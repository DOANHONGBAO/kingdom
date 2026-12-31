// The Golden Scorpion: dunes that slide, claws that close, and the bones that lie under both.
#include "../Manner.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float circle = 6.2831853f;
constexpr Style own = Style::Sand;
// As in tools/manners/sand.py.
constexpr Rectangle puff{0, 0, 64, 64}, rib{0, 64, 48, 64}, jaws{288, 64, 64, 64}, gouge{0, 128, 128, 64}, lance{128, 128, 192, 48}, pocks{320, 128, 32, 32},
    streak{352, 128, 48, 16}, dune{0, 192, 64, 96}, stinger{256, 192, 48, 96}, funnel{0, 288, 128, 96}, mask{0, 384, 128, 128}, claw{128, 384, 128, 128};
Rectangle bone(int i) { return {384 + 32 * float(i & 3), 0, 32, 32}; }
Rectangle shell(int i) { return {384 + 32 * float(i & 3), 32, 32, 32}; }

void cloud(Fx &fx, float x, float y, float size, float angle, float speed, float wait = 0) {
    fx.add({.style = own, .cell = puff, .frames = 6, .x = x, .y = y, .size = size, .grow = 1.25f, .vx = speed * std::cos(angle), .vy = speed * std::sin(angle) * .7f, .drag = 2.5f,
            .span = fx.roll(.5f, .75f), .wait = wait, .fade = .2f, .flip = fx.roll(0, 1) < .5f});
}
// Thrown up, turns over and comes down.
void toss(Fx &fx, Rectangle cell, float x, float y, float size, float speed, float wait = 0) {
    const float a = fx.roll(0, circle);
    fx.add({.style = own, .cell = cell, .x = x, .y = y, .size = size, .vx = speed * std::cos(a), .vy = speed * std::sin(a) * .6f - fx.roll(170, 300), .lift = 760,
            .turn = fx.roll(0, 360), .spin = fx.roll(-420, 420), .span = fx.roll(.55f, .8f), .wait = wait, .fade = .15f});
}
bool clear(const Run &r, float x, float y) { return std::abs(x - r.player.x) > 80 || std::abs(y - r.player.y) > 95; } // Off the hero.
void grave(Fx &fx, float x, float y, float size, float span, float wait, bool flip) {
    fx.add({.style = own, .cell = rib, .frames = 6, .x = x, .y = y - size * .5f, .size = size, .span = span, .wait = wait, .fade = .1f, .flip = flip});
}
// Sand that is dragged along the ground from a distance towards the middle.
void draw(Fx &fx, float x, float y, float far, float span, float wait) {
    const float a = fx.roll(0, circle);
    fx.add({.style = own, .cell = streak, .x = x + far * std::cos(a), .y = y + far * .7f * std::sin(a), .size = fx.roll(70, 110), .grow = .5f, .vx = -far * .8f * std::cos(a) / span,
            .vy = -far * .56f * std::sin(a) / span, .turn = std::atan2(-.7f * std::sin(a), -std::cos(a)) * RAD2DEG, .span = span, .wait = wait, .ground = true});
}

void tell(Fx &fx, const Cue &c, const Run &) {
    for (int i = 0, n = fx.some(c.minor ? 7 : 14); i < n; ++i)
        draw(fx, c.x, c.y + 40, fx.roll(130, 230), .4f, fx.roll(0, c.minor ? .1f : .3f));
    for (float side : {-1.f, 1.f})
        cloud(fx, c.x + side * c.size * 1.3f, c.y + c.size, 60, side > 0 ? 0 : circle / 2, 60);
}

void blow(Fx &fx, const Cue &c, const Run &) {
    const float a = std::atan2(c.dy, c.dx), turn = a * RAD2DEG;
    auto along = [&](float share) { return Vector2{c.x + c.dx * c.size * share, c.y + c.dy * c.size * share}; };
    if (c.arc < .3f) { // The sting: a long scar, and it stabs up at the end of it.
        const Vector2 mid = along(.5f), hole = along(.86f);
        fx.add({.style = own, .cell = lance, .x = mid.x, .y = mid.y, .size = c.size * .96f, .turn = turn, .span = 1.7f, .fade = .4f, .ground = true});
        fx.add({.style = own, .cell = stinger, .frames = 5, .x = hole.x, .y = hole.y - 66, .size = 84, .span = .5f, .wait = .1f, .fade = 0, .flip = c.dx < 0});
        cloud(fx, hole.x, hole.y, 70, a, 90);
        for (int i = 0, n = fx.some(3); i < n; ++i)
            toss(fx, bone(i + 1), hole.x, hole.y, 32, 130);
        return;
    }
    const Vector2 mid = along(.6f), bite = along(.72f), end = along(.95f);
    fx.add({.style = own, .cell = gouge, .x = mid.x, .y = mid.y, .size = c.size * .85f, .turn = turn, .span = 1.5f, .fade = .4f, .ground = true});
    fx.add({.style = own, .cell = jaws, .frames = 3, .x = bite.x, .y = bite.y, .size = 128, .vx = c.dx * 90, .vy = c.dy * 90, .turn = turn, .span = .22f, .fade = .2f});
    for (int i = 0, n = fx.some(3); i < n; ++i)
        cloud(fx, end.x, end.y, fx.roll(46, 66), a + fx.roll(-1, 1), 150, .08f);
    toss(fx, bone(int(fx.roll(0, 4))), end.x, end.y, 32, 110, .05f);
}

// The back of the wave rides behind its crest, and where it has passed the dead stick out for a moment.
void wave(Fx &fx, const Cue &c, const Run &r) {
    const Wave *w = nullptr;
    for (const auto &each : r.waves)
        if (each.style == own && (!w || each.radius < w->radius)) w = &each;
    if (!w) return;
    const float open = circle - 2 * w->half, from = w->door + w->half;
    const int n = std::max(6, fx.some(9));
    for (int i = 0; i < n; ++i) {
        const float a = from + open * (float(i) + .5f) / float(n), start = w->radius - 60;
        fx.add({.style = own, .cell = dune, .frames = 4, .x = w->x + start * std::cos(a), .y = w->y + start * std::sin(a), .size = 84, .grow = 2.2f, .vx = (w->speed - 28) * std::cos(a),
                .vy = (w->speed - 28) * std::sin(a), .turn = a * RAD2DEG, .span = 1.6f, .fps = 9, .fade = .3f, .ground = true});
    }
    for (int i = 0, m = fx.some(5); i < m; ++i) {
        const float a = from + open * fx.roll(.06f, .94f), d = fx.roll(140, 420), x = w->x + d * std::cos(a), y = w->y + d * std::sin(a), when = (d - w->radius) / w->speed;
        if (clear(r, x, y)) grave(fx, x, y, fx.roll(56, 74), .8f, when, fx.roll(0, 1) < .5f);
        if (i % 2) toss(fx, bone(i / 2), x, y, 34, 80, when);
        else cloud(fx, x, y, 70, a, 120, when);
    }
    for (int i = 0, m = fx.some(4); i < m; ++i)
        cloud(fx, c.x, c.y + c.size * .8f, 80, circle * (float(i) + fx.roll(0, 1)) / float(m), 260);
}

void ray(Fx &fx, const Cue &c, const Run &) {
    const float a = std::atan2(c.dy, c.dx);
    for (int i = 0, n = fx.some(4); i < n; ++i) { // The blast drags sand along on both sides.
        const float side = i % 2 ? 1.f : -1.f, d = fx.roll(70, 240), off = side * (c.size + 12);
        fx.add({.style = own, .cell = streak, .x = c.x + c.dx * d - c.dy * off, .y = c.y + c.dy * d + c.dx * off, .size = 110, .grow = 1.4f, .vx = c.dx * 460, .vy = c.dy * 460, .drag = 1.5f,
                .turn = a * RAD2DEG + side * 5, .span = .45f, .wait = fx.roll(0, .1f), .ground = true});
    }
    cloud(fx, c.x + c.dx * 70, c.y + c.dy * 70, 56, a + 2.6f, 90);
}

void blast(Fx &fx, const Cue &c, const Run &) {
    if (fx.roll(0, 1) < .3f) toss(fx, bone(int(fx.roll(0, 4))), c.x, c.y, 32, 90);
}

// Its shell splits while a ring of buried ribs rises around it.
void broken(Fx &fx, const Cue &c, const Run &r) {
    for (int i = 0; i < 11; ++i) {
        const float a = circle * (float(i) + .5f) / 11, x = c.x + 222 * std::cos(a), y = c.y + 20 + 190 * std::sin(a);
        if (clear(r, x, y)) grave(fx, x, y, 84, 1.45f, .04f * float(i), x > c.x);
    }
    for (int i = 0, n = fx.some(14); i < n; ++i)
        toss(fx, shell(i), c.x + fx.roll(-90, 90), c.y - fx.roll(0, 70), fx.roll(34, 56), 190, .1f * float(i / 5));
    for (int i = 0, n = fx.some(18); i < n; ++i)
        draw(fx, c.x, c.y + 40, fx.roll(190, 290), .5f, fx.roll(.2f, .9f));
    for (int i = 0, n = fx.some(8); i < n; ++i)
        cloud(fx, c.x, c.y + c.size, 84, circle * float(i) / float(n), 330);
}

// The desert takes it back: a pit opens, the shell breaks piece by piece, and only its mask and a claw stay.
void fall(Fx &fx, const Cue &c, const Run &r) {
    const float x = c.x, y = c.y + c.size * .7f, side = c.dx < 0 ? -1.f : 1.f;
    fx.add({.style = own, .cell = funnel, .frames = 4, .x = x, .y = y, .size = 270, .grow = 1.5f, .span = Fx::scene, .fps = 10, .fade = .12f, .ground = true});
    for (int i = 0, n = fx.some(22); i < n; ++i)
        draw(fx, x, y, fx.roll(200, 300), .45f, fx.roll(0, 1.5f));
    for (float when : {0.f, .3f, .55f, .72f, .86f, .96f}) // With the cracks that are heard.
        for (int i = 0; i < 2; ++i)
            toss(fx, shell(int(fx.roll(0, 4))), x + fx.roll(-120, 120), c.y - fx.roll(0, 80), fx.roll(36, 58), 170, when);
    for (int i = 0; i < 8; ++i) {
        const float a = circle * (float(i) + .5f) / 8, px = x + 215 * std::cos(a), py = y + 150 * std::sin(a);
        if (clear(r, px, py)) grave(fx, px, py, 88, 1.2f, .5f + .06f * float(i), px > x);
    }
    for (int i = 0, n = fx.some(12); i < n; ++i)
        cloud(fx, x, y - 20, fx.roll(90, 130), circle * float(i) / float(n), 420, Fx::dying);
    for (int i = 0, n = fx.some(14); i < n; ++i)
        toss(fx, i % 2 ? shell(i / 2) : bone(i / 2), x, c.y - 30, fx.roll(36, 60), 330, Fx::dying);
    fx.add({.style = own, .cell = claw, .x = x - side * 118, .y = y - 22, .size = 118, .span = Fx::scene - Fx::dying, .wait = Fx::dying, .fade = .12f, .flip = side > 0});
    fx.add({.style = own, .cell = mask, .x = x + side * 18, .y = y - 30, .size = 178, .span = Fx::scene - Fx::dying, .wait = Fx::dying, .fade = .12f, .flip = side < 0});
}

void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    if (fx.often(4, dt))
        fx.add({.style = own, .cell = pocks, .x = e.x + fx.roll(-1.9f, 1.9f) * e.radius, .y = e.y + fx.roll(.7f, 1.2f) * e.radius, .size = 46, .span = 2.4f, .fade = .5f, .ground = true,
                .flip = fx.roll(0, 1) < .5f});
    if (fx.often(1.5f, dt)) cloud(fx, e.x + fx.roll(-1.7f, 1.7f) * e.radius, e.y + 1.1f * e.radius, 36, -circle / 4, 20);
}
} // namespace
const Manner sandManner{.tell = tell, .blow = blow, .wave = wave, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
