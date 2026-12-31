#pragma once
#include "Fx.hpp"
namespace arena {
// What only one kind of boss shows: how it gathers strength, strikes, breaks and dies. One file in manners/ for each.
// They come on top of the common drawing in BossFx.cpp, may only read the simulation, and any of them may be missing.
struct Manner {
    using Act = void (*)(Fx &, const Cue &, const Run &);
    Act tell{};   // It winds up at (x, y). size is its radius. minor: for a blow at close range, about .5 s ahead.
    Act blow{};   // A blow lands on the sector around atan2(dy, dx), half as wide as arc, out to size.
    Act wave{};   // A shock wave leaves (x, y).
    Act volley{}; // Shots leave (x, y). Up to ten times a second, so keep it small.
    Act ray{};    // A ray along (dx, dy) starts to burn. size is half its width.
    Act blast{};  // Something it threw or marked goes off, out to size. Often many at once: keep it small.
    Act broken{}; // It lost a bar of health and gathers itself for 1.5 s.
    Act fall{};   // It dies. Its body stands for Fx::dying seconds, then the last of it goes. The scene lasts Fx::scene.
    void (*live)(Fx &, const Enemy &, const Run &, float dt){}; // Every frame while it lives. Use Fx::often.
};
const Manner &mannerOf(Style s);
// Each is defined in the file of its name.
extern const Manner emberManner, abyssManner, scytheManner, sandManner, frostManner, sunManner, rotManner, silkManner, bladeManner, runeManner,
    crystalManner, featherManner, galeManner;
} // namespace arena
