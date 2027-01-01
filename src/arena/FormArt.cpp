// Evolved forms, special shapes, their auras and the evolution itself.
#include "Art.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
namespace arena {
namespace {
constexpr unsigned heroGlow[]{0x8fdc74, 0xffc65a, 0xff8a3c, 0xb48cff, 0x7cc8ff, 0xff4a62, 0xffb04a};
constexpr unsigned shapeGlow[]{0x7ce6ff, 0xff6a2e, 0xb45cff, 0x9a4cff, 0x8fe8ff, 0xff2447, 0xffd05a};
Color glowOf(const Run &r) {
    if (r.shifted() && r.hero < int(std::size(shapeGlow))) return rgb(shapeGlow[r.hero]);
    return rgb(r.hero < int(std::size(heroGlow)) ? heroGlow[r.hero] : 0xffc65a);
}
} // namespace

int Art::look(const Run &r) const { return r.shifted() && has("hero" + std::to_string(r.hero) + "x") ? shapeLook : r.form(); }

// The best sheet up to this look. A hero without any sheet keeps its base sprite.
std::string Art::sheet(int id, int look) const {
    const std::string base = "hero" + std::to_string(id);
    if (look == shapeLook) return has(base + "x") ? base + "x" : "";
    for (int i = look; i > 0; --i)
        if (has(base + std::to_string(i))) return base + std::to_string(i);
    return "";
}

void Art::figure(int id, int look, bool evolved, Vector2 at, float size, int row, int frame, bool flip,
                 Color tint) const {
    const std::string key = sheet(id, look);
    if (key.empty()) {
        hero(id, evolved, at, size, row, frame, flip, tint);
        return;
    }
    const float left = flip ? cellW - midX : midX;
    DrawTexturePro(images.at(key).tex, {cellW * float(frame), cellH * float(row), flip ? -cellW : cellW, cellH},
                   {std::round(at.x - left * size), std::round(at.y + (10 - foot) * size), cellW * size, cellH * size},
                   {}, 0, tint);
}

// The same figure cut to a box, for portraits. Large sheets never spill over their frame.
void Art::figureIn(int id, int look, bool evolved, Rectangle box, float size, int frame) const {
    const std::string key = sheet(id, look);
    const Vector2 mid{box.x + box.width / 2, box.y + box.height / 2};
    if (key.empty()) {
        heroIn(id, evolved, box, size, frame);
        return;
    }
    const float w = std::min(cellW, std::floor(box.width / size)), h = std::min(cellH, std::floor(box.height / size));
    const float x = std::clamp(midX + 1 - w / 2, 0.f, cellW - w);
    float y = std::clamp(31 - h / 2, 0.f, cellH - h);
    if (const auto it = crowns.find(key); it != crowns.end()) y = std::clamp(float(it->second) - 2, 0.f, y);
    DrawTexturePro(images.at(key).tex, {cellW * float(frame) + std::floor(x), std::floor(y), w, h},
                   {std::round(mid.x - w * size / 2), std::round(mid.y - h * size / 2), w * size, h * size}, {}, 0, WHITE);
}

// Below the hero: light that grows with every form, then a turning seal and rising sparks.
void Art::aura(const Run &r, float t) const {
    for (const auto &w : r.wells) {
        const float a = std::clamp(w.remaining / Run::wellSpan, 0.f, 1.f), reach = w.radius * (.35f + .65f * a);
        DrawCircleGradient(int(w.x), int(w.y), reach, Fade(rgb(0x1a0b36), .75f * a), Fade(rgb(0x6a28b0), 0));
        for (int i = 0; i < 3; ++i)
            DrawRing({w.x, w.y}, reach * (.4f + .25f * float(i)), reach * (.4f + .25f * float(i)) + 3, t * 500 + 120 * i,
                     t * 500 + 120 * i + 95, 16, Fade(rgb(0xb45cff), a));
    }
    for (const auto &g : r.guards()) guardian(r.hero, {g.x, g.y}, std::atan2(g.y - r.player.y, g.x - r.player.x), t);
    const int form = r.form();
    if (!form && !r.shifted()) return;
    const auto &p = r.player;
    const Color glow = glowOf(r);
    const float feet = p.y + 19, size = 24 + 5 * float(form), beat = .85f + .15f * std::sin(t * 4);
    DrawCircleGradient(int(p.x), int(p.y), 52 + 12 * float(form), Fade(glow, (.16f + .06f * float(form)) * beat), Fade(glow, 0));
    if (form >= 2 || r.shifted()) {
        // Broken arcs flattened to the ground.
        const int arcs = 3 + form;
        for (int i = 0; i < arcs; ++i)
            for (int k = 0; k < 7; ++k) {
                const float a = t * (form > 2 ? 1.6f : 1.1f) + 2 * PI * (float(i) + k * .09f) / float(arcs);
                DrawRectangle(int(p.x + size * std::cos(a)) - 1, int(feet + size * .36f * std::sin(a)) - 1, 3, 3, Fade(glow, .9f - .1f * float(k)));
            }
    }
    const int sparks = 3 * form + 4 * int(r.shifted());
    for (int i = 0; i < sparks; ++i) {
        const float life = std::fmod(t * (.7f + .13f * float(i % 4)) + i * .37f, 1.f);
        const float x = p.x + (std::fmod(i * 23.7f, 2 * size) - size) + 4 * std::sin(t * 3 + i), y = feet - 62 * life;
        const int s = life < .5f ? 4 : 2;
        DrawRectangle(int(x) / 2 * 2, int(y) / 2 * 2, s, s, Fade(i % 3 ? glow : WHITE, 1 - life));
    }
}

// One of the blades, shields or orbs that circle a hero, each in the hero's own shape.
void Art::guardian(int id, Vector2 at, float turn, float t) const {
    const Color glow = rgb(heroGlow[id]), pale = ColorBrightness(glow, .6f), deep = ColorBrightness(glow, -.55f);
    DrawCircleGradient(int(at.x), int(at.y), 26, Fade(glow, .55f), Fade(glow, 0));
    for (int i = 1; i < 6; ++i) // A trail along the circle.
        DrawCircleV({at.x + std::sin(turn) * 7 * float(i), at.y - std::cos(turn) * 6 * float(i)}, 7.f - float(i), Fade(glow, .5f - .08f * float(i)));
    const float d = turn * RAD2DEG;
    if (id == 0) { // Moon.
        DrawCircleV(at, 11, pale);
        DrawCircleV({at.x + 5 * std::cos(t * 5), at.y + 5 * std::sin(t * 5)}, 8, deep);
    } else if (id == 1) { // Shield.
        DrawRectangle(int(at.x) - 9, int(at.y) - 11, 18, 14, deep);
        DrawTriangle({at.x - 9, at.y + 3}, {at.x, at.y + 13}, {at.x + 9, at.y + 3}, deep);
        DrawRectangle(int(at.x) - 7, int(at.y) - 9, 14, 11, glow);
        DrawTriangle({at.x - 7, at.y + 2}, {at.x, at.y + 10}, {at.x + 7, at.y + 2}, glow);
        DrawRectangle(int(at.x) - 1, int(at.y) - 8, 2, 14, pale);
        DrawRectangle(int(at.x) - 5, int(at.y) - 4, 10, 2, pale);
    } else if (id == 3) { // Spinning double blade.
        for (int i = 0; i < 2; ++i) {
            const float a = t * 900 + 180.f * float(i);
            DrawCircleSector(at, 17, a, a + 70, 8, pale);
            DrawCircleSector(at, 11, a - 8, a + 74, 8, deep);
        }
    } else if (id == 4) { // Thunder drum.
        DrawCircleV(at, 12, deep);
        DrawCircleV(at, 9, rgb(0xfff3d8));
        DrawLineEx({at.x + 3, at.y - 8}, {at.x - 3, at.y}, 3, glow);
        DrawLineEx({at.x - 3, at.y}, {at.x + 4, at.y}, 3, glow);
        DrawLineEx({at.x + 4, at.y}, {at.x - 2, at.y + 8}, 3, glow);
    } else if (id == 6) { // Little drone.
        DrawRectangle(int(at.x) - 9, int(at.y) - 6, 18, 11, deep);
        DrawRectangle(int(at.x) - 7, int(at.y) - 4, 14, 7, glow);
        DrawRectangle(int(at.x) - 3, int(at.y) - 2, 6, 3, rgb(0x7ce6ff));
        const int w = int(14 * std::abs(std::sin(t * 30)));
        DrawRectangle(int(at.x) - w, int(at.y) - 11, 2 * w, 2, WHITE);
    } else { // Fire or blood.
        DrawPoly(at, 6, 12, d, deep);
        DrawCircleV(at, 9, glow);
        DrawCircleV({at.x - 2, at.y - 2}, 4, pale);
    }
}

// Shots that a form adds.
bool Art::runeShot(const Run &r, const Shot &s, float t) const {
    if (s.rune == Rune::None) return false;
    const Color glow = glowOf(r), pale = ColorBrightness(glow, .65f), deep = ColorBrightness(glow, -.5f);
    const float turn = std::atan2(s.vy, s.vx), d = turn * RAD2DEG, c = std::cos(turn), n = std::sin(turn);
    const Vector2 at{s.x, s.y};
    if (s.rune == Rune::Wave && fx.ready()) {
        fx.wave(s, r, t);
    } else if (s.rune == Rune::Wave) {
        for (int i = 3; i >= 0; --i) {
            const Vector2 back{at.x - c * (26 + 13 * float(i)), at.y - n * (26 + 13 * float(i))};
            DrawRing(back, 40, 48.f - 2 * float(i), d - 52, d + 52, 18, Fade(i ? glow : pale, i ? .5f - .13f * float(i) : 1));
        }
    } else if (s.rune == Rune::Knife) {
        const float a = t * 26;
        DrawLineEx({at.x - c * 26, at.y - n * 26}, at, 5, Fade(glow, .4f));
        for (float q : {a, a + PI / 2})
            DrawLineEx({at.x - 11 * std::cos(q), at.y - 11 * std::sin(q)}, {at.x + 11 * std::cos(q), at.y + 11 * std::sin(q)}, 5, q == a ? pale : deep);
        DrawCircleV(at, 4, glow);
    } else if (s.rune == Rune::Bat) {
        const float flap = 9 * std::sin(t * 28 + s.x * .02f);
        DrawCircleGradient(int(at.x), int(at.y), 20, Fade(glow, .5f), Fade(glow, 0));
        for (int side : {-1, 1})
            for (int k = 1; k <= 4; ++k)
                DrawRectangle(int(at.x + float(side * k * 4)) - 2, int(at.y - flap * float(k) / 4) - 2, 5, k < 3 ? 7 : 4, k < 3 ? deep : glow);
        DrawRectangle(int(at.x) - 4, int(at.y) - 5, 8, 10, deep);
        DrawRectangle(int(at.x) - 3, int(at.y) - 3, 2, 2, WHITE);
        DrawRectangle(int(at.x) + 1, int(at.y) - 3, 2, 2, WHITE);
    } else {
        for (int i = 1; i < 6; ++i)
            DrawCircleV({at.x - c * (8 + 7 * float(i)), at.y - n * (8 + 7 * float(i)) + std::sin(t * 40 + float(i)) * 2}, 7.f - float(i), Fade(i < 3 ? rgb(0xffd95a) : rgb(0xff7a2e), .9f - .12f * float(i)));
        DrawLineEx({at.x - c * 9, at.y - n * 9}, {at.x + c * 7, at.y + n * 7}, 9, rgb(0x4a5a80));
        DrawLineEx({at.x - c * 7, at.y - n * 7}, {at.x + c * 5, at.y + n * 5}, 5, rgb(0xdfe8ff));
        DrawCircleV({at.x + c * 8, at.y + n * 8}, 4, rgb(0xf0475a));
    }
    return true;
}

// The black sun of the last form lies on the ground around the hero's feet, so that it hides nobody.
void Art::eclipseSeal(const Run &r, float t) const {
    if (r.eclipseTime <= 0) return;
    const auto &p = r.player;
    const Color glow = glowOf(r);
    const float age = Run::eclipseSpan - r.eclipseTime, dark = std::min({1.f, age * 3, r.eclipseTime * 3});
    constexpr float flat = .42f; // Seen from above at a slant, like the other seals.
    const float y = p.y + 19, wide = 84 * (.6f + .4f * dark);
    auto on = [&](float a, float d) { return Vector2{p.x + d * std::cos(a), y + d * flat * std::sin(a)}; };
    DrawEllipse(int(p.x), int(y), wide, wide * flat, Fade(rgb(0x0c0718), .35f * dark));
    for (int i = 0; i < 48; ++i) {
        const float a = 2 * PI * float(i) / 48;
        DrawLineEx(on(a, wide), on(a + 2 * PI / 48, wide), 3, Fade(ColorBrightness(glow, .5f), .85f * dark));
    }
    for (int i = 0; i < 16; ++i) {
        const float a = 2 * PI * float(i) / 16 + t * .45f;
        DrawLineEx(on(a, wide + 7), on(a, wide + 22 + 6 * std::sin(t * 9 + float(i))), 3, Fade(glow, .6f * dark));
    }
}

// Bolts, and the slightly darkened sky of the last form.
void Art::formSky(const Run &r) const {
    const Color glow = glowOf(r);
    if (r.eclipseTime > 0) {
        const Vec c = r.cameraCenter();
        const float age = Run::eclipseSpan - r.eclipseTime, dark = std::min({1.f, age * 3, r.eclipseTime * 3});
        DrawRectangle(int(c.x) - 660, int(c.y) - 420, 1320, 780, Fade(rgb(0x0c0718), .2f * dark));
    }
    for (const auto &b : r.bolts) {
        const float a = std::clamp(b.remaining / (b.kind ? .4f : .28f), 0.f, 1.f);
        if (b.kind && r.hero == 1 && fx.ready()) {
            fx.verdict(b.x, b.y, .4f - b.remaining, b.remaining);
            continue;
        }
        if (b.kind && r.hero != 4) { // A column of light.
            const float w = 4 + 16 * a;
            DrawRectangleGradientV(int(b.x - w), int(b.y) - 430, int(2 * w), 440, Fade(glow, 0), Fade(glow, .8f * a));
            DrawRectangleGradientV(int(b.x - w / 3), int(b.y) - 430, int(2 * w / 3), 440, Fade(WHITE, 0), Fade(WHITE, a));
            DrawEllipse(int(b.x), int(b.y + 8), 30 * a + 8, 10 * a + 3, Fade(glow, .6f * a));
            continue;
        }
        Vector2 from{b.x + 20 * std::sin(b.x), b.y - 330};
        for (int i = 1; i <= 7; ++i) {
            const Vector2 to{b.x + (i == 7 ? 0 : 22 * std::sin(b.x * 3 + float(i) * 2.4f + b.y)), b.y - 330 + 47.2f * float(i)};
            DrawLineEx(from, to, 9 * a, Fade(rgb(0x3c9cf0), .6f * a));
            DrawLineEx(from, to, 4 * a, Fade(rgb(0xfffbd0), a));
            from = to;
        }
        DrawCircleGradient(int(b.x), int(b.y), 34, Fade(rgb(0xfffbd0), .8f * a), Fade(rgb(0x3c9cf0), 0));
    }
}

// Above the actors. Rays gather, the hero flashes, and the new name rises.
void Art::evolution(const Run &r, float t) const {
    formSky(r);
    constexpr float show = 1.6f;
    const bool turned = r.shifted() && r.shapeTime > r.shapeSpan - show; // The special item has just taken hold.
    if (r.evolveTime <= 0 && !turned) return;
    const float age = turned ? r.shapeSpan - r.shapeTime : Run::evolveSpan - r.evolveTime;
    const float fade = std::min(1.f, (turned ? show - age : r.evolveTime) * 2);
    const auto &p = r.player;
    const Color glow = glowOf(r);
    const Vector2 mid{p.x, p.y - 8};
    const float burst = std::min(1.f, age / .55f);
    for (int i = 0; i < 14; ++i) {
        const float a = 360.f * float(i) / 14 + t * 22, wide = i % 2 ? 5.f : 9.f, reach = (i % 2 ? 150.f : 205.f) * burst;
        DrawCircleSector(mid, reach, a, a + wide, 4, Fade(i % 3 ? glow : rgb(0xfff3b0), .34f * fade));
    }
    DrawRectangleGradientV(int(p.x) - 26, int(p.y) - 330, 52, 352, Fade(glow, 0), Fade(WHITE, .5f * fade * (1 - .5f * burst)));
    for (int i = 0; i < 3; ++i) {
        const float grow = std::clamp((age - .16f * float(i)) / .7f, 0.f, 1.f);
        if (grow > 0 && grow < 1)
            DrawRing(mid, 270 * grow, 270 * grow + 9 * (1 - grow) + 2, 0, 360, 64, Fade(i % 2 ? WHITE : glow, 1 - grow));
    }
    if (age < .5f) DrawCircleGradient(int(mid.x), int(mid.y), 95, Fade(WHITE, 1 - age / .5f), Fade(WHITE, 0));
    auto label = [&](const std::string &s, float y, float px, Color c) {
        const Font &face = pixel.texture.id ? pixel : font;
        const float x = std::round(p.x - MeasureTextEx(face, s.c_str(), px, 0).x / 2);
        for (auto [dx, dy] : {std::pair{-2, 0}, {2, 0}, {0, -2}, {0, 3}})
            DrawTextEx(face, s.c_str(), {x + float(dx), y + float(dy)}, px, 0, Fade(rgb(0x17162b), fade));
        DrawTextEx(face, s.c_str(), {x, y}, px, 0, Fade(c, fade));
    };
    const float y = std::round(p.y - 128 - 10 * burst);
    label(turned ? "HÓA HÌNH" : "TIẾN HÓA", y - 26, 24, glow);
    label(r.title(), y, 32, rgb(0xfff3d8));
}

// Attacks of the special shapes keep their own colors.
bool Art::shapeShot(const Run &r, const Shot &s, float t) const {
    if (runeShot(r, s, t)) return true;
    if (!r.shifted() || s.card != Run::heroCard(r.hero) || s.hostile || (r.hero != 0 && r.hero != 2)) return false;
    const float len = std::max(1.f, std::hypot(s.vx, s.vy)), dx = s.vx / len, dy = s.vy / len;
    const Color glow = glowOf(r), deep = rgb(r.hero ? 0x2a0f4c : 0x2456c8);
    const float big = r.hero ? 11.f : 7.f;
    DrawCircleGradient(int(s.x), int(s.y), big * 2.2f, Fade(glow, .6f), Fade(glow, 0));
    for (int i = 5; i > 0; --i) { // A tail of shrinking blocks.
        const float back = big * .75f * float(i), sway = 3 * std::sin(t * 22 + i * 1.3f), side = big * (1.1f - .16f * float(i));
        DrawRectangle(int(s.x - dx * back - dy * sway - side / 2), int(s.y - dy * back + dx * sway - side / 2), int(side), int(side),
                      Fade(i % 2 ? glow : deep, .85f));
    }
    DrawCircleV({s.x, s.y}, big, deep);
    DrawCircleV({s.x, s.y}, big * .72f, glow);
    DrawCircleV({s.x + dx, s.y + dy}, big * .36f, r.hero ? rgb(0x120d22) : WHITE);
    return true;
}
} // namespace arena
