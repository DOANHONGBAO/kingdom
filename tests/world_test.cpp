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
    check(w.ray({13, 86}, {16, 86}).blocked, "Straight shot crossed mountains");
    check(!w.visible({16, 86}, {13, 86}, 50, true), "Revealed target behind mountain");
    check(w.ray({14, 85}, {13, 86}).blocked && w.ray({13, 86}, {14, 85}).blocked,
          "Ray slipped through mountain corner");
    check(!w.ray({10, 82}, {16, 82}).blocked && w.visible({16, 82}, {10, 82}, 6),
          "Water should allow sight and projectiles");
    check(w.ray({14, 89}, {13, 89}).forest == 1 && w.ray({13, 89}, {14, 89}).forest == 0,
          "Only the destination counts toward depth on adjacent cells");
    check(w.visible({18, 89}, {13, 89}, 7) && !w.visible({18, 89}, {13, 89}, 6),
          "Forest detection penalty");
    check(w.ray({14, 89}, {11, 89}).forest == 2 && !w.visible({14, 89}, {11, 89}, 30),
          "Deep forest should conceal targets");
    check(w.visible({14, 89}, {12, 89}, 2, true) && !w.visible({14, 89}, {12, 89}, 1, true) &&
              !w.visible({14, 89}, {12, 89}, 30),
          "Reveal bypasses forest only and must not poison cache");
    check(w.revealDuration == 2.5f && w.ambushBonus == 0.5f, "Map 1 combat rules");
    check(!w.visible({0, -1}, {3, 7}, 50, true), "Out-of-map sight");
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
    // Sample routes across the whole grid, including corners and both objectives.
    for (int n = 0; n < count; ++n) {
        if (n % 37 && n != count - 1 && n != id(w.spawn) && n != id(w.keep)) continue;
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
    check(w.width == 100 && w.height == 100 && w.waves == 12, "Map 1 layout");
    check(w.keep == Cell{7, 93} && w.portal == Cell{97, 2} && w.spawn == Cell{94, 4},
          "Map 1 objectives");
    check(w.coverAt({22, 84}) == .15f && w.coverAt({11, 85}) == .08f && w.coverAt({17, 81}) == .12f &&
              w.coverAt({13, 89}) == w.coverMiss,
          "Soft cover penalties");
    check(w.mines.size() == 9 && w.starts.size() == 8, "Map 1 placements");
    check(w.mineAt({11, 89}) && w.mineAt({11, 89})->ore == Ore::Gold && w.mineAt({20, 84}) &&
              w.mineAt({20, 84})->ore == Ore::Iron && w.mineAt({28, 87}) &&
              w.mineAt({28, 87})->ore == Ore::Diamond && !w.mineAt(w.keep),
          "Map 1 ore types");
    for (int x = 3; x <= 7; ++x)
        for (int y = 93; y <= 96; ++y)
            check(w.terrain({x, y}) == Terrain::Plains && !w.passable({x, y}), "Keep overlaps terrain");
    check(!w.passable(w.keep, true) && !w.passable(w.portal, true), "Building occupancy");
    for (int y = 0; y < w.height; ++y)
        for (int x = 0; x < w.width; ++x) {
            const Cell c{x, y};
            check(w.forbidden(c) == (x >= 95 && y <= 4), "Portal zone should be exactly 5x5");
            if (w.forbidden(c))
                check(!w.passable(c) && (c == w.portal || w.passable(c, true)), "Portal barrier");
        }
    check(w.passable(w.spawn) && !w.path({96, 2}, w.spawn, true).empty(), "Blocked portal exit");
    check(w.speed({13, 89}) == 0.8f && w.speed({14, 89}) == 1.0f, "Movement rules");
    check(!w.path(w.spawn, {w.keep.x + 1, w.keep.y}, true).empty(), "No path for wave");
    check(w.path({-1, 0}, w.spawn).empty(), "Invalid origin");
    check(w.path({10, 82}, {16, 82}, false, Cell{13, 82}, 3).empty(), "Chase left leash");
    const auto detour = w.path({10, 82}, {16, 82}, false, Cell{13, 82}, 4);
    check(detour.size() > 6, "No legal detour around lake");
    for (Cell c : detour)
        check(std::hypot(c.x - 13, c.y - 82) <= 4, "Detour left leash");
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
