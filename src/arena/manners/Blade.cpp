#include "../Manner.hpp"

#include <cmath>

// The Red Armoured General. His cuts stay in the air for a moment, and wherever he fights, banners and broken blades are left in the ground.
namespace arena {
namespace {
constexpr Style me = Style::Blade;
constexpr float tau = 6.2831853f;
// As in tools/manners/blade.py.
constexpr Rectangle cut{0, 0, 96, 16}, relic{0, 32, 24, 48}, rag{96, 32, 24, 24}, plate{96, 56, 20, 20}, helm{192, 32, 56, 44}, dust{248, 32, 32, 32},
    crack{192, 80, 64, 32}, banner{0, 112, 44, 80}, katana{176, 112, 28, 92}, oni{208, 112, 80, 80}, shine{288, 112, 64, 64};

void light(Fx &fx, float x, float y, float size, float span, float wait = 0) {
    fx.add({.style = me, .cell = shine, .x = x, .y = y, .size = size, .grow = 1.6f, .span = span, .wait = wait, .fade = .8f, .glow = true});
}

// A stroke through (x, y) along the angle.
void line(Fx &fx, float x, float y, float angle, float size, float span, float wait = 0) {
    fx.add({.style = me, .cell = cut, .frames = 6, .x = x, .y = y, .size = size, .grow = 1.08f, .turn = angle * RAD2DEG, .span = span, .wait = wait, .fade = .2f});
}

void smoke(Fx &fx, float x, float y, float vx, float vy, float size, float span, float wait = 0) {
    fx.add({.style = me, .cell = dust, .frames = 5, .x = x, .y = y, .size = size, .grow = 1.4f, .vx = vx, .vy = vy, .drag = 2.5f, .span = span, .wait = wait, .ground = true, .flip = vx < 0});
}

void shred(Fx &fx, float x, float y, float angle, float speed, float wait = 0) {
    fx.add({.style = me, .cell = rag, .frames = 4, .x = x, .y = y, .size = fx.roll(30, 46), .vx = speed * std::cos(angle), .vy = speed * std::sin(angle), .drag = 2,
            .lift = 110, .spin = fx.roll(-120, 120), .span = fx.roll(.8f, 1.1f), .wait = wait, .fps = 9});
}

void shell(Fx &fx, float x, float y, float angle, float speed, float wait = 0) {
    fx.add({.style = me, .cell = plate, .frames = 4, .x = x, .y = y, .size = fx.roll(26, 38), .vx = speed * std::cos(angle), .vy = speed * std::sin(angle) - 190, .lift = 780,
            .spin = fx.roll(-400, 400), .span = fx.roll(.55f, .8f), .wait = wait, .fps = 12, .fade = .15f});
}

// Something that stands in the ground, under the bodies. The point is where it enters.
void plant(Fx &fx, float x, float y, float span, float wait = 0) {
    Rectangle cell = relic;
    cell.x += cell.width * float(int(fx.roll(0, 3.99f)));
    fx.add({.style = me, .cell = cell, .x = x, .y = y - 38, .size = 46, .turn = fx.roll(-7, 7), .span = span, .wait = wait, .fade = .25f, .ground = true, .flip = fx.roll(0, 1) < .5f});
    smoke(fx, x, y - 4, 0, -14, 40, .45f, wait);
}

void raise(Fx &fx, float x, float y, float size, float span, float wait) {
    fx.add({.style = me, .cell = banner, .frames = 4, .x = x, .y = y - .86f * size, .size = size, .span = span, .wait = wait, .fps = 7, .fade = .2f, .tint = {214, 200, 206, 255}, .ground = true});
    smoke(fx, x - .34f * size, y, 0, -14, 52, .5f, wait);
}

void tell(Fx &fx, const Cue &c, const Run &) {
    const float foot = c.y + 1.1f * c.size;
    light(fx, c.x, c.y, c.size * 3, .45f);
    line(fx, c.x, c.y - .8f * c.size, -.7f, 2.6f * c.size, .34f, .1f); // The drawn blade catches the light.
    for (int side : {-1, 1}) // The drum shakes the dust off the ground.
        for (int i = 0; i < 2; ++i) smoke(fx, c.x + 34 * float(side), foot, float(side) * (130 + 90 * float(i)), -20, 48, .5f, .18f * float(i));
    if (c.minor) return;
    for (int i = 0, n = fx.some(3); i < n; ++i) {
        const float a = fx.roll(0, tau);
        plant(fx, c.x + 130 * std::cos(a), foot + 75 * std::sin(a), 1.9f, .1f * float(i));
        shred(fx, c.x, c.y - 1.6f * c.size, a, fx.roll(60, 160));
    }
}

void blow(Fx &fx, const Cue &c, const Run &) {
    const float turn = std::atan2(c.dy, c.dx);
    if (c.arc < .5f) { // The thrust.
        line(fx, c.x + .56f * c.size * c.dx, c.y + .56f * c.size * c.dy, turn, c.size * .95f, .7f);
        fx.add({.style = me, .cell = crack, .x = c.x + .55f * c.size * c.dx, .y = c.y + .55f * c.size * c.dy, .size = .9f * c.size, .turn = turn * RAD2DEG, .span = 1.6f, .ground = true});
        plant(fx, c.x + c.size * c.dx, c.y + c.size * c.dy, 2.2f, .1f);
    } else {
        for (int i : {-1, 0, 1}) {
            const float a = turn + .55f * c.arc * float(i), d = c.size * (i ? .72f : .6f);
            line(fx, c.x + d * std::cos(a), c.y + d * std::sin(a), a + tau / 4 + .2f * float(i), c.size * (i ? .62f : .85f), .6f, .05f * float(i + 1));
        }
        const float a = turn + fx.roll(-.8f, .8f) * c.arc;
        plant(fx, c.x + .9f * c.size * std::cos(a), c.y + .9f * c.size * std::sin(a), 2.2f, .1f);
    }
    for (int i = 0, n = fx.some(2); i < n; ++i) {
        shell(fx, c.x + .3f * c.size * c.dx, c.y + .3f * c.size * c.dy, turn + fx.roll(-.8f, .8f), fx.roll(140, 300));
        shred(fx, c.x + .5f * c.size * c.dx, c.y + .5f * c.size * c.dy, turn + fx.roll(-1, 1), fx.roll(120, 260));
    }
}

void wave(Fx &fx, const Cue &c, const Run &) {
    const float foot = c.y + .8f * c.size;
    for (int i = 0, n = fx.some(10); i < n; ++i) { // It stays behind the crest, so the gap in it is never hidden.
        const float a = tau * float(i) / float(n);
        smoke(fx, c.x + c.size * std::cos(a), foot + .6f * c.size * std::sin(a), 170 * std::cos(a), 120 * std::sin(a), 58, .7f);
    }
    for (int i = 0; i < 5; ++i) {
        const float a = tau * (float(i) + fx.roll(-.2f, .2f)) / 5;
        fx.add({.style = me, .cell = crack, .x = c.x + 100 * std::cos(a), .y = foot + 70 * std::sin(a), .size = 130, .turn = a * RAD2DEG, .span = 1.4f, .ground = true});
    }
    fx.jolt(.6f);
}

void ray(Fx &fx, const Cue &c, const Run &) {
    const float turn = std::atan2(c.dy, c.dx);
    light(fx, c.x, c.y, 130, .4f);
    line(fx, c.x + 60 * c.dx, c.y + 60 * c.dy, turn + .5f, 130, .4f);
    line(fx, c.x + 60 * c.dx, c.y + 60 * c.dy, turn - .5f, 130, .4f, .06f);
}

void blast(Fx &fx, const Cue &c, const Run &) {
    if (fx.roll(0, 1) < .4f) smoke(fx, c.x, c.y + .3f * c.size, fx.roll(-40, 40), -20, 50, .55f, .1f);
}

// The demon of his mask roars over him, and his standards go up around the red mark.
void broken(Fx &fx, const Cue &c, const Run &) {
    const float r = c.size;
    light(fx, c.x, c.y - r, 340, .9f);
    fx.add({.style = me, .cell = oni, .x = c.x, .y = c.y - 3.7f * r, .size = 130, .grow = 1.75f, .vy = -26, .span = 1.5f, .fade = .5f, .glow = true});
    for (int i = 0; i < 4; ++i) raise(fx, c.x + (i % 2 ? 1.f : -1.f) * (i < 2 ? 205.f : 120.f), c.y + (i < 2 ? 40.f : -150.f), 88, 1.9f, .1f + .09f * float(i));
    for (int i = 0, n = fx.some(7); i < n; ++i) {
        const float a = tau * (float(i) + .5f) / float(n);
        plant(fx, c.x + 235 * std::cos(a), c.y + 25 + 200 * std::sin(a), 2.4f, .25f + .06f * float(i));
    }
    for (int i = 0, n = fx.some(12); i < n; ++i) {
        const float a = tau * float(i) / float(n);
        shell(fx, c.x, c.y - .4f * r, a, fx.roll(200, 460));
        if (i % 2) shred(fx, c.x, c.y - 1.5f * r, a, fx.roll(180, 380));
    }
}

// Every cut he ever took opens again. He falls out of his armour, and helmet, sword and standard remain.
void fall(Fx &fx, const Cue &c, const Run &) {
    const float r = c.size, x = c.x, foot = c.y + 1.2f * r, gone = Fx::dying;
    for (int i = 0; i < 5; ++i) line(fx, x + fx.roll(-12, 12), c.y - fx.roll(-.1f, 1.1f) * r, (i % 2 ? .6f : -.7f) + fx.roll(-.3f, .3f), 190 + 22 * float(i), .6f, .06f + .22f * float(i));
    for (int i = 0, n = fx.some(12); i < n; ++i) shell(fx, x + fx.roll(-.7f, .7f) * r, c.y - fx.roll(0, 1.2f) * r, fx.roll(0, tau), fx.roll(120, 260), gone * float(i) / float(n));
    for (int i = 0, n = fx.some(6); i < n; ++i) {
        const float a = tau * (float(i) + .3f) / float(n);
        plant(fx, x + 175 * std::cos(a), foot + 95 * std::sin(a), 2.4f, .1f + .15f * float(i));
    }
    raise(fx, x - 74, foot - 26, 100, 2.2f, .5f);
    light(fx, x, c.y - .5f * r, 380, .5f, gone);
    fx.add({.style = me, .cell = oni, .x = x, .y = c.y - 1.4f * r, .size = 140, .grow = 1.9f, .vy = -95, .span = .85f, .wait = gone, .fade = .8f, .glow = true});
    for (int i = 0, n = fx.some(12); i < n; ++i) {
        const float a = tau * float(i) / float(n);
        shell(fx, x, c.y - .5f * r, a, fx.roll(220, 520), gone);
        smoke(fx, x + 40 * std::cos(a), foot + 22 * std::sin(a), 300 * std::cos(a), 150 * std::sin(a), 64, .8f, gone);
        if (i % 2) shred(fx, x, c.y - r, a, fx.roll(200, 420), gone);
    }
    fx.add({.style = me, .cell = helm, .x = x, .y = foot - 150, .size = 112, .vy = -170, .lift = 1500, .turn = 24, .spin = -48, .span = .5f, .wait = gone, .fade = 0});
    fx.add({.style = me, .cell = helm, .x = x, .y = foot - 44, .size = 112, .span = 1.2f, .wait = gone + .5f, .fade = .2f});
    fx.add({.style = me, .cell = katana, .x = x + 82, .y = foot - 470, .size = 52, .vy = 1220, .turn = 8, .span = .32f, .wait = gone, .fade = 0});
    fx.add({.style = me, .cell = katana, .x = x + 82, .y = foot - 80, .size = 52, .turn = 8, .span = 1.2f, .wait = gone + .32f, .fade = .2f});
    smoke(fx, x + 78, foot, 0, -14, 56, .5f, gone + .32f);
}

void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    const float r = e.radius;
    if (e.charge > 0) { // At a run he raises dust and leaves strokes behind.
        if (fx.often(22, dt)) smoke(fx, e.x + fx.roll(-.5f, .5f) * r, e.y + r, -90 * e.heading.x, -90 * e.heading.y - 10, 54, .55f);
        if (fx.often(9, dt)) line(fx, e.x, e.y - fx.roll(-.4f, 1) * r, std::atan2(e.heading.y, e.heading.x), 120, .4f);
        return;
    }
    if (fx.often(.7f, dt)) shred(fx, e.x + (e.faceLeft ? .8f : -.8f) * r, e.y - 1.5f * r, e.faceLeft ? .2f : 2.9f, fx.roll(50, 100));
    if (e.wrath && fx.often(1.2f, dt)) shell(fx, e.x + fx.roll(-.6f, .6f) * r, e.y - .3f * r, fx.roll(0, tau), fx.roll(30, 80));
}
} // namespace

const Manner bladeManner{.tell = tell, .blow = blow, .wave = wave, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
