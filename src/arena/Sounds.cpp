#include "Sounds.hpp"
#include "Signature.hpp"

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
        {"bow.wav", .60f, .13f}, {"dawn.wav", .66f, .15f}, {"inferno.wav", .59f, .17f},
        {"twin.wav", .58f, .14f}, {"thunder.wav", .67f, .22f}, {"siphon.wav", .60f, .19f},
        {"cannon.wav", .54f, .13f},
        {"forest-step.wav", .58f, .24f}, {"charge.wav", .62f, .24f}, {"flame-step.wav", .58f, .24f},
        {"vanish.wav", .58f, .24f}, {"storm-step.wav", .63f, .24f}, {"swarm.wav", .58f, .24f},
        {"jet.wav", .59f, .24f},
        {"scout.wav", .31f, .24f}, {"mortar.wav", .35f, .32f}, {"guard.wav", .34f, .24f},
        // The spells. Bolts and rocks come thick, so each has a short rest. Their files are quiet, hence the gains. Without its file a spell uses a common sound.
        {"spell-freeze.wav", 1.3f, .5f}, {"spell-shatter.wav", 1.f, .3f}, {"spell-meteor-fall.wav", 3.4f, .5f},
        {"spell-meteor-hit.wav", 3.5f, .16f}, {"spell-storm.wav", 1.2f, .5f}, {"spell-bolt.wav", 4.4f, .2f},
        {"spell-quake.wav", 1.2f, .5f}, {"spell-pit.wav", 1.1f, .5f},
        {"sea-arms.wav", .64f, .3f}, {"sea-tide.wav", .66f, .4f}, {"sea-pull.wav", .66f, .4f},
        {"sea-spear.wav", .7f, .35f}, {"sea-flood.wav", .68f, .4f}, {"sea-lash.wav", .61f, .25f},
        {"sea-fin.wav", .65f, .16f},
        {"sea-splash.wav", .65f, .16f},
        {"sea-inhale.wav", .65f, .16f},
        {"sea-spit.wav", .65f, .16f},
        {"sea-gurgle.wav", .65f, .16f},
        {"sea-pop.wav", .65f, .16f},
        {"sea-skim.wav", .65f, .16f},
        {"sea-wake.wav", .65f, .16f},
        {"sea-boil.wav", .65f, .16f},
        {"sea-breach.wav", .65f, .16f},
        {"sea-surge.wav", .68f, .12f}, {"sea-rise.wav", .66f, .12f},
        {"sea-coil.wav", .60f, .5f}, {"sea-rain.wav", .65f, .18f},
        {"reap-00.wav", .65f, .12f},
        {"reap-01.wav", .65f, .12f},
        {"reap-02.wav", .65f, .12f},
        {"reap-03.wav", .65f, .12f},
        {"reap-04.wav", .65f, .12f},
        {"reap-05.wav", .65f, .12f},
        {"reap-06.wav", .65f, .12f},
        {"reap-07.wav", .65f, .12f},
        {"reap-08.wav", .65f, .12f},
        {"reap-09.wav", .65f, .12f},
        {"reap-10.wav", .65f, .12f},
        {"reap-11.wav", .65f, .12f},
        {"reap-12.wav", .65f, .12f},
        {"reap-13.wav", .65f, .12f},
        {"reap-14.wav", .65f, .12f},
        {"reap-15.wav", .65f, .12f},
        {"reap-16.wav", .65f, .12f},
        {"reap-17.wav", .65f, .12f},
        {"reap-18.wav", .65f, .12f},
        {"reap-19.wav", .65f, .12f},
        {"reap-20.wav", .65f, .12f},
        {"reap-21.wav", .65f, .12f},
        {"sand-00.wav", .65f, .12f},
        {"sand-01.wav", .65f, .12f},
        {"sand-02.wav", .65f, .12f},
        {"sand-03.wav", .65f, .12f},
        {"sand-04.wav", .65f, .12f},
        {"sand-05.wav", .65f, .12f},
        {"sand-06.wav", .65f, .12f},
        {"sand-07.wav", .65f, .12f},
        {"sand-08.wav", .65f, .12f},
        {"sand-09.wav", .65f, .12f},
        {"sand-10.wav", .65f, .12f},
        {"sand-11.wav", .65f, .12f},
        {"sand-12.wav", .65f, .12f},
        {"sand-13.wav", .65f, .12f},
        {"sand-14.wav", .65f, .12f},
        {"sand-15.wav", .65f, .12f},
        {"sand-16.wav", .65f, .12f},
        {"sand-17.wav", .65f, .12f},
        {"sand-18.wav", .65f, .12f},
        {"sand-19.wav", .65f, .12f},
        {"sand-20.wav", .65f, .12f},
        {"sand-21.wav", .65f, .12f},
        {"dragon-00.wav", .65f, .08f},
        {"dragon-01.wav", .65f, .08f},
        {"dragon-02.wav", .65f, .08f},
        {"dragon-03.wav", .65f, .08f},
        {"dragon-04.wav", .65f, .08f},
        {"dragon-05.wav", .65f, .08f},
        {"dragon-06.wav", .65f, .08f},
        {"dragon-07.wav", .65f, .08f},
        {"dragon-08.wav", .65f, .08f},
        {"dragon-09.wav", .65f, .08f},
        {"dragon-10.wav", .65f, .08f},
        {"dragon-11.wav", .65f, .08f},
        {"dragon-12.wav", .65f, .08f},
        {"dragon-13.wav", .65f, .08f},
        {"dragon-14.wav", .65f, .08f},
        {"dragon-15.wav", .65f, .08f},
        {"dragon-16.wav", .65f, .08f},
        {"dragon-17.wav", .65f, .08f},
        {"dragon-18.wav", .65f, .08f},
        {"dragon-19.wav", .65f, .08f},
        {"dragon-20.wav", .65f, .08f},
        {"dragon-21.wav", .65f, .08f},
        {"slime-00.wav", .65f, .08f},
        {"slime-01.wav", .65f, .08f},
        {"slime-02.wav", .65f, .08f},
        {"slime-03.wav", .65f, .08f},
        {"slime-04.wav", .65f, .08f},
        {"slime-05.wav", .65f, .08f},
        {"slime-06.wav", .65f, .08f},
        {"slime-07.wav", .65f, .08f},
        {"slime-08.wav", .65f, .08f},
        {"slime-09.wav", .65f, .08f},
        {"slime-10.wav", .65f, .08f},
        {"slime-11.wav", .65f, .08f},
        {"slime-12.wav", .65f, .08f},
        {"slime-13.wav", .65f, .08f},
        {"slime-14.wav", .65f, .08f},
        {"slime-15.wav", .65f, .08f},
        {"slime-16.wav", .65f, .08f},
        {"slime-17.wav", .65f, .08f},
        {"slime-18.wav", .65f, .08f},
        {"slime-19.wav", .65f, .08f},
        {"slime-20.wav", .65f, .08f},
        {"blacksun-00.wav", .65f, .08f},
        {"blacksun-01.wav", .65f, .08f},
        {"blacksun-02.wav", .65f, .08f},
        {"blacksun-03.wav", .65f, .08f},
        {"blacksun-04.wav", .65f, .08f},
        {"blacksun-05.wav", .65f, .08f},
        {"blacksun-06.wav", .65f, .08f},
        {"blacksun-07.wav", .65f, .08f},
        {"blacksun-08.wav", .65f, .08f},
        {"blacksun-09.wav", .65f, .08f},
        {"blacksun-10.wav", .65f, .08f},
        {"blacksun-11.wav", .65f, .08f},
        {"blacksun-12.wav", .65f, .08f},
        {"blacksun-13.wav", .65f, .08f},
        {"blacksun-14.wav", .65f, .08f},
        {"blacksun-15.wav", .65f, .08f},
        {"blacksun-16.wav", .65f, .08f},
        {"blacksun-17.wav", .65f, .08f},
        {"blacksun-18.wav", .65f, .08f},
        {"blacksun-19.wav", .65f, .08f},
        {"blacksun-20.wav", .65f, .08f},
        {"blacksun-21.wav", .65f, .08f},
        {"buckler.wav", .49f, .22f}, {"drum.wav", .42f, .46f}, {"howitzer.wav", .47f, .45f},
        {"lance.wav", .45f, .23f}, {"axes.wav", .42f, .22f}, {"hammer.wav", .5f, .38f},
    }};
    home = folder;
    for (std::size_t i = 0; i < samples.size(); ++i)
        samples[i] = open(folder / definitions[i].file, definitions[i].gain, definitions[i].delay);
}

Sounds::Sample Sounds::open(const std::filesystem::path &file, float gain, float delay) {
    Sample sample;
    sample.name = file.filename().string();
    std::ifstream source(file, std::ios::binary);
    const std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(source), {}};
    if (bytes.empty()) return sample;
    ::Wave wave = LoadWaveFromMemory(file.extension().string().c_str(), bytes.data(), int(bytes.size()));
    if (!IsWaveValid(wave)) return sample;
    sample.sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    if (IsSoundValid(sample.sound)) sample.alias = LoadSoundAlias(sample.sound);
    sample.gain = gain;
    sample.delay = delay;
    return sample;
}

void Sounds::close(Sample &s) {
    if (IsSoundValid(s.alias)) UnloadSoundAlias(s.alias);
    if (IsSoundValid(s.sound)) UnloadSound(s.sound);
    s = {};
}

Sounds::~Sounds() {
    for (auto &s : samples) close(s);
    for (auto &s : voices) close(s);
}

void Sounds::prepare(int style) {
    if (style == bank) return;
    bank = style;
    struct Definition { const char *name; float gain, delay; };
    constexpr std::array<Definition, VoiceCount> definitions{{
        {"tell", .62f, .45f}, {"blow", .85f, .16f}, {"wave", .8f, .4f}, {"shot", .42f, .2f},
        {"ray", .6f, .35f}, {"blast", .58f, .24f}, {"roar", .95f, .9f}, {"fall", 1.f, 2.f},
    }};
    for (std::size_t i = 0; i < voices.size(); ++i) {
        close(voices[i]);
        voices[i] = open(home / "boss" / (std::string(styleNames[style]) + "_" + definitions[i].name + ".ogg"), definitions[i].gain, definitions[i].delay);
    }
}

// The boss speaks with its own voices. What has none falls back to the common sounds.
bool Sounds::sing(const Run &run, float volume, int &playing) {
    const auto center = run.cameraCenter();
    auto distance = [&](const Cue &c) { return std::hypot(c.x - center.x, c.y - center.y); };
    std::array<const Cue *, VoiceCount> best{};
    for (const auto &cue : run.cues) {
        const Voice v = voiceOf(cue);
        if (v == VoiceCount || voices[v].cooldown > 0 || !IsSoundValid(voices[v].sound)) continue;
        if (!best[v] || distance(cue) < distance(*best[v])) best[v] = &cue;
    }
    if (best[Fall]) best[Cry] = best[Burst] = nullptr;
    if (best[Cry]) best[Tell] = nullptr;
    for (const Voice v : {Fall, Cry, Blow, Wave, Tell, Ray, Burst, Volley}) {
        const Cue *cue = best[v];
        const bool important = v == Fall || v == Cry || v == Blow || v == Wave;
        if (!cue || playing >= (important ? 13 : 9)) continue;
        // The blue twin has the same voice, a little higher.
        const float pitch = (cue->style == Style::Gale ? 1.13f : 1.f) * (v == Fall || v == Cry ? 1.f : .95f + .025f * float(played++ % 5));
        if (play(voices[v], volume * (important ? 1.f : std::clamp(1.15f - distance(*cue) / 900, .25f, 1.f)), pitch, cue->x - center.x)) ++playing;
    }
    return best[Cry] || best[Fall];
}

bool Sounds::play(Sample &sample, float volume, float pitch, float aside) {
    const Sound sound = IsSoundValid(sample.sound) && !IsSoundPlaying(sample.sound) ? sample.sound : sample.alias;
    if (!IsSoundValid(sound) || IsSoundPlaying(sound)) return false;
    const float pan = std::clamp(.5f + aside / 1640.f, .15f, .85f);
    SetSoundVolume(sound, volume * sample.gain);
    SetSoundPitch(sound, pitch);
    SetSoundPan(sound, pan);
    PlaySound(sound);
    sample.cooldown = sample.delay;
    if (heard) heard(sample.name, volume * sample.gain, pitch, pan);
    return true;
}

Sounds::Voice Sounds::voiceOf(const Cue &cue) const {
    const int style = int(cue.style == Style::Gale ? Style::Feather : cue.style);
    if (!style || style != bank) return VoiceCount;
    switch (cue.type) {
    case Cue::Tell: return Tell;
    case Cue::Slash: return cue.hostile ? Blow : VoiceCount;
    case Cue::Wave: return Wave;
    case Cue::Volley: return Volley;
    case Cue::Ray: return Ray;
    case Cue::Blast: return cue.hostile ? Burst : VoiceCount;
    case Cue::Roar: return Cry;
    case Cue::Kill: return Fall;
    default: return VoiceCount;
    }
}

std::size_t Sounds::voiced() const {
    return std::count_if(voices.begin(), voices.end(), [](const Sample &s) { return IsSoundValid(s.sound); });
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
    const bool enters = run.phase == Phase::Event && !below;
    below = run.phase == Phase::Event;
    if (const Enemy *lord = run.boss())
        if (const Style own = run.bossOf(*lord).style; own != Style::None) prepare(int(own));
    int playing = 0;
    auto follow = [&](Sample &sample) {
        sample.cooldown = std::max(0.f, sample.cooldown - dt);
        for (const Sound sound : {sample.sound, sample.alias}) {
            if (!IsSoundValid(sound) || !IsSoundPlaying(sound)) continue;
            if (volume > 0) ++playing;
            else StopSound(sound);
        }
    };
    for (auto &sample : samples) follow(sample);
    for (auto &sample : voices) follow(sample);
    if (volume <= 0) return;
    const bool cried = sing(run, volume, playing);
    auto either = [&](Clip own, Clip common) { return IsSoundValid(samples[own].sound) ? own : common; };
    auto effect = [&](const Cue &cue) -> Clip {
        if (const Voice v = voiceOf(cue); v != VoiceCount && IsSoundValid(voices[v].sound)) return Count;
        auto available = [&](Clip clip) { return IsSoundValid(samples[clip].sound); };
        if (heroStrike(cue, run.hero) && available(Clip(Bow + run.hero))) return Clip(Bow + run.hero);
        if (cue.type == Cue::Dash && available(Clip(ForestStep + run.hero))) return Clip(ForestStep + run.hero);
        const int soldier = soldierStrike(cue);
        if (soldier >= 0 && available(Clip(Scout + soldier))) return Clip(Scout + soldier);
        switch (cue.type) {
        case Cue::Slash: return Slash;
        case Cue::Hit: return cue.minor ? Count : Impact;
        case Cue::Shot: return cue.minor ? Count : cue.burning || cue.card == Run::heroCard(2) ? Magic : Arrow;
        case Cue::Blast: return !cue.hostile && cue.card == Run::spellCard(Spell::Meteor) ? either(SpellHit, Blast) : Blast;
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
        case Cue::Tell: return Windup;
        case Cue::Magic:
            return either(cue.card == Run::spellCard(Spell::Freeze) ? SpellFreeze : cue.card == Run::spellCard(Spell::Meteor) ? SpellFall
                          : cue.card == Run::spellCard(Spell::Storm) ? SpellStorm : SpellQuake, Magic);
        case Cue::Lightning: return either(SpellBolt, Blast);
        case Cue::SunSound: return Clip(SunFirst+cue.card);
        case Cue::SlimeSound: return Clip(SlimeFirst+cue.card);
        case Cue::DragonSound: return Clip(DragonFirst+cue.card);
        case Cue::SandSound: return Clip(SandFirst+cue.card);
        case Cue::ReaperSound: return Clip(ReapFirst+cue.card);
        case Cue::RecruitAction: return Clip(Buckler + cue.card - Shieldman);
        case Cue::SeaArms: case Cue::SeaTide: case Cue::SeaPull:
        case Cue::SeaSpear: case Cue::SeaFlood: case Cue::SeaLash:
        case Cue::Fin: case Cue::Splash: case Cue::Inhale: case Cue::Spit: case Cue::Gurgle: case Cue::Pop: case Cue::Skim: case Cue::Wake: case Cue::Boil: case Cue::Breach:
        case Cue::SeaSurge: case Cue::SeaRise: case Cue::SeaCoil: case Cue::SeaRain:
            return Clip(SeaArms + (cue.type - Cue::SeaArms));
        case Cue::Shock: return Blast;
        case Cue::Shatter: return either(SpellShatter, Impact);
        case Cue::Wave: return Blast;
        case Cue::Ray: return Magic;
        case Cue::Kill: return cue.style != Style::None ? Roar : Count;
        case Cue::Volley:
        case Cue::Break: return Count;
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
    if (enters) add(either(SpellPit, Magic), self);
    if (best[Roar] || cried) best[Windup] = nullptr;
    if (best[Level]) best[Gem] = nullptr;
    // Reserve channels for player feedback and boss calls even in a crowded x3 fight.
    constexpr std::array roarPitch{.89f, 1.03f, .95f, .84f, 1.09f, .78f};
    const Clip weapon = Clip(Bow + run.hero);
    const Clip movement = Clip(ForestStep + run.hero);
    for (int i=ReapFirst;i<=SunLast;++i)
        if (const Cue *sound=best[i]; sound && playing<12 &&
            play(samples[i],volume,1.f,sound->x-center.x)) ++playing;
    for (const Clip clip : {Roar, SeaArms, SeaTide, SeaPull, SeaSpear, SeaFlood, SeaLash, Fin, Splash, Inhale, Spit, Gurgle, Pop, Skim, Wake, Boil, Breach, SeaSurge, SeaRise, SeaCoil, SeaRain, Hurt, Block, Level, Chest, Heal, Dice, SpellPit, SpellFreeze, SpellFall, SpellStorm, SpellQuake,
                            SpellShatter, SpellHit, SpellBolt, Dash,
                           Windup, movement, weapon, Blast, Slash, Impact, Magic, Arrow, Gem, Coin, Scout, Mortar, Guard, Buckler, Drum, ShellFire, Spear, Axes, Hammer}) {
        const Cue *cue = best[clip];
        const bool important = clip == Roar || clip == Hurt || clip == Block || clip == Level || clip == Chest || (clip >= SpellFreeze && clip <= SeaRain);
        if (!cue || playing >= (important ? 12 : clip == weapon || clip == movement ? 10 : 8)) continue;
        auto &sample = samples[clip];
        const float near = important ? 1.f : std::clamp(1.f - distance(*cue) / 880.f, 0.f, 1.f);
        if (near <= 0) continue;
        const float pitch = clip == Roar ? roarPitch[std::clamp(run.progress.stage - 1, 0, 5)]
                                         : .96f + .02f * float(played++ % 5);
        if (play(sample, volume * near * (clip == weapon && cue->minor ? .64f : 1.f), pitch, cue->x - center.x)) ++playing;
    }
}
} // namespace arena
