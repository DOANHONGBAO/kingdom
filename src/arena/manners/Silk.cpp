// The Spider Queen: threads under tension, legs that go through the floor, and what hatches when she dies.
#include "../Manner.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float tau = 6.2831853f;
// As laid out in tools/manners/silk.py.
constexpr Rectangle web{0, 0, 128, 96}, torn{128, 0, 128, 96}, husk{256, 0, 112, 80}, brood{368, 0, 16, 16}, shard{368, 16, 16, 16},
    singing{0, 96, 160, 16}, snapped{320, 96, 160, 16}, stab{0, 112, 112, 48}, severed{0, 160, 48, 32},
    hole{96, 160, 48, 32}, venom{192, 160, 48, 32}, sack{288, 160, 32, 32};

Scrap make(Rectangle cell, int frames, float x, float y, float size, float span, float wait = 0) {
    Scrap p;
    p.style = Style::Silk, p.cell = cell, p.frames = frames, p.x = x, p.y = y, p.size = size, p.span = span, p.wait = wait;
    return p;
}
// One of the kinds that stand side by side in the atlas.
Rectangle kind(Fx &fx, Rectangle cell, int kinds) {
    cell.x += cell.width * float(std::min(kinds - 1, int(fx.roll(0, float(kinds)))));
    return cell;
}
void lay(Fx &fx, Rectangle cell, float x, float y, float size, float span, unsigned char alpha, float wait = 0) {
    Scrap p = make(cell, 1, x, y, size, span, wait);
    p.ground = true, p.flip = fx.roll(0, 1) < .5f, p.fade = .5f, p.tint.a = alpha;
    fx.add(p);
}
// A thread between two distances from (x, y).
void thread(Fx &fx, Rectangle cell, int frames, float x, float y, float angle, float from, float to, float span, float wait = 0, float speed = 0) {
    const float mid = (from + to) / 2;
    Scrap p = make(cell, frames, x + mid * std::cos(angle), y + mid * std::sin(angle), to - from, span, wait);
    p.turn = angle * RAD2DEG, p.vx = speed * std::cos(angle), p.vy = speed * std::sin(angle), p.fps = frames > 1 ? 24.f : 0;
    fx.add(p);
}
void splinters(Fx &fx, float x, float y, int n, float speed, float size, float wait = 0) {
    for (int i = 0; i < n; ++i) {
        const float a = fx.roll(0, tau), v = speed * fx.roll(.4f, 1);
        Scrap p = make(kind(fx, shard, 4), 1, x, y, size * fx.roll(.7f, 1.2f), fx.roll(.4f, .7f), wait);
        p.vx = v * std::cos(a), p.vy = v * std::sin(a) - speed * .5f, p.lift = speed * 3, p.turn = fx.roll(0, 360), p.spin = fx.roll(-700, 700);
        fx.add(p);
    }
}
void egg(Fx &fx, float x, float y, float size, float span, float wait = 0) {
    Scrap p = make(sack, 5, x, y, size, span, wait);
    p.flip = fx.roll(0, 1) < .5f, p.fade = .15f;
    fx.add(p);
}

void tell(Fx &fx, const Cue &c, const Run &) {
    const float first = fx.roll(0, tau);
    for (int i = 0, n = fx.some(c.minor ? 5 : 9); i < n; ++i) // She draws her threads in.
        thread(fx, singing, 2, c.x, c.y, first + tau * float(i) / float(n) + fx.roll(-.2f, .2f), 90, fx.roll(210, 290), fx.roll(.35f, .5f), .02f * float(i), -190);
    if (!c.minor) lay(fx, web, c.x, c.y + c.size * .5f, c.size * 6, .9f, 190);
}

void blow(Fx &fx, const Cue &c, const Run &) {
    const float a = std::atan2(c.dy, c.dx), x = c.x + c.size * .92f * c.dx, y = c.y + c.size * .92f * c.dy;
    Scrap p = make(stab, 4, c.x + c.size * .5f * c.dx, c.y + c.size * .5f * c.dy - 8, c.size, .3f);
    p.flip = c.dx < 0, p.turn = a * RAD2DEG - (p.flip ? 180.f : 0.f), p.fade = .2f;
    fx.add(p);
    lay(fx, kind(fx, hole, 2), x, y, 84, 2.2f, 255);
    lay(fx, kind(fx, venom, 2), x - 46 * c.dx + fx.roll(-16, 16), y - 46 * c.dy + fx.roll(-16, 16), fx.roll(40, 58), 1.6f, 220);
    splinters(fx, x, y, fx.some(5), 260, 20);
}

void wave(Fx &fx, const Cue &c, const Run &) {
    Scrap p = make(web, 1, c.x, c.y + 10, c.size * 3, .75f);
    p.grow = 3.4f, p.ground = true, p.fade = .6f, p.tint.a = 210;
    fx.add(p);
    for (int i = 0, n = fx.some(8); i < n; ++i)
        thread(fx, snapped, 1, c.x, c.y, tau * (float(i) + .5f) / float(n), 60, 170, .6f, 0, 330);
}

void ray(Fx &fx, const Cue &c, const Run &) {
    const float a = std::atan2(c.dy, c.dx);
    for (float side : {-1.f, 1.f})
        for (int i = 0; i < 3; ++i)
            thread(fx, singing, 2, c.x - side * (c.size + 9) * c.dy, c.y + side * (c.size + 9) * c.dx, a, 40 + 190.f * float(i), 230 + 190.f * float(i), .45f, .03f * float(i));
}

void blast(Fx &fx, const Cue &c, const Run &) {
    if (c.size < 150) lay(fx, torn, c.x, c.y, c.size * 1.9f, .9f, 200, .25f);
}

void broken(Fx &fx, const Cue &c, const Run &r) {
    lay(fx, web, c.x, c.y + c.size * .6f, c.size * 9, 1.6f, 200);
    for (int i = 0, n = fx.some(10); i < n; ++i)
        thread(fx, snapped, 1, c.x, c.y, tau * float(i) / float(n) + fx.roll(-.2f, .2f), 80, fx.roll(200, 260), .7f, 0, fx.roll(200, 380));
    splinters(fx, c.x, c.y - 30, fx.some(16), 420, 28);
    for (int i = 0; i < 8; i += fx.some(2) > 1 ? 1 : 2) { // Her eggs swell and tear.
        const float a = -.35f + 3.84f * float(i) / 7, x = c.x + c.size * 3.6f * std::cos(a), y = c.y + c.size * (.6f + 2.1f * std::sin(a)), wait = fx.roll(0, .3f);
        if (std::hypot(x - r.player.x, y - r.player.y) < 80) continue;
        egg(fx, x, y, fx.roll(52, 70), 1.1f, wait);
        lay(fx, kind(fx, venom, 2), x, y + 14, 74, .9f, 230, wait + .7f);
    }
    fx.jolt(.7f);
}

// Her own threads tighten around her until the shell gives way. The young run from what is left.
void fall(Fx &fx, const Cue &c, const Run &) {
    const float s = c.size, foot = c.y + s * .6f, end = Fx::dying;
    lay(fx, web, c.x, foot, s * 11, end + .25f, 255);
    for (int i = 0, n = fx.some(12); i < n; ++i) {
        const float a = tau * float(i) / float(n) + fx.roll(-.12f, .12f), wait = .06f * float(i);
        thread(fx, singing, 2, c.x, c.y - 20, a, 40, 330, end - wait, wait);
        thread(fx, snapped, 1, c.x, c.y - 20, a, 90, 330, .55f, end, 260);
    }
    for (int i = 0, n = fx.some(6); i < n; ++i) {
        const float a = -.3f + 3.74f * (float(i) + .5f) / float(n);
        egg(fx, c.x + s * 3.2f * std::cos(a), foot + s * 1.7f * std::sin(a), fx.roll(54, 72), 1.2f + .08f * float(i), .1f);
    }
    for (int i = 0; i < 4; ++i) splinters(fx, c.x + fx.roll(-1.4f, 1.4f) * s, c.y + fx.roll(-1, .4f) * s, fx.some(3), 280, 24, .2f + .22f * float(i));
    splinters(fx, c.x, c.y - 20, fx.some(12), 520, 34, end);
    for (int i = 0; i < 5; ++i) { // Her legs fly off and stay where they fall.
        const float a = tau * float(i) / 5 + fx.roll(-.3f, .3f), v = fx.roll(560, 760);
        Scrap p = make(kind(fx, severed, 2), 1, c.x, c.y, 104, Fx::scene - end, end);
        p.vx = v * std::cos(a), p.vy = v * .7f * std::sin(a), p.drag = 4, p.turn = fx.roll(0, 360), p.spin = fx.roll(-60, 60);
        fx.add(p);
        lay(fx, kind(fx, venom, 2), c.x + s * 2.6f * std::cos(a + .6f), foot + s * 1.5f * std::sin(a + .6f), fx.roll(90, 130), Fx::scene - end, 240, end);
    }
    Scrap shell = make(husk, 1, c.x, c.y - 10, s * 5, Fx::scene - end, end);
    shell.grow = .94f, shell.fade = .25f;
    fx.add(shell);
    for (int i = 0, n = fx.some(16); i < n; ++i) {
        const float a = tau * float(i) / float(n) + fx.roll(-.15f, .15f), v = fx.roll(180, 330);
        Scrap p = make(brood, 4, c.x + 50 * std::cos(a), foot + 30 * std::sin(a), fx.roll(24, 34), Fx::scene - end - .15f, end + fx.roll(.05f, .15f));
        p.vx = v * std::cos(a), p.vy = v * std::sin(a), p.turn = a * RAD2DEG, p.fps = 16;
        fx.add(p);
    }
}

void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    if (fx.often(3, dt)) // Her feet pierce the floor.
        lay(fx, kind(fx, hole, 2), e.x + (fx.roll(0, 1) < .5f ? -1.f : 1.f) * fx.roll(1.6f, 2.5f) * e.radius, e.y + fx.roll(.7f, 1.5f) * e.radius, fx.roll(26, 36), 1.8f, 200);
    if (fx.often(.8f, dt)) lay(fx, torn, e.x + fx.roll(-1, 1) * e.radius, e.y + e.radius, 110, 2, 120);
}
} // namespace

const Manner silkManner{.tell = tell, .blow = blow, .wave = wave, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
