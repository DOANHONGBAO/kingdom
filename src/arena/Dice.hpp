#pragma once
#include "Art.hpp"
#include <array>
namespace arena::dice {
// Two solid dice drawn in code. The simulation has already rolled: `faces` only tells the
// tumble where to end. Everything follows from `age`, so nothing has to be stored.
constexpr float shake = .4f, land = 1.02f, toss = 1.35f, fly = .3f; // Seconds from the start; fly is after toss.
struct Pose {
    Quaternion turn;
    float x, height; // Pixels from the middle of the throw, and of the lowest corner above the table.
};
Pose pose(int die, int face, float age, unsigned seed);
int top(Quaternion turn); // The face that points up.
void draw(Vector2 at, float half, Quaternion turn, Color edge);
// The throw itself, around `middle`. Its last frame matches draw() at rest().
void tumble(Vector2 middle, float half, std::array<int, 2> faces, float age, unsigned seed, Color metal, int tier);
Vector2 rest(int die, Vector2 middle, float half);
} // namespace arena::dice
