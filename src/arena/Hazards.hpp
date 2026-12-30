#pragma once
#include "Terrain.hpp"

namespace arena {
enum class Hazard { None, Brambles, Graves, Ash, Bog, Wind, Lava, Heat, Ice, Rift };
struct TerrainSample {
    unsigned color{};
    bool pool{};
    Hazard hazard{};
};
// x and y are ground texels. Each texel covers exactly four world units.
TerrainSample sampleTerrain(Map map, int stage, int room, int width, int height, int x, int y);
const char *hazardHint(Hazard hazard);
inline constexpr Hazard hazardFor(Map map) {
    constexpr Hazard types[]{Hazard::Brambles, Hazard::Graves, Hazard::Ash, Hazard::Bog, Hazard::Wind,
                             Hazard::Lava, Hazard::Heat, Hazard::Ice, Hazard::Rift};
    return types[static_cast<int>(map)];
}
} // namespace arena
