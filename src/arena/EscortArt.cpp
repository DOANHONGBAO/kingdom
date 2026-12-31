// Signs of the heralds and shield bearers. Gold marks a call, red bodies are in a frenzy, and pale blue plates
// show which side a shield covers and how much of it is left. None of them looks like a warning on the ground.
// The red line of a foe that blinks is one, and is drawn here as well.
#include "arena/Art.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
void Art::escortGround(const Run &r, float t) const {
    for (const auto &e : r.enemies) {
        if (e.hp <= 0) continue;
        if (e.slash > 0) { // The line that the blade will follow, in the red of every warning.
            const float k = 1 - e.slash / Enemy::slashTime, turn = std::atan2(e.heading.y, e.heading.x) * RAD2DEG, wide = 2 * e.slashHalf();
            DrawRectanglePro({e.x, e.y, e.slashReach(), wide}, {0, wide / 2}, turn, Fade(rgb(0xff3b37), .32f));
            DrawRectanglePro({e.x, e.y, e.slashReach() * k, wide}, {0, wide / 2}, turn, Fade(rgb(0xff6650), .38f));
            for (int side : {-1, 1})
                DrawRectanglePro({e.x, e.y, e.slashReach(), 3}, {0, 1.5f + float(side) * (wide / 2 - 1.5f)}, turn, rgb(0xff6650));
        }
        if (r.raging(e)) {
            DrawCircleGradient(int(e.x), int(e.y + 24), e.radius * 1.9f, Fade(rgb(0xff2a1c), .5f * std::min(1.f, e.fervor * 2)), BLANK);
            continue;
        }
        if (r.escort(e) != Trait::Herald) continue;
        const float wide = r.fervorRange();
        if (e.tell > 0) { // Notes of the call gather around it.
            const float k = 1 - e.tell / e.tellSpan;
            for (int i = 0; i < 20; ++i)
                DrawRing({e.x, e.y}, wide - 3, wide, float(i) * 18 + t * 25, float(i) * 18 + 8 + t * 25, 3, Fade(rgb(0xffcf5a), .25f + .5f * k));
            DrawRing({e.x, e.y}, 34 + 10 * k, 38 + 10 * k, -90, -90 + 360 * k, 32, Fade(rgb(0xffe9a8), .9f));
        }
        if (e.shout > 0) { // Then it rolls over the field.
            const float k = 1 - e.shout / Enemy::shoutTime, far = wide * std::sqrt(k);
            DrawRing({e.x, e.y}, std::max(0.f, far - 16), far, 0, 360, 64, Fade(rgb(0xff5a2a), .55f * (1 - k)));
            DrawRing({e.x, e.y}, far, far + 4, 0, 360, 64, Fade(rgb(0xffe07a), .9f * (1 - k)));
        }
        // Red threads lead from the frenzied back to their herald.
        for (const auto &o : r.enemies)
            if (o.hp > 0 && r.raging(o) && o.patron == e.id) {
                const Vector2 from{e.x, e.y - 40}, to{o.x, o.y};
                DrawLineEx(from, to, 2, Fade(rgb(0xff4a34), .28f));
                const float k = std::fmod(t * 1.4f + float(o.id) * .37f, 1.f);
                DrawRectangle(int(from.x + (to.x - from.x) * k) - 2, int(from.y + (to.y - from.y) * k) - 2, 4, 4, Fade(rgb(0xffb46a), .8f));
            }
    }
}

// Over the body.
void Art::escortMarks(const Run &r, const Enemy &e, float t) const {
    if (e.trail > 0) { // One long cut, thin at both ends.
        const float k = e.trail / Enemy::trailTime, far = e.slashReach(), half = 1.35f * e.slashHalf() * k;
        const Vector2 n{-e.heading.y, e.heading.x};
        auto at = [&](float along, float off) { return Vector2{e.x + e.heading.x * along + n.x * off, e.y + e.heading.y * along + n.y * off}; };
        auto cut = [&](float wide, Color c) {
            DrawTriangle(at(0, 0), at(far * .6f, wide), at(far * .6f, -wide), c);
            DrawTriangle(at(far * 1.05f, 0), at(far * .6f, -wide), at(far * .6f, wide), c);
        };
        cut(half, Fade(rgb(0xb0184a), .85f * k));
        cut(half * .62f, Fade(rgb(0xff6a9a), k));
        cut(half * .28f, Fade(WHITE, k));
    }
    if (r.raging(e)) // Two arrowheads climb beside it.
        for (int side : {-1, 1}) {
            const float k = std::fmod(t * 1.6f + (side > 0 ? .5f : 0) + float(e.id) * .13f, 1.f);
            const float x = std::round(e.x + float(side) * (e.radius + 5)), y = std::round(e.y + 14 - 44 * k);
            DrawTriangle({x, y - 8}, {x - 7, y + 4}, {x + 7, y + 4}, Fade(rgb(0x3a0610), 1 - k));
            DrawTriangle({x, y - 5}, {x - 4, y + 2}, {x + 4, y + 2}, Fade(rgb(0xff6a3a), 1 - k));
        }
    if (e.bulwark <= 0) return;
    constexpr int plates = 5;
    const int whole = std::clamp(int(std::ceil(float(plates) * e.bulwark / e.maxBulwark)), 1, plates);
    const float span = 2 * Enemy::shieldArc * RAD2DEG / float(plates), from = (e.facing - Enemy::shieldArc) * RAD2DEG;
    const float inner = e.radius + Enemy::shieldReach - 1, push = e.clang > 0 ? -3.f : 0.f;
    for (int i = 0; i < plates; ++i) {
        // They break from both ends towards the middle.
        const int order = i % 2 ? plates / 2 + (i + 1) / 2 : plates / 2 - i / 2;
        const float a = from + span * float(order) + 2, b = from + span * float(order + 1) - 2;
        if (i >= whole) {
            DrawRing({e.x, e.y}, inner + 2, inner + 4, a, b, 6, Fade(rgb(0x8fb4d8), .3f));
            continue;
        }
        DrawRing({e.x, e.y}, inner + push - 2, inner + push + 8, a - 1, b + 1, 6, Fade(rgb(0x16233c), .82f));
        DrawRing({e.x, e.y}, inner + push, inner + push + 6, a, b, 6, e.clang > 0 ? WHITE : rgb(0x8cc4f4));
        DrawRing({e.x, e.y}, inner + push + 4, inner + push + 6, a, b, 6, rgb(0xe4f6ff));
    }
}
} // namespace arena
