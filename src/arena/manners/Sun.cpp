#include "../Manner.hpp"
#include <cmath>

namespace arena {
namespace {
constexpr float tau = 6.2831853f;
constexpr Style sun = Style::Sun;
constexpr Rectangle nova{0, 0, 128, 128}, eclipse{0, 128, 128, 128}, lens{128, 128, 128, 128}, scorch{256, 128, 128, 128}, maw{384, 128, 128, 128},
    flare{0, 256, 64, 64}, beam{192, 384, 192, 48};
constexpr Color soot{255, 255, 255, 190}, faint{255, 255, 255, 150};
Rectangle coal(int i) { return {384 + 32.f * float(i & 3), 256, 32, 32}; }
Rectangle flake(int i) { return {384 + 16.f * float(i & 3), 288, 16, 16}; }
Rectangle plate(int i) { return {48.f * float(i & 3), 384, 48, 48}; } // Horn, shell, tooth, hand.

constexpr float core = 98; // Its middle hangs that high above the place where it stands.

// A tongue of the corona whose root is far from (x, y) along the angle a.
void tongue(Fx &fx, float x, float y, float a, float far, float size, float span, float wait = 0) {
    const float d = far + size / 2;
    fx.add({.style = sun, .cell = flare, .frames = 6, .x = x + d * std::cos(a), .y = y + d * std::sin(a), .size = size, .grow = 1.15f,
            .turn = a * RAD2DEG, .span = span, .wait = wait, .fade = .15f});
}

// Matter that falls into (x, y) and arrives when span is over.
void infall(Fx &fx, float x, float y, Rectangle cell, float far, float size, float span, float wait = 0) {
    const float a = fx.roll(0, tau), v = far / span, swirl = .55f;
    fx.add({.style = sun, .cell = cell, .x = x + far * std::cos(a), .y = y + far * std::sin(a), .size = size, .grow = .35f,
            .vx = v * -std::cos(a + swirl * .4f), .vy = v * -std::sin(a + swirl * .4f), .turn = fx.roll(0, 360), .spin = fx.roll(-260, 260), .span = span, .wait = wait, .fade = .12f});
}

void light(Fx &fx, float x, float y, float a, float size, float span, float wait, float spin) {
    fx.add({.style = sun, .cell = beam, .x = x + size / 2 * std::cos(a), .y = y + size / 2 * std::sin(a), .size = size, .turn = a * RAD2DEG, .spin = spin,
            .span = span, .wait = wait, .fade = .5f, .glow = true});
}

// Light bends and debris falls in: the heavier the attack, the more of it.
void tell(Fx &fx, const Cue &c, const Run &) {
    const float far = c.minor ? 150.f : 230.f;
    fx.add({.style = sun, .cell = lens, .x = c.x, .y = c.y - core, .size = far * 2, .grow = .4f, .spin = 90, .span = c.minor ? .42f : .75f, .ground = true, .glow = true});
    if (!c.minor) fx.add({.style = sun, .cell = lens, .x = c.x, .y = c.y - core, .size = far * 2.3f, .grow = .35f, .turn = 70, .spin = -130, .span = .6f, .wait = .18f, .ground = true, .glow = true});
    for (int i = 0, n = fx.some(c.minor ? 4 : 9); i < n; ++i)
        infall(fx, c.x, c.y - core, i % 3 ? flake(i) : coal(i), far * fx.roll(.8f, 1.1f), i % 3 ? 22.f : 30.f, c.minor ? .4f : .65f, .02f * float(i));
}

// The corona lashes all around and leaves glass and soot.
void blow(Fx &fx, const Cue &c, const Run &) {
    fx.add({.style = sun, .cell = scorch, .x = c.x, .y = c.y, .size = c.size * 1.9f, .turn = fx.roll(0, 360), .span = 1.5f, .tint = soot, .ground = true});
    const float a = fx.roll(0, tau);
    for (int i = 0, n = fx.some(9); i < n; ++i) tongue(fx, c.x, c.y, a + tau * float(i) / float(n), c.size * .5f, c.size * fx.roll(.42f, .52f), fx.roll(.34f, .46f));
    for (int i = 0, n = fx.some(6); i < n; ++i) {
        const float b = fx.roll(0, tau), v = fx.roll(150, 300);
        fx.add({.style = sun, .cell = coal(i), .x = c.x + c.size * .5f * std::cos(b), .y = c.y + c.size * .5f * std::sin(b), .size = fx.roll(16, 28), .grow = .7f,
                .vx = v * std::cos(b), .vy = v * std::sin(b) - 90, .drag = 1.5f, .lift = 420, .spin = fx.roll(-400, 400), .span = .6f, .ground = true});
    }
}

void wave(Fx &fx, const Cue &c, const Run &) {
    fx.add({.style = sun, .cell = nova, .frames = 4, .x = c.x, .y = c.y, .size = 380, .grow = 1.6f, .turn = fx.roll(0, 360), .span = .5f, .ground = true});
    fx.add({.style = sun, .cell = scorch, .x = c.x, .y = c.y, .size = 330, .turn = fx.roll(0, 360), .span = 1.6f, .tint = soot, .ground = true});
    fx.add({.style = sun, .cell = lens, .x = c.x, .y = c.y, .size = 200, .grow = 4, .spin = 60, .span = .7f, .fade = .7f, .ground = true, .glow = true});
}

void volley(Fx &fx, const Cue &c, const Run &) {
    tongue(fx, c.x, c.y - core, fx.roll(0, tau), 95, 70, .3f);
}

// The root of the ray boils, and light is dragged along it.
void ray(Fx &fx, const Cue &c, const Run &) {
    const float a = std::atan2(c.dy, c.dx);
    for (float side : {-.75f, -.35f, .35f, .75f}) tongue(fx, c.x, c.y, a + side, 34, 100 + 40 * (1 - std::abs(side)), .4f);
    fx.add({.style = sun, .cell = lens, .x = c.x, .y = c.y, .size = 260, .grow = .5f, .spin = 200, .span = .5f, .glow = true});
    for (int i = 0, n = fx.some(4); i < n; ++i) {
        const float d = fx.roll(120, 420), side = i % 2 ? 1.f : -1.f, v = side * fx.roll(60, 130);
        fx.add({.style = sun, .cell = flake(i), .x = c.x + d * c.dx - side * c.size * c.dy, .y = c.y + d * c.dy + side * c.size * c.dx, .size = 22,
                .vx = -v * c.dy, .vy = v * c.dx, .drag = 1, .spin = 220, .span = .6f, .ground = true});
    }
}

void blast(Fx &fx, const Cue &c, const Run &) {
    if (fx.roll(0, 1) < .5f) return; // Of a storm of blasts only some leave a mark.
    fx.add({.style = sun, .cell = scorch, .x = c.x, .y = c.y, .size = std::min(c.size * 1.7f, 210.f), .turn = fx.roll(0, 360), .span = 1.1f, .tint = faint, .ground = true});
}

// An eclipse stands behind it while its eye opens above, and what it lost comes off in slabs.
void broken(Fx &fx, const Cue &c, const Run &) {
    const float y = c.y - core;
    fx.jolt(.8f);
    fx.add({.style = sun, .cell = nova, .frames = 4, .x = c.x, .y = y, .size = 380, .grow = 1.5f, .turn = fx.roll(0, 360), .span = .5f, .ground = true});
    fx.add({.style = sun, .cell = eclipse, .x = c.x, .y = y, .size = 560, .grow = 1.1f, .spin = 9, .span = 1.45f, .wait = .08f, .fade = .25f, .tint = {255, 255, 255, 205}, .ground = true});
    for (int i = 0; i < 2; ++i)
        fx.add({.style = sun, .cell = lens, .x = c.x, .y = y, .size = 760, .grow = .35f, .turn = 90.f * float(i), .spin = i ? 80.f : -80.f, .span = .8f, .wait = .3f * float(i), .ground = true, .glow = true});
    const float a = fx.roll(0, tau);
    for (int i = 0, n = fx.some(8); i < n; ++i) light(fx, c.x, y, a + tau * float(i) / float(n), fx.roll(340, 460), 1.1f, .06f * float(i), 14);
    for (int i = 0, n = fx.some(10); i < n; ++i) {
        const float b = fx.roll(0, tau), v = fx.roll(200, 420);
        fx.add({.style = sun, .cell = i % 3 ? coal(i) : plate(1), .x = c.x + 60 * std::cos(b), .y = y + 60 * std::sin(b), .size = i % 3 ? 30.f : 50.f,
                .vx = v * std::cos(b), .vy = v * std::sin(b) - 160, .drag = .9f, .lift = 520, .spin = fx.roll(-360, 360), .span = .9f});
    }
    for (int i = 0, n = fx.some(14); i < n; ++i) infall(fx, c.x, y, i % 2 ? flake(i) : coal(i), fx.roll(260, 420), 26, .6f, .55f + .025f * float(i));
}

// Light breaks out of the shell while everything near falls in. A breath of darkness, and then all of it at once.
void fall(Fx &fx, const Cue &c, const Run &) {
    const float y = c.y - core;
    constexpr float end = Fx::dying;
    fx.add({.style = sun, .cell = scorch, .x = c.x, .y = c.y + 30, .size = 520, .turn = 20, .span = 1.02f, .wait = end - .02f, .fade = .5f, .ground = true});
    fx.add({.style = sun, .cell = maw, .x = c.x, .y = y, .size = 620, .grow = .45f, .spin = -420, .span = end - .05f, .fade = .06f, .tint = {255, 255, 255, 215}, .ground = true});
    for (int i = 0; i < 3; ++i)
        fx.add({.style = sun, .cell = lens, .x = c.x, .y = y, .size = 900, .grow = .15f, .turn = 60.f * float(i), .spin = i % 2 ? 160.f : -160.f, .span = .6f, .wait = .24f * float(i), .ground = true, .glow = true});
    const float a = fx.roll(0, tau);
    for (int i = 0, n = fx.some(11); i < n; ++i) light(fx, c.x, y, a + 2.4f * float(i), fx.roll(260, 480), end - .08f * float(i), .08f * float(i), i % 2 ? 24.f : -18.f);
    for (int i = 0, n = fx.some(18); i < n; ++i) infall(fx, c.x, y, i % 2 ? flake(i) : coal(i), fx.roll(220, 430), i % 2 ? 26.f : 34.f, .55f, .03f * float(i));
    // The last blast.
    fx.add({.style = sun, .cell = eclipse, .x = c.x, .y = y, .size = 230, .grow = 2.2f, .spin = 25, .span = .45f, .wait = end - .06f, .fade = .7f});
    fx.add({.style = sun, .cell = nova, .frames = 4, .x = c.x, .y = y, .size = 440, .grow = 1.5f, .turn = 15, .span = .55f, .wait = end});
    for (int i = 0, n = fx.some(16); i < n; ++i) tongue(fx, c.x, y, a + tau * float(i) / float(n), fx.roll(60, 100), fx.roll(130, 210), fx.roll(.4f, .6f), end + .015f * float(i % 4));
    fx.add({.style = sun, .cell = nova, .frames = 4, .x = c.x, .y = y, .size = 260, .grow = 1.7f, .turn = 130, .span = .5f, .wait = end + .14f});
    fx.add({.style = sun, .cell = lens, .x = c.x, .y = y, .size = 260, .grow = 5, .spin = 40, .span = .7f, .wait = end, .fade = .8f, .glow = true});
    for (int i = 0, n = fx.some(10); i < n; ++i) light(fx, c.x, y, a + tau * float(i) / float(n), fx.roll(480, 680), .75f, end, 10);
    for (int i = 0, n = fx.some(20); i < n; ++i) { // Horns, shell, teeth and four hands.
        const float b = tau * (float(i) + fx.roll(-.3f, .3f)) / float(n), v = fx.roll(210, 520);
        fx.add({.style = sun, .cell = plate(i), .x = c.x + 50 * std::cos(b), .y = y + 50 * std::sin(b), .size = i % 4 == 2 ? 26.f : fx.roll(48, 74),
                .vx = v * std::cos(b), .vy = v * std::sin(b) - 190, .drag = 1.1f, .lift = 430, .turn = fx.roll(0, 360), .spin = fx.roll(-300, 300), .span = 1, .wait = end});
    }
    for (int i = 0, n = fx.some(14); i < n; ++i) // Ash that comes down on the empty place.
        fx.add({.style = sun, .cell = flake(i), .x = c.x + fx.roll(-240, 240), .y = y + fx.roll(-190, 60), .size = 24, .vx = fx.roll(-30, 30), .vy = 50, .spin = fx.roll(-160, 160),
                .span = .85f, .wait = end + .13f, .fade = .5f});
    // The eye looks once more, over the place where it was.
    fx.add({.style = sun, .cell = {384, 320, 128, 64}, .frames = 1, .x = c.x, .y = y, .size = 290, .grow = .9f, .span = .34f, .wait = end + .42f, .fade = .1f});
    fx.add({.style = sun, .cell = {128, 320, 128, 64}, .frames = 1, .x = c.x, .y = y, .size = 261, .span = .07f, .wait = end + .76f, .fade = 0});
    fx.add({.style = sun, .cell = {0, 320, 128, 64}, .frames = 1, .x = c.x, .y = y, .size = 261, .span = .17f, .wait = end + .83f, .fade = .5f});
}

// Embers rain off its corona, and faint light bends around it.
void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    if (fx.often(5, dt))
        fx.add({.style = sun, .cell = flake(int(fx.roll(0, 3.99f))), .x = e.x + fx.roll(-120, 120), .y = e.y + fx.roll(-160, 40), .size = 22, .vx = fx.roll(-30, 30), .vy = 30, .lift = 60,
                .turn = fx.roll(0, 360), .spin = fx.roll(-150, 150), .span = 1.1f, .fade = .5f, .ground = true});
    if (fx.often(.7f, dt))
        fx.add({.style = sun, .cell = lens, .x = e.x, .y = e.y - core, .size = 520, .grow = .55f, .turn = fx.roll(0, 360), .spin = 50, .span = 1.3f, .fade = .6f, .tint = {255, 255, 255, 130}, .ground = true, .glow = true});
}
} // namespace

const Manner sunManner{tell, blow, wave, volley, ray, blast, broken, fall, live};
} // namespace arena
