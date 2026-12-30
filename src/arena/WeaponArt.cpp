#include "Art.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace arena {
namespace {
constexpr float tau = 2 * std::numbers::pi_v<float>;

// A 17-pixel silhouette for both the armory and the small combat slot.
const std::vector<const char *> chakram{
    ".......###.......",
    "......#wP#.......",
    "....##wwP####....",
    "...#wwPPppVV##...",
    "..#wPPpV##vVpp#..",
    "..#wPp#...##vpP#.",
    ".#wPp#......#VP#.",
    "#wPp#...g...#vP#.",
    "#PPV#..gwg..#pPP#",
    ".#Pv#...g...#pPw#",
    ".#PV#......#pPw#.",
    ".#Ppv##...#pPw#..",
    "..#ppVv##VpPPw#..",
    "...##VVppPPww#...",
    "....####Pww##....",
    ".......#Pw#......",
    ".......###......."};
const std::vector<const char *> spear{
    "..............###",
    "............##ww#",
    "..........##wwgg#",
    ".........#wwggG#.",
    ".......#..#wgGG#.",
    "......#g##wgGG#..",
    "......#wg#wG##...",
    ".......#wCg#..g..",
    ".......#gcwg#....",
    "......#n##gg#....",
    "...###B#rr##.....",
    "..#roB#R#r#......",
    ".#rrB###.R#......",
    ".#nB#....#.......",
    "#wg#.............",
    "#g#..............",
    "##..............."};
const std::vector<const char *> lantern{
    "......#####......",
    ".....#gwGgg#.....",
    ".....#G#.#G#.....",
    ".....##ggg##.....",
    "....#gnnBBBG#....",
    "..##wgGGGGGgg##..",
    "..#GG#######GG#..",
    "...#g#vvoRv#g#...",
    "...#g#vrogR#g#...",
    "...#g#orggo#G#...",
    "...#g#ogwgo#G#...",
    "...#G#rgwor#G#...",
    "..#gg#######gg#..",
    "..##GGgggggGG##..",
    "....####g####....",
    ".......#r#.......",
    "........R........"};
const std::vector<const char *> frost{
    ".......#C#.......",
    "......#CwC#......",
    "..##..#cCc#..##..",
    "..#C##.#C#.##C#..",
    "..#wCc#cCc#cCw#..",
    "...#CcwCCCwcC#...",
    "....#cCwwwCc#....",
    ".###cCwwCwwCc###.",
    "#CwCCCwCcCwCCCwC#",
    ".###cCwwCwwCc###.",
    "....#cCwwwCc#....",
    "...#CcwCCCwcC#...",
    "..#wCc#cCc#cCw#..",
    "..#C##.#C#.##C#..",
    "..##..#cCc#..##..",
    "......#CwC#......",
    ".......#C#......."};

Vector2 offset(Vector2 p, float angle, float distance) {
    return {p.x + distance * std::cos(angle), p.y + distance * std::sin(angle)};
}
void glint(Vector2 p, float radius, Color color) {
    DrawRectangleRec({p.x - radius, p.y - 1, radius * 2, 2}, color);
    DrawRectangleRec({p.x - 1, p.y - radius, 2, radius * 2}, color);
}
void thunder(const WeaponFx &fx, Vector2 at, float t, float alpha) {
    const Vector2 from{fx.from.x, fx.from.y};
    const float angle = std::atan2(at.y - from.y, at.x - from.x);
    const float length = std::hypot(at.x - from.x, at.y - from.y);
    const auto gold = rgb(0xffb328);
    DrawLineEx(from, at, 2 * fx.radius * (1 - t), Fade(gold, .15f * alpha));
    DrawLineEx(from, at, fx.dash ? 10 : 7, Fade(gold, alpha));
    DrawLineEx(from, at, 3, Fade(WHITE, alpha));
    for (int side : {-1, 1}) {
        auto atBolt = [&](int i) {
            const float jump = i == 0 || i == 16 ? 0 : .5f + .45f * std::sin(i * 3.f + int(t * 8));
            return offset(offset(from, angle, length * i / 16), angle + side * tau / 4, fx.radius * jump);
        };
        auto prev = from;
        for (int i = 1; i <= 16; ++i) {
            auto next = atBolt(i);
            DrawLineEx(prev, next, 2, Fade(rgb(0xfff799), alpha));
            prev = next;
        }
        DrawLineEx(at, offset(at, angle + side * .45f, -36), 5, Fade(WHITE, alpha));
    }
    glint(at, 18 * (1 - t), Fade(WHITE, alpha));
}
} // namespace

void Art::weaponIcon(Weapon type, Vector2 at, float size) {
    const float pixel = size / 17;
    switch (type) {
    case Weapon::Chakram: stamp(chakram, at, pixel); break;
    case Weapon::Spear: stamp(spear, at, pixel); break;
    case Weapon::Lantern: stamp(lantern, at, pixel); break;
    case Weapon::Frost: stamp(frost, at, pixel); break;
    case Weapon::None: break;
    }
}

void Art::weaponEffects(const Run &r) const {
    for (const WeaponFx &fx : r.weaponFx) {
        if (fx.duration <= 0 || fx.remaining <= 0 || fx.type == Weapon::None) continue;
        const float t = std::clamp(1 - fx.remaining / fx.duration, 0.f, 1.f);
        const float alpha = std::min(1.f, (1 - t) * 2);
        const Vector2 at{fx.to.x, fx.to.y};
        if (fx.type == Weapon::Spear) {
            thunder(fx, at, t, alpha);
            continue;
        }
        if (fx.type == Weapon::Chakram) {
            const float radius = fx.radius * (.75f + .25f * std::sin(t * tau * .5f));
            const int blades = fx.dash ? 4 : 3;
            for (int i = 0; i < blades; ++i) {
                const float a = t * 360 + i * 360.f / blades;
                DrawRing(at, radius - 10, radius, a - 78, a, 24, Fade(rgb(0x9855ff), .62f * alpha));
                DrawRing(at, radius - 4, radius, a - 53, a, 18, Fade(rgb(0xe6c8ff), alpha));
                DrawRing(at, radius - 2, radius + 1, a - 28, a, 12, Fade(WHITE, alpha));
                glint(offset(at, a * tau / 360, radius), 9, Fade(WHITE, alpha));
            }
            continue;
        }
        const bool ice = fx.type == Weapon::Frost;
        const Color hue = ice ? rgb(0x68edff) : rgb(0xff7827);
        const Color light = ice ? rgb(0xe6ffff) : rgb(0xffec83);
        const float outer = fx.radius * (1 - .6f * (1 - t) * (1 - t));
        DrawCircleGradient(int(at.x), int(at.y), outer, Fade(hue, .35f * alpha), Fade(hue, 0));
        DrawRing(at, outer - 4, outer, 0, 360, 56, Fade(hue, .72f * alpha));
        const int count = fx.dash ? 18 : 12;
        for (int i = 0; i < count; ++i) {
            const float a = i * tau / count;
            const float reach = outer * (i % 2 ? .7f : 1.f);
            auto tip = offset(at, a, reach);
            if (ice) {
                const auto base = offset(at, a, reach * .55f);
                DrawLineEx(base, tip, 3, Fade(hue, alpha));
                const auto fork = offset(at, a, reach * .78f);
                for (int side : {-1, 1})
                    DrawLineEx(fork, offset(fork, a + side * .9f, 14), 3, Fade(light, alpha));
            } else {
                tip.y -= 35 * t;
                for (int j = 0; j < 4; ++j) {
                    const float w = 13 - j * 3;
                    DrawRectangleRec({tip.x - w / 2 + 3 * std::sin(i + j + t * 9), tip.y - j * 6.f, w, 8},
                                     Fade(j < 2 ? hue : light, alpha));
                }
            }
            glint(tip, 5, Fade(light, alpha));
        }
    }
}
} // namespace arena
