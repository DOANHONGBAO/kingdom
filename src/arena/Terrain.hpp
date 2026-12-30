#pragma once
#include <string_view>

namespace arena {

// Scenery only. A map changes the picture and never the rules of a room.
enum class Map { Meadow, Graveyard, Ash, Swamp, Heaven, Hell };

// Each stage opens on its first map and moves to its second one for room 3 and the boss.
constexpr Map mapFor(int stage, int room) {
    return Map((room < 3 ? 0 : 3) + (stage < 1 ? 0 : stage > 3 ? 2 : stage - 1));
}

unsigned hash(int x, int y);
float noise(int x, int y, int period);

struct Ground {
    unsigned color{};
    bool pool{}; // Bog water, open sky or lava. Purely visual.
};
// Ground pixel for the last three maps. trail is the distance to the nearest path.
Ground paint(Map map, int x, int y, int shade, float trail);

struct Prop {
    const char *key{};
    float scale{}; // Screen pixels per sprite pixel. 0 leaves the cell empty.
    bool shadow{};
};
// Decoration for a grid cell of the last three maps, chosen by its hash.
Prop decorate(Map map, unsigned cell, bool pool);

// Most prop sheets hold variants (season, shade, damage), not an animation.
// Returns the frame to show: a running one for real animations, else one fixed by the cell.
int propFrame(std::string_view key, unsigned cell, float time);

} // namespace arena
