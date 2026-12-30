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
    // Desert: rippled sand with a few oases.
    {{0xb98a55, 0xc4965e, 0xcea267, 0xd7ad70, 0xdfb87a, 0xe7c487},
     {0xa57c55, 0xaf865c},
     0x8d6646,
     {0x4fa39a, 0x3d8f92, 0x2f7a86},
     {0x8fae62, 0xb39a5c},
     .70f},
    // Snow: wind-packed snow around frozen lakes.
    {{0xa9bfdc, 0xb6cae2, 0xc3d5e8, 0xcfdfed, 0xdae7f1, 0xe5eff5},
     {0x93a0b8, 0x9ca9bf},
     0x7f8ca8,
     {0x86b9dc, 0x74a9d2, 0x659bc8},
     {0xf2f8fb, 0x9db4d2},
     .62f},
    // Eclipse: violet slate over a starry void.
    {{0x2c2746, 0x332d50, 0x3a3359, 0x413962, 0x49406b, 0x524876},
     {0x6b5f92, 0x75689c},
     0x241f3b,
     {0x1a1533, 0x130f28, 0x0d0a1f},
     {0x7a57a8, 0x3b2c5c},
     .62f},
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
        if (map == Map::Desert && noise(x / 5, y, 3) > .86f) return {0x6cbcae, true};
        if (map == Map::Snow && std::abs(noise(x, y, 21) - .5f) < .018f) return {0xb8dcf0, true}; // Cracks
        if (map == Map::Eclipse && q % 97 == 0) return {q % 5 ? 0x8a7ac0u : 0xf0e2ffu, true};     // Stars
        return {p.pool[level < .03f ? 0 : level < .085f ? 1 : 2], true};
    }
    if (level > -.02f) return {p.shore[0]};
    if (level > -.035f) return {p.shore[1]};
    if (map == Map::Hell && std::abs(noise(x, y, 37) - .5f) < .012f && noise(x, y, 83) > .5f)
        return {q % 3 ? 0x6b2a26u : 0x8f3c26u}; // Thin glowing cracks
    if (map == Map::Desert && std::sin(y * .55f + 5 * noise(x, y, 31)) > .88f) return {p.tones[std::max(0, shade - 1)]};
    if (map == Map::Eclipse && std::abs(noise(x, y, 41) - .5f) < .01f && noise(x, y, 83) > .5f)
        return {q % 3 ? 0x5e3f8au : 0x8a5cc0u};
    if (q % 87 == 0) return {p.tones[0]};
    if (q % 79 == 0) return {p.tones[5]};
    return {p.tones[shade]};
}

Prop decorate(Map map, unsigned h, bool pool) {
    const float scale = 2 + (h >> 5) % 3 * .25f;
    const unsigned pick = (h >> 12) % 100;
    const bool landmark = h % 127 == 4, tall = h % 11 == 1, middle = h % 6 == 0;
    if (map == Map::Meadow) {
        if (pool) return {};
        if (landmark) return {(h >> 8) % 2 ? "meadowmill" : "meadowhouse", 2, true};
        if (tall) return {pick < 58 ? "meadowoak" : "meadowpine", scale, true};
        if (middle) return {pick < 68 ? "meadowbush" : "meadowrock", 2, true};
        return pick < 26 ? Prop{"meadowgrass", 2} : pick < 44 ? Prop{"meadowflowers", 2} : Prop{};
    }
    if (map == Map::Graveyard) {
        if (pool) return {};
        if (landmark) return {"gravecrypt", 2, true};
        if (tall) return {pick < 74 ? "gravetree" : "gravelamp", pick < 74 ? scale : 2, true};
        if (middle) return {pick < 48 ? "gravestone" : pick < 76 ? "gravecross" : "gravefence", 2, true};
        return pick < 36 ? Prop{"gravetuft", 2} : Prop{};
    }
    if (map == Map::Ash) {
        if (pool) return {};
        if (landmark) return {"ashidol", 2, true};
        if (tall) return {pick < 64 ? "ashtree" : "ashrock", scale, true};
        if (middle) return {pick < 52 ? "ashstump" : "ashrock", pick < 52 ? 2 : 1.5f, true};
        return pick < 34 ? Prop{"ashgrass", 2} : Prop{};
    }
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
    if (map == Map::Desert) {
        if (pool) return {};
        if (landmark) return {(h >> 8) % 2 ? "desertpyramid" : "desertobelisk", 2.25f, true};
        if (tall) return {pick < 62 ? "desertcactus" : "desertpalm", scale, true};
        if (middle) return pick < 55 ? Prop{"desertrock", 2, true} : pick < 70 ? Prop{"hellbones", 2} : Prop{};
        return pick < 30 ? Prop{"desertgrass", 2} : Prop{};
    }
    if (map == Map::Snow) {
        if (pool) return {};
        if (landmark) return {(h >> 8) % 2 ? "iceigloo" : "icesnowman", 2.25f, true};
        if (tall) return {pick < 72 ? "icepine" : "icecrystal", scale, true};
        if (middle) return pick < 30 ? Prop{"icecrystal", 1.5f, true} : Prop{"icedrift", 2};
        return pick < 22 ? Prop{"icedrift", 1.5f} : Prop{};
    }
    if (map == Map::Eclipse) {
        if (pool) return pick < 12 ? Prop{"voidshard", 2} : Prop{};
        if (landmark) return {"voidgate", 2.25f, true};
        if (tall) return {pick < 60 ? "voidtree" : "voidobelisk", scale, true};
        if (middle) return {"voidshard", 2, true};
        return pick < 34 ? Prop{"voidflower", 2} : Prop{};
    }
    if (pool) return {};
    if (landmark) return {"hellgate", 2.25f, true};
    if (tall) return {pick < 45 ? "helltree" : pick < 80 ? "hellspikes" : "hellbrazier", scale, true};
    if (middle) return {pick < 45 ? "hellskulls" : "hellspikes", pick < 45 ? 2 : 1.5f, true};
    return pick < 24 ? Prop{"hellbones", 2} : pick < 31 ? Prop{"hellember", 2} : Prop{};
}

int propFrame(std::string_view key, unsigned cell, float time) {
    if (key == "hellbrazier") return int(time * 7 + cell % 7);
    if (key == "meadowmill" || key == "gravelamp") return int(time * 5 + cell % 7);
    return int((cell >> 16) % 60);
}
} // namespace arena
