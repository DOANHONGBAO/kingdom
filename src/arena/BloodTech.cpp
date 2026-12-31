#include "Run.hpp"
#include <raylib.h>
#include <algorithm>
#include <cmath>

namespace arena {
namespace {
// Keep the marks on the same two-pixel grid as the hero sprites.
void pixel(Vector2 p, int x, int y, int w, int h, Color color) {
    DrawRectangle(int(std::round(p.x)) + x * 2, int(std::round(p.y)) + y * 2, w * 2, h * 2, color);
}

void siphon(const Cue &c, float age, const Run &r) {
    const float t = age / .32f;
    const float heading = std::atan2(c.dy, c.dx);
    const float half = c.arc > 0 ? c.arc : PI;
    const float rage = 1.f - r.player.hp / std::max(1.f, r.player.maxHp);
    // A little flock peels away from the scythe's edge and folds back into the count.
    // The angular sweep stays inside the actual attack even for a narrow cut.
    for (int i = 0; i < 5; ++i) {
        const float u = (t + .12f - .035f * float(i)) / .98f;
        if (u <= 0 || u >= 1) continue;
        const float alpha = std::min({1.f, u * 9.f, (1 - u) * 4.f});
        const float theta = heading + half * (.37f * float(i - 2) + .23f * (u - .5f));
        const float radius = c.size * (.87f - .68f * u * u);
        const Vector2 p{c.x + radius * std::cos(theta), c.y + radius * std::sin(theta)};
        const Color wine = Fade({54, 8, 49, 255}, alpha);
        const Color ruby = Fade({255, 41, 98, 255}, alpha);
        const Color glint = Fade({255, 205, 200, 255}, alpha);
        if (i % 2 == 0) {
            const int wing = int(std::round(1.5f * std::sin(u * 13 + float(i))));
            for (int side : {-1, 1}) {
                pixel(p, side < 0 ? -5 : 2, wing - 1, 3, 2, wine);
                pixel(p, side < 0 ? -4 : 1, wing, 3, 1, ruby);
                pixel(p, side < 0 ? -3 : 1, 0, 2, 2, wine);
                pixel(p, side < 0 ? -3 : 1, 0, 2, 1, ruby);
            }
        }
        pixel(p, -1, -1, 3, 3, wine);
        pixel(p, 0, -1, 1, 4, ruby);
        pixel(p, -1, 0, 3, 1, ruby);
        pixel(p, 0, 0, 1, 1, glint);
        if (rage > .4f) pixel(p, 1, -3, 1, 1, ruby);
    }
}

void discharge(const Cue &c, float age) {
    const float u = age / (c.minor ? .16f : .29f);
    if (u >= 1) return;
    const float scale = c.minor ? .53f : 1.f;
    auto point = [&](float ahead, float across) {
        return Vector2{c.x + scale * (c.dx * ahead - c.dy * across),
                       c.y + scale * (c.dy * ahead + c.dx * across)};
    };
    const Color copper = Fade({255, 170, 52, 255}, 1 - u);
    const Color plasma = Fade({24, 250, 221, 255}, 1 - u * u);
    const Color hot = Fade({226, 255, 241, 255}, 1 - u);
    // Segmented induction coils propagate away from the muzzle. Leave the centre
    // open to keep the real projectile and incoming shots visible.
    for (int coil = 0; coil < (c.minor ? 1 : 2); ++coil) {
        const float x = 36 + 49 * u + 15 * float(coil);
        const float radius = (9 + 12 * u) * (coil ? .72f : 1.f);
        auto rim = [&](float a) { return point(x + radius * .44f * std::cos(a), radius * std::sin(a)); };
        for (int j = 0; j < 8; ++j) {
            const float angle = PI * .25f * float(j) + (coil ? -u : u) * 2;
            DrawLineEx(rim(angle), rim(angle + .57f), c.minor ? 1.5f : 2.6f, j % 4 ? plasma : copper);
        }
    }
    if (u < .38f)
        DrawLineEx(point(33, 0), point(33 + 31 * (1 - u / .38f), 0), 5 * scale, hot);
    if (!c.minor) {
        for (int side : {-1, 1}) {
            const float y = float(side) * (8 + 20 * u);
            DrawLineEx(point(41 + 22 * u, y), point(53 + 10 * u, y), 2, plasma);
            pixel(point(33 - 13 * u, y + 15 * u * u), -1, 0, 2, 1, copper);
        }
    }
}
} // namespace

void bloodTech(const Cue &c, float age, const Run &r) {
    if (age < 0 || age >= .32f) return;
    if (r.hero == 5 && c.type == Cue::Slash) siphon(c, age, r);
    if (r.hero == 6 && c.type == Cue::Shot) discharge(c, age);
}
} // namespace arena
