#include "../Manner.hpp"

#include <cmath>

// The Reaper of the Eclipse. The dead claw at whoever he looks at, his blade leaves burning rifts, and souls get away from him.
namespace arena {
namespace {
constexpr Style me = Style::Scythe;
constexpr float tau = 6.2831853f;
// As in tools/manners/scythe.py.
constexpr Rectangle soul{0, 0, 32, 48}, wisp{128, 0, 16, 24}, rag{192, 0, 24, 24}, skull{288, 0, 32, 32}, hand{0, 48, 32, 40}, gash{160, 48, 32, 64},
    eclipse{0, 112, 96, 96}, scythe{96, 112, 96, 112}, shine{192, 112, 64, 64};

void flame(Fx &fx, float x, float y, float vx, float vy, float span, float wait = 0) {
    fx.add({.style = me, .cell = wisp, .frames = 4, .x = x, .y = y, .size = fx.roll(20, 32), .grow = .4f, .vx = vx, .vy = vy, .lift = -40, .span = span, .wait = wait, .fps = 11});
}

void ghost(Fx &fx, float x, float y, float vx, float vy, float size, float span, float wait = 0) {
    fx.add({.style = me, .cell = soul, .frames = 4, .x = x, .y = y, .size = size, .grow = 1.25f, .vx = vx, .vy = vy, .drag = .6f, .lift = -90, .turn = vx * .09f, .span = span,
            .wait = wait, .fps = 9, .fade = .5f, .tint = {255, 255, 255, 215}, .flip = vx < 0});
}

void shred(Fx &fx, float x, float y, float angle, float speed, float wait = 0) {
    fx.add({.style = me, .cell = rag, .frames = 4, .x = x, .y = y, .size = fx.roll(34, 54), .grow = .7f, .vx = speed * std::cos(angle), .vy = speed * std::sin(angle), .drag = 2.4f,
            .lift = 130, .spin = fx.roll(-160, 160), .span = fx.roll(.7f, 1), .wait = wait, .fps = 8});
}

// Hands of the dead on a flat circle. They lie under the bodies, so they never hide the hero.
void grasp(Fx &fx, float x, float y, float far, int n, float span, float wait) {
    const float from = fx.roll(0, tau);
    for (int i = 0; i < n; ++i) {
        const float a = from + tau * float(i) / float(n), d = far * fx.roll(.85f, 1.15f), size = fx.roll(54, 74);
        fx.add({.style = me, .cell = hand, .frames = 5, .x = x + d * std::cos(a), .y = y + d * .6f * std::sin(a), .size = size, .span = span, .wait = wait * fx.roll(0, 1), .fade = .12f,
                .ground = true, .flip = std::cos(a) > 0});
    }
}

void light(Fx &fx, float x, float y, float size, float span, float wait = 0) {
    fx.add({.style = me, .cell = shine, .x = x, .y = y, .size = size, .grow = 1.6f, .span = span, .wait = wait, .fade = .8f, .glow = true});
}

void tell(Fx &fx, const Cue &c, const Run &) {
    light(fx, c.x, c.y - c.size * .4f, c.size * 3, .5f);
    grasp(fx, c.x, c.y + c.size, c.size * 2, fx.some(c.minor ? 4 : 6), c.minor ? .6f : .8f, .12f);
    for (int i = 0, n = fx.some(6); i < n; ++i) { // Soul fire runs into him.
        const float a = tau * float(i) / float(n) + fx.roll(0, .6f), d = c.size * fx.roll(2.2f, 2.9f);
        flame(fx, c.x + d * std::cos(a), c.y + d * .8f * std::sin(a), -d * 1.6f * std::cos(a), -d * 1.3f * std::sin(a), .48f);
    }
}

void blow(Fx &fx, const Cue &c, const Run &) {
    const float turn = std::atan2(c.dy, c.dx), d = c.size * .8f;
    const int n = std::max(1, int(2 * c.arc * d / 105));
    for (int i = 0; i < n; ++i) {
        const float a = turn + c.arc * (2 * (float(i) + .5f) / float(n) - 1);
        fx.add({.style = me, .cell = gash, .frames = 4, .x = c.x + d * std::cos(a), .y = c.y + d * std::sin(a), .size = 56, .turn = a * RAD2DEG, .span = 1.7f + .06f * float(i), .fade = .3f,
                .ground = true});
    }
    for (int i = 0, m = fx.some(3); i < m; ++i) {
        const float a = turn + fx.roll(-.8f, .8f) * c.arc;
        ghost(fx, c.x + d * std::cos(a), c.y + d * std::sin(a), 90 * std::cos(a), -fx.roll(60, 120), fx.roll(40, 52), .75f, .08f * float(i));
        shred(fx, c.x + .5f * d * std::cos(a), c.y + .5f * d * std::sin(a), a + 1, fx.roll(140, 260));
    }
}

void ray(Fx &fx, const Cue &c, const Run &) {
    light(fx, c.x, c.y, 150, .4f);
    for (int i = 0, n = fx.some(4); i < n; ++i) {
        const float d = 50 + 65 * float(i), side = i % 2 ? 1.f : -1.f;
        flame(fx, c.x + d * c.dx - side * c.size * c.dy, c.y + d * c.dy + side * c.size * c.dx, -side * 60 * c.dy, side * 60 * c.dx - 40, .5f, .03f * float(i));
    }
}

void blast(Fx &fx, const Cue &c, const Run &) {
    if (fx.roll(0, 1) < .4f) flame(fx, c.x + fx.roll(-.3f, .3f) * c.size, c.y, 0, -50, .6f, .15f);
}

// A black sun rises over his head, clear of the red mark at his feet.
void broken(Fx &fx, const Cue &c, const Run &) {
    const float r = c.size;
    light(fx, c.x, c.y - 1.5f * r, 330, .8f);
    light(fx, c.x, c.y - 5.2f * r, 300, 1.5f, .1f);
    fx.add({.style = me, .cell = eclipse, .x = c.x, .y = c.y - 4.2f * r, .size = 60, .grow = 3.2f, .vy = -75, .drag = .6f, .spin = 26, .span = 1.6f, .fade = .2f});
    grasp(fx, c.x, c.y + .4f * r, 262, fx.some(10), 1.3f, .3f);
    for (int i = 0, n = fx.some(12); i < n; ++i) {
        const float a = tau * float(i) / float(n);
        ghost(fx, c.x + 1.6f * r * std::cos(a), c.y + r * std::sin(a), 130 * std::cos(a), -fx.roll(70, 150), fx.roll(46, 66), 1.1f, .06f * float(i));
        if (i % 2) shred(fx, c.x, c.y - r, a, fx.roll(260, 460));
    }
}

// The dead drag him down into his own eclipse. Only the scythe is left, planted like the mark of a grave.
void fall(Fx &fx, const Cue &c, const Run &) {
    const float r = c.size, x = c.x, foot = c.y + 1.2f * r, gone = Fx::dying;
    fx.add({.style = me, .cell = eclipse, .x = x, .y = foot, .size = 90, .grow = 4.4f, .spin = 40, .span = gone + .05f, .fade = 0, .ground = true});
    fx.add({.style = me, .cell = eclipse, .x = x, .y = foot, .size = 400, .grow = .1f, .turn = 44, .spin = 420, .span = .4f, .wait = gone + .04f, .fade = 0, .ground = true});
    grasp(fx, x, foot, 1.5f * r, fx.some(9), .95f, .2f);
    grasp(fx, x, foot, 2.7f * r, fx.some(9), .8f, .4f);
    for (int i = 0, n = fx.some(14); i < n; ++i)
        ghost(fx, x + fx.roll(-1, 1) * r, c.y - fx.roll(-.5f, 2) * r, fx.roll(-110, 110), -fx.roll(80, 170), fx.roll(38, 58), .9f, gone * float(i) / float(n));
    light(fx, x, c.y - r, 460, .5f, gone);
    for (int i = 0, n = fx.some(12); i < n; ++i) {
        const float a = tau * float(i) / float(n);
        ghost(fx, x, c.y - r, 330 * std::cos(a), 230 * std::sin(a) - 60, fx.roll(50, 72), 1, gone + .02f * float(i));
        shred(fx, x, c.y - 1.5f * r, a + .3f, fx.roll(240, 520), gone);
    }
    fx.add({.style = me, .cell = skull, .x = x - 40, .y = c.y - 2.4f * r, .size = 62, .vx = -75, .vy = -160, .lift = 1150, .turn = 197, .spin = -260, .span = .757f, .wait = gone, .fade = 0});
    fx.add({.style = me, .cell = skull, .x = x - 97, .y = foot + 10, .size = 62, .span = 1, .wait = gone + .757f, .fade = .2f});
    fx.add({.style = me, .cell = scythe, .x = x + 6, .y = foot - 480, .size = 200, .vy = 1100, .turn = -360, .spin = 1125, .span = .32f, .wait = gone, .fade = 0});
    fx.add({.style = me, .cell = scythe, .x = x + 6, .y = foot - 110, .size = 200, .span = 1.2f, .wait = gone + .32f, .fade = .2f});
    for (int i = 0; i < 6; ++i) flame(fx, x + 24 * float(i - 3), foot + (i % 2 ? 8.f : -4.f), 0, -20, .75f, gone + .34f + .05f * float(i));
}

void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    const float r = e.radius;
    if (e.veil > 0) { // Only shreds of the shroud are left where he stood.
        if (fx.often(16, dt)) shred(fx, e.x + fx.roll(-.8f, .8f) * r, e.y - fx.roll(-1, 2) * r, fx.roll(-2.6f, -.5f), fx.roll(40, 120));
        return;
    }
    if (fx.often(4, dt)) flame(fx, e.x + fx.roll(-1.3f, 1.3f) * r, e.y + fx.roll(.9f, 1.4f) * r, fx.roll(-15, 15), -35, .8f);
    if (fx.often(.5f + .15f * float(e.wrath), dt)) ghost(fx, e.x + fx.roll(-1, 1) * r, e.y - fx.roll(0, 1.5f) * r, fx.roll(-60, 60), -50, fx.roll(34, 44), 1.1f);
}
} // namespace

const Manner scytheManner{.tell = tell, .blow = blow, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
