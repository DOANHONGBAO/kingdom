#pragma once
#include <algorithm>
#include <string_view>

namespace arena {

// Scenery only. A map changes the picture and never the rules of a room.
enum class Map { Meadow, Graveyard, Ash, Swamp, Heaven, Hell, Desert, Snow, Eclipse };

// Stages 1..3 open on their first map and move to their second one for room 2 and the boss.
// The later stages keep one map.
constexpr Map mapFor(int stage, int room) {
    if (stage > 3) return Map(std::min(stage, 6) + 2);
    return Map((room < 2 ? 0 : 3) + (stage < 1 ? 0 : stage - 1));
}

unsigned hash(int x, int y);
float noise(int x, int y, int period);

struct Ground {
    unsigned color{};
    bool pool{}; // Bog water, open sky or lava. Purely visual.
};
// Ground pixel for the maps from Swamp on. trail is the distance to the nearest path.
Ground paint(Map map, int x, int y, int shade, float trail);

struct Prop {
    const char *key{};
    float scale{}; // Screen pixels per sprite pixel. 0 leaves the cell empty.
    bool shadow{};
};
// Decoration for a grid cell, chosen by its hash. The sprites come from tools/draw_maps.py.
Prop decorate(Map map, unsigned cell, bool pool);

// Most prop sheets hold variants (season, shade, damage), not an animation.
// Returns the frame to show: a running one for real animations, else one fixed by the cell.
int propFrame(std::string_view key, unsigned cell, float time);

} // namespace arena
