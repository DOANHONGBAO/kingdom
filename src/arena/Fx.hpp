#pragma once
#include "Run.hpp"
#include <raylib.h>
#include <unordered_map>
namespace arena {
// Combat effects. They read the simulation and never change it. Every buffer has a
// fixed size and slow frames spawn fewer particles, so a crowded room stays smooth.
class Fx {
  public:
    bool steady{}; // Tests keep every effect however slow the machine is.
    static constexpr int maxMotes = 600, maxBursts = 140, maxMarks = 36, maxArcs = 40, maxRings = 24, maxGhosts = 6,
                         maxFallen = 40, maxNumbers = 26, maxCuts = 24, maxEruptions = 70;
    Fx();
    Fx(const Fx &) = delete;
    Fx &operator=(const Fx &) = delete;
    ~Fx();
    void load(const std::filesystem::path &atlas);
    bool ready() const { return sheet.id != 0; }
    void update(Run &r); // Drains r.cues. Time follows r.elapsed, so a pause freezes effects.
    void ground(const Run &r) const; // Below the actors.
    void beams(const Run &r) const;  // Light trails behind the hero's shots, under the shots.
    void blades(const Run &r) const; // The knight's blows, above the actors and under every shot.
    void wave(const Shot &s, const Run &r, float t) const; // The blade that flies off his sword.
    void verdict(float x, float y, float age, float left) const; // The sword from the sky of his last form.
    void air(const Run &r) const;    // Above the actors.
    void missile(const Shot &s, int stage, float t) const; // Hostile fireball.
    // BossFx.cpp. Everything a boss does in its own manner.
    bool styled(Style s) const { return bossSheet.id != 0 && s != Style::None; }
    static Color styleTone(Style s, int i); // 0 light, 1 middle, 2 deep.
    void thrown(const Run &r, float t) const; // All of its shots.
    void crest(const Run &r, const Wave &w, float t) const;
    void burn(const Run &r, const Beam &b, float t) const;
    void sign(const Warning &w, float t) const;
    void reach(const Swing &w) const;
    void keg(const Enemy &e, float t) const;
    Vector2 shake() const;
    int count() const { return int(motes.size() + bursts.size() + marks.size() + arcs.size() + rings.size() + ghosts.size() + corpses.size() + digits.size() + cuts.size() + eruptions.size()); }

    struct Ghost { // An afterimage of the dashing hero, drawn by Art.
        float x, y, life, span;
        bool flip;
    };
    const std::vector<Ghost> &trail() const { return ghosts; }
    struct Fallen { // A beaten foe topples and fades. A breed below -1 is -2 minus its kind.
        int breed;
        float x, y, push, size, life, span;
        bool flip;
    };
    const std::vector<Fallen> &fallen() const { return corpses; }
    struct Number { // Damage over a foe. Quick hits on one body add up.
        int id;
        float x, y, amount, life, span;
    };
    const std::vector<Number> &numbers() const { return digits; }
    static Color glowOf(int hero); // The color of a hero's steps, dash and aura.

  private:
    struct Cut { // A crescent that sweeps along the direction of a blow.
        float x, y, turn, half, reach, life, span;
        bool follow;
        Color color;
        int edge{-1}; // Row of the painted blades, -1 for a crescent of blocks, or -2 for a boss.
        bool flip{};
    };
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
    struct Eruption { // Waits while its life is longer than its span.
        Style style;
        float x, y, size, life, span;
        bool flip;
    };
    Texture2D sheet{}, bossSheet{};
    std::vector<Eruption> eruptions;
    void erupt(Style s, float x, float y, float radius);
    void eruption(bool ground) const;
    void strike(const Cue &c, float turn);
    void sweep(const Cut &c) const;
    void piece(Rectangle src, Vector2 at, Vector2 size, float turn, Color tint, Vector2 pivot = {.5f, .5f}) const;
    std::vector<Mote> motes;
    std::vector<Burst> bursts;
    std::vector<Mark> marks;
    std::vector<Arc> arcs;
    std::vector<Ring> rings;
    std::vector<Ghost> ghosts;
    std::vector<Fallen> corpses;
    std::vector<Number> digits;
    std::vector<Cut> cuts;
    std::unordered_map<int, float> health; // Of every foe one frame ago.
    void count(const Run &r);
    void crescent(const Cut &c, const Run &r) const;
    static int bladeOf(const Run &r, bool gold);
    void blade(const Cue &c, float turn, float reach, int edge, float wait);
    void cleave(const Cue &c, float turn, int edge);
    void quake(const Cue &c, int edge);
    bool backhand{};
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
