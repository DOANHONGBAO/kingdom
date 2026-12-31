// Dodges by reading the warnings a player sees. Used to check that fights can be won, and how hard they are.
#pragma once
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace pilot {
using namespace arena;
constexpr float circle = 2 * std::numbers::pi_v<float>;

struct Move {
    float dx{}, dy{};
    bool dash{};
};

// How bad it is to walk (vx, vy) for the next moments.
inline float danger(const Run &r, float vx, float vy, float reach) {
    const auto &p = r.player;
    float cost = 0;
    const Enemy *lord = r.boss();
    for (const auto &s : r.shots) { // Nearest pass within the next moments.
        if (!s.hostile) continue;
        const float x = s.x - p.x, y = s.y - p.y, u = s.vx - vx, v = s.vy - vy, uv = u * u + v * v;
        const float t = uv > 1 ? std::clamp(-(x * u + y * v) / uv, 0.f, .8f) : 0;
        const float room = std::hypot(x + u * t, y + v * t) - s.radius - p.radius;
        if (room < 9) cost += (room < 2 ? 190.f : 60.f) * (1.2f - t);
    }
    for (int i = 1; i <= 9; ++i) {
        const float t = .1f * float(i), k = 1.2f - t * .8f;
        const float x = std::clamp(p.x + vx * t, r.left + p.radius, r.right - p.radius);
        const float y = std::clamp(p.y + vy * t, r.top + p.radius, r.bottom - p.radius);
        for (const auto &w : r.warnings) {
            const float in = w.radius + p.radius + 8 - std::hypot(x - w.x, y - w.y);
            if (in > 0 && std::abs(w.remaining - t) < .06f) cost += 100 * k;
            else if (in > 0 && w.remaining > t) cost += (2 + in * .05f) / (1 + 2 * (w.remaining - t));
        }
        for (const auto &w : r.waves) {
            const float wx = x - w.x, wy = y - w.y;
            if (std::abs(std::hypot(wx, wy) - w.radius - w.speed * t) < Wave::edge + 16 &&
                std::abs(std::remainder(std::atan2(wy, wx) - w.door, circle)) > w.half - .05f)
                cost += 70 * k;
        }
        for (const auto &q : r.pools)
            if (std::hypot(x - q.x, y + 12 - q.y) < q.radius + 6) cost += 5;
        for (const auto &b : r.beams) {
            const float gone = std::max(0.f, t - std::max(0.f, b.warn) - (b.net ? std::max(0.f, b.hold) : 0.f));
            const float a = b.angle + b.spin * gone, c = std::cos(a), s = std::sin(a);
            Vec o{b.x, b.y};
            if (b.net) {
                const float ct = std::cos(b.spin * gone), st = std::sin(b.spin * gone), px = b.x - b.pivot.x, py = b.y - b.pivot.y;
                o = {b.pivot.x + px * ct - py * st, b.pivot.y + px * st + py * ct};
            }
            const float bx = x - o.x, by = y - o.y;
            if (bx * c + by * s > 0 && bx * c + by * s < b.reach && std::abs(by * c - bx * s) < b.half + p.radius + 12) cost += b.warn > t ? 6 : 90 * k;
        }
        for (const auto &e : r.enemies) {
            if (e.ward || e.veil > 0 || e.hop > 0 || e.tired > 0) continue;
            const float gap = std::hypot(e.x - x, e.y - y) - e.radius - p.radius;
            if (gap < 14) cost += 40 * k;
            if (e.cast > 0 || e.charge > 0) {
                const float ex = x - e.x, ey = y - e.y;
                const float along = ex * e.heading.x + ey * e.heading.y, off = std::abs(ey * e.heading.x - ex * e.heading.y);
                if (along > -20 && along < 520 && off < e.radius + p.radius + 8) cost += 25 * k;
            }
        }
    }
    const float x = p.x + vx * .6f, y = p.y + vy * .6f;
    if (!r.havens.empty()) {
        float best = 1e9f;
        for (const auto &h : r.havens)
            best = std::min(best, std::max(0.f, std::hypot(x - h.x, y - h.y) - h.radius * .7f));
        cost += best * .5f;
    } else {
        // Stay within reach of a stone, or else of the boss.
        float tx = p.x, ty = p.y, near = 1e9f;
        for (const auto &e : r.enemies)
            if (e.ward && std::hypot(e.x - p.x, e.y - p.y) < near) {
                near = std::hypot(e.x - p.x, e.y - p.y);
                tx = e.x;
                ty = e.y;
            }
        if (near > 1e8f && lord) {
            tx = lord->x;
            ty = lord->y;
        }
        if (near < 1e8f || lord) cost += .06f * std::abs(std::hypot(tx - x, ty - y) - reach);
        else if (!r.gems.empty()) { // Nobody to fight up close, so gather experience.
            float best = 1e9f;
            for (const auto &g : r.gems)
                best = std::min(best, std::hypot(g.x - x, g.y - y));
            cost += .03f * std::min(best, 900.f);
        }
    }
    const float edge = std::min({x - r.left, r.right - x, y - r.top, r.bottom - y});
    if (edge < 300) cost += (300 - edge) * .1f;
    return cost;
}

inline Move dodge(const Run &r) {
    const float reach = Run::melee(r.hero) ? 105.f : 230.f;
    Move best;
    float least = danger(r, 0, 0, reach);
    for (int i = 0; i < 16; ++i) {
        const float a = circle * float(i) / 16, c = std::cos(a), s = std::sin(a);
        const float cost = danger(r, c * r.player.speed, s * r.player.speed, reach);
        if (cost < least) {
            least = cost;
            best = {c, s};
        }
    }
    best.dash = least > 75 && r.player.dashCooldown == 0;
    return best;
}

// Worth of each card to the pilot.
constexpr int preference[] = {4, 0, 3, 3, 5, 1, 8, 7, 6, 5, 2, 6, 1, 4, 3, 4, 0, 4, 0, 4, 0,
                              4, 4, 4, 4, 5, 4, 5, 4, 5, 4, 5, 4};
inline int favorite(const Run &r) {
    int slot = 0;
    for (int i = 1; i < 3; ++i)
        if (preference[r.choices[i]] > preference[r.choices[slot]]) slot = i;
    return slot;
}
} // namespace pilot
