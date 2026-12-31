#include "Hazards.hpp"
#include "Run.hpp"
#include <cmath>

namespace arena {
namespace {
constexpr float step = 1.f / 60.f;
constexpr unsigned textures[][2]{
    {0x713b52, 0xa34e69}, {0x3e345a, 0x705aa9}, {0x68414a, 0xaf6857},
    {0x325973, 0x58a5a0}, {0x678fbd, 0xbddaff}, {0xba4127, 0xff9649},
    {0xac6835, 0xe1aa58}, {0x77aadf, 0xc8edff}, {0x5a3a8c, 0xa16fdd}
};
} // namespace

TerrainSample sampleTerrain(Map map, int stage, int room, int w, int h, int x, int y) {
    if (x < 0 || y < 0 || x >= w || y >= h) return {};
    const int id = 3 * (stage - 1) + room - 1; // Three rooms per stage, as in Art.
    const int i = x + id * 216, j = y + id * 45;
    const auto q = hash(i, j);
    const float n = .48f * noise(i, j, 57) + .26f * noise(i, j, 23) + .17f * noise(i, j, 6) + .09f * noise(i, j, 2);
    const int shade = std::clamp(int(n * 8) - 1, 0, 5);
    const float main = (h / 2) + 34 * std::sin(x * .016f + id) + 63 * std::sin(x * .006f + id * .67f);
    const float branch = w * .5f + 108 * std::sin(.011f * y + id) + 36 * std::sin(.023f * y);
    const float edge = std::min(std::abs(y - main), std::abs(x - branch) * 1.35f) +
                       14 * (noise(i, j, 17) - .5f) + (q % 5);
    Ground ground{};
    if (map >= Map::Swamp) ground = paint(map, i, j, shade, edge);
    else {
        const unsigned colors[][6] = {
            {0x4c8e59, 0x5b9a57, 0x68a759, 0x72af5a, 0x7db65f, 0x88bf65},
            {0x477378, 0x50807b, 0x548783, 0x5e9488, 0x659d90, 0x73a89b},
            {0x524357, 0x59485c, 0x644e60, 0x6b5260, 0x765962, 0x805f62}
        };
        const unsigned roads[][3]{{0xa89159, 0xd6b472, 0xcda66b}, {0x627577, 0x9a9680, 0x958c78},
                                  {0x433d50, 0x8a685f, 0x956d60}};
        const int biome = static_cast<int>(map);
        ground.color = edge < 16 ? roads[biome][edge > 13 ? 0 : shade > 2 ? 1 : 2]
                                 : colors[biome][q % 87 == 0 ? 0 : q % 79 == 0 ? 5 : shade];
    }

    // Paths and the immediate spawn stay safe. Existing water, ice and lava supply the exact masks.
    const bool safe = std::abs(x - w / 2) < 48 && std::abs(y - h / 2) < 44;
    const bool natural = map == Map::Swamp || map == Map::Hell || map == Map::Snow ||
                         map == Map::Heaven || map == Map::Eclipse;
    // On the other maps, place one small, patterned patch per terrain cell. Oases remain safe.
    constexpr int cell = 180;
    const unsigned patch = hash(x / cell + id, y / cell);
    const int dx = x % cell - (50 + int(patch % 81));
    const int dy = y % cell - (46 + int((patch >> 8) % 87));
    const bool patchHere = dx * dx + 2 * dy * dy <= 38 * 38;
    if (safe || edge < 16 || !(natural ? ground.pool : patchHere && !ground.pool))
        return {ground.color, ground.pool};

    const auto &palette = textures[static_cast<int>(map)];
    const bool stripes = (x + y * 2) % 12 < 2;
    return {palette[stripes || q % 19 == 0], ground.pool, hazardFor(map)};
}

const char *hazardHint(Hazard hazard) {
    switch (hazard) {
    case Hazard::Brambles: return "Bụi gai   ·   Đi chậm nhẹ";
    case Hazard::Graves: return "Âm khí   ·   Hồi lướt chậm";
    case Hazard::Ash: return "Tro nóng   ·   Hồi máu yếu";
    case Hazard::Bog: return "Bùn lầy   ·   Đi chậm";
    case Hazard::Wind: return "Luồng gió   ·   Đẩy sang phải";
    case Hazard::Lava: return "Dung nham   ·   Gây cháy";
    case Hazard::Heat: return "Cát nóng   ·   Lướt ngắn hơn";
    case Hazard::Ice: return "Băng   ·   Trượt khi đổi hướng";
    case Hazard::Rift: return "Khe hư không   ·   Nhận thêm sát thương";
    default: return "";
    }
}

Hazard Run::hazardAt(float x, float y) const {
    if (x < left || y < top || x >= right || y >= bottom) return Hazard::None;
    return sampleTerrain(mapFor(progress.stage, room), progress.stage, room,
                         int((right - left) / 4), int((bottom - top) / 4),
                         int((x - left) / 4), int((y - top) / 4)).hazard;
}

Vec Run::terrainMotion(Vec requested, Hazard ground, bool dashing) {
    const float speed = dashing ? dashSpeed_ : player.speed;
    Vec velocity{requested.x * speed, requested.y * speed};
    if (ground == Hazard::Ice && !dashing) {
        velocity.x = std::lerp(terrainVelocity_.x, velocity.x, .075f);
        velocity.y = std::lerp(terrainVelocity_.y, velocity.y, .075f);
    }
    if (ground == Hazard::Wind) velocity.x += 46;
    if (!dashing) {
        const float walking = ground == Hazard::Bog ? .65f : ground == Hazard::Brambles ? healthTuning_.brambleWalk : 1.f;
        velocity.x *= walking;
        velocity.y *= walking;
    }
    if (ground == Hazard::Heat && dashing) { velocity.x *= .72f; velocity.y *= .72f; }
    terrainVelocity_ = velocity;
    return {velocity.x * step, velocity.y * step};
}

void Run::tickTerrain() {
    const auto underfoot = hazardAt(player.x, player.y);
    if (underfoot == Hazard::Lava) terrainBurn = healthTuning_.burnSeconds;
    else terrainBurn = std::max(0.f, terrainBurn - step);
    terrainDamageClock_ = std::max(0.f, terrainDamageClock_ - step);
    if (terrainDamageClock_ > .0001f || terrainBurn <= 0) return;
    // A room-wide burn timer prevents leaving and reentering lava to restart the damage cadence.
    terrainDamageClock_ = healthTuning_.terrainInterval;
    loseHealth(float(healthTuning_.terrainDamage));

}
} // namespace arena
