#include "Run.hpp"
#include <raylib.h>
#include <algorithm>
#include <cmath>

namespace arena {
namespace {
// Work in the attack's local basis. Snap the little glints to the sprite grid.
struct Sweep {
    Vector2 center;
    float angle, reach;

    Vector2 at(float turn, float fraction) const {
        const float a = angle + turn;
        return {center.x + reach * fraction * std::cos(a), center.y + reach * fraction * std::sin(a)};
    }
};

void gleam(Vector2 p, int n, Color color, float alpha) {
    const int x = 2 * int(std::round(p.x / 2)), y = 2 * int(std::round(p.y / 2));
    DrawRectangle(x - n, y - 1, n * 2, 2, Fade(color, alpha));
    DrawRectangle(x - 1, y - n, 2, n * 2, Fade(color, alpha));
    DrawRectangle(x - 2, y - 2, 4, 4, Fade(WHITE, alpha));
}

void dawn(const Sweep &s, float half, float t, bool gold) {
    // Short rays light in succession behind the existing sweeping crescent.
    const Color light = gold ? Color{255, 208, 69, 255} : Color{85, 240, 255, 255};
    for (int i = -2; i <= 2; ++i) {
        const float a = half * i * .38f;
        const float u = (t - .07f * (i + 2)) * 1.42f;
        if (u < 0 || u >= 1) continue;
        const float end = .63f + .34f * u;
        const Vector2 tip = s.at(a, end);
        const float fade = 1 - u;
        DrawLineEx(s.at(a, end - .21f * fade), tip, 4, Fade(light, .7f * fade));
        gleam(tip, (i == 0 ? 10 : 6), light, fade);
    }
}

void twinBlades(const Sweep &s, float t, bool critical) {
    // Two cuts cross just inside the hit radius. Only a critical strike leaves a gold star.
    const Color edge = critical ? Color{255, 114, 181, 255} : Color{191, 117, 255, 255};
    for (int side : {-1, 1}) {
        const float u = (t - (side > 0 ? .18f : 0.f)) * 1.25f;
        if (u < 0 || u >= 1) continue;
        const float head = std::min(1.f, u * 2.6f), tail = std::max(0.f, (u - .3f) * 1.42f);
        const auto point = [&](float k) { return s.at(side * (.48f - .96f * k), .52f + .43f * k); };
        DrawLineEx(point(tail), point(head), 7, Fade(edge, .72f * (1 - u)));
        DrawLineEx(point(tail), point(head), 2, Fade(WHITE, 1 - u));
    }
    if (critical && t > .29f) gleam(s.at(0, .735f), 11, GOLD, (1 - t) * 1.4f);
}

void thunder(const Sweep &s, float half, float t) {
    // Branching, stationary fractures. Keep gaps open to see incoming shots.
    const Color ice{79, 198, 255, 255};
    for (int i = 0; i < 6; ++i) {
        const float a = half * (i - 2.5f) / 3;
        const float bend = (i % 2 ? 1 : -1) * std::min(.12f, half * .11f);
        const float u = t - .035f * (i % 3);
        if (u <= 0) continue;
        const float alpha = std::min(1.f, 1.7f * (1 - t));
        const auto bolt = [&](Vector2 p, Vector2 q) {
            DrawLineEx(p, q, 5, Fade(ice, .74f * alpha));
            DrawLineEx(p, q, 2, Fade(WHITE, alpha));
        };
        const auto elbow = s.at(a + bend, .65f);
        bolt(s.at(a, .39f), elbow);
        if (u > .09f) {
            bolt(elbow, s.at(a - bend, .73f));
            bolt(elbow, s.at(a + bend * 1.45f, .83f));
        }
        if (u > .17f) {
            const auto tip = s.at(a, .96f - .045f * (i % 3));
            bolt(s.at(a - bend, .73f), tip);
            if (u < .44f) gleam(tip, 5, ice, alpha);
        }
    }
}
} // namespace

void meleeFlair(const Cue &c, float age, const Run &r) {
    if (age < 0 || age >= .32f || (c.type != Cue::Slash && c.type != Cue::Stab)) return;
    const float t = age / .32f;
    const float half = c.arc > 0 ? c.arc : PI;
    const Sweep swing{{r.player.x, r.player.y}, std::atan2(c.dy, c.dx), c.size};
    switch (r.hero) {
    case 1: dawn(swing, half, t, c.burning); break;
    case 3: twinBlades(swing, t, c.burning); break;
    case 4: thunder(swing, half, t); break;
    }
}
} // namespace arena
