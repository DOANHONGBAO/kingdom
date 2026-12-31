#pragma once

#include "raylib.h"
#include <array>
#include <filesystem>

namespace arena {
class Run;

// Plays one-shots on the device owned by Jukebox. Construct after it and destroy before it.
class Sounds {
    enum Clip { Slash, Impact, Arrow, Magic, Blast, Dash, Block, Hurt, Roar,
                Windup, Gem, Chest, Level, Coin, Heal, Dice, Count };
    struct Sample {
        Sound sound{}, alias{};
        float gain{}, delay{}, cooldown{};
    };
    std::array<Sample, Count> samples{};
    unsigned played{};
    float evolving{}, shaped{}; // As of the last update, to hear a change begin.
    int fort{};

  public:
    explicit Sounds(const std::filesystem::path &folder);
    ~Sounds();
    Sounds(const Sounds &) = delete;
    Sounds &operator=(const Sounds &) = delete;
    void update(const Run &run, float volume, float dt, bool tossing = false);
    [[nodiscard]] std::size_t loaded() const;
};
} // namespace arena
