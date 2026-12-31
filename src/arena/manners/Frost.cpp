// The Eternal Ice Dragon: the glacier cracks under it, its claws leave trenches, its skull is what remains.
#include "../Manner.hpp"
#include <cmath>

namespace arena {
namespace {
constexpr float pi = 3.1415927f, tau = 2 * pi;
constexpr Rectangle crack{0, 0, 128, 96}, claws{0, 96, 96, 64}, mist{288, 96, 48, 48}, pillar{0, 160, 48, 80}, shard{288, 160, 32, 32},
    scale{288, 192, 16, 16}, chip{352, 192, 16, 16}, light{416, 160, 64, 64}, skull{0, 240, 128, 96}, wing{128, 240, 112, 96},
    seam{240, 240, 128, 96}, split{368, 240, 64, 48};

Rectangle pick(Fx &fx, Rectangle cell, int n) {
    cell.x += cell.width * float(int(fx.roll(0, float(n) - .01f)));
    return cell;
}
float side(const Run &r) { return r.boss() && r.boss()->faceLeft ? -1.f : 1.f; }

// Ice and hide thrown up at angle a. They fall back.
void debris(Fx &fx, float x, float y, float a, float speed, float wait = 0) {
    const bool big = fx.roll(0, 1) < .35f, hide = !big && fx.roll(0, 1) < .4f;
    fx.add({.style = Style::Frost, .cell = big ? pick(fx, shard, 4) : pick(fx, hide ? scale : chip, 4), .x = x, .y = y, .size = big ? fx.roll(40, 60) : fx.roll(24, 34),
            .vx = speed * std::cos(a), .vy = speed * .6f * std::sin(a) - fx.roll(170, 330), .drag = .6f, .lift = 900,
            .turn = fx.roll(0, 360), .spin = fx.roll(-420, 420), .span = fx.roll(.5f, .75f), .wait = wait, .fade = .2f});
}
void puff(Fx &fx, float x, float y, float vx, float vy, float size, float span, float wait = 0, bool ground = false) {
    fx.add({.style = Style::Frost, .cell = mist, .frames = 4, .x = x, .y = y, .size = size, .grow = 1.5f, .vx = vx, .vy = vy, .drag = 1.6f,
            .span = span, .wait = wait, .fade = .5f, .tint = {255, 255, 255, 170}, .ground = ground, .flip = fx.roll(0, 1) < .5f});
}
void fissure(Fx &fx, float x, float y, float size, float span, float wait = 0) {
    fx.add({.style = Style::Frost, .cell = crack, .frames = 4, .x = x, .y = y, .size = size, .span = .28f, .wait = wait, .fade = 0, .ground = true});
    fx.add({.style = Style::Frost, .cell = {crack.x + 3 * crack.width, crack.y, crack.width, crack.height}, .x = x, .y = y, .size = size, .span = span, .wait = wait + .28f, .ground = true});
}
void spire(Fx &fx, float x, float y, float size, float span, float wait = 0) {
    fx.add({.style = Style::Frost, .cell = pillar, .frames = 6, .x = x, .y = y - size * .6f, .size = size, .span = span, .wait = wait, .fade = .12f, .flip = fx.roll(0, 1) < .5f});
}
void shine(Fx &fx, float x, float y, float size, float span, float wait = 0) {
    fx.add({.style = Style::Frost, .cell = light, .x = x, .y = y, .size = size, .grow = .5f, .span = span, .wait = wait, .fade = .6f, .glow = true});
}

// Breath is drawn in through the jaws, and the ground gives a first crack.
void tell(Fx &fx, const Cue &c, const Run &r) {
    const float to = side(r), x = c.x + to * 150, y = c.y - 165;
    for (int i = 0, n = fx.some(c.minor ? 3 : 6); i < n; ++i) {
        const float a = fx.roll(-1.1f, 1.1f), d = fx.roll(70, 120);
        puff(fx, x + to * d * std::cos(a), y + d * std::sin(a), -to * d * 2.6f * std::cos(a), -d * 2.6f * std::sin(a), 46, .42f, .05f * float(i));
    }
    shine(fx, x, y, c.minor ? 64 : 100, .4f);
    if (c.minor) return;
    fx.add({.style = Style::Frost, .cell = pick(fx, split, 2), .x = c.x - to * 60, .y = c.y + 105, .size = 130, .span = .9f, .ground = true});
    for (int i = 0, n = fx.some(4); i < n; ++i)
        fx.add({.style = Style::Frost, .cell = pick(fx, chip, 4), .x = c.x + fx.roll(-120, 120), .y = c.y + fx.roll(70, 115), .size = 24,
                .vy = -fx.roll(60, 130), .spin = fx.roll(-120, 120), .span = .5f, .wait = .06f * float(i)});
}

// The bite tears three trenches. The tail grinds a ring into the ice.
void blow(Fx &fx, const Cue &c, const Run &) {
    const float a = std::atan2(c.dy, c.dx);
    if (c.arc < 2) {
        fx.add({.style = Style::Frost, .cell = claws, .frames = 3, .x = c.x + c.size * .62f * c.dx, .y = c.y + c.size * .62f * c.dy, .size = 190,
                .turn = a * RAD2DEG, .span = .12f, .fade = 0, .ground = true});
        fx.add({.style = Style::Frost, .cell = {claws.x + 2 * claws.width, claws.y, claws.width, claws.height}, .x = c.x + c.size * .62f * c.dx, .y = c.y + c.size * .62f * c.dy,
                .size = 190, .turn = a * RAD2DEG, .span = 1.5f, .wait = .12f, .ground = true});
        for (int i = 0, n = fx.some(7); i < n; ++i)
            debris(fx, c.x + c.size * .8f * c.dx, c.y + c.size * .8f * c.dy, a + fx.roll(-.7f, .7f), fx.roll(120, 330));
        return;
    }
    const float from = fx.roll(0, tau);
    for (int i = 0; i < 6; ++i) {
        const float b = from + tau * float(i) / 6, x = c.x + c.size * .74f * std::cos(b), y = c.y + c.size * .74f * std::sin(b);
        fx.add({.style = Style::Frost, .cell = {claws.x + 2 * claws.width, claws.y, claws.width, claws.height}, .x = x, .y = y, .size = 118, .turn = b * RAD2DEG + 90,
                .span = 1.2f, .wait = .025f * float(i), .ground = true});
        puff(fx, x, y, 200 * std::cos(b + 1), 200 * std::sin(b + 1), 62, .5f, .025f * float(i), true);
        debris(fx, x, y, b + .8f, 190, .025f * float(i));
    }
}

// The sheet of ice splits under it. Spires follow the wave, but none stands in the gap that saves the hero.
void wave(Fx &fx, const Cue &c, const Run &r) {
    fissure(fx, c.x, c.y + 40, 330, .9f);
    fx.add({.style = Style::Frost, .cell = seam, .x = c.x, .y = c.y + 40, .size = 330, .span = .5f, .fade = .8f, .ground = true, .glow = true});
    for (int i = 0, n = fx.some(10); i < n; ++i) {
        const float a = tau * (float(i) + fx.roll(-.2f, .2f)) / float(n), x = std::cos(a), y = std::sin(a);
        if (!r.waves.empty() && std::abs(std::remainder(a - r.waves.back().door, tau)) < r.waves.back().half + .2f) continue;
        puff(fx, c.x + 80 * x, c.y + 80 * y, 330 * x, 330 * y, 74, .7f, 0, true);
        if (i % 2) spire(fx, c.x + 175 * x, c.y + 175 * y, 58, .5f, .4f);
    }
    fx.jolt(.5f);
}

void ray(Fx &fx, const Cue &c, const Run &) {
    const float a = std::atan2(c.dy, c.dx);
    shine(fx, c.x + 40 * c.dx, c.y + 40 * c.dy, 190, .4f);
    for (int i = 0, n = fx.some(6); i < n; ++i) {
        const float b = a + (i % 2 ? 1.f : -1.f) * fx.roll(.35f, .9f), v = fx.roll(230, 420);
        puff(fx, c.x + 50 * c.dx, c.y + 50 * c.dy, v * std::cos(b), v * std::sin(b), 58, .55f, .05f * float(i));
    }
    for (int i = 1; i < 5; ++i) // The ground freezes and splits beneath it.
        fx.add({.style = Style::Frost, .cell = pick(fx, split, 2), .x = c.x + 130 * float(i) * c.dx, .y = c.y + 130 * float(i) * c.dy + 8, .size = 104,
                .turn = a * RAD2DEG, .span = .8f, .wait = .05f * float(i), .ground = true, .flip = i % 2 == 0});
}

void blast(Fx &fx, const Cue &c, const Run &) {
    if (c.size < 50 || fx.count() > 330) return;
    fx.add({.style = Style::Frost, .cell = pick(fx, split, 2), .x = c.x, .y = c.y + 6, .size = std::min(150.f, c.size * 1.5f), .span = 1.1f, .ground = true, .flip = fx.roll(0, 1) < .5f});
    debris(fx, c.x, c.y, fx.roll(0, tau), 150);
}

// It beats its wings, sheds its hide, and spires close around it.
void broken(Fx &fx, const Cue &c, const Run &) {
    fissure(fx, c.x, c.y + 60, 460, 1.5f);
    fx.add({.style = Style::Frost, .cell = seam, .x = c.x, .y = c.y + 60, .size = 460, .span = 1.3f, .wait = .2f, .fade = .8f, .ground = true, .glow = true});
    for (int i = 0, n = fx.some(26); i < n; ++i)
        debris(fx, c.x + fx.roll(-90, 90), c.y - fx.roll(0, 170), fx.roll(0, tau), fx.roll(120, 420), i < n / 2 ? 0 : fx.roll(.05f, .3f));
    for (int beat = 0; beat < 2; ++beat)
        for (int i = 0, n = fx.some(8); i < n; ++i) {
            const float to = i % 2 ? 1.f : -1.f, v = fx.roll(260, 520);
            puff(fx, c.x + to * fx.roll(60, 130), c.y + fx.roll(40, 110), to * v, fx.roll(-30, 90), fx.roll(70, 100), .7f, .55f * float(beat), true);
        }
    for (int i = 0; i < 8; ++i) {
        const float a = tau * (float(i) + .5f) / 8;
        spire(fx, c.x + 142 * std::cos(a), c.y + 66 + 70 * std::sin(a), fx.roll(58, 76), 1.25f - .03f * float(i), .1f + .04f * float(i));
    }
    shine(fx, c.x, c.y - 90, 380, .6f);
    fx.jolt(1);
}

// The ice takes it back: spires climb around the body and light leaks from the cracks. Then all of it bursts,
// the wings are torn away, and the skull drops into the crater.
void fall(Fx &fx, const Cue &c, const Run &r) {
    constexpr float end = Fx::dying;
    const float to = c.dx < 0 ? -1.f : 1.f, ground = c.y + 85;
    fissure(fx, c.x, ground, 420, 1.75f);
    fx.add({.style = Style::Frost, .cell = seam, .x = c.x, .y = ground, .size = 420, .span = 1.2f, .wait = .25f, .fade = .4f, .ground = true, .glow = true});
    for (int i = 0; i < 11; ++i) {
        const float k = float(i) / 10 * 2 - 1, near = std::sqrt(1 - .8f * k * k);
        spire(fx, c.x + 190 * k, ground + 42 * near - 14 * float(i % 3), 70 + 62 * near - 13 * float(i % 3), end + .25f - .055f * float(i), .06f + .055f * float(i));
    }
    for (int i = 0, n = fx.some(9); i < n; ++i) {
        debris(fx, c.x + fx.roll(-110, 110), c.y - fx.roll(0, 200), fx.roll(0, tau), 120, .1f * float(i));
        if (i % 3 == 0) shine(fx, c.x + fx.roll(-90, 90), c.y - fx.roll(0, 180), 130, .3f, .1f * float(i));
    }
    shine(fx, c.x, c.y - 60, 640, .5f, end);
    for (int i = 0, n = fx.some(28); i < n; ++i)
        debris(fx, c.x + fx.roll(-90, 90), c.y - fx.roll(0, 180), tau * float(i) / float(n), fx.roll(240, 640), end + fx.roll(0, .08f));
    for (int i = 0, n = fx.some(10); i < n; ++i) {
        const float a = tau * float(i) / float(n), v = fx.roll(260, 420);
        puff(fx, c.x + 60 * std::cos(a), ground + 30 * std::sin(a), v * std::cos(a), v * .5f * std::sin(a), fx.roll(90, 130), .95f, end, true);
    }
    for (float way : {-1.f, 1.f})
        fx.add({.style = Style::Frost, .cell = wing, .x = c.x + way * 90, .y = c.y - 110, .size = 230, .vx = way * 230, .vy = -190, .drag = .7f, .lift = 640,
                .turn = -way * 10, .spin = way * 75, .span = .98f, .wait = end, .fade = .25f, .flip = way < 0});
    // It falls for .5 s, strikes, and stays, on the side away from the hero.
    const float x = c.x + (r.player.x > c.x ? -70.f : 70.f), high = 215, drop = .5f;
    fx.add({.style = Style::Frost, .cell = skull, .x = x - to * 40, .y = ground - 20 - high, .size = 250, .vx = to * 80, .lift = 2 * high / (drop * drop), .turn = -to * 26, .spin = to * 52,
            .span = drop, .wait = end, .fade = 0, .flip = to < 0});
    fx.add({.style = Style::Frost, .cell = skull, .x = x, .y = ground - 20, .size = 250, .span = 1.3f, .wait = end + drop, .fade = .3f, .flip = to < 0});
    fissure(fx, x, ground + 10, 300, 1, end + drop);
    for (int i = 0; i < 6; ++i)
        puff(fx, x, ground + 20, (i % 2 ? 1.f : -1.f) * fx.roll(150, 330), fx.roll(-20, 60), 80, .6f, end + drop, true);
    shine(fx, x + to * 14, ground - 42, 96, .8f, end + drop + .05f); // The last light in the eye.
}

// Cold sinks from its body, and now and then an icicle breaks off the jaw.
void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    if (e.veil > 0 || e.hop > 0) return;
    if (fx.often(3.2f, dt)) puff(fx, e.x + fx.roll(-110, 110), e.y + fx.roll(70, 110), fx.roll(-40, 40), 12, fx.roll(60, 84), 1.3f, 0, true);
    if (fx.often(1.1f, dt))
        fx.add({.style = Style::Frost, .cell = pick(fx, chip, 4), .x = e.x + (e.faceLeft ? -1.f : 1.f) * fx.roll(110, 170), .y = e.y - 120, .size = 26, .lift = 760, .turn = 90, .span = .72f, .fade = .15f});
}
} // namespace

const Manner frostManner{.tell = tell, .blow = blow, .wave = wave, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
