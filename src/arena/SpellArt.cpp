#include "SpellArt.hpp"
#include "Art.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
namespace arena {
namespace {
constexpr std::array<const char *, SpellArt::pieceCount> names{
    "freeze_spike", "freeze_block", "meteor_fall", "meteor_hit", "meteor_mark", "storm_bolt", "storm_hit", "storm_cloud",
    "quake_crack", "quake_rock", "icon_freeze", "icon_meteor", "icon_storm", "icon_quake", "pit_scene"};
constexpr std::array<unsigned, spellCount> moods{0x2f8fe0, 0xff5a1e, 0x241a52, 0x7a4a24};
constexpr std::array<float, spellCount> depths{.24f, .12f, .4f, .16f};

// Where the feet of a body stand.
float sole(float y, float radius) { return y + std::max(37.f, radius * 1.5f); }
} // namespace
SpellArt::~SpellArt() {
    for (auto &s : strips)
        if (s.sheet.id) UnloadTexture(s.sheet);
}
void SpellArt::load(const std::filesystem::path &dir) {
    std::ifstream f(dir / "frames.json");
    const auto list = nlohmann::json::parse(f, nullptr, false);
    if (!list.is_object()) return;
    for (int i = 0; i < pieceCount; ++i) {
        const auto file = dir / (std::string(names[i]) + ".png");
        if (!list.contains(names[i]) || !std::filesystem::is_regular_file(file)) continue;
        const auto &row = list.at(names[i]);
        Strip s;
        s.w = row.value("w", 0);
        s.h = row.value("h", 0);
        s.frames = row.value("frames", 1);
        s.fps = row.value("fps", 1.f);
        s.ax = row.value("ax", 0.f);
        s.ay = row.value("ay", 0.f);
        if (s.w < 1 || s.h < 1 || s.frames < 1 || s.fps <= 0) continue;
        s.sheet = LoadTexture(file.string().c_str());
        if (s.sheet.id && s.sheet.width < s.w * s.frames) {
            UnloadTexture(s.sheet);
            continue;
        }
        if (s.sheet.id) SetTextureFilter(s.sheet, TEXTURE_FILTER_POINT);
        strips[i] = s;
    }
}
void SpellArt::put(Piece piece, int frame, Vector2 at, float zoom, Color color, bool flip) const {
    const Strip &s = strips[piece];
    if (!s.sheet.id) return;
    const float w = float(s.w), h = float(s.h), ax = flip ? w - s.ax : s.ax;
    DrawTexturePro(s.sheet, {w * float(std::clamp(frame, 0, s.frames - 1)), 0, flip ? -w : w, h},
                   {std::round(at.x - ax * zoom), std::round(at.y - s.ay * zoom), w * zoom, h * zoom}, {}, 0, color);
}
void SpellArt::add(Piece piece, float x, float y, float zoom, Fx &fx, float wait, bool ground, float linger, int from) {
    const Strip &s = strips[piece];
    if (int(stamps.size()) >= maxStamps || !s.sheet.id) return;
    stamps.push_back({piece, x, y, zoom, -wait, float(s.frames - from) / s.fps + linger, fx.roll(0, 1) < .5f, ground, from});
}
bool SpellArt::react(const Cue &c, const Run &r, Fx &fx) {
    if (!ready()) return false;
    const Vec mid = r.cameraCenter();
    auto wide = [&] { return fx.roll(-600, 600); };
    auto tall = [&] { return fx.roll(-270, 300); };
    switch (c.type) {
    case Cue::Magic:
        for (int i = 0; i < spellCount; ++i)
            if (c.card == Run::spellCard(Spell(i))) mood = Spell(i);
        flash = .3f;
        fx.jolt(.35f);
        if (mood == Spell::Freeze) // The cold runs outwards from the hero.
            for (int i = 0; i < 26; ++i) {
                const float x = mid.x + wide(), y = mid.y + tall();
                add(Spike, x, y, 2, fx, std::hypot(x - r.player.x, y - r.player.y) / 1400);
            }
        return true;
    case Cue::Lightning:
        add(Bolt, c.x, c.y, 2, fx);
        add(Spark, c.x, c.y, 2, fx, .05f);
        flash = std::max(flash, .12f);
        fx.jolt(.3f);
        return true;
    case Cue::Shock:
        for (int i = 0; i < 6; ++i)
            add(Crack, mid.x + wide(), mid.y + tall(), 2, fx, .05f * float(i), true, 1.4f);
        for (int i = 0; i < 8; ++i)
            add(Rubble, mid.x + wide(), mid.y + tall(), 2, fx, .04f * float(i));
        fx.jolt(1);
        return true;
    case Cue::Shatter:
        add(Block, c.x, sole(c.y, c.size), std::max(2.f, std::round(c.size / 11)), fx, 0, false, 0, 4);
        fx.jolt(.3f);
        return true;
    case Cue::Blast:
        if (c.hostile || c.card != Run::spellCard(Spell::Meteor)) return false;
        add(Scorch, c.x, c.y, 2, fx, .08f, true, 1.6f);
        add(Hit, c.x, c.y, 2, fx);
        for (int i = 0, n = fx.some(16); i < n; ++i)
            fx.mote(c.x, c.y, fx.roll(-3.1f, 0), fx.roll(160, 620), fx.roll(.3f, .7f), 7, i % 2 ? rgb(0xffcf38) : rgb(0xff7014), 520);
        fx.jolt(.7f);
        return true;
    default: return false;
    }
}
void SpellArt::update(float dt) {
    flash = std::max(0.f, flash - dt);
    std::erase_if(stamps, [&](Stamp &s) { return (s.age += dt) >= s.span; });
}
void SpellArt::clear() {
    stamps.clear();
    flash = 0;
}
void SpellArt::show(bool ground) const {
    for (auto &s : stamps) {
        if (s.ground != ground || s.age < 0) continue;
        const float left = s.span - s.age;
        put(s.piece, s.from + int(s.age * strips[s.piece].fps), {s.x, s.y}, s.zoom, Fade(WHITE, ground ? std::min(1.f, left / .6f) : 1.f), s.flip);
    }
}
void SpellArt::ground(const Run &r) const {
    if (r.ritual) { // The whole view takes on the colour of the spell.
        const auto &rite = *r.ritual;
        const float k = std::min({1.f, (rite.span - rite.time) / .3f, rite.time / .4f});
        const Vec c = r.cameraCenter();
        const auto kind = std::size_t(rite.kind);
        DrawRectangle(int(c.x) - 680, int(c.y) - 420, 1360, 800, Fade(rgb(moods[kind]), depths[kind] * std::max(0.f, k)));
    }
    for (auto &rock : r.rocks) { // Where a meteor will come down.
        const float k = 1 - std::clamp(rock.remaining / Run::rockFall, 0.f, 1.f);
        DrawEllipse(int(rock.x), int(rock.y), 120 * k, 80 * k, Fade(BLACK, .4f * k));
        DrawEllipseLines(int(rock.x), int(rock.y), Run::rockRadius, Run::rockRadius * .67f, Fade(rgb(0xff7014), .35f + .5f * k));
    }
    show(true);
}
void SpellArt::air(const Run &r) const {
    if (ready())
        for (auto &e : r.enemies) {
            if (e.ice <= 0 || e.hp <= 0) continue;
            // It closes at once, holds, and shivers before it bursts.
            const bool forming = r.ritual && r.ritual->kind == Spell::Freeze && r.ritual->span - r.ritual->time < .16f;
            const int frame = forming ? int((r.ritual->span - r.ritual->time) * 12) : 2 + int(e.age * 4) % 2;
            const float shiver = e.ice < .3f ? std::round(2 * std::sin(e.ice * 90)) : 0;
            put(Block, frame, {e.x + shiver, sole(e.y, e.radius)}, std::max(2.f, std::round(e.radius / 11)));
        }
    show(false);
    for (auto &rock : r.rocks) {
        const float far = std::max(0.f, rock.remaining / Run::rockFall);
        put(Fall, int(r.elapsed * strips[Fall].fps) % strips[Fall].frames, {rock.x + 330 * far, rock.y - 620 * far}, 2);
    }
    const Vec c = r.cameraCenter();
    if (r.ritual && r.ritual->kind == Spell::Storm) {
        const auto &rite = *r.ritual;
        const float k = std::clamp(std::min((rite.span - rite.time) / .4f, rite.time / .5f), 0.f, 1.f);
        for (int i = 0; i < 6; ++i)
            put(Cloud, (int(r.elapsed * strips[Cloud].fps) + i) & 3,
                {c.x - 560 + 224 * float(i) + 16 * std::sin(r.elapsed * .8f + float(i)), c.y - 268 - 90 * (1 - k) + float(i % 2) * 26}, 2, Fade(WHITE, k), i % 2);
    }
    if (flash > 0) // Kept faint, so that a storm never strobes.
        DrawRectangle(int(c.x) - 680, int(c.y) - 420, 1360, 800, Fade(mood == Spell::Quake || mood == Spell::Meteor ? rgb(0xffdca0) : rgb(0xd8ecff), std::min(.28f, flash * .9f)));
}
bool SpellArt::icon(Spell spell, Vector2 at, float size, Color color) const {
    const auto piece = Piece(IconFreeze + int(spell));
    if (!strips[piece].sheet.id) return false;
    put(piece, 0, at, std::max(1.f, std::floor(2 * size / float(strips[piece].w)) / 2), color);
    return true;
}
bool SpellArt::pit(Rectangle box, float t) const {
    const Strip &s = strips[Pit];
    if (!s.sheet.id) return false;
    put(Pit, int(t * s.fps) % s.frames, {box.x, box.y}, box.width / float(s.w));
    return true;
}
} // namespace arena
