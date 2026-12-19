#include "World.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>

namespace kingdom {
namespace {

using Json = nlohmann::json;

Json read(const std::filesystem::path &file) {
    std::ifstream stream(file);
    if (!stream) throw std::runtime_error("Could not read " + file.string());
    return Json::parse(stream);
}

Cell cell(const Json &value) {
    if (!value.is_array() || value.size() != 2 || !value.at(0).is_number_integer() ||
        !value.at(1).is_number_integer())
        throw std::runtime_error("Expected map coordinate [x,y]");
    return {value.at(0).get<int>(), value.at(1).get<int>()};
}

int distanceSquared(Cell a, Cell b) {
    const int dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

} // namespace

World::World(const std::filesystem::path &dataDir) {
    const auto config = read(dataDir / "terrain.json");
    const auto map = read(dataDir / "maps/map1.json");

    std::unordered_map<char, Terrain> legend;
    const std::array names{"plains", "forest", "lake", "mountain"};
    for (std::size_t i = 0; i < names.size(); ++i) {
        const auto &rule = config.at(names[i]);
        auto symbol = rule.at("symbol").get<std::string>();
        if (symbol.size() != 1 || !legend.emplace(symbol[0], static_cast<Terrain>(i)).second)
            throw std::runtime_error("Terrain symbols must be unique single characters");
        speeds_[i] = rule.at("speed").get<float>();
        opaque_[i] = rule.at("opaque").get<bool>();
        const bool walkable = i == int(Terrain::Plains) || i == int(Terrain::Forest);
        if (!std::isfinite(speeds_[i]) || (walkable ? speeds_[i] <= 0 : speeds_[i] != 0) ||
            opaque_[i] != (i == int(Terrain::Mountain)))
            throw std::runtime_error("Invalid terrain movement or opacity");
    }
    const auto &forest = config.at("forest");
    forestDepth_ = forest.at("max_depth").get<int>();
    forestPenalty_ = forest.at("vision_penalty").get<float>();
    revealDuration = forest.at("reveal_duration").get<float>();
    ambushBonus = forest.at("ambush_bonus").get<float>();
    forestMiss = forest.at("miss_per_tile").get<float>();
    coverMiss = forest.at("cover_miss").get<float>();
    if (forestDepth_ < 0 || forestPenalty_ < 0 || revealDuration <= 0 || ambushBonus < 0 ||
        forestMiss < 0 || forestMiss > 1 || coverMiss < 0 || coverMiss > 1)
        throw std::runtime_error("Invalid forest configuration");

    const auto rows = map.at("rows").get<std::vector<std::string>>();
    if (rows.empty() || rows.front().empty() || rows.size() > 256 || rows.front().size() > 256)
        throw std::runtime_error("Invalid map size");
    width = static_cast<int>(rows.front().size());
    height = static_cast<int>(rows.size());
    for (const auto &row : rows) {
        if (row.size() != rows.front().size()) throw std::runtime_error("Unequal map row lengths");
        for (const char symbol : row) {
            if (!legend.contains(symbol)) throw std::runtime_error("Unknown terrain symbol");
            tiles_.push_back(legend.at(symbol));
        }
    }
    rays_.resize(tiles_.size());
    keep = cell(map.at("keep"));
    portal = cell(map.at("portal"));
    spawn = cell(map.at("spawn"));
    waves = map.at("waves").get<int>();
    exclusionRadius_ = map.at("forbidden_radius").get<int>();
    for (const auto &value : map.at("starts"))
        starts.push_back(cell(value));
    for (const auto &value : map.at("mines")) {
        const auto c = cell(value.is_array() ? value : value.at("cell"));
        const auto ore = value.is_array() ? "gold" : value.at("ore").get<std::string>();
        if (mineAt(c)) throw std::runtime_error("Duplicate mine");
        if (ore == "gold")
            mines.push_back({c, Ore::Gold});
        else if (ore == "iron")
            mines.push_back({c, Ore::Iron});
        else if (ore == "diamond")
            mines.push_back({c, Ore::Diamond});
        else
            throw std::runtime_error("Unknown ore type");
    }
    if (map.contains("cover")) {
        for (auto &[kind, locations] : map.at("cover").items()) {
            const float miss = config.at("cover_miss").at(kind);
            for (const auto &value : locations) {
                auto c = cell(value);
                if (!passable(c) || terrain(c) != Terrain::Plains || miss <= 0 || miss > 1 ||
                    coverAt(c) > 0)
                    throw std::runtime_error("Invalid soft cover position or miss rate");
                covers.push_back({c, kind, miss});
            }
        }
    }
    if (!inside(keep) || !inside(portal) || keep.x >= width / 2 || keep.y < height / 2 ||
        portal.x < width / 2 || portal.y >= height / 2 || waves <= 0 || exclusionRadius_ < 1 ||
        speed(keep) == 0 || speed(portal) == 0 || !passable(spawn, true) || starts.empty())
        throw std::runtime_error("Invalid map objectives");

    for (int y = keep.y; y <= keep.y + 3; ++y)
        for (int x = keep.x - 4; x <= keep.x; ++x)
            if (terrain({x, y}) != Terrain::Plains)
                throw std::runtime_error("Keep courtyard must be on level ground");
    const Cell front{keep.x + 1, keep.y}, flank{keep.x, keep.y - 1};
    if (!passable(front) || !passable(flank) || path(spawn, front, true).empty() ||
        path(spawn, flank, true).empty())
        throw std::runtime_error("Missing siege route");
    const auto validate = [&](Cell c) {
        if (!passable(c) || (c != front && path(front, c).empty()))
            throw std::runtime_error("Unreachable unit or mine");
    };
    for (Cell c : starts)
        validate(c);
    for (const auto &mine : mines)
        validate(mine.cell);
}

const Mine *World::mineAt(Cell c) const {
    for (const auto &mine : mines)
        if (mine.cell == c) return &mine;
    return nullptr;
}

float World::coverAt(Cell c) const {
    if (terrain(c) == Terrain::Forest) return coverMiss;
    for (const auto &spot : covers)
        if (c == spot.cell) return spot.miss;
    return 0;
}

bool World::inside(Cell c) const { return c.x >= 0 && c.y >= 0 && c.x < width && c.y < height; }

Terrain World::terrain(Cell c) const { return inside(c) ? tiles_[index(c)] : Terrain::Mountain; }

bool World::forbidden(Cell c) const {
    return inside(c) && std::max(std::abs(c.x - portal.x), std::abs(c.y - portal.y)) <= exclusionRadius_;
}

float World::speed(Cell c) const { return speeds_[static_cast<std::size_t>(terrain(c))]; }

bool World::passable(Cell c, bool enemy) const {
    if (!inside(c) || inKeep(c) || c == portal || speed(c) <= 0) return false;
    return enemy ? (c.x >= keep.x && c.y <= keep.y) : !forbidden(c);
}

Ray World::trace(Cell from, Cell to) const {
    const auto opaque = [&](Cell c) { return opaque_[static_cast<std::size_t>(terrain(c))]; };
    const int dx = std::abs(to.x - from.x), dy = std::abs(to.y - from.y);
    const int sx = to.x > from.x ? 1 : -1, sy = to.y > from.y ? 1 : -1;
    // Center-to-center DDA. Cross-multiply boundary times to catch exact corners.
    int tx = dy, ty = dx, depth = 0;
    Cell c = from;
    while (c != to) {
        if (tx == ty && (opaque({c.x + sx, c.y}) || opaque({c.x, c.y + sy}))) return {true, depth};
        const bool stepX = tx <= ty, stepY = ty <= tx;
        if (stepX) {
            c.x += sx;
            tx += 2 * dy;
        }
        if (stepY) {
            c.y += sy;
            ty += 2 * dx;
        }
        if (opaque(c)) return {true, depth};
        if (terrain(c) == Terrain::Forest) ++depth;
    }
    return {false, depth};
}

Ray World::ray(Cell from, Cell to) const {
    if (!inside(from) || !inside(to)) return {true, 0};
    // Keep the cache local to the viewing radius even on a 100 x 100 battlefield.
    constexpr int radius = 12, span = 2 * radius + 1;
    const int dx = to.x - from.x, dy = to.y - from.y;
    if (std::abs(dx) > radius || std::abs(dy) > radius) return trace(from, to);
    // Immutable terrain, lazy rows by observer. Zero is uncached, sign encodes
    // hard blockage and magnitude is depth + 1. Rays are directional.
    auto &row = rays_[index(from)];
    if (row.empty()) row.resize(span * span);
    auto &entry = row[(dy + radius) * span + dx + radius];
    if (entry == 0) {
        const auto result = trace(from, to);
        entry = static_cast<std::int16_t>((result.blocked ? -1 : 1) * (1 + result.forest));
    }
    return {entry < 0, std::abs(entry) - 1};
}

bool World::visible(Cell from, Cell to, float range, bool revealed) const {
    if (!inside(from) || !inside(to) || range < 0) return false;
    const float d2 = static_cast<float>(distanceSquared(from, to));
    if (d2 > range * range) return false;
    const auto sight = ray(from, to);
    if (sight.blocked) return false;
    if (revealed) return true;
    const float remaining = range - forestPenalty_ * sight.forest;
    return sight.forest <= forestDepth_ && remaining >= 0 && d2 <= remaining * remaining;
}

std::vector<Cell> World::path(Cell from, Cell to, bool enemy, std::optional<Cell> anchor,
                              float leash) const {
    const auto allowed = [&](Cell c) {
        return passable(c, enemy) && (!anchor || distanceSquared(c, *anchor) <= leash * leash);
    };
    if ((anchor && (!inside(*anchor) || leash < 0)) || from == to || !allowed(from) || !allowed(to))
        return {};

    struct Node {
        Cell c;
        float cost, estimate;
        int deviation;
        bool operator<(const Node &b) const {
            if (estimate != b.estimate) return estimate > b.estimate;
            if (deviation != b.deviation) return deviation > b.deviation;
            return cost < b.cost;
        }
    };
    std::priority_queue<Node> open;
    std::vector<float> best(tiles_.size(), std::numeric_limits<float>::infinity());
    std::vector<Cell> parent(tiles_.size());
    const float fastest = *std::max_element(speeds_.begin(), speeds_.end());
    best[index(from)] = 0;
    open.push({from, 0, 0, 0});
    constexpr Cell moves[]{{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
    while (!open.empty()) {
        const auto node = open.top();
        open.pop();
        if (node.cost > best[index(node.c)]) continue;
        if (node.c == to) {
            std::vector<Cell> route;
            for (Cell c = to; c != from; c = parent[index(c)])
                route.push_back(c);
            std::reverse(route.begin(), route.end());
            return route;
        }
        for (Cell step : moves) {
            const Cell next{node.c.x + step.x, node.c.y + step.y};
            if (!allowed(next)) continue;
            const float cost = node.cost + 1.0f / speed(next);
            if (cost >= best[index(next)]) continue;
            best[index(next)] = cost;
            parent[index(next)] = node.c;
            const float h = (std::abs(next.x - to.x) + std::abs(next.y - to.y)) / fastest;
            // Prefer equally short paths close to the direct line.
            const int deviation =
                std::abs((next.x - from.x) * (to.y - from.y) - (next.y - from.y) * (to.x - from.x));
            open.push({next, cost, cost + h, deviation});
        }
    }
    return {};
}

} // namespace kingdom
