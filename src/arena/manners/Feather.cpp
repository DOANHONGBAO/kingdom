#include "../Manner.hpp"
#include <cmath>

namespace arena {
namespace {
constexpr float tau = 6.2831853f, pi = tau / 2;
constexpr Style own = Style::Feather; // The atlas of both twins.
constexpr Rectangle wings{0, 352, 128, 128}, staff{384, 256, 64, 64};
constexpr Color dim{255, 255, 255, 200};
bool blue(const Cue &c) { return c.style == Style::Gale; }
Rectangle fan(bool b) { return {0, b ? 64.f : 0.f, 96, 64}; }
Rectangle whirl(bool b) { return {b ? 256.f : 0.f, 128, 64, 96}; }
Rectangle raven(bool b) { return {b ? 256.f : 0.f, 224, 32, 32}; }
Rectangle plume(bool b) { return {b ? 384.f : 128.f, 224, 32, 32}; }
Rectangle furrows(bool b) { return {b ? 128.f : 0.f, 256, 128, 96}; }
Rectangle mask(int half) { return {256 + 64.f * float(half), 256, 64, 64}; }
Rectangle dust(bool b) { return {b ? 384.f : 256.f, 352, 128, 128}; }

// Feathers sail: they lose their speed at once and sink.
void feathers(Fx &fx, bool b, float x, float y, float a, float open, int n, float speed, float span, float wait = 0, bool ground = true) {
    for (int i = 0; i < n; ++i) {
        const float to = a + fx.roll(-open, open), v = speed * fx.roll(.4f, 1);
        fx.add({.style = own, .cell = plume(b), .frames = 4, .x = x, .y = y, .size = fx.roll(28, 40), .vx = v * std::cos(to), .vy = v * std::sin(to), .drag = 3, .lift = 70,
                .turn = fx.roll(0, 360), .spin = fx.roll(-200, 200), .span = span * fx.roll(.7f, 1), .wait = wait, .fps = 7, .ground = ground});
    }
}

void bird(Fx &fx, bool b, float x, float y, float a, float speed, float size, float span, float wait = 0) {
    const bool left = std::cos(a) < 0;
    fx.add({.style = own, .cell = raven(b), .frames = 4, .x = x, .y = y, .size = size, .vx = speed * std::cos(a), .vy = speed * std::sin(a), .lift = -170,
            .turn = (left ? std::sin(a) * -28 : std::sin(a) * 28), .span = span, .wait = wait, .fps = 13, .fade = .2f, .flip = left});
}

// Fans snap open over the shoulders. The blue one calls the wind up around its feet as well.
void tell(Fx &fx, const Cue &c, const Run &) {
    const bool b = blue(c);
    const float span = c.minor ? .42f : .7f;
    for (float side : {-1.f, 1.f})
        fx.add({.style = own, .cell = fan(b), .frames = 5, .x = c.x + side * 66, .y = c.y - 78, .size = c.minor ? 78.f : 104.f, .vy = -26, .turn = side * 32, .spin = side * 14, .span = span, .fade = .2f});
    fx.add({.style = own, .cell = dust(b), .x = c.x, .y = c.y + 20, .size = b ? 270.f : 210.f, .grow = .6f, .spin = b ? 420.f : 300.f, .span = span, .tint = dim, .ground = true});
    if (c.minor) return;
    if (b) {
        for (float side : {-1.f, 1.f}) fx.add({.style = own, .cell = whirl(b), .frames = 4, .x = c.x + side * 96, .y = c.y - 8, .size = 46, .grow = 1.5f, .vx = side * -30, .span = span, .fps = 14, .ground = true});
    } else feathers(fx, b, c.x, c.y + 30, -pi / 2, 1.2f, fx.some(5), 260, .8f);
}

// Furrows across the sector, and what the fan lost.
void cut(Fx &fx, const Cue &c, bool b) {
    const float a = std::atan2(c.dy, c.dx), d = c.size * .58f;
    fx.add({.style = own, .cell = furrows(b), .x = c.x + d * c.dx, .y = c.y + d * c.dy, .size = c.size * .95f, .turn = a * RAD2DEG, .span = 1.5f, .tint = dim, .ground = true});
    fx.add({.style = own, .cell = {288, b ? 64.f : 0.f, 96, 64}, .x = c.x + c.size * .74f * std::cos(a - .5f), .y = c.y + c.size * .74f * std::sin(a - .5f), .size = 100, .vx = 300 * -c.dy, .vy = 300 * c.dx,
            .drag = 5, .turn = a * RAD2DEG + 50, .spin = 260, .span = .26f, .fade = .4f});
}
void blow(Fx &fx, const Cue &c, const Run &) {
    cut(fx, c, false);
    feathers(fx, false, c.x + c.size * .6f * c.dx, c.y + c.size * .6f * c.dy, std::atan2(c.dy, c.dx), .9f, fx.some(6), 380, .9f);
}
void gust(Fx &fx, const Cue &c, const Run &) {
    cut(fx, c, true);
    for (float side : {-.45f, .45f}) {
        const float a = std::atan2(c.dy, c.dx) + side, d = c.size * .55f;
        fx.add({.style = own, .cell = whirl(true), .frames = 4, .x = c.x + d * std::cos(a), .y = c.y + d * std::sin(a) - 14, .size = 44, .grow = 1.4f, .vx = 190 * std::cos(a), .vy = 190 * std::sin(a), .drag = 1.5f,
                .span = .55f, .fps = 15, .ground = true});
    }
    feathers(fx, true, c.x + c.size * .5f * c.dx, c.y + c.size * .5f * c.dy, std::atan2(c.dy, c.dx), .7f, fx.some(3), 460, .8f);
}

void wave(Fx &fx, const Cue &c, const Run &) {
    const bool b = blue(c);
    fx.add({.style = own, .cell = dust(b), .x = c.x, .y = c.y, .size = 190, .grow = 2.4f, .spin = 420, .span = .7f, .fade = .6f, .ground = true});
    const float a = fx.roll(0, tau);
    for (int i = 0, n = fx.some(5); i < n; ++i) {
        const float to = a + tau * float(i) / float(n);
        fx.add({.style = own, .cell = whirl(b), .frames = 4, .x = c.x + 60 * std::cos(to), .y = c.y + 50 * std::sin(to), .size = 46, .grow = 1.5f, .vx = 210 * std::cos(to), .vy = 210 * std::sin(to), .drag = 1.2f,
                .span = .7f, .fps = 15, .ground = true});
    }
    feathers(fx, b, c.x, c.y, a, pi, fx.some(6), 420, 1);
}

void volley(Fx &fx, const Cue &c, const Run &) { feathers(fx, false, c.x, c.y - 20, fx.roll(0, tau), .3f, 1, 260, .5f); }
void puff(Fx &fx, const Cue &c, const Run &) {
    fx.add({.style = own, .cell = dust(true), .x = c.x, .y = c.y + 10, .size = 110, .grow = 1.5f, .turn = fx.roll(0, 360), .spin = 500, .span = .3f, .tint = dim, .ground = true});
}

void ray(Fx &fx, const Cue &c, const Run &) {
    const bool b = blue(c);
    const float a = std::atan2(c.dy, c.dx);
    fx.add({.style = own, .cell = {288, b ? 64.f : 0.f, 96, 64}, .x = c.x + 34 * c.dx, .y = c.y + 34 * c.dy, .size = 130, .grow = 1.15f, .turn = a * RAD2DEG + 90, .span = .45f});
    for (float side : {-1.f, 1.f}) feathers(fx, b, c.x + 90 * c.dx, c.y + 90 * c.dy, a + side * .9f, .3f, fx.some(3), 340, .7f);
}

void blast(Fx &fx, const Cue &c, const Run &) { feathers(fx, blue(c), c.x, c.y, -pi / 2, 1.3f, fx.some(1), c.size * 3, .7f); }

// Both great wings spread, and a flight of ravens bursts from under them.
void broken(Fx &fx, const Cue &c, const Run &) {
    const bool b = blue(c);
    fx.jolt(.7f);
    for (bool left : {false, true}) {
        const float side = left ? -1.f : 1.f;
        fx.add({.style = own, .cell = wings, .frames = 2, .x = c.x + side * 150, .y = c.y - 100, .size = 340, .grow = 1.08f, .turn = side * 10, .spin = side * -14, .span = 1.25f, .fade = .25f, .ground = true, .flip = left});
        for (int i = 0; i < 2; ++i)
            fx.add({.style = own, .cell = whirl(b), .frames = 4, .x = c.x + side * (110 + 70.f * float(i)), .y = c.y + 26.f * float(i), .size = 60, .grow = 1.5f, .vx = side * 40, .span = 1.2f, .wait = .12f * float(i), .fps = 15, .ground = true});
    }
    fx.add({.style = own, .cell = dust(b), .x = c.x, .y = c.y + 20, .size = 240, .grow = 1.9f, .spin = 420, .span = 1.2f, .ground = true});
    for (int i = 0, n = fx.some(9); i < n; ++i) bird(fx, b, c.x, c.y - 30, -pi / 2 + fx.roll(-1.4f, 1.4f), fx.roll(190, 340), fx.roll(50, 74), 1.1f, .05f * float(i));
    feathers(fx, b, c.x, c.y - 40, -pi / 2, 2.2f, fx.some(14), 520, 1.4f, .05f, false);
}

// The wind that carried it turns on it. Its mask splits, and only ravens are left of the body.
void fall(Fx &fx, const Cue &c, const Run &) {
    constexpr float end = Fx::dying;
    fx.add({.style = own, .cell = dust(false), .x = c.x, .y = c.y + 20, .size = 480, .grow = .55f, .spin = 520, .span = end, .fade = .1f, .ground = true});
    fx.add({.style = own, .cell = dust(true), .x = c.x, .y = c.y + 20, .size = 380, .grow = .55f, .turn = 40, .spin = 640, .span = end, .fade = .1f, .ground = true});
    for (int i = 0; i < 6; ++i) { // Red and blue wind circle it, ever closer.
        const float a = tau * float(i) / 6, d = 190, v = 150;
        fx.add({.style = own, .cell = whirl(i % 2), .frames = 4, .x = c.x + d * std::cos(a), .y = c.y + d * .8f * std::sin(a), .size = 62, .grow = 1.3f, .vx = v * -std::cos(a + .7f), .vy = v * -.8f * std::sin(a + .7f),
                .span = end, .fps = 15, .fade = .1f, .ground = std::sin(a) < .3f});
    }
    for (int i = 0, n = fx.some(16); i < n; ++i) feathers(fx, i % 3 == 0, c.x + fx.roll(-60, 60), c.y + fx.roll(-70, 20), -pi / 2, 1.5f, 1, 330, 1, .06f * float(i), i % 2 == 0);
    // Gone: a gust, the wings alone for a moment, and the flock.
    fx.add({.style = own, .cell = dust(false), .x = c.x, .y = c.y, .size = 240, .grow = 2.6f, .spin = 380, .span = .7f, .wait = end, .fade = .6f, .ground = true});
    for (bool left : {false, true})
        fx.add({.style = own, .cell = {128, 352, 128, 128}, .x = c.x + (left ? -118.f : 118.f), .y = c.y - 74, .size = 285, .grow = .75f, .vx = left ? -110.f : 110.f, .vy = -60, .lift = 300, .spin = left ? -50.f : 50.f,
                .span = .7f, .wait = end - .04f, .fade = .5f, .flip = left});
    for (int i = 0, n = fx.some(26); i < n; ++i) {
        const float a = tau * (float(i) + fx.roll(-.3f, .3f)) / float(n);
        bird(fx, i % 3 == 0, c.x + 40 * std::cos(a), c.y - 30 + 40 * std::sin(a), a, fx.roll(200, 460), fx.roll(56, 88), 1, end + .02f * float(i % 7));
    }
    for (int i = 0; i < 2; ++i)
        fx.add({.style = own, .cell = mask(i), .x = c.x + (i ? 34.f : -34.f), .y = c.y - 60, .size = 124, .vx = i ? 70.f : -70.f, .vy = -170, .lift = 440, .spin = i ? 70.f : -80.f, .span = 1, .wait = end, .fade = .2f});
    fx.add({.style = own, .cell = staff, .x = c.x + 70, .y = c.y - 20, .size = 104, .vx = 190, .vy = -190, .lift = 440, .spin = 260, .span = 1, .wait = end, .fade = .2f});
    feathers(fx, false, c.x, c.y - 30, -pi / 2, pi, fx.some(12), 560, 1, end, false);
}

// They shed feathers. Wind curls at the feet of the blue one.
void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    const bool b = e.role == Enemy::Second;
    if (fx.often(b ? 1.2f : 2.2f, dt)) feathers(fx, b, e.x + fx.roll(-70, 70), e.y - 50, pi / 2, 1.2f, 1, 80, 1.3f);
    if (b && fx.often(1.6f, dt))
        fx.add({.style = own, .cell = dust(true), .x = e.x, .y = e.y + 34, .size = 120, .grow = 1.4f, .turn = fx.roll(0, 360), .spin = 300, .span = .6f, .fade = .6f, .tint = {255, 255, 255, 150}, .ground = true});
}
} // namespace

const Manner featherManner{tell, blow, wave, volley, ray, blast, broken, fall, live};
const Manner galeManner{tell, gust, wave, puff, ray, blast, broken, nullptr, live}; // The blue twin goes with the red one.
} // namespace arena
