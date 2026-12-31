// Release animations in the local axis of the primary shot, anchored at launch.
#include "Run.hpp"
#include <raylib.h>
#include <cmath>

namespace arena {
namespace {
struct Release {
    const Cue &c;
    float t;
    Vector2 at(float along, float across) const {
        return {std::round(c.x + along * c.dx - across * c.dy),
                std::round(c.y + along * c.dy + across * c.dx)};
    }
};

void bowWind(const Release &a, bool fox, bool triple) {
    const float t = a.t, fade = 1 - t;
    const Color leaf = fox ? Color{70, 201, 255, 255} : Color{68, 238, 137, 255};
    const Color glint = fox ? Color{214, 255, 255, 255} : Color{241, 255, 151, 255};
    // Two vanes of compressed air peel away from the string.
    for (float side : {-1.f, 1.f}) {
        const float x = 35 + 49 * t, y = side * (6 + 17 * t);
        const Vector2 crease = a.at(x + 10, y);
        DrawLineEx(a.at(x - 12, y * 1.4f), crease, 3 * fade, Fade(leaf, fade));
        DrawLineEx(crease, a.at(x + 24, y * .45f), 2, Fade(glint, fade));
        for (int i = 0; i < 3; ++i) {
            const float k = float(i);
            const float u = 34 + k * 9 + t * (26 + k * 7);
            const float v = side * (7 + (32 - 9 * k) * t);
            const float tilt = std::sin(8 * t + k * 2 + side);
            const Vector2 end = a.at(u + 6, v + tilt * 4);
            DrawLineEx(a.at(u - 3, v), end, 4 * fade, Fade(leaf, fade));
            DrawLineEx(a.at(u, v), end, 1.5f, Fade(glint, fade));
        }
    }
    // The two outer arrows actually leave at +/- 0.15 radians.
    const int spread = triple ? 1 : 0;
    for (int i = -spread; i <= spread; ++i) {
        const float slope = float(i) * .151f, x = 33 + 66 * t;
        DrawLineEx(a.at(x, slope * x), a.at(x + 27, slope * (x + 27)), 3 * fade,
                   Fade(a.c.burning && !fox ? GOLD : glint, fade * fade));
    }
}

void fireSeal(const Release &a, bool demon) {
    const float t = a.t, fade = 1 - t;
    const Color flame = demon ? Color{197, 84, 255, 255} : Color{255, 110, 32, 255};
    const Color core = demon ? Color{255, 191, 248, 255} : Color{255, 236, 116, 255};
    const float x = 47 + 17 * t, radius = (a.c.burning ? 24.f : 19.f) + 10 * t;
    // A foreshortened casting seal. Leave its centre clear for the projectile.
    auto onSeal = [&](float angle, float scale) {
        return a.at(x + radius * .6f * scale * std::cos(angle), radius * scale * std::sin(angle));
    };
    for (int i = 0; i < 6; ++i) {
        const float angle = float(i) * PI / 3 + t * 1.6f;
        const Vector2 node = onSeal(angle, 1);
        DrawLineEx(node, onSeal(angle + PI / 3, 1), 2, Fade(flame, fade));
        DrawLineEx(node, onSeal(angle + 2 * PI / 3, 1), 1.5f, Fade(core, .74f * fade));
        DrawRectangle(int(node.x) - 2, int(node.y) - 2, 4, 4, Fade(core, fade));
        // Shed embers in the firing direction, then lift in world space.
        Vector2 spark = onSeal(angle, 1.2f);
        const float travel = (i % 2 ? 22.f : 40.f) * t;
        spark.x += travel * a.c.dx;
        spark.y += travel * a.c.dy - 20 * t * t;
        DrawLineEx(spark, {spark.x - 3 * a.c.dx, spark.y - 3 * a.c.dy + 7 * t}, 3, Fade(flame, fade));
        DrawRectangle(int(spark.x), int(spark.y), 2, 2, Fade(core, fade));
    }
}
} // namespace

void rangerMagic(const Cue &c, float age, const Run &r) {
    if (age < 0 || age >= .32f) return;
    const Release release{c, age / .32f};
    if (c.card == 0) bowWind(release, r.shifted(), r.evolved(0));
    if (c.card == 2) fireSeal(release, r.shifted());
}
} // namespace arena
