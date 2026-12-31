#include "../Manner.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr Style own = Style::Ember;
constexpr float circle = 6.2831853f;
constexpr float sole = 82, chest = -70, brow = -205; // From the middle of his circle.
// tools/manners/ember.py
constexpr Rectangle falling{0, 0, 64, 128}, grave{64, 0, 64, 128}, spirit{320, 0, 64, 64}, smoke{320, 64, 48, 48}, crater{0, 128, 128, 64}, cooled{256, 128, 128, 64},
    gash{0, 192, 48, 64}, flame{192, 192, 32, 64}, crown{288, 256, 64, 48}, halo{352, 256, 64, 64}, step{192, 272, 32, 24};
Rectangle shard(int i) { return {32.f * float(i % 6), 256, 32, 32}; }
Rectangle slag(int i) { return {192 + 16.f * float(i % 4), 256, 16, 16}; }

void light(Fx &fx, float x, float y, float size, float span, float wait = 0, float grow = .4f) {
    fx.add({.style = own, .cell = halo, .x = x, .y = y, .size = size, .grow = grow, .span = span, .wait = wait, .fade = .7f, .glow = true});
}
// Its foot stays at y.
void burn(Fx &fx, float x, float y, float size, float wait = 0) {
    fx.add({.style = own, .cell = flame, .frames = 7, .x = x, .y = y - size, .size = size, .span = fx.roll(.45f, .65f), .wait = wait, .fade = 0, .flip = fx.roll(0, 1) < .5f});
}
void puff(Fx &fx, float x, float y, float size, float angle, float speed, float wait = 0) {
    fx.add({.style = own, .cell = smoke, .frames = 4, .x = x, .y = y, .size = size, .grow = 1.5f, .vx = speed * std::cos(angle), .vy = speed * std::sin(angle), .drag = 2, .lift = -60,
            .spin = fx.roll(-40, 40), .span = fx.roll(.7f, 1), .wait = wait});
}
// A lump of slag or a plate of iron that is thrown and drops.
void hurl(Fx &fx, Rectangle cell, float x, float y, float size, float angle, float speed, float span, float wait = 0) {
    fx.add({.style = own, .cell = cell, .x = x, .y = y, .size = size, .vx = speed * std::cos(angle), .vy = speed * std::sin(angle) * .8f - 170, .lift = 620, .turn = fx.roll(0, 360),
            .spin = fx.roll(-420, 420), .span = span, .wait = wait, .fade = .2f});
}

// The furnace draws breath: embers rush into his ribs. Before a blow only the blade heats up.
void tell(Fx &fx, const Cue &c, const Run &) {
    const float x = c.x, y = c.y + chest;
    light(fx, x, y, c.minor ? 130.f : 170.f, .5f, 0, 1.5f);
    for (int i = 0, n = fx.some(c.minor ? 5 : 10); i < n; ++i) {
        const float a = fx.roll(0, circle), d = fx.roll(120, 190), span = fx.roll(.35f, .5f);
        fx.add({.style = own, .cell = slag(i), .x = x + d * std::cos(a), .y = y + d * std::sin(a), .size = fx.roll(16, 24), .grow = .4f, .vx = -d * std::cos(a) / span, .vy = -d * std::sin(a) / span,
                .spin = 300, .span = span, .wait = .02f * float(i), .fade = .1f});
    }
    if (c.minor) return;
    for (int side : {-1, 1})
        burn(fx, c.x + float(side) * fx.roll(48, 70), c.y + sole, 38, fx.roll(0, .15f));
}

// The greatsword ploughs a molten furrow.
void blow(Fx &fx, const Cue &c, const Run &) {
    const float turn = std::atan2(c.dy, c.dx), d = c.size * .74f;
    for (int i = -1; i <= 1; ++i) {
        const float a = turn + c.arc * .64f * float(i), x = c.x + d * std::cos(a), y = c.y + d * std::sin(a);
        fx.add({.style = own, .cell = gash, .frames = 4, .x = x, .y = y, .size = 88, .turn = a * RAD2DEG, .span = 1.5f, .wait = .03f * float(i + 1), .fade = .35f, .ground = true});
        burn(fx, x, y + 14, 26, .12f + .05f * float(i + 1));
    }
    for (int i = 0, n = fx.some(7); i < n; ++i) {
        const float a = turn + fx.roll(-c.arc, c.arc);
        hurl(fx, slag(i), c.x + d * std::cos(a), c.y + d * std::sin(a), fx.roll(16, 26), a + .7f, fx.roll(90, 260), fx.roll(.4f, .65f));
    }
}

// He drives the blade into the ground.
void wave(Fx &fx, const Cue &c, const Run &) {
    fx.add({.style = own, .cell = crater, .frames = 4, .x = c.x, .y = c.y + sole, .size = 260, .span = 1.5f, .ground = true});
    light(fx, c.x, c.y + sole, 260, .35f);
    for (int i = 0, n = fx.some(8); i < n; ++i) {
        const float a = circle * (float(i) + .5f) / 8;
        puff(fx, c.x + 60 * std::cos(a), c.y + sole + 26 * std::sin(a), 64, a, 230);
        hurl(fx, slag(i), c.x, c.y + sole - 10, fx.roll(16, 26), a, fx.roll(120, 260), .6f);
    }
}

void volley(Fx &fx, const Cue &c, const Run &) { light(fx, c.x, c.y, 80, .14f); }

void ray(Fx &fx, const Cue &c, const Run &) {
    const float turn = std::atan2(c.dy, c.dx);
    light(fx, c.x + 40 * c.dx, c.y + 40 * c.dy, 240, .4f);
    for (int i = 0, n = fx.some(5); i < n; ++i) {
        puff(fx, c.x, c.y, 58, turn + circle / 2 + fx.roll(-.9f, .9f), fx.roll(120, 260));
        hurl(fx, slag(i), c.x + 30 * c.dx, c.y + 30 * c.dy, fx.roll(14, 22), turn + fx.roll(-.5f, .5f), fx.roll(200, 420), .5f);
    }
}

// Dull from the start, for only his pools of fire still hurt.
void blast(Fx &fx, const Cue &c, const Run &) {
    fx.add({.style = own, .cell = cooled, .frames = 2, .x = c.x, .y = c.y, .size = std::min(c.size * 1.7f, 210.f), .span = 1, .fade = .6f, .tint = {190, 180, 180, 210}, .ground = true, .flip = fx.roll(0, 1) < .5f});
    for (int i = 0; i < 2; ++i) hurl(fx, slag(i), c.x, c.y, 18, fx.roll(0, circle), fx.roll(60, 170), .5f);
}

// His armour splits, and what burns in it looks out for a moment.
void broken(Fx &fx, const Cue &c, const Run &) {
    const float low = c.y + sole;
    fx.add({.style = own, .cell = crater, .frames = 4, .x = c.x, .y = low, .size = 330, .span = 2.2f, .ground = true});
    light(fx, c.x, c.y + chest, 380, .8f, 0, 1.3f);
    for (int i = 0, n = fx.some(14); i < n; ++i)
        hurl(fx, shard(i), c.x + fx.roll(-50, 50), c.y + chest + fx.roll(-60, 60), fx.roll(28, 48), circle * float(i) / float(n), fx.roll(180, 380), fx.roll(.6f, .85f));
    for (int i = 0, n = fx.some(9); i < n; ++i) {
        const float a = circle * float(i) / float(n);
        burn(fx, c.x + 125 * std::cos(a), low + 44 * std::sin(a), fx.roll(34, 52), .06f * float(i));
        puff(fx, c.x + 60 * std::cos(a), low + 20 * std::sin(a), 70, a, 170, .1f);
    }
    fx.add({.style = own, .cell = spirit, .frames = 3, .x = c.x, .y = c.y + brow + 20, .size = 140, .grow = 1.4f, .vy = -130, .drag = 1, .span = .9f, .wait = .25f, .fade = .6f});
    fx.jolt(.8f);
}

// Fire bursts from every seam, he is blown apart, and his sword falls back as his own gravestone.
void fall(Fx &fx, const Cue &c, const Run &) {
    const float low = c.y + sole, end = Fx::dying, stuck = end + .34f;
    fx.add({.style = own, .cell = crater, .x = c.x, .y = low, .size = 150, .grow = 2.4f, .span = end, .fade = 0, .ground = true});
    fx.add({.style = own, .cell = crater, .frames = 4, .x = c.x, .y = low, .size = 360, .span = 1.3f, .wait = end, .fade = 0, .ground = true});
    for (int i = 0, n = fx.some(16); i < n; ++i) // First few, then many.
        burn(fx, c.x + fx.roll(-75, 75), c.y + fx.roll(-150, 80), fx.roll(26, 44), (end - .3f) * std::sqrt(float(i) / float(n)));
    for (int i = 0, n = fx.some(9); i < n; ++i) {
        const float at = .1f * float(i);
        hurl(fx, shard(i), c.x + fx.roll(-60, 60), c.y + fx.roll(-150, 0), fx.roll(26, 40), fx.roll(0, circle), fx.roll(60, 190), .7f, at);
        light(fx, c.x + fx.roll(-50, 50), c.y + fx.roll(-150, 40), 150, .25f, at);
    }
    light(fx, c.x, c.y + chest, 120, .35f, end - .33f, 4);
    light(fx, c.x, c.y + chest, 620, .45f, end, .6f);
    for (int i = 0, n = fx.some(18); i < n; ++i) {
        const float a = circle * float(i) / float(n);
        hurl(fx, i % 3 ? shard(i) : slag(i), c.x, c.y + chest, i % 3 ? fx.roll(30, 56) : 28, a, fx.roll(260, 560), fx.roll(.6f, .95f), end);
        if (i % 2) puff(fx, c.x + 40 * std::cos(a), low - 20 + 20 * std::sin(a), 84, a, 280, end + .05f);
    }
    fx.add({.style = own, .cell = spirit, .frames = 3, .x = c.x, .y = c.y + chest + 10, .size = 170, .grow = 1.4f, .vy = -80, .drag = 1, .span = .95f, .wait = end + .1f, .fade = .4f});
    constexpr float drop = 1900, wide = 104;
    const float stands = low - wide * .72f;
    fx.add({.style = own, .cell = falling, .x = c.x, .y = stands - drop * .26f, .size = wide, .vy = drop, .span = .26f, .wait = stuck - .26f, .fade = 0});
    fx.add({.style = own, .cell = grave, .frames = 4, .x = c.x, .y = stands, .size = wide, .span = 1.1f, .wait = stuck, .fade = 0});
    light(fx, c.x, low, 260, .3f, stuck);
    for (int side : {-1, 1}) puff(fx, c.x + 20 * float(side), low, 70, side < 0 ? circle / 2 : 0, 240, stuck);
    // The crown comes down last, and rolls once.
    fx.add({.style = own, .cell = crown, .x = c.x - 20, .y = c.y + brow, .size = 84, .vx = 190, .vy = -260, .lift = 1550, .turn = -250, .spin = 360, .span = .7f, .wait = end, .fade = 0});
    fx.add({.style = own, .cell = crown, .x = c.x + 113, .y = low + 14, .size = 84, .turn = 2, .spin = 14, .span = .8f, .wait = end + .7f, .fade = 0});
}

void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    const float side = e.faceLeft ? -1.f : 1.f;
    if (e.hop > 0 || e.veil > 0) return;
    if (e.tell <= 0 && e.tired <= 0 && e.shift <= 0 && fx.often(2.4f, dt)) // Where he walks the ground smoulders.
        fx.add({.style = own, .cell = step, .frames = 3, .x = e.x + fx.roll(-34, 34), .y = e.y + sole - 4, .size = 46, .span = 1.8f, .fade = .4f, .ground = true, .flip = side < 0});
    if (fx.often(4, dt)) { // The blade drips.
        const float k = fx.roll(0, 1);
        fx.add({.style = own, .cell = slag(int(k * 40)), .x = e.x + side * (62 + 58 * k), .y = e.y + 18 + 46 * k, .size = 13, .lift = 420, .span = .32f, .fade = .2f});
    }
    if (e.wrath > 1 && fx.often(3.f + 1.5f * float(e.wrath), dt)) burn(fx, e.x + fx.roll(-36, 36), e.y + brow + 8, 20);
}
} // namespace

const Manner emberManner{.tell = tell, .blow = blow, .wave = wave, .volley = volley, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
