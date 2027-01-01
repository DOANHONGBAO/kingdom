// The Queen of the Abyss: black water, wet arms, and the drowned that never let go of her.
#include "../Manner.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float tau = 6.2831853f;
// As laid out in tools/manners/abyss.py.
constexpr Rectangle riser{0, 0, 48, 64}, bubble{384, 0, 16, 16}, crown{384, 24, 48, 32}, lash{0, 64, 96, 32}, whirl{0, 96, 128, 80},
    hand{0, 176, 32, 48}, splat{192, 176, 64, 40}, spout{0, 224, 80, 96};

Scrap make(Rectangle cell, int frames, float x, float y, float size, float span, float wait = 0) {
    Scrap p;
    p.ground = true;
    p.style = Style::Abyss, p.cell = cell, p.frames = frames, p.x = x, p.y = y, p.size = size, p.span = span, p.wait = wait;
    return p;
}
// Grows out of the ground at (x, y).
void rise(Fx &fx, Rectangle cell, int frames, float x, float y, float size, float span, float wait = 0) {
    Scrap p = make(cell, frames, x, y - size * cell.height / cell.width * .42f, size, span, wait);
    p.flip = fx.roll(0, 1) < .5f, p.fade = .12f;
    fx.add(p);
}
void sea(Fx &fx, float x, float y, float size, float grow, float span, unsigned char alpha, float wait = 0) {
    Scrap p = make(whirl, 4, x, y, size, span, wait);
    p.grow = grow, p.fps = 11, p.ground = true, p.tint.a = alpha;
    fx.add(p);
}
void puddle(Fx &fx, float x, float y, float size, float span, unsigned char alpha, float wait = 0) {
    Scrap p = make(splat, 1, x, y, size, span, wait);
    if (fx.roll(0, 1) < .5f) p.cell.x += splat.width;
    p.ground = true, p.flip = fx.roll(0, 1) < .5f, p.fade = .6f, p.tint.a = alpha;
    fx.add(p);
}
void air(Fx &fx, float x, float y, float vx, float vy, float span, float wait = 0) {
    Scrap p = make(bubble, 4, x, y, fx.roll(14, 27), span, wait);
    p.vx = vx, p.vy = vy, p.lift = -90, p.drag = 1.2f, p.fade = .1f;
    fx.add(p);
}

void tell(Fx &fx, const Cue &c, const Run &) {
    sea(fx, c.x, c.y + c.size * .7f, c.size * (c.minor ? 6.5f : 8.5f), .6f, c.minor ? .55f : .8f, 190);
    for (int i = 0, n = fx.some(c.minor ? 6 : 12); i < n; ++i) { // The water draws back to her.
        const float a = fx.roll(0, tau), d = c.size * fx.roll(3, 4.4f), v = -d * 1.9f;
        air(fx, c.x + d * std::cos(a), c.y + d * .75f * std::sin(a), v * std::cos(a), v * .75f * std::sin(a), fx.roll(.4f, .6f));
    }
}

void blow(Fx &fx, const Cue &c, const Run &) {
    // Each helper sweeps only its marked fan. The queen herself strikes all around.
    const bool fan = c.arc > 0 && c.arc < 3;
    const int n = fan ? 3 : std::max(6, fx.some(9));
    const float first = fan ? std::atan2(c.dy,c.dx)-c.arc*.65f : fx.roll(0, tau);
    for (int i = 0; i < n; ++i) {
        const float a = first + (fan ? c.arc*.65f : tau/n)*i, d = c.size * .62f;
        Scrap p = make(lash, 5, c.x + d * std::cos(a), c.y + d * std::sin(a), c.size * .84f, .36f);
        p.turn = a * RAD2DEG, p.fade = .15f;
        fx.add(p);
        if (i % 2) puddle(fx, c.x + c.size * .85f * std::cos(a), c.y + c.size * .85f * std::sin(a), fx.roll(70, 100), 1.6f, 200, .12f);
    }
}

void wave(Fx &fx, const Cue &c, const Run &) {
    sea(fx, c.x, c.y + 20, c.size * 3, 2.6f, .7f, 170);
    for (int i = 0, n = fx.some(14); i < n; ++i) {
        const float a = tau * float(i) / float(n), v = fx.roll(260, 420);
        air(fx, c.x + 80 * std::cos(a), c.y + 80 * std::sin(a), v * std::cos(a), v * std::sin(a), fx.roll(.5f, .9f));
    }
}

void ray(Fx &fx, const Cue &c, const Run &) {
    for (int i = 0, n = fx.some(5); i < n; ++i) {
        const float d = fx.roll(60, 520), side = (i % 2 ? 1.f : -1.f) * (c.size + 14);
        air(fx, c.x + d * c.dx - side * c.dy, c.y + d * c.dy + side * c.dx, -side * c.dy * 3, side * c.dx * 3, fx.roll(.4f, .8f), d * .0004f);
    }
}

void blast(Fx &fx, const Cue &c, const Run &) {
    if (c.size < 150) puddle(fx, c.x, c.y + 6, c.size * 1.5f, 1, 170, .15f);
}

void broken(Fx &fx, const Cue &c, const Run &r) {
    const float foot = c.y + c.size * .7f;
    auto open = [&](float x, float y) { return std::hypot(x - r.player.x, y - r.player.y) > 95; }; // The hero stays in sight.
    sea(fx, c.x, foot, c.size * 7, 1.35f, 1.5f, 235);
    for (int i = 0, n = fx.some(8); i < n; ++i) { // Her arms close around her.
        const float a = tau * (float(i) + .25f) / float(n);
        const float x = c.x + c.size * 3.9f * std::cos(a), y = foot + c.size * 2.1f * std::sin(a);
        if (open(x, y) && std::sin(a) > -.8f) rise(fx, riser, 8, x, y, fx.roll(96, 124), fx.roll(1, 1.2f), .05f * float(i % 4));
    }
    for (int i = 0, n = fx.some(9); i < n; ++i) {
        const float a = tau * float(i) / float(n) + .2f;
        const float x = c.x + c.size * 2.6f * std::cos(a), y = foot + c.size * 1.4f * std::sin(a);
        if (open(x, y)) rise(fx, hand, 6, x, y, fx.roll(56, 70), fx.roll(.8f, 1), fx.roll(.1f, .45f));
    }
    for (int i = 0, n = fx.some(18); i < n; ++i)
        air(fx, c.x + fx.roll(-3, 3) * c.size, foot + fx.roll(-1, 1) * c.size, fx.roll(-40, 40), fx.roll(-190, -70), fx.roll(.6f, 1), fx.roll(0, .5f));
    fx.jolt(.7f);
}

// The sea opens under her, the drowned pull her down, and only her crown comes back.
void fall(Fx &fx, const Cue &c, const Run &) {
    const float foot = c.y + c.size * .7f, s = c.size;
    sea(fx, c.x, foot, s * 6, 1.6f, Fx::dying, 255);
    sea(fx, c.x, foot, s * 9.6f, .45f, Fx::scene - Fx::dying, 255, Fx::dying);
    for (int i = 0, n = fx.some(9); i < n; ++i) {
        const float a = tau * float(i) / float(n);
        rise(fx, riser, 8, c.x + s * 3.8f * std::cos(a), foot + s * 1.9f * std::sin(a), fx.roll(110, 140), 1.15f, .04f * float(i));
    }
    for (int i = 0, n = fx.some(14); i < n; ++i) { // Closer and closer.
        const float a = fx.roll(0, 3.14159f), d = s * (2.6f - 1.5f * float(i) / float(n));
        rise(fx, hand, 6, c.x + d * std::cos(a), foot + d * .5f * std::sin(a), fx.roll(60, 80), .6f, .05f + .5f * float(i) / float(n));
    }
    for (int i = 0, n = fx.some(16); i < n; ++i)
        air(fx, c.x + fx.roll(-2.5f, 2.5f) * s, foot + fx.roll(-1, 1) * s, fx.roll(-30, 30), fx.roll(-220, -80), fx.roll(.6f, 1), fx.roll(0, 1.3f));
    for (int i = 0; i < 6; ++i) {
        const float a = tau * float(i) / 6 + .5f;
        rise(fx, spout, 6, c.x + s * 2.6f * std::cos(a), foot + s * 1.3f * std::sin(a), 110, .62f, Fx::dying + .06f + .03f * float(i));
    }
    rise(fx, spout, 6, c.x, foot + 14, 310, .8f, Fx::dying - .06f);
    for (int i = 0, n = fx.some(6); i < n; ++i) {
        const float a = tau * float(i) / float(n);
        puddle(fx, c.x + s * 4 * std::cos(a), foot + s * 2.4f * std::sin(a), fx.roll(90, 130), .9f, 230, Fx::dying + .1f);
    }
    constexpr float flight = .5f, pull = 1500;
    Scrap gold = make(crown, 1, c.x, foot - 120, 96, flight, Fx::dying + .06f);
    gold.vy = -pull * flight / 2 + 120 / flight, gold.lift = pull, gold.spin = 720, gold.fade = 0;
    fx.add(gold);
    gold = make(crown, 1, c.x, foot, 96, .44f, Fx::dying + .06f + flight);
    gold.fade = .35f, gold.vy = 14;
    fx.add(gold);
}

void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    if (fx.often(3.2f, dt)) puddle(fx, e.x + fx.roll(-2.6f, 2.6f) * e.radius, e.y + fx.roll(.6f, 1.6f) * e.radius, fx.roll(50, 84), 1.7f, 150);
    if (fx.often(e.hp < e.maxHp * .45f ? 5.f : 2.5f, dt))
        air(fx, e.x + fx.roll(-2.4f, 2.4f) * e.radius, e.y + fx.roll(-1, 1) * e.radius, fx.roll(-15, 15), fx.roll(-70, -30), fx.roll(.7f, 1.2f));
}
} // namespace

const Manner abyssManner{.tell = tell, .blow = blow, .wave = wave, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
