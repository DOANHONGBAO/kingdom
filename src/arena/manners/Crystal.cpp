// The Crystal Slime King: slime that slaps, stretches and swallows, the dead inside it, and a crown that outlives the king.
#include "../Manner.hpp"
#include <cmath>

namespace arena {
namespace {
constexpr float pi = 3.1415927f, tau = 2 * pi;
constexpr Rectangle splat{0, 0, 96, 64}, rope{0, 64, 40, 80}, hand{200, 64, 48, 64}, glob{0, 144, 24, 24}, bubble{0, 168, 24, 24}, gem{96, 144, 24, 24},
    cluster{192, 144, 64, 64}, crown{0, 208, 64, 56}, skull{64, 208, 56, 64}, light{128, 208, 64, 64};

Rectangle pick(Fx &fx, Rectangle cell, int n) {
    cell.x += cell.width * float(int(fx.roll(0, float(n) - .01f)));
    return cell;
}
// Slapped slime. It spreads fast, then the rest of its life it sinks in.
void puddle(Fx &fx, float x, float y, float size, float span, float wait = 0) {
    fx.add({.style = Style::Crystal, .cell = splat, .frames = 5, .x = x, .y = y, .size = size, .span = span, .wait = wait, .fade = .3f, .ground = true, .flip = fx.roll(0, 1) < .5f});
}
// Lumps and broken crystal thrown at angle a. They fall back.
void debris(Fx &fx, float x, float y, float a, float speed, float wait = 0) {
    const bool stone = fx.roll(0, 1) < .45f;
    fx.add({.style = Style::Crystal, .cell = pick(fx, stone ? gem : glob, 4), .x = x, .y = y, .size = fx.roll(28, stone ? 44.f : 52.f), .grow = stone ? 1.f : .6f,
            .vx = speed * std::cos(a), .vy = speed * .6f * std::sin(a) - fx.roll(150, 330), .drag = .7f, .lift = 950,
            .turn = fx.roll(0, 360), .spin = stone ? fx.roll(-380, 380) : fx.roll(-90, 90), .span = fx.roll(.5f, .75f), .wait = wait, .fade = .2f});
}
// Something that stands on the ground at y: its foot is there whatever its size.
void rise(Fx &fx, Rectangle cell, float x, float y, float size, float span, float wait = 0) {
    fx.add({.style = Style::Crystal, .cell = cell, .frames = 5, .x = x, .y = y - size * (cell.height / cell.width * .5f - .14f), .size = size, .span = span, .wait = wait, .fade = .12f,
            .flip = fx.roll(0, 1) < .5f});
}
void boil(Fx &fx, float x, float y, float size, float wait = 0) {
    fx.add({.style = Style::Crystal, .cell = bubble, .frames = 4, .x = x, .y = y, .size = size, .vy = -22, .span = fx.roll(.45f, .7f), .wait = wait, .fade = .1f});
}
void shine(Fx &fx, float x, float y, float size, float span, float wait = 0) {
    fx.add({.style = Style::Crystal, .cell = light, .x = x, .y = y, .size = size, .grow = .4f, .span = span, .wait = wait, .fade = .6f, .glow = true});
}

// Its slime is pulled up in ropes that tear, and the crystals on its back light up.
void tell(Fx &fx, const Cue &c, const Run &) {
    for (int i = 0, n = fx.some(c.minor ? 2 : 5); i < n; ++i) {
        const float k = n > 1 ? float(i) / float(n - 1) * 2 - 1 : 0;
        rise(fx, rope, c.x + 128 * k + fx.roll(-8, 8), c.y + 74 + 26 * (1 - k * k), fx.roll(54, 70), c.minor ? .5f : fx.roll(.5f, .65f), .03f * float(i));
    }
    for (float way : {-1.f, 1.f}) shine(fx, c.x + way * 92, c.y - 18, c.minor ? 70 : 110, .45f, .1f);
    for (int i = 0, n = fx.some(4); i < n; ++i) boil(fx, c.x + fx.roll(-90, 90), c.y + fx.roll(40, 85), fx.roll(26, 42), .07f * float(i));
}

// The belly lands: slime bursts out from under it on all sides.
void blow(Fx &fx, const Cue &c, const Run &) {
    puddle(fx, c.x, c.y + 40, c.size * 1.75f, 1.3f);
    const float from = fx.roll(0, tau);
    for (int i = 0; i < 5; ++i) {
        const float a = from + tau * float(i) / 5;
        puddle(fx, c.x + c.size * .85f * std::cos(a), c.y + 20 + c.size * .75f * std::sin(a), fx.roll(74, 110), fx.roll(1, 1.4f), .1f);
    }
    for (int i = 0, n = fx.some(16); i < n; ++i) {
        const float a = from + tau * float(i) / float(n);
        debris(fx, c.x + 70 * std::cos(a), c.y + 40 + 40 * std::sin(a), a, fx.roll(200, 420));
    }
}

// Crystals tear up behind the wave, but none stands in the gap that saves the hero.
void wave(Fx &fx, const Cue &c, const Run &r) {
    puddle(fx, c.x, c.y + 40, 330, 1.1f);
    for (int i = 0, n = fx.some(10); i < n; ++i) {
        const float a = tau * (float(i) + fx.roll(-.2f, .2f)) / float(n), x = std::cos(a), y = std::sin(a);
        if (!r.waves.empty() && std::abs(std::remainder(a - r.waves.back().door, tau)) < r.waves.back().half + .2f) continue;
        if (i % 2) rise(fx, cluster, c.x + 165 * x, c.y + 20 + 165 * y, 82, .5f, .4f);
        else puddle(fx, c.x + 215 * x, c.y + 215 * y, 96, .9f, .55f);
        debris(fx, c.x + 70 * x, c.y + 70 * y, a, 330);
    }
    fx.jolt(.5f);
}

void ray(Fx &fx, const Cue &c, const Run &) {
    const float a = std::atan2(c.dy, c.dx);
    shine(fx, c.x + 40 * c.dx, c.y + 40 * c.dy, 200, .4f);
    for (int i = 0, n = fx.some(6); i < n; ++i) debris(fx, c.x + 40 * c.dx, c.y + 40 * c.dy, a + (i % 2 ? 1.f : -1.f) * fx.roll(.4f, 1.1f), fx.roll(200, 380));
    for (int i = 1; i < 5; ++i) puddle(fx, c.x + 125 * float(i) * c.dx, c.y + 125 * float(i) * c.dy + 8, 78, .9f, .05f * float(i));
}

void blast(Fx &fx, const Cue &c, const Run &) {
    if (c.size < 50 || fx.count() > 330) return;
    puddle(fx, c.x, c.y + 6, std::min(170.f, c.size * 1.7f), 1.2f);
    debris(fx, c.x, c.y, fx.roll(0, tau), 140);
}

// Its skin splits: crystals burst out around it, and the dead inside reach for a way out.
void broken(Fx &fx, const Cue &c, const Run &) {
    puddle(fx, c.x, c.y + 60, 430, 1.9f);
    for (int i = 0; i < 9; ++i) { // On his sides and before him, so that his face stays free.
        const float a = pi * (float(i) / 8 * 1.16f - .08f), x = c.x + 138 * std::cos(a), y = c.y + 66 + 62 * std::sin(a);
        if (i % 2 == 0) rise(fx, cluster, x, y, fx.roll(78, 100), 1.3f, .05f + .03f * float(i));
        else rise(fx, hand, x, y - 4, fx.roll(68, 82), 1.05f, .25f + .04f * float(i));
    }
    for (int i = 0, n = fx.some(24); i < n; ++i)
        debris(fx, c.x + fx.roll(-80, 80), c.y - fx.roll(0, 90), tau * float(i) / float(n), fx.roll(160, 460), i % 2 ? 0 : .1f);
    for (int i = 0, n = fx.some(8); i < n; ++i) boil(fx, c.x + fx.roll(-140, 140), c.y + fx.roll(50, 120), fx.roll(30, 52), .15f * float(i));
    shine(fx, c.x, c.y - 30, 360, .55f);
    fx.jolt(1);
}

// He boils over and the dead drag at him. Then the slime bursts, and the crown and the skull come down in what is left.
void fall(Fx &fx, const Cue &c, const Run &r) {
    constexpr float end = Fx::dying;
    const float ground = c.y + 72, away = r.player.x > c.x ? -1.f : 1.f;
    puddle(fx, c.x, ground, 400, 1.5f);
    for (int i = 0; i < 9; ++i) {
        const float k = float(i) / 8 * 2 - 1;
        rise(fx, i % 2 ? hand : rope, c.x + 150 * k, ground + 46 * std::sqrt(1 - .8f * k * k), fx.roll(74, 92), fx.roll(.8f, .95f), .04f * float((i * 4) % 9));
    }
    for (int i = 0; i < 4; ++i) { // Crystals break through his own body.
        const float k = float(i) / 3 * 2 - 1;
        rise(fx, cluster, c.x + 98 * k, c.y + 34 + 32 * (1 - k * k), 104 - 22 * (1 - k * k), end - .15f * float(i), .15f + .15f * float(i));
        shine(fx, c.x + 98 * k, c.y, 150, .35f, .15f + .15f * float(i));
    }
    for (int i = 0, n = fx.some(14); i < n; ++i) boil(fx, c.x + fx.roll(-130, 130), c.y + fx.roll(-30, 110), fx.roll(30, 60), .07f * float(i));

    shine(fx, c.x, c.y - 20, 560, .45f, end);
    puddle(fx, c.x, ground, 480, 1.5f, end);
    for (int i = 0, n = fx.some(30); i < n; ++i)
        debris(fx, c.x + fx.roll(-80, 80), c.y - fx.roll(-20, 90), tau * float(i) / float(n), fx.roll(220, 620), end + fx.roll(0, .08f));
    for (int i = 0, n = fx.some(9); i < n; ++i) {
        const float a = tau * (float(i) + fx.roll(-.3f, .3f)) / float(n);
        puddle(fx, c.x + 250 * std::cos(a), ground + 150 * std::sin(a), fx.roll(80, 130), 1, end + fx.roll(.45f, .6f));
    }
    // Thrown up from height high at speed up, the crown is back on the ground after air seconds. One bounce, then it lies.
    constexpr float air = .62f, high = 150, up = 430, hop = .2f;
    const float x = c.x + away * 92, y = ground + 14;
    fx.add({.style = Style::Crystal, .cell = crown, .x = c.x, .y = y - high, .size = 122, .vx = away * 80 / air, .vy = -up, .lift = 2 * (high + up * air) / (air * air),
            .turn = -away * 20, .spin = away * 580, .span = air, .wait = end, .fade = 0});
    fx.add({.style = Style::Crystal, .cell = crown, .x = c.x + away * 80, .y = y, .size = 122, .vx = away * 60, .vy = -170, .lift = 2 * 170 / hop, .turn = -away * 20, .spin = away * 160, .span = hop, .wait = end + air, .fade = 0});
    fx.add({.style = Style::Crystal, .cell = crown, .x = x, .y = y, .size = 122, .turn = away * 12, .span = 1, .wait = end + air + hop, .fade = .25f});
    puddle(fx, x, y + 34, 170, 1.4f, end + air);
    fx.add({.style = Style::Crystal, .cell = skull, .x = c.x - away * 22, .y = ground - 70, .size = 108, .vy = 60 / .3f, .turn = away * -14, .span = .3f, .wait = end, .fade = 0});
    fx.add({.style = Style::Crystal, .cell = skull, .x = c.x - away * 22, .y = ground - 10, .size = 108, .vy = 7, .turn = away * -14, .span = 1.6f, .wait = end + .3f, .fade = .3f});
    for (int i = 0; i < 5; ++i) debris(fx, x, y, fx.roll(0, tau), 170, end + air);
}

// It leaves slime behind, and the slime never rests.
void live(Fx &fx, const Enemy &e, const Run &, float dt) {
    if (e.veil > 0 || e.hop > 0) return;
    if (fx.often(2.2f, dt)) puddle(fx, e.x + fx.roll(-60, 60), e.y + fx.roll(62, 80), fx.roll(84, 124), 2.2f);
    if (fx.often(2.4f, dt)) boil(fx, e.x + fx.roll(-90, 90), e.y + fx.roll(30, 78), fx.roll(20, 34));
}
} // namespace

const Manner crystalManner{.tell = tell, .blow = blow, .wave = wave, .ray = ray, .blast = blast, .broken = broken, .fall = fall, .live = live};
} // namespace arena
