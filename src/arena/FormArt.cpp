// Evolved forms, special shapes, their auras and the evolution itself.
#include "Art.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>
namespace arena {
namespace {
// Layout of the sheets drawn by tools/draw_heroes.py.
constexpr float cellW = 72, cellH = 60, midX = 34.5f, foot = 53;
constexpr unsigned heroGlow[]{0x8fdc74, 0xffc65a, 0xff8a3c, 0xb48cff, 0x7cc8ff, 0xff4a62, 0xffb04a};
constexpr unsigned shapeGlow[]{0x7ce6ff, 0xff6a2e, 0xb45cff};
Color glowOf(const Run &r) {
    if (r.shifted() && r.hero < int(std::size(shapeGlow))) return rgb(shapeGlow[r.hero]);
    return rgb(r.hero < int(std::size(heroGlow)) ? heroGlow[r.hero] : 0xffc65a);
}
} // namespace

int Art::look(const Run &r) const { return r.shifted() ? shapeLook : r.form(); }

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
    if (evolved && look < 3) { // Gold skills lend wings to the forms that have none.
        const float y = at.y - (5 + (row == 1 ? float(frame / 2 % 2) : 0)) * size;
        draw("wing", {at.x - 13 * size, y}, 13 * size, 0, false, tint);
        draw("wing", {at.x + 13 * size, y}, 13 * size, 0, true, tint);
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
        hero(id, evolved, {mid.x, mid.y + 2}, size + 1, 0, frame, false);
        return;
    }
    const float w = std::min(cellW, std::floor(box.width / size)), h = std::min(cellH, std::floor(box.height / size));
    const float x = std::clamp(midX + 1 - w / 2, 0.f, cellW - w), y = std::clamp(31 - h / 2, 0.f, cellH - h);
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

// Above the actors. Rays gather, the hero flashes, and the new name rises.
void Art::evolution(const Run &r, float t) const {
    if (r.evolveTime <= 0) return;
    const float age = Run::evolveSpan - r.evolveTime, fade = std::min(1.f, r.evolveTime * 2);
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
    label("TIẾN HÓA", y - 26, 24, glow);
    label(r.title(), y, 32, rgb(0xfff3d8));
}

// Attacks of the special shapes keep their own colors.
bool Art::shapeShot(const Run &r, const Shot &s, float t) const {
    if (!r.shifted() || s.card != r.hero || s.hostile || (r.hero != 0 && r.hero != 2)) return false;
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
