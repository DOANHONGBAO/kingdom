#include "world/World.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace kingdom;

void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

void checkSight(const World &w) {
    check(w.ray({8, 10}, {11, 10}).blocked, "Straight shot crossed mountains");
    check(!w.visible({11, 10}, {8, 10}, 50, true), "Revealed target behind mountain");
    check(w.ray({9, 9}, {8, 10}).blocked && w.ray({8, 10}, {9, 9}).blocked,
          "Ray slipped through mountain corner");
    check(!w.ray({5, 6}, {11, 6}).blocked && w.visible({11, 6}, {5, 6}, 6),
          "Water should allow sight and projectiles");
    check(w.ray({9, 13}, {8, 13}).forest == 1 && w.ray({8, 13}, {9, 13}).forest == 0,
          "Only the destination counts toward depth on adjacent cells");
    check(w.visible({13, 13}, {8, 13}, 7) && !w.visible({13, 13}, {8, 13}, 6),
          "Forest detection penalty");
    check(w.ray({9, 13}, {6, 13}).forest == 2 && !w.visible({9, 13}, {6, 13}, 30),
          "Deep forest should conceal targets");
    check(w.visible({9, 13}, {7, 13}, 2, true) && !w.visible({9, 13}, {7, 13}, 1, true) &&
              !w.visible({9, 13}, {7, 13}, 30),
          "Reveal bypasses forest only and must not poison cache");
    check(w.revealDuration == 2.5f && w.ambushBonus == 0.5f, "Map 1 combat rules");
    check(!w.visible({0, -1}, {3, 3}, 50, true), "Out-of-map sight");
    check(w.visible(w.keep, w.keep, 0), "Zero-length ray");
}

// Independent Dijkstra baseline using a linear scan instead of the A* queue.
void checkRoutes(const World &w, bool enemy) {
    const auto id = [&](Cell c) { return c.y * w.width + c.x; };
    const auto cell = [&](int n) { return Cell{n % w.width, n / w.width}; };
    const int count = w.width * w.height;
    const Cell origin = enemy ? w.spawn : w.starts.front();
    std::vector<float> dist(count, std::numeric_limits<float>::infinity());
    std::vector<bool> visited(count);
    dist[id(origin)] = 0;
    for (;;) {
        int best = -1;
        for (int n = 0; n < count; ++n)
            if (!visited[n] && std::isfinite(dist[n]) && (best == -1 || dist[n] < dist[best])) best = n;
        if (best == -1) break;
        visited[best] = true;
        const Cell c = cell(best);
        for (Cell next :
             {Cell{c.x + 1, c.y}, Cell{c.x - 1, c.y}, Cell{c.x, c.y + 1}, Cell{c.x, c.y - 1}})
            if (w.passable(next, enemy))
                dist[id(next)] = std::min(dist[id(next)], dist[best] + 1.0f / w.speed(next));
    }
    for (int n = 0; n < count; ++n) {
        const Cell goal = cell(n);
        const auto route = w.path(origin, goal, enemy);
        if (!visited[n] || origin == goal) {
            check(route.empty(), "Unexpected route");
            continue;
        }
        Cell prev = origin;
        float cost = 0;
        for (Cell c : route) {
            check(w.passable(c, enemy) && std::abs(c.x - prev.x) + std::abs(c.y - prev.y) == 1,
                  "Route contains an illegal step");
            if (enemy)
                check(c.x >= w.keep.x && c.y <= w.keep.y, "Flanked keep");
            else
                check(!w.forbidden(c), "Crossed portal exclusion zone");
            cost += 1.0f / w.speed(c);
            prev = c;
        }
        check(prev == goal && std::abs(cost - dist[n]) < 0.0001f, "A* cost differs from Dijkstra");
    }
}

void checkMap(const World &w) {
    check(w.width == 32 && w.height == 20 && w.waves == 12, "Map 1 layout");
    check(w.coverAt({17, 8}) == .15f && w.coverAt({6, 9}) == .08f && w.coverAt({12, 5}) == .12f &&
              w.coverAt({8, 13}) == w.coverMiss,
          "Soft cover penalties");
    check(w.mines.size() == 3 && w.starts.size() == 8, "Map 1 placements");
    check(!w.passable(w.keep, true) && !w.passable(w.portal, true), "Building occupancy");
    check(w.forbidden({27, 4}) && !w.passable({27, 4}) && w.passable({27, 4}, true),
          "Portal exclusion zone");
    check(w.speed({8, 13}) == 0.8f && w.speed({9, 13}) == 1.0f, "Movement rules");
    check(!w.path(w.spawn, {w.keep.x + 1, w.keep.y}, true).empty(), "No path for wave");
    check(w.path({-1, 0}, w.spawn).empty(), "Invalid origin");
    check(w.path({5, 6}, {11, 6}, false, Cell{8, 6}, 3).empty(), "Chase left leash");
    const auto detour = w.path({5, 6}, {11, 6}, false, Cell{8, 6}, 4);
    check(detour.size() > 6, "No legal detour around lake");
    for (Cell c : detour)
        check(std::hypot(c.x - 8, c.y - 6) <= 4, "Detour left leash");
}
} // namespace

int main(int argc, char **argv) try {
    check(argc == 2, "Usage: world_tests <dataDir>");
    const kingdom::World world(argv[1]);
    checkMap(world);
    checkSight(world);
    checkRoutes(world, false);
    checkRoutes(world, true);
    std::cout << "Map, occlusion, reveal, leash and weighted path checks passed\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
