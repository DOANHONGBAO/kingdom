#pragma once

#include "raylib.h"
#include <array>
#include <filesystem>
#include <functional>
#include <string>

namespace arena {
class Run;
struct Cue;

// Plays one-shots on the device owned by Jukebox. Construct after it and destroy before it.
class Sounds {
    enum Clip { Slash, Impact, Arrow, Magic, Blast, Dash, Block, Hurt, Roar,
                Windup, Gem, Chest, Level, Coin, Heal, Dice,
                Bow, Dawn, Inferno, Twin, Thunder, Siphon, Cannon,
                ForestStep, Charge, FlameStep, Vanish, StormStep, Swarm, Jet,
                Scout, Mortar, Guard,
                SpellFreeze, SpellShatter, SpellFall, SpellHit, SpellStorm, SpellBolt, SpellQuake, SpellPit, SeaArms, SeaTide, SeaPull, SeaSpear, SeaFlood, SeaLash,
                Fin, Splash, Inhale, Spit, Gurgle, Pop, Skim, Wake, Boil, Breach, SeaSurge, SeaRise, SeaCoil, SeaRain, ReapFirst, ReapLast=ReapFirst+21, SandFirst, SandLast=SandFirst+21, DragonFirst, DragonLast=DragonFirst+21, SlimeFirst, SlimeLast=SlimeFirst+20, SunFirst, SunLast=SunFirst+21, Buckler, Drum, ShellFire, Spear, Axes, Hammer, Count };
    struct Sample {
        Sound sound{}, alias{};
        float gain{}, delay{}, cooldown{};
        std::string name;
    };
    std::array<Sample, Count> samples{};
    // Of a boss with a style, from boss/<style>_<voice>.ogg. Only those of the boss in the room are loaded.
    enum Voice { Tell, Blow, Wave, Volley, Ray, Burst, Cry, Fall, VoiceCount };
    std::array<Sample, VoiceCount> voices{};
    int bank{}; // The style they belong to.
    std::filesystem::path home;
    static Sample open(const std::filesystem::path &file, float gain, float delay);
    static void close(Sample &s);
    bool play(Sample &s, float volume, float pitch, float aside);
    [[nodiscard]] Voice voiceOf(const Cue &cue) const; // VoiceCount: not the boss's.
    void prepare(int style);
    bool sing(const Run &run, float volume, int &playing); // Whether the boss cried out.
    unsigned played{};
    float evolving{}, shaped{}; // As of the last update, to hear a change begin.
    int fort{};
    bool below{}; // Standing at the purple pit.

  public:
    explicit Sounds(const std::filesystem::path &folder);
    ~Sounds();
    Sounds(const Sounds &) = delete;
    Sounds &operator=(const Sounds &) = delete;
    void update(const Run &run, float volume, float dt, bool tossing = false);
    static constexpr std::size_t sampleCount() { return Count; }
    [[nodiscard]] std::size_t loaded() const;
    [[nodiscard]] std::size_t voiced() const; // Of the boss.
    std::function<void(const std::string &file, float volume, float pitch, float pan)> heard; // Told of every sound, for captures.
};
} // namespace arena
