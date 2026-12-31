// The Rune Machine: slabs of an old floor, copper gears, and the light that runs in its cracks.
#include "../Manner.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float circle = 6.2831853f;
constexpr Style own = Style::Rune;
// As in tools/manners/rune.py.
constexpr Rectangle puff{0, 0, 64, 64}, slab{0, 64, 64, 64}, seal{0, 128, 160, 160}, gear{160, 128, 96, 96}, cog{256, 128, 64, 64}, shaft{320, 128, 32, 128}, flash{352, 128, 96, 96},
    crack{0, 288, 128, 128}, crater{256, 288, 128, 96}, ruin{0, 416, 160, 96};
Rectangle lit(Rectangle dark) { return {dark.x + dark.width, dark.y, dark.width, dark.height}; } // Its light is the next cell.
Rectangle rock(int i) { return {384 + 32 * float(i & 3), 32 * float((i >> 2) & 1), 32, 32}; }
Rectangle glyph(int i) { return {384 + 32 * float(i & 3), 64 + 32 * float((i >> 2) & 1), 32, 32}; }

void cloud(Fx &fx, float x, float y, float size, float angle, float speed, float wait = 0) {
    fx.add({.style = own, .cell = puff, .frames = 6, .x = x, .y = y, .size = size, .grow = 1.25f, .vx = speed * std::cos(angle), .vy = speed * std::sin(angle) * .7f, .drag = 3,
            .span = fx.roll(.5f, .75f), .wait = wait, .fade = .2f, .flip = fx.roll(0, 1) < .5f});
}
void toss(Fx &fx, int i, float x, float y, float size, float speed, float wait = 0) {
    const float a = fx.roll(0, circle);
    fx.add({.style = own, .cell = rock(i), .x = x, .y = y, .size = size, .vx = speed * std::cos(a), .vy = speed * std::sin(a) * .6f - fx.roll(150, 270), .lift = 950,
            .turn = fx.roll(0, 360), .spin = fx.roll(-300, 300), .span = fx.roll(.45f, .7f), .wait = wait, .fade = .12f});
}
bool clear(const Run &r, float x, float y) { return std::abs(x - r.player.x) > 75 || std::abs(y - r.player.y) > 90; } // Off the hero.
void heave(Fx &fx, float x, float y, float size, float span, float wait) {
    fx.add({.style = own, .cell = slab, .frames = 6, .x = x, .y = y - size * .3f, .size = size, .span = span, .wait = wait, .fade = .1f, .flip = fx.roll(0, 1) < .5f});
}
void shine(Fx &fx, Rectangle cell, float x, float y, float size, float turn, float span, float wait) {
    fx.add({.style = own, .cell = cell, .x = x, .y = y, .size = size, .turn = turn, .span = span, .wait = wait, .fade = .8f, .ground = true, .glow = true});
}
void rise(Fx &fx, float x, float y, float size, float wait) {
    fx.add({.style = own, .cell = glyph(int(fx.roll(0, 8))), .x = x, .y = y, .size = size, .vy = -fx.roll(50, 110), .span = fx.roll(.5f, .8f), .wait = wait, .fade = .5f});
}

// The plate under it turns, two gears lock, and glyphs run into the core.
void tell(Fx &fx, const Cue &c, const Run &) {
    const float span = c.minor ? .5f : .75f, y = c.y + c.size * .9f;
    fx.add({.style = own, .cell = seal, .x = c.x, .y = y, .size = 250, .spin = 70, .span = span, .fade = .35f, .tint = {255, 255, 255, 215}, .ground = true});
    for (float side : {-1.f, 1.f})
        fx.add({.style = own, .cell = gear, .x = c.x + side * 128, .y = y - 6, .size = 92, .spin = side * 190, .span = span, .fade = .35f, .ground = true});
    for (int i = 0, n = fx.some(c.minor ? 4 : 8); i < n; ++i) {
        const float a = circle * (float(i) + fx.roll(0, .6f)) / float(n), far = 150;
        fx.add({.style = own, .cell = glyph(i), .x = c.x + far * std::cos(a), .y = c.y - 20 + far * std::sin(a), .size = 36, .grow = .5f, .vx = -far * std::cos(a) / .36f, .vy = -far * std::sin(a) / .36f,
                .span = .32f, .wait = c.minor ? 0 : .05f * float(i), .fade = .2f});
    }
}

void blow(Fx &fx, const Cue &c, const Run &) {
    const float x = c.x + c.dx * c.size * .68f, y = c.y + c.dy * c.size * .68f;
    fx.add({.style = own, .cell = crater, .x = x, .y = y, .size = 172, .span = 1.7f, .fade = .35f, .ground = true});
    shine(fx, lit(crater), x, y, 172, 0, .8f, 0);
    for (float side : {-1.f, 1.f}) // The floor jumps on both sides of the fist.
        heave(fx, x + c.dx * 34 - c.dy * side * 84, y + c.dy * 34 + c.dx * side * 84, 62, .42f, .04f);
    for (int i = 0, n = fx.some(5); i < n; ++i)
        toss(fx, int(fx.roll(0, 6)), x, y, fx.roll(24, 38), 200);
    cloud(fx, x - 40, y, 62, circle / 2, 130, .05f);
    cloud(fx, x + 40, y, 62, 0, 130, .05f);
}

// Rings of slabs stand up one after another where the wave passes, except in its door.
void wave(Fx &fx, const Cue &c, const Run &r) {
    const Wave *w = nullptr;
    for (const auto &each : r.waves)
        if (each.style == own && (!w || each.radius < w->radius)) w = &each;
    if (!w) return;
    const float open = circle - 2 * w->half, from = w->door + w->half;
    for (int ring = 1; ring <= 3; ++ring)
        for (int i = 0, n = fx.some(2 + 2 * ring); i < n; ++i) {
            const float d = 40 + 115 * float(ring), a = from + open * (float(i) + fx.roll(.25f, .75f)) / float(n), x = w->x + d * std::cos(a), y = w->y + d * std::sin(a);
            if (clear(r, x, y)) heave(fx, x, y, 70, .6f, (d - w->radius) / w->speed - .06f);
        }
    fx.add({.style = own, .cell = crack, .x = c.x, .y = c.y + c.size * .7f, .size = 250, .turn = fx.roll(0, 360), .span = .9f, .fade = .5f, .ground = true});
    for (int i = 0, n = fx.some(4); i < n; ++i)
        cloud(fx, c.x, c.y + c.size * .8f, 70, circle * (float(i) + fx.roll(0, 1)) / float(n), 250);
}

void ray(Fx &fx, const Cue &c, const Run &) {
    const float x = c.x + c.dx * 62, y = c.y + c.dy * 62;
    fx.add({.style = own, .cell = cog, .x = x, .y = y, .size = 74, .spin = 520, .span = .4f, .fade = .4f});
    fx.add({.style = own, .cell = flash, .x = x, .y = y, .size = 90, .grow = 1.4f, .turn = fx.roll(0, 90), .span = .2f, .fade = .6f, .glow = true});
    for (int i = 0, n = fx.some(3); i < n; ++i)
        toss(fx, 3 + i, x + c.dx * 60 * float(i), y + c.dy * 60 * float(i), 26, 110);
}

void blast(Fx &fx, const Cue &c, const Run &) {
    if (fx.roll(0, 1) < .4f) toss(fx, int(fx.roll(0, 6)), c.x, c.y, 30, 130);
}

void broken(Fx &fx, const Cue &c, const Run &r) {
    const float y = c.y + c.size * .8f, turn = fx.roll(0, 360);
    fx.add({.style = own, .cell = crack, .x = c.x, .y = y, .size = 390, .turn = turn, .span = 2.2f, .fade = .3f, .ground = true});
    for (float wait : {0.f, .45f, .9f})
        shine(fx, lit(crack), c.x, y, 390, turn, .6f, wait);
    fx.add({.style = own, .cell = seal, .x = c.x, .y = y, .size = 300, .spin = -95, .span = 1.5f, .fade = .2f, .tint = {255, 255, 255, 215}, .ground = true});
    for (int i = 0; i < 9; ++i) { // They stand up one by one, like the teeth of a wheel.
        const float a = circle * float(i) / 9, sx = c.x + 222 * std::cos(a), sy = y - 20 + 185 * std::sin(a);
        if (clear(r, sx, sy)) heave(fx, sx, sy, 86, 1.05f, .05f * float(i));
    }
    for (int i = 0, n = fx.some(18); i < n; ++i)
        toss(fx, i, c.x + fx.roll(-60, 60), c.y - fx.roll(0, 80), fx.roll(30, 50), 260, .12f * float(i / 6));
    for (int i = 0, n = fx.some(10); i < n; ++i)
        rise(fx, c.x + fx.roll(-90, 90), c.y - fx.roll(-30, 60), 42, .12f * float(i));
    for (int i = 0, n = fx.some(6); i < n; ++i)
        cloud(fx, c.x, y, 80, circle * float(i) / float(n), 330);
}

// Light tears it open from below, then it is a heap of stone, and the core flickers and goes out.
void fall(Fx &fx, const Cue &c, const Run &) {
    const float x = c.x, y = c.y + c.size * .8f, turn = fx.roll(0, 360), rest = Fx::scene - Fx::dying;
    fx.add({.style = own, .cell = crack, .x = x, .y = y, .size = 250, .grow = 1.7f, .turn = turn, .span = Fx::scene, .fade = .15f, .ground = true});
    fx.add({.style = own, .cell = lit(crack), .x = x, .y = y, .size = 250, .grow = 1.36f, .turn = turn, .span = Fx::dying, .fade = 0, .ground = true, .glow = true});
    for (float when : {0.f, .34f, .6f, .8f, .95f}) { // With the jolts that are heard.
        for (int i = 0; i < 4; ++i)
            toss(fx, int(fx.roll(0, 8)), x + fx.roll(-55, 55), c.y - fx.roll(0, 80), fx.roll(28, 46), 210, when);
        const float at = x + fx.roll(-80, 80);
        fx.add({.style = own, .cell = shaft, .x = at, .y = y - 92 + fx.roll(-20, 30), .size = 52, .grow = 1.5f, .turn = (at - x) * .22f, .span = Fx::dying - when, .wait = when, .fade = .2f, .glow = true});
        rise(fx, at, c.y - 30, 44, when);
    }
    fx.add({.style = own, .cell = flash, .x = x, .y = c.y - 20, .size = 260, .grow = 1.6f, .turn = 11, .span = .3f, .wait = Fx::dying, .fade = .7f, .glow = true});
    for (int i = 0, n = fx.some(20); i < n; ++i)
        toss(fx, i, x, c.y - 30, fx.roll(32, 58), 380, Fx::dying);
    for (int i = 0, n = fx.some(8); i < n; ++i)
        cloud(fx, x, y, fx.roll(80, 110), circle * float(i) / float(n), 420, Fx::dying);
    for (int i = 0; i < 3; ++i) { // Its gears roll away.
        const float a = circle * (.08f + .34f * float(i)), side = std::cos(a) < 0 ? -1.f : 1.f;
        fx.add({.style = own, .cell = i ? cog : gear, .x = x, .y = y, .size = i ? 66.f : 96.f, .vx = 420 * std::cos(a), .vy = 290 * std::sin(a), .drag = 2, .spin = side * 260, .span = rest,
                .wait = Fx::dying, .fade = .12f});
    }
    fx.add({.style = own, .cell = ruin, .x = x, .y = y - 34, .size = 250, .span = rest, .wait = Fx::dying, .fade = .12f});
    for (float when : {0.f, .4f, .58f, .8f})
        fx.add({.style = own, .cell = lit(ruin), .x = x, .y = y - 34, .size = 250, .span = when > 0 ? .14f : .36f, .wait = Fx::dying + when, .fade = .4f, .glow = true});
}

void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    if (fx.often(1.6f, dt)) rise(fx, e.x + fx.roll(-1, 1) * e.radius, e.y - fx.roll(0, 1) * e.radius, 26, 0);
    if (fx.often(1.5f, dt)) cloud(fx, e.x + (fx.roll(0, 1) < .5f ? -.6f : .6f) * e.radius, e.y + 1.1f * e.radius, 34, -circle / 4, 15);
}
} // namespace
const Manner runeManner{.tell = tell, .blow = blow, .wave = wave, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
