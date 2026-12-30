#pragma once
#include "Run.hpp"
#include <raylib.h>
namespace arena {
// Combat effects. They read the simulation and never change it. Every buffer has a
// fixed size and slow frames spawn fewer particles, so a crowded room stays smooth.
class Fx {
  public:
    bool steady{}; // Tests keep every effect however slow the machine is.
    static constexpr int maxMotes = 600, maxBursts = 140, maxMarks = 36, maxArcs = 40, maxRings = 24, maxGhosts = 6;
    Fx();
    Fx(const Fx &) = delete;
    Fx &operator=(const Fx &) = delete;
    ~Fx();
    void load(const std::filesystem::path &atlas);
    bool ready() const { return sheet.id != 0; }
    void update(Run &r); // Drains r.cues. Time follows r.elapsed, so a pause freezes effects.
    void ground(const Run &r) const; // Below the actors.
    void beams(const Run &r) const;  // Light trails behind the hero's shots, under the shots.
    void air(const Run &r) const;    // Above the actors.
    void missile(const Shot &s, int stage, float t) const; // Hostile fireball.
    Vector2 shake() const;
    int count() const { return int(motes.size() + bursts.size() + marks.size() + arcs.size() + rings.size() + ghosts.size()); }

    struct Ghost { // An afterimage of the dashing hero, drawn by Art.
        float x, y, life, span;
        bool flip;
    };
    const std::vector<Ghost> &trail() const { return ghosts; }
    static Color glowOf(int hero); // The color of a hero's steps, dash and aura.

  private:
    struct Ring {
        float x, y, size, life, span;
        Color color;
    };
    struct Mote {
        float x, y, vx, vy, life, span, size, lift;
        Color color;
    };
    struct Burst {
        int sheet;
        float x, y, size, life, span, turn;
        bool follow; // Stays on the player.
        Color tint;
    };
    struct Mark {
        int palette;
        float x, y, size, life, span;
    };
    struct Arc {
        float x, y, dx, dy, life, span;
        unsigned seed;
    };
    Texture2D sheet{};
    std::vector<Mote> motes;
    std::vector<Burst> bursts;
    std::vector<Mark> marks;
    std::vector<Arc> arcs;
    std::vector<Ring> rings;
    std::vector<Ghost> ghosts;
    float stride{};
    float clock{}, trauma{}, detail{1};
    unsigned seed{7};
    float roll(float min, float max);
    void mote(float x, float y, float angle, float speed, float span, float size, Color c, float lift = 0);
    void spray(float x, float y, int n, float speed, float span, float size, int palette, float lift = 0);
    void burst(int id, float x, float y, float size, float span, float turn = 0, bool follow = false,
               Color tint = WHITE);
    void ring(float x, float y, float size, float span, Color c);
    void blast(float x, float y, float radius, int palette, bool hostile, Color tint = WHITE);
    void react(const Cue &c, const Run &r);
    void ambient(const Run &r, float dt);
    void stamp(Rectangle src, Vector2 at, Vector2 size, float turn, Color tint, Vector2 pivot = {.5f, .5f}) const;
};
} // namespace arena
