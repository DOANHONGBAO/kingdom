#pragma once
#include "Run.hpp"
#include <raylib.h>
#include <array>
#include <filesystem>
#include <vector>
namespace arena {
class Fx;
// The four spells of the pit, drawn from the strips in assets_custom/spells. Made by tools/draw_spells.py.
// It reads the simulation and never changes it.
class SpellArt {
  public:
    enum Piece { Spike, Block, Fall, Hit, Scorch, Bolt, Spark, Cloud, Crack, Rubble, IconFreeze, IconMeteor, IconStorm, IconQuake, Pit, pieceCount };
    static constexpr int maxStamps = 90;
    SpellArt() { stamps.reserve(maxStamps); }
    SpellArt(const SpellArt &) = delete;
    SpellArt &operator=(const SpellArt &) = delete;
    ~SpellArt();
    void load(const std::filesystem::path &dir);
    [[nodiscard]] bool ready() const { return strips[Pit].sheet.id != 0; }
    bool react(const Cue &c, const Run &r, Fx &fx); // True when the cue was a spell's and is drawn here.
    void update(float dt);
    void clear();
    void ground(const Run &r) const; // Below the actors.
    void air(const Run &r) const;    // Above them.
    bool icon(Spell spell, Vector2 at, float size, Color tint = WHITE) const; // Centred. False without the art.
    bool pit(Rectangle box, float t) const;

  private:
    struct Strip {
        Texture2D sheet{};
        int w{}, h{}, frames{1};
        float fps{1}, ax{}, ay{};
    };
    struct Stamp { // One strip that plays once in the world. A negative age still waits.
        Piece piece;
        float x, y, zoom, age, span;
        bool flip, ground;
        int from; // First frame.
    };
    std::array<Strip, pieceCount> strips{};
    std::vector<Stamp> stamps;
    float flash{};
    Spell mood{};
    void add(Piece piece, float x, float y, float zoom, Fx &fx, float wait = 0, bool ground = false, float linger = 0, int from = 0);
    void put(Piece piece, int frame, Vector2 at, float zoom, Color tint = WHITE, bool flip = false) const;
    void show(bool ground) const;
};
} // namespace arena
