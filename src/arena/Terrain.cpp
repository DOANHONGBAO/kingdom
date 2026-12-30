#include "Terrain.hpp"
#include <cmath>

namespace arena {
unsigned hash(int x, int y) {
    unsigned n = unsigned(x) * 14987551u + unsigned(y) * 2654435761u;
    n = (n ^ (n >> 16)) * 0x7feb352du;
    n = (n ^ (n >> 15)) * 0x846ca68bu;
    return n ^ (n >> 16);
}
float noise(int x, int y, int period) {
    auto sample = [](int i, int j) { return (hash(i, j) & 255) / 255.f; };
    int i = x / period, j = y / period;
    float a = float(x % period) / period, b = float(y % period) / period;
    return std::lerp(std::lerp(sample(i, j), sample(i + 1, j), a),
                     std::lerp(sample(i, j + 1), sample(i + 1, j + 1), a), b);
}
namespace {
struct Palette {
    unsigned tones[6];
    unsigned path[2], pathEdge;
    unsigned pool[3], shore[2]; // Pool from its rim to its center. Shore from the water outwards.
    float level;                // Noise above this value becomes a pool.
};
constexpr Palette palettes[] = {
    // Swamp: wet moss, mud and still green water.
    {{0x3f5a44, 0x486548, 0x526f4b, 0x5c784d, 0x678250, 0x738b56},
     {0x7a6547, 0x84704e},
     0x5e5340,
     {0x39655f, 0x2f5857, 0x284b50},
     {0x6f8a5a, 0x4c5a3f},
     .60f},
    // Heaven: cloud floor over open sky, with a pale marble road.
    {{0xc0b4ce, 0xcabdd2, 0xd4c7d6, 0xdcd0d9, 0xe4d9dc, 0xebe2df},
     {0xe9cf94, 0xf0daa4},
     0xc4984f,
     {0x86aede, 0x739fd8, 0x6391d0},
     {0xfbf7f4, 0xf0e8ea},
     .61f},
    // Hell: scorched rock. The lava stays darker than hostile shots and boss warnings.
    {{0x33222d, 0x3b2731, 0x432c35, 0x4b3139, 0x53373d, 0x5c3e42},
     {0x6d4f4f, 0x765755},
     0x2a1c26,
     {0x6b2422, 0x82301f, 0x984020},
     {0x1f151d, 0x291b24},
     .67f},
};
} // namespace

Ground paint(Map map, int x, int y, int shade, float trail) {
    const auto &p = palettes[int(map) - int(Map::Swamp)];
    const auto q = hash(x, y);
    if (trail < 16) {
        if (trail > 13) return {p.pathEdge};
        // Heaven's road is laid in offset slabs. The others are bare earth.
        if (map == Map::Heaven && (y % 9 == 0 || (x + y / 9 * 7) % 15 == 0)) return {0xd2b272};
        return {p.path[shade > 2]};
    }
    const float depth =
        .74f * noise(x, y, 61) + .2f * noise(x, y, 19) + .06f * noise(x, y, 4) - p.level;
    // Pools fade out towards a path so that the road stays readable.
    const float level = depth - (trail < 40 ? (40 - trail) * .008f : 0);
    if (level > 0) {
        if (map == Map::Swamp && q % 61 == 0) return {0x5f8a63, true}; // Duckweed
        if (map == Map::Swamp && level > .04f && noise(x / 5, y, 3) > .86f) return {0x4a7a71, true};
        if (map == Map::Heaven && noise(x / 4, y, 5) > .83f) return {0x9cc0e8, true};
        if (map == Map::Hell && noise(x, y, 5) > .78f) return {0x5a1f20, true};
        return {p.pool[level < .03f ? 0 : level < .085f ? 1 : 2], true};
    }
    if (level > -.02f) return {p.shore[0]};
    if (level > -.035f) return {p.shore[1]};
    if (map == Map::Hell && std::abs(noise(x, y, 37) - .5f) < .012f && noise(x, y, 83) > .5f)
        return {q % 3 ? 0x6b2a26u : 0x8f3c26u}; // Thin glowing cracks
    if (q % 87 == 0) return {p.tones[0]};
    if (q % 79 == 0) return {p.tones[5]};
    return {p.tones[shade]};
}

Prop decorate(Map map, unsigned h, bool pool) {
    const float scale = 2 + (h >> 5) % 3 * .25f;
    const unsigned pick = (h >> 12) % 100;
    const bool landmark = h % 127 == 4, tall = h % 11 == 1, middle = h % 6 == 0;
    if (map == Map::Swamp) {
        if (pool) return pick < 34 ? Prop{"swamplily", 2} : pick < 50 ? Prop{"swampreeds", 2} : Prop{};
        if (landmark) return {"swamphut", 2.5f, true};
        if (tall) return {pick < 68 ? "swamptree" : "swampsnag", scale, true};
        if (middle) return {pick < 50 ? "swampshroom" : "swamplog", 2, true};
        return pick < 48 ? Prop{"swampreeds", 2} : Prop{};
    }
    if (map == Map::Heaven) {
        if (pool) return pick < 22 ? Prop{"heavencloud", scale} : Prop{};
        if (landmark) return {(h >> 8) % 2 ? "heavengate" : "heavenangel", 2.25f, true};
        if (tall) return {pick < 56 ? "heaventree" : "heavencolumn", scale, true};
        if (middle) return pick < 28 ? Prop{"heavenruin", 2, true} : Prop{"heavencloud", 2};
        return pick < 52 ? Prop{"heavenflowers", 2} : Prop{};
    }
    if (pool) return {};
    if (landmark) return {"hellgate", 2.25f, true};
    if (tall) return {pick < 45 ? "helltree" : pick < 80 ? "hellspikes" : "hellbrazier", scale, true};
    if (middle) return {pick < 45 ? "hellskulls" : "hellspikes", pick < 45 ? 2 : 1.5f, true};
    return pick < 24 ? Prop{"hellbones", 2} : pick < 31 ? Prop{"hellember", 2} : Prop{};
}

int propFrame(std::string_view key, unsigned cell, float time) {
    // Windmill sails, blinking stump, glowing buds, weeping idol and the brazier flame.
    if (key == "mill" || key == "thorns" || key == "eye" || key == "idol") return int(time * 4 + cell % 7);
    if (key == "hellbrazier") return int(time * 7 + cell % 7);
    if (key == "house") return 0; // The other two frames are its burnt and collapsed states.
    return int((cell >> 16) % 60);
}
} // namespace arena
