// What the bosses throw and break, each in its own manner: shots, blasts, shock waves, rays and signs on the ground.
// The atlas comes from tools/draw_boss_fx.py, one row for each Style.
#include "Fx.hpp"
#include "Manner.hpp"
#include "Art.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float tau = 6.2831853f, row = 64;
constexpr float small = 0, large = 128, blasts = 320, crests = 768, rays = 864, signs = 960; // As in the tool.
constexpr int blastFrames = 7;
// Light, middle and deep tone of each manner, for sparks and rings.
constexpr unsigned tones[][3]{{0xffd65a, 0xffa030, 0xf0681f}, {0xffd070, 0xf4701e, 0xc23418}, {0x86f2cc, 0x2cc2a4, 0x12797a}, {0xe6a8ff, 0xb85af4, 0x7a2cc0},
                              {0xffdc8c, 0xe2ab4c, 0xb0742a}, {0xffffff, 0xa8e4ff, 0x3c8edc}, {0xffc440, 0xf0641c, 0x3a1020}, {0xdcf27c, 0xa0c832, 0x5a6a1c},
                              {0xffd0ec, 0xe05cb0, 0x982c80}, {0xffd8cc, 0xff5444, 0xc41c2c}, {0xb8fbff, 0x48e8f0, 0x70747e}, {0xa8f4ff, 0xf47cdc, 0xb03cd0},
                              {0xffc47c, 0xf47034, 0xc8301e}, {0xa8e4ff, 0x4ca8f8, 0x2468cc}};
float top(Style s) { return row * float(int(s) - 1); }
bool near(const Run &r, float x, float y, float margin) {
    const Vec c = r.cameraCenter();
    return std::abs(x - c.x) < 640 + margin && std::abs(y - c.y) < 360 + margin;
}
} // namespace

Color Fx::styleTone(Style s, int i) { return rgb(tones[int(s)][i % 3]); }

void Fx::piece(Rectangle src, Vector2 at, Vector2 size, float turn, Color tint, Vector2 pivot) const {
    DrawTexturePro(bossSheet, src, {at.x, at.y, size.x, size.y}, {size.x * pivot.x, size.y * pivot.y}, turn, tint);
}

// One blast, or several that fill a wide circle.
void Fx::erupt(Style s, float x, float y, float radius) {
    auto add = [&](float px, float py, float size, float wait) {
        if (int(eruptions.size()) < maxEruptions) eruptions.push_back({s, px, py, size, .56f + wait, .56f, roll(0, 1) < .5f});
    };
    if (radius <= 125) {
        add(x, y, radius * 2.35f, 0);
    } else {
        add(x, y, 230, 0);
        for (float far = 95; far < radius - 20; far += 85) {
            const int n = int(tau * far / 115);
            for (int i = 0; i < n; ++i) {
                const float a = tau * (float(i) + roll(-.2f, .2f)) / float(n);
                add(x + far * std::cos(a), y + far * std::sin(a), roll(130, 175), far * .0007f);
            }
        }
    }
    ring(x, y, radius, .34f, styleTone(s, 1));
    // Ice and stone fall back quickly, dust and embers hang in the air.
    const float lift = s == Style::Frost || s == Style::Rune || s == Style::Crystal ? 420.f : s == Style::Ember || s == Style::Sand ? -60.f : 120.f;
    for (int i = 0, n = int(std::min(26.f, radius * .26f) * detail); i < n; ++i)
        mote(x, y, roll(0, tau), roll(.3f, 1) * radius * 4, roll(.3f, .65f), roll(5, 8), styleTone(s, i), lift);
}

// Halos first and sprites after them, so that a storm of shots takes two draw calls.
void Fx::thrown(const Run &r, float t) const {
    if (!bossSheet.id) return;
    for (const auto &s : r.shots)
        if (!s.soul && s.water==Water::None && s.style != Style::None && near(r, s.x, s.y, 60)) // Whoever sees red knows that it hurts.
            DrawCircleGradient(int(s.x), int(s.y), s.radius > 10 ? 48.f : 36.f, {240, 24, 50, 205}, BLANK);
    for (const auto &s : r.shots) {
        if (s.soul || s.water != Water::None || s.style == Style::None || !near(r, s.x, s.y, 60)) continue;
        const float speed = std::max(1.f, std::hypot(s.vx, s.vy));
        const Vec go = s.age > 0 ? Run::flight(s.style, s.age) : Vec{1, 0};
        float turn = (std::atan2(s.vy, s.vx) + std::atan2(go.y * s.sway, speed * std::max(.5f, go.x))) * RAD2DEG;
        int frame = int(t * 11 + s.sway + s.x * .003f) & 3;
        if (s.style == Style::Scythe) turn = t * 720 * s.sway, frame = 0;
        if (s.style == Style::Rot) turn = t * 130 * s.sway;
        if (s.style == Style::Sun || s.style == Style::Rune || s.style == Style::Crystal) turn = 0;
        if (s.style == Style::Crystal) frame = (int(std::fmod(s.age / .55f, 1.f) * 4 + .5f) + 1) & 3; // Flat as it lands.
        const bool big = s.radius > 10;
        const float cell = big ? 48.f : 32.f, size = big ? (s.radius < 14 ? 58.f : 74.f) : 48.f;
        piece({(big ? large : small) + cell * float(frame), top(s.style), cell, cell}, {s.x, s.y}, {size, size}, turn, WHITE);
    }
}

// Pieces of a crest side by side along the ring. The front of the drawing is where it strikes.
void Fx::crest(const Run &r, const Wave &w, float t) const {
    const float fade = std::clamp((Wave::reach - w.radius) / 160, .2f, 1.f), open = tau - 2 * w.half;
    const int n = std::max(6, int(std::ceil(open * w.radius / 46)));
    const float wide = open * w.radius / float(n) * 1.16f;
    for (int i = 0; i < n; ++i) {
        const float a = w.door + w.half + open * (float(i) + .5f) / float(n), x = w.x + w.radius * std::cos(a), y = w.y + w.radius * std::sin(a);
        if (near(r, x, y, 50))
            piece({crests + 32 * float((int(t * 12) + i) % 3), top(w.style), 32, 32}, {x, y}, {60, wide}, a * RAD2DEG, Fade(WHITE, fade), {.6f, .5f});
    }
}

void Fx::burn(const Run &r, const Beam &b, float t) const {
    const float tall = b.half * 2.6f, len = std::max(30.f, tall), c = std::cos(b.angle), s = std::sin(b.angle);
    for (float at = 0; at < Beam::length; at += len) {
        const float x = b.x + at * c, y = b.y + at * s;
        if (near(r, x, y, len + 20)) // A hair longer than its step, or seams show.
            piece({rays + 32 * float(int(t * 20) % 3) + .02f, top(b.style), 31.96f, 32}, {x, y}, {len + .6f, tall}, b.angle * RAD2DEG, WHITE, {0, .5f});
    }
}

// The sector that a blow will cover. It fills from the boss outwards until it lands.
void Fx::reach(const Swing &w) const {
    const float k = 1 - w.remaining / w.duration, from = (w.angle - w.half) * RAD2DEG, to = (w.angle + w.half) * RAD2DEG;
    const bool whole = w.half > 3;
    const float a = whole ? 0 : from, b = whole ? 360 : to;
    const int steps = std::max(8, int((b - a) / 6));
    DrawCircleSector({w.x, w.y}, w.reach, a, b, steps, Fade(rgb(0xff3b37), .16f + .12f * k));
    DrawCircleSector({w.x, w.y}, w.reach * k, a, b, steps, Fade(styled(w.style) ? styleTone(w.style, 1) : rgb(0xff6650), .26f));
    DrawRing({w.x, w.y}, w.reach - 4, w.reach, a, b, steps, rgb(0xff6650));
    if (!whole)
        for (float turn : {w.angle - w.half, w.angle + w.half})
            DrawLineEx({w.x, w.y}, {w.x + w.reach * std::cos(turn), w.y + w.reach * std::sin(turn)}, 3, rgb(0xff6650));
}

// The blow itself: a blade of the boss's own matter over the whole sector.
void Fx::strike(const Cue &c, float turn) {
    const Color hue = styled(c.style) ? styleTone(c.style, 1) : rgb(0xff5a48);
    for (float share : {1.f, .72f})
        if (int(cuts.size()) < maxCuts) cuts.push_back({c.x, c.y, turn, c.arc, c.size * share, .26f, .26f, false, share < 1 ? ColorBrightness(hue, -.2f) : hue, -2});
    if (styled(c.style)) {
        const int n = std::clamp(int(c.arc * c.size / 95), 1, 6);
        for (int i = 0; i < n; ++i) {
            const float a = turn + c.arc * (n > 1 ? 2 * (float(i) + .5f) / float(n) - 1 : 0), d = c.size * .74f;
            if (int(eruptions.size()) < maxEruptions)
                eruptions.push_back({c.style, c.x + d * std::cos(a), c.y + d * std::sin(a), c.arc < .4f ? 150.f : 120.f, .46f + .02f * float(i), .46f, i % 2 == 0});
        }
    }
    for (int i = 0, n = int(26 * detail); i < n; ++i) {
        const float a = turn + roll(-c.arc, c.arc), d = c.size * roll(.4f, 1);
        mote(c.x + d * std::cos(a), c.y + d * std::sin(a), a + .5f, roll(120, 380), roll(.2f, .45f), roll(5, 9), styled(c.style) ? styleTone(c.style, i) : hue);
    }
    trauma = std::max(trauma, .55f);
}

void Fx::sweep(const Cut &c) const {
    const float age = 1 - c.life / c.span, gone = std::min(1.f, age * 2.6f), fade = std::min(1.f, 2.4f * (1 - age));
    const int n = std::max(6, int(c.half * 12));
    for (int i = 0; i < n; ++i) {
        const float k = float(i) / float(n), from = (c.turn - c.half + 2 * c.half * gone * k) * RAD2DEG, to = from + 2 * c.half * gone / float(n) * RAD2DEG;
        const float thick = c.reach * .3f * std::sin(3.1416f * std::min(1.f, .1f + .82f * k)) * (1 - .5f * age);
        const Vector2 at{c.x, c.y};
        DrawRing(at, c.reach - thick, c.reach, from, to, 3, Fade(ColorBrightness(c.color, -.35f), fade * (.3f + .5f * k)));
        DrawRing(at, c.reach - thick * .66f, c.reach, from, to, 3, Fade(c.color, fade));
        DrawRing(at, c.reach - thick * .28f, c.reach, from, to, 3, Fade(WHITE, fade));
    }
}

void Fx::keg(const Enemy &e, float t) const {
    const float left = e.cooldown;
    const bool hot = left < 2.5f && int(t * 9) % 2;
    DrawCircleGradient(int(e.x), int(e.y), 46, Fade(rgb(0xff7a2a), hot ? .7f : .34f + .1f * std::sin(t * 6)), BLANK);
    DrawEllipse(int(e.x), int(e.y + 24), 24, 8, Fade(BLACK, .4f));
    piece({32 * float(int(t * 8) & 3), 32, 32, 32}, {std::round(e.x), std::round(e.y - 4)}, {64, 64}, 0, e.flash > 0 || hot ? rgb(0xffd0b0) : WHITE);
}

void Fx::sign(const Warning &w, float t) const {
    const float k = 1 - w.remaining / w.duration;
    const bool still = w.style == Style::Scythe || w.style == Style::Blade || w.style == Style::Rune || w.style == Style::Abyss;
    auto draw = [&](float x, float y, float size) {
        piece({signs, top(w.style), 64, 64}, {x, y}, {size, size}, still ? 0 : t * 45 + w.x, Fade(WHITE, .3f + .55f * k));
    };
    if (w.radius <= 125) return draw(w.x, w.y, w.radius * 1.75f);
    draw(w.x, w.y, 150);
    for (int i = 0; i < 6; ++i)
        draw(w.x + w.radius * .68f * std::cos(tau * float(i) / 6), w.y + w.radius * .68f * std::sin(tau * float(i) / 6), w.radius * .48f);
}

void Fx::eruption(bool ground) const {
    for (const auto &e : eruptions) {
        if (e.life > e.span) continue;
        const float k = 1 - e.life / e.span;
        if (ground) { // A shade under it lifts it off the floor.
            DrawEllipse(int(e.x), int(e.y + e.size * .08f), e.size * .4f * std::min(1.f, k * 3), e.size * .3f * std::min(1.f, k * 3), Fade(rgb(0x120a1c), .34f * (1 - k)));
            continue;
        }
        const int frame = std::min(blastFrames - 1, int(k * blastFrames));
        piece({blasts + 64 * float(frame), top(e.style), e.flip ? -64.f : 64.f, 64}, {std::round(e.x), std::round(e.y)}, {e.size, e.size}, 0, WHITE);
    }
}

const Manner &mannerOf(Style s) {
    static const Manner plain{};
    switch (s) {
    case Style::Ember: return emberManner;
    case Style::Abyss: return abyssManner;
    case Style::Scythe: return scytheManner;
    case Style::Sand: return sandManner;
    case Style::Frost: return frostManner;
    case Style::Sun: return sunManner;
    case Style::Rot: return rotManner;
    case Style::Silk: return silkManner;
    case Style::Blade: return bladeManner;
    case Style::Rune: return runeManner;
    case Style::Crystal: return crystalManner;
    case Style::Feather: return featherManner;
    case Style::Gale: return galeManner;
    case Style::None: break;
    }
    return plain;
}

void Fx::act(const Cue &c, const Run &r) {
    if (!styled(c.style) || !near(r, c.x, c.y, 180)) return;
    const Manner &m = mannerOf(c.style);
    auto show = [&](Manner::Act f) { if (f) f(*this, c, r); };
    switch (c.type) {
    case Cue::Tell: return show(m.tell);
    case Cue::Slash: return show(m.blow);
    case Cue::Wave: return show(m.wave);
    case Cue::Volley: return show(m.volley);
    case Cue::Ray: return show(m.ray);
    case Cue::Blast: return show(m.blast);
    case Cue::Break: return show(m.broken);
    case Cue::Kill: return show(m.fall);
    default: return;
    }
}

void Fx::add(const Scrap &p) {
    if (int(scraps.size()) < maxScraps) scraps.push_back(p);
}

void Fx::showScraps(bool ground) const {
    auto draw = [&](bool glow) {
        for (const auto &p : scraps) {
            const Texture2D &atlas = atlases[std::size_t(p.style)];
            if (p.wait > 0 || p.ground != ground || p.glow != glow || !atlas.id) continue;
            const float k = p.age / p.span, size = p.size * (1 + (p.grow - 1) * k), left = 1 - k;
            const int frame = p.fps > 0 ? int(p.age * p.fps) % p.frames : std::min(p.frames - 1, int(k * float(p.frames)));
            Rectangle src = p.cell;
            src.x += src.width * float(frame);
            if (p.flip) src.width = -src.width;
            const Vector2 box{size, size * p.cell.height / p.cell.width};
            const float a = p.fade > 0 ? std::min(1.f, left / p.fade) : 1.f;
            DrawTexturePro(atlas, src, {std::round(p.x), std::round(p.y), box.x, box.y}, {box.x / 2, box.y / 2}, p.turn, ColorAlpha(p.tint, a * float(p.tint.a) / 255));
        }
    };
    draw(false);
    if (std::none_of(scraps.begin(), scraps.end(), [&](auto &p) { return p.glow && p.ground == ground; })) return;
    BeginBlendMode(BLEND_ADDITIVE);
    draw(true);
    EndBlendMode();
}
} // namespace arena
