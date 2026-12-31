#include "../Manner.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr Style own = Style::Rot;
constexpr float circle = 6.2831853f;
constexpr float sole = 74, mouth = 15, top = -115; // From the middle of his circle.
// tools/manners/rot.py
constexpr Rectangle root{0, 0, 64, 96}, bough{384, 0, 64, 48}, halo{448, 0, 64, 64}, flies{384, 64, 32, 32}, web{0, 96, 128, 64}, stump{0, 160, 128, 96}, spores{0, 256, 48, 48},
    toadstools{240, 256, 32, 32}, skull{368, 256, 24, 24}, lit{392, 256, 24, 24}, scar{416, 256, 96, 32};
Rectangle splinter(int i) { return {240 + 32.f * float(i % 4), 288, 32, 16}; }

void light(Fx &fx, float x, float y, float size, float span, float wait = 0, float grow = .4f) {
    fx.add({.style = own, .cell = halo, .x = x, .y = y, .size = size, .grow = grow, .span = span, .wait = wait, .fade = .7f, .glow = true});
}
// Its foot stays at y.
void sprout(Fx &fx, float x, float y, float size, float span, float wait = 0) {
    fx.add({.style = own, .cell = root, .frames = 6, .x = x, .y = y - size * .62f, .size = size, .span = span, .wait = wait, .fade = .1f, .flip = fx.roll(0, 1) < .5f});
}
void puff(Fx &fx, float x, float y, float size, float angle, float speed, float wait = 0) {
    fx.add({.style = own, .cell = spores, .frames = 5, .x = x, .y = y, .size = size, .grow = 1.6f, .vx = speed * std::cos(angle), .vy = speed * std::sin(angle), .drag = 2.4f, .lift = -30,
            .spin = fx.roll(-30, 30), .span = fx.roll(.8f, 1.2f), .wait = wait});
}
void leaf(Fx &fx, float x, float y, float wait = 0) {
    fx.add({.style = own, .cell = {368, 288, 16, 16}, .frames = 4, .x = x, .y = y, .size = 18, .vx = fx.roll(-60, 60), .vy = fx.roll(10, 50), .drag = .5f, .lift = 70, .spin = fx.roll(-160, 160),
            .span = fx.roll(1, 1.6f), .wait = wait, .fps = fx.roll(6, 10)});
}
void hurl(Fx &fx, int i, float x, float y, float angle, float speed, float wait = 0) {
    fx.add({.style = own, .cell = splinter(i), .x = x, .y = y, .size = fx.roll(26, 46), .vx = speed * std::cos(angle), .vy = speed * std::sin(angle) * .8f - 160, .lift = 640, .turn = angle * RAD2DEG,
            .spin = fx.roll(-500, 500), .span = fx.roll(.45f, .75f), .wait = wait, .fade = .2f});
}
// Flies to (x + dx, y) for as long as span, and lies there.
void drop(Fx &fx, Rectangle cell, float x, float from, float dx, float y, float size, float span, float wait, float stay) {
    constexpr float weight = 900;
    const float spin = dx < 0 ? -400.f : 400.f, lies = fx.roll(-25, 25);
    fx.add({.style = own, .cell = cell, .x = x, .y = from, .size = size, .vx = dx / span, .vy = (y - from) / span - weight * span / 2, .lift = weight, .turn = lies - spin * span, .spin = spin,
            .span = span, .wait = wait, .fade = 0, .flip = dx < 0});
    fx.add({.style = own, .cell = cell, .x = x + dx, .y = y, .size = size, .turn = lies, .span = stay, .wait = wait + span, .flip = dx < 0});
}

// The trunk shudders: roots stir, leaves drop, and spores are drawn into his mouth.
void tell(Fx &fx, const Cue &c, const Run &) {
    for (int side : {-1, 1}) sprout(fx, c.x + float(side) * fx.roll(70, 95), c.y + sole + fx.roll(-4, 12), c.minor ? 46.f : 36.f, .6f, fx.roll(0, .12f));
    for (int i = 0, n = fx.some(c.minor ? 3 : 6); i < n; ++i) leaf(fx, c.x + fx.roll(-85, 85), c.y + top + fx.roll(-20, 40));
    if (c.minor) return;
    light(fx, c.x, c.y + mouth, 110, .55f, 0, 1.7f);
    for (int i = 0, n = fx.some(6); i < n; ++i) {
        const float a = circle * (float(i) + fx.roll(0, .5f)) / float(n), d = fx.roll(110, 150);
        fx.add({.style = own, .cell = spores, .x = c.x + d * std::cos(a), .y = c.y + mouth + d * std::sin(a), .size = 34, .grow = .3f, .vx = -d * std::cos(a) / .5f, .vy = -d * std::sin(a) / .5f,
                .spin = 200, .span = .45f, .wait = .03f * float(i), .fade = .1f});
    }
}

// Roots tear the earth open, one after another.
void blow(Fx &fx, const Cue &c, const Run &) {
    const float turn = std::atan2(c.dy, c.dx), nx = -c.dy, ny = c.dx;
    for (int i = 0; i < 3; ++i) {
        const float d = c.size * (.3f + .29f * float(i));
        fx.add({.style = own, .cell = scar, .x = c.x + c.dx * d, .y = c.y + c.dy * d, .size = 122, .turn = turn * RAD2DEG, .span = 1.8f, .wait = .05f * float(i), .ground = true, .flip = i % 2 == 1});
    }
    for (int i = 0; i < 5; ++i) {
        const float d = c.size * (.24f + .165f * float(i)), aside = d * std::tan(c.arc) * (i % 2 ? .45f : -.45f), x = c.x + c.dx * d + nx * aside, y = c.y + c.dy * d + ny * aside, wait = .035f * float(i);
        sprout(fx, x, y + 12, 56 + 8 * float(i), .66f, wait);
        hurl(fx, i, x, y, turn + fx.roll(-1, 1), fx.roll(80, 220), wait);
    }
}

void wave(Fx &fx, const Cue &c, const Run &) {
    fx.add({.style = own, .cell = web, .frames = 4, .x = c.x, .y = c.y + sole, .size = 300, .span = 1.1f, .ground = true});
    for (int i = 0, n = fx.some(8); i < n; ++i) puff(fx, c.x, c.y + sole, 54, circle * float(i) / 8, 220);
}

void volley(Fx &fx, const Cue &c, const Run &) {
    if (fx.roll(0, 1) < .5f) puff(fx, c.x, c.y, 26, std::atan2(c.dy, c.dx), 70);
}

void ray(Fx &fx, const Cue &c, const Run &) {
    const float turn = std::atan2(c.dy, c.dx);
    light(fx, c.x + 40 * c.dx, c.y + 40 * c.dy, 200, .4f);
    for (int i = 0, n = fx.some(5); i < n; ++i) {
        puff(fx, c.x, c.y, 54, turn + circle / 2 + fx.roll(-.9f, .9f), 200);
        hurl(fx, i, c.x + 30 * c.dx, c.y + 30 * c.dy, turn + fx.roll(-.6f, .6f), fx.roll(150, 350));
    }
}

// Toadstools feed on whatever he struck.
void blast(Fx &fx, const Cue &c, const Run &) {
    for (int i = 0; i < 2; ++i) {
        const float a = fx.roll(0, circle), d = c.size * fx.roll(.2f, .6f);
        fx.add({.style = own, .cell = toadstools, .frames = 4, .x = c.x + d * std::cos(a), .y = c.y + d * std::sin(a), .size = fx.roll(30, 40), .span = 1.5f, .wait = .25f, .fade = .2f,
                .tint = {205, 205, 205, 255}, .ground = true, .flip = i == 1});
        hurl(fx, i, c.x, c.y, a, fx.roll(80, 180));
    }
}

// The crown breaks off, and the roots go for the light.
void broken(Fx &fx, const Cue &c, const Run &) {
    const float low = c.y + sole;
    fx.add({.style = own, .cell = web, .frames = 4, .x = c.x, .y = low, .size = 380, .span = 2.4f, .ground = true});
    light(fx, c.x, c.y + mouth, 340, .8f, 0, 1.3f);
    for (int i = 0; i < 9; ++i) {
        const float a = circle * (float(i) + .5f) / 9;
        sprout(fx, c.x + 135 * std::cos(a), low + 46 * std::sin(a), fx.roll(52, 76), 1.1f, .05f * float(i));
    }
    for (int side : {-1, 1}) {
        drop(fx, bough, c.x + 50 * float(side), c.y + top, 105 * float(side), low + 4, 92, .6f, .05f, 1);
        drop(fx, skull, c.x + 30 * float(side), c.y + top, 150 * float(side), low + 26, 30, .7f, .15f, 1);
    }
    for (int i = 0, n = fx.some(12); i < n; ++i) {
        leaf(fx, c.x + fx.roll(-95, 95), c.y + top + fx.roll(-30, 60), .04f * float(i));
        if (i % 2) hurl(fx, i, c.x + fx.roll(-40, 40), c.y + top + 30, circle * float(i) / float(n), fx.roll(150, 320));
        else puff(fx, c.x, c.y + mouth, 70, circle * float(i) / float(n), 230);
    }
    fx.jolt(.7f);
}

// Limb by limb he comes apart. Then the trunk bursts, and something else begins to grow on it.
void fall(Fx &fx, const Cue &c, const Run &) {
    const float low = c.y + sole, end = Fx::dying;
    fx.add({.style = own, .cell = web, .frames = 4, .x = c.x, .y = low, .size = 400, .span = 2.4f, .fade = 0, .ground = true});
    for (int i = 0; i < 9; ++i) { // They clutch at the air.
        const float a = circle * float(i * 4 % 9) / 9;
        sprout(fx, c.x + 130 * std::cos(a), low + 40 * std::sin(a), fx.roll(56, 84), fx.roll(.7f, 1), .1f * float(i));
    }
    for (int i = 0; i < 5; ++i) {
        const float side = i % 2 ? -1.f : 1.f;
        light(fx, c.x + fx.roll(-15, 15), c.y + mouth, 160 + 40 * float(i), .24f, .22f * float(i));
        if (i < 4) drop(fx, i == 2 ? skull : bough, c.x + side * fx.roll(20, 70), c.y + top + fx.roll(-20, 30), side * fx.roll(80, 130), low + fx.roll(-12, 30), i == 2 ? 30.f : fx.roll(76, 100), .55f, .16f + .2f * float(i), 2);
        for (int k = 0; k < 2; ++k) hurl(fx, k, c.x + fx.roll(-50, 50), c.y + fx.roll(-90, 30), fx.roll(0, circle), fx.roll(80, 200), .22f * float(i));
    }
    for (int i = 0, n = fx.some(26); i < n; ++i) leaf(fx, c.x + fx.roll(-110, 110), c.y + top + fx.roll(-40, 70), (end + .3f) * float(i) / float(n));
    // What remains.
    constexpr float wide = 236;
    fx.add({.style = own, .cell = stump, .frames = 4, .x = c.x, .y = low - wide * .3f, .size = wide, .span = 1.25f, .wait = end, .fade = 0});
    light(fx, c.x, low - 60, 130, .9f, end + .2f, 1);
    light(fx, c.x, c.y + mouth, 560, .4f, end, .6f);
    for (int i = 0, n = fx.some(18); i < n; ++i) {
        const float a = circle * float(i) / float(n);
        hurl(fx, i, c.x + 30 * std::cos(a), c.y - 20, a, fx.roll(260, 520), end);
        if (i % 2) puff(fx, c.x + 60 * std::cos(a), c.y + 20 + 40 * std::sin(a), 96, a, 280, end);
    }
    for (int side : {-1, 1}) {
        drop(fx, bough, c.x, c.y + top + 40, 165 * float(side), low + fx.roll(-30, 0), 100, .5f, end, 2);
        drop(fx, side < 0 ? skull : lit, c.x, c.y - 30, 95 * float(side), low + 30, 32, .55f, end, 2);
    }
    constexpr Vector2 beds[]{{-120, 22}, {-58, 40}, {20, 34}, {84, 44}, {140, 10}};
    float wait = end + .3f;
    for (const Vector2 at : beds)
        fx.add({.style = own, .cell = toadstools, .frames = 4, .x = c.x + at.x, .y = low + at.y - 8, .size = fx.roll(38, 52), .span = .8f, .wait = wait += .06f, .fade = 0, .flip = at.x > 50});
}

void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    if (e.hop > 0 || e.veil > 0) return;
    if (fx.often(1.1f, dt)) // Flies follow the smell.
        fx.add({.style = own, .cell = flies, .frames = 4, .x = e.x + fx.roll(-90, 90), .y = e.y + fx.roll(top - 10, 30), .size = 58, .vx = fx.roll(-26, 26), .vy = fx.roll(-14, 14), .span = 1.8f,
                .fps = 13, .fade = .2f, .flip = fx.roll(0, 1) < .5f});
    if (fx.often(2, dt)) leaf(fx, e.x + fx.roll(-85, 85), e.y + top + fx.roll(0, 50));
    if (fx.often(1.4f, dt)) puff(fx, e.x + fx.roll(-80, 80), e.y + sole - 6, 34, -circle / 4, 40);
    // Once he has torn himself loose, toadstools mark his way.
    if (e.wrath > 0 && e.tell <= 0 && e.tired <= 0 && e.shift <= 0 && fx.often(2.2f, dt))
        fx.add({.style = own, .cell = toadstools, .frames = 4, .x = e.x + fx.roll(-60, 60), .y = e.y + sole + fx.roll(-8, 6), .size = fx.roll(26, 36), .span = 2, .fade = .2f, .tint = {205, 205, 205, 255},
                .ground = true, .flip = fx.roll(0, 1) < .5f});
}
} // namespace

const Manner rotManner{.tell = tell, .blow = blow, .wave = wave, .volley = volley, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
