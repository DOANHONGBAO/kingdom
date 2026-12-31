#include "Sounds.hpp"
#include "Run.hpp"

#include <cmath>
#include <fstream>
#include <iterator>

namespace arena {
Sounds::Sounds(const std::filesystem::path &folder) {
    if (!IsAudioDeviceReady()) return;
    struct Definition { const char *file; float gain, delay; };
    constexpr std::array<Definition, Count> definitions{{
        {"slash.wav", .85f, .12f}, {"impact.wav", .56f, .13f}, {"arrow.wav", .55f, .16f},
        {"magic.wav", .53f, .16f}, {"blast.wav", .65f, .25f}, {"dash.wav", .67f, .15f},
        {"block.wav", 1.f, .14f}, {"hurt.wav", .95f, .14f}, {"roar.wav", .93f, .85f},
        {"windup.wav", .65f, .42f}, {"gem.wav", .48f, .14f}, {"chest.wav", .82f, .30f},
        {"level.wav", .69f, .45f}, {"coin.wav", .62f, .14f}, {"heal.wav", .66f, .25f},
        {"dice.wav", .64f, .23f},
    }};
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const auto &[file, gain, delay] = definitions[i];
        std::ifstream source(folder / file, std::ios::binary);
        const std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(source), {}};
        if (bytes.empty()) continue;
        auto &sample = samples[i];
        ::Wave wave = LoadWaveFromMemory(".wav", bytes.data(), int(bytes.size()));
        if (!IsWaveValid(wave)) continue;
        sample.sound = LoadSoundFromWave(wave);
        UnloadWave(wave);
        if (IsSoundValid(sample.sound)) sample.alias = LoadSoundAlias(sample.sound);
        sample.gain = gain;
        sample.delay = delay;
    }
}

Sounds::~Sounds() {
    for (const auto &sample : samples) {
        if (IsSoundValid(sample.alias)) UnloadSoundAlias(sample.alias);
        if (IsSoundValid(sample.sound)) UnloadSound(sample.sound);
    }
}

std::size_t Sounds::loaded() const {
    return std::count_if(samples.begin(), samples.end(), [](const Sample &s) { return IsSoundValid(s.sound); });
}

void Sounds::update(const Run &run, float volume, float dt, bool tossing) {
    if (!IsAudioDeviceReady()) return;
    // These have no cue of their own. They are followed even while muted, so that none sounds late.
    const bool evolves = run.evolveTime > evolving, shapes = run.shapeTime > shaped;
    const bool guards = run.fort.state == FortState::Fighting && fort == int(FortState::Sealed);
    const bool opens = run.fort.state == FortState::Unlocked && fort == int(FortState::Fighting);
    evolving = run.evolveTime;
    shaped = run.shapeTime;
    fort = int(run.fort.state);
    int playing = 0;
    for (auto &sample : samples) {
        sample.cooldown = std::max(0.f, sample.cooldown - dt);
        for (const Sound sound : {sample.sound, sample.alias}) {
            if (!IsSoundValid(sound) || !IsSoundPlaying(sound)) continue;
            if (volume > 0) ++playing;
            else StopSound(sound);
        }
    }
    if (volume <= 0) return;
    auto effect = [&](const Cue &cue) -> Clip {
        switch (cue.type) {
        case Cue::Slash: return Slash;
        case Cue::Hit: return cue.minor ? Count : Impact;
        case Cue::Shot: return cue.minor ? Count : cue.burning || cue.card == Run::heroCard(2) ? Magic : Arrow;
        case Cue::Blast: return Blast;
        case Cue::Cast: return cue.hostile ? Windup : Magic;
        case Cue::Arc: return Magic;
        case Cue::Dash: return Dash;
        case Cue::Block: return cue.hostile ? Impact : Block; // The shield of a foe, or of the hero.
        case Cue::Wounded: return Hurt;
        case Cue::Roar: return Roar;
        case Cue::Gem: return Gem;
        case Cue::OpenChest: return Chest;
        case Cue::LevelUp: return Level;
        case Cue::Coin: return Coin;
        case Cue::Heal: return Heal;
        case Cue::Kill: return Count;
        }
        return Count;
    };
    std::array<const Cue *, Count> best{};
    const auto center = run.cameraCenter();
    const Cue dice{Cue::Shot, center.x, center.y};
    if (tossing && samples[Dice].cooldown <= 0) best[Dice] = &dice;
    auto distance = [&](const Cue &c) { return std::hypot(c.x - center.x, c.y - center.y); };
    for (const auto &cue : run.cues) {
        const Clip clip = effect(cue);
        if (clip == Count || samples[clip].cooldown > 0) continue;
        if (!best[clip] || distance(cue) < distance(*best[clip])) best[clip] = &cue;
    }
    const Cue self{Cue::LevelUp, run.player.x, run.player.y}, gate{Cue::Cast, run.fort.x, run.fort.y};
    auto add = [&](Clip clip, const Cue &cue) {
        if (samples[clip].cooldown <= 0) best[clip] = &cue;
    };
    if (evolves || shapes) add(Level, self);
    if (shapes) add(Magic, self);
    if (guards) add(Windup, gate);
    if (opens) add(Block, gate); // The lock falls.
    if (best[Roar]) best[Windup] = nullptr;
    if (best[Level]) best[Gem] = nullptr;
    // Reserve channels for player feedback and boss calls even in a crowded x3 fight.
    constexpr std::array roarPitch{.89f, 1.03f, .95f, .84f, 1.09f, .78f};
    for (const Clip clip : {Roar, Hurt, Block, Level, Chest, Heal, Dice, Dash,
                           Windup, Blast, Slash, Impact, Magic, Arrow, Gem, Coin}) {
        const Cue *cue = best[clip];
        const bool important = clip == Roar || clip == Hurt || clip == Block || clip == Level || clip == Chest;
        if (!cue || playing >= (important ? 12 : 8)) continue;
        auto &sample = samples[clip];
        const Sound sound = IsSoundValid(sample.sound) && !IsSoundPlaying(sample.sound)
                                ? sample.sound : sample.alias;
        if (!IsSoundValid(sound) || IsSoundPlaying(sound)) continue;
        const float near = important ? 1.f : std::clamp(1.f - distance(*cue) / 880.f, 0.f, 1.f);
        if (near <= 0) continue;
        SetSoundVolume(sound, volume * sample.gain * near);
        const float pitch = clip == Roar ? roarPitch[std::clamp(run.progress.stage - 1, 0, 5)]
                                         : .96f + .02f * float(played++ % 5);
        SetSoundPitch(sound, pitch);
        SetSoundPan(sound, std::clamp(.5f + (cue->x - center.x) / 1640.f, .15f, .85f));
        PlaySound(sound);
        sample.cooldown = sample.delay;
        ++playing;
    }
}
} // namespace arena
