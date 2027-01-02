// What bosses put on the field, drawn by code: the closed arena, pools, waves, landing marks, helpers and the dark.
#include "arena/Art.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float tau = 6.2831853f;
Color hex(unsigned c) { return {(unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c, 255}; }
} // namespace

void Art::bossGround(const Run &r, float t) const {
    seaFloor(r,t);
    if (const auto &a = r.arena; a.radius > 0) { // Burning posts on a glowing line.
        DrawRing({a.x, a.y}, a.radius + 4, a.radius + 1700, 0, 360, 96, Fade(hex(0x120a1c), .5f));
        DrawRing({a.x, a.y}, a.radius, a.radius + 5, 0, 360, 96, Fade(hex(0xff6a4a), .75f + .2f * std::sin(t * 4)));
        for (int i = 0; i < 40; ++i) {
            const float turn = tau * float(i) / 40, x = a.x + (a.radius + 12) * std::cos(turn), y = a.y + (a.radius + 12) * std::sin(turn);
            const float tall = 13 + 5 * std::sin(t * 9 + float(i) * 2.3f);
            DrawRectangle(int(x) - 4, int(y) - 6, 8, 16, hex(0x2a1f38));
            DrawTriangle({x, y - 6 - tall}, {x - 6, y - 4}, {x + 6, y - 4}, hex(0xff7a3a));
            DrawTriangle({x, y - 5 - tall * .6f}, {x - 3, y - 4}, {x + 3, y - 4}, hex(0xffe08a));
        }
    }
    static constexpr unsigned deep[]{0, 0xc23a18, 0x4b2a78, 0x4a9ad8}, light[]{0, 0xffb347, 0x9be36a, 0xd9f6ff};
    for (const auto &p : r.pools) {
        const float fade = std::min({1.f, p.remaining * 1.5f, (p.duration - p.remaining) * 5});
        const Color low = hex(deep[p.kind]), high = hex(light[p.kind]);
        DrawEllipse(int(p.x), int(p.y), p.radius, p.radius * .86f, Fade(low, .5f * fade));
        DrawEllipse(int(p.x), int(p.y), p.radius * .8f, p.radius * .68f, Fade(high, .2f * fade));
        DrawEllipseLines(int(p.x), int(p.y), p.radius, p.radius * .86f, Fade(high, .8f * fade));
        for (int i = 0; i < 6; ++i) { // Flames, bubbles or shards.
            const float a = float(i) * 2.4f + p.x, far = p.radius * (.2f + .11f * float(i)), beat = std::fmod(t * 1.4f + float(i) * .37f, 1.f);
            const float x = p.x + far * std::cos(a), y = p.y + far * .8f * std::sin(a);
            if (p.kind == Pool::Fire) {
                const float tall = 12 + 8 * std::sin(t * 11 + float(i));
                DrawTriangle({x, y - tall}, {x - 6, y + 3}, {x + 6, y + 3}, Fade(high, .85f * fade));
            } else if (p.kind == Pool::Poison)
                DrawCircleV({x, y - 9 * beat}, 2 + 4 * beat, Fade(high, (1 - beat) * fade));
            else
                DrawPoly({x, y}, 4, 5 + float(i % 3), a * 57, Fade(high, .8f * fade));
        }
    }
    for (const auto &w : r.waves) { // Open where the door is.
        if (fx.styled(w.style)) {
            fx.crest(r, w, t);
            continue;
        }
        const float from = (w.door + w.half) * RAD2DEG, to = (w.door - w.half) * RAD2DEG + 360, fade = std::clamp((Wave::reach - w.radius) / 160, .2f, 1.f);
        DrawRing({w.x, w.y}, std::max(0.f, w.radius - Wave::edge * 2.2f), w.radius, from, to, 72, Fade(hex(0xff6a3a), .3f * fade));
        DrawRing({w.x, w.y}, w.radius - Wave::edge, w.radius + Wave::edge, from, to, 72, Fade(hex(0xff9a4a), .8f * fade));
        DrawRing({w.x, w.y}, w.radius - 3, w.radius + 3, from, to, 72, Fade(hex(0xfff0c8), fade));
    }
    for (const auto &e : r.enemies)
        if (e.hop > 0 || (e.veil > 0 && r.reaper.move!=Run::Reaper::Blink)) { // Where it comes down or comes back.
            const float k = e.hop > 0 ? 1 - e.hop / e.hopSpan : .7f;
            DrawEllipse(int(e.goal.x), int(e.goal.y + e.radius * .5f), e.radius * (.5f + .7f * k), e.radius * (.2f + .28f * k), Fade(BLACK, .3f + .3f * k));
        }
}

// Helpers without a sprite. True if this one is done.
bool Art::helper(const Run &r, const Enemy &e, float t) const {
    if (e.role==Enemy::Satellite) return true; // Draw all three together with their trails.
    if (e.role==Enemy::Mirror)
        draw("jellymirror",{e.x,e.y-32},98,int(t*12),false,e.flash>0 ? PINK : WHITE);
    else if (e.role==Enemy::Half)
        draw("jellyright",{e.x,e.y},302,int(t*9),r.player.x<e.x);
    else if (e.role==Enemy::IceWall)
        draw("wyrmwall",{e.x,e.y-28},96,3*std::clamp(e.wrath,0,2));
    else if (e.role==Enemy::Snowball)
        draw("wyrmball",{e.x,e.y},e.radius*2,int(t*15));
    else if (e.role==Enemy::ShadowDragon) {
        if (const auto *main=r.boss()) {
            Enemy twin=*main;
            twin.role=e.role;
            twin.x=e.x; twin.y=e.y; twin.faceLeft=r.player.x<e.x;
            if (staged("boss4")) lord("boss4",r,twin,{e.x,e.y+65},2,1,Fade(hex(0x8befff),.73f));
            else draw("boss4",{e.x,e.y-32},185,int(t*9),twin.faceLeft,Fade(hex(0x8befff),.73f));
        }
    } else if (e.role==Enemy::Pillar) draw("scarrock",{e.x,e.y-22},82,int(t*10));
    else if (e.role==Enemy::Stinger) {
        draw("scarmound",{e.x,e.y-16},95,int(t*12));
        draw("scartail",{e.x,e.y-84},190,int(t*10),r.player.x<e.x);
    } else if (e.role == Enemy::Tentacle) seaArm(e,t);
    else if (e.orbit >= 0) {
        const float glow = e.cooldown < .4f ? 1.f : .5f;
        DrawCircleGradient(int(e.x), int(e.y), e.radius * 2.2f, Fade(hex(0xffb347), glow), BLANK);
        DrawCircleV({e.x, e.y}, e.radius * .85f, hex(0x2b1838));
        DrawRing({e.x, e.y}, e.radius * .62f, e.radius * .85f, t * 120, t * 120 + 250, 24, hex(0xffc85a));
        DrawCircleV({e.x, e.y}, e.radius * .38f, e.flash > 0 ? WHITE : hex(0xff7a3a));
    } else if (e.role == Enemy::Leech) {
        const Enemy *lord = r.boss();
        const float a = lord ? std::atan2(lord->y - e.y, lord->x - e.x) : 0;
        for (int i = 5; i >= 0; --i) {
            const float wave = 5 * std::sin(t * 12 - float(i)), x = e.x - float(i) * 7 * std::cos(a) - wave * std::sin(a), y = e.y - float(i) * 7 * std::sin(a) + wave * std::cos(a);
            DrawCircleV({x, y}, 10 - float(i), hex(0x1d0b1e));
            DrawCircleV({x, y}, 8 - float(i), e.flash > 0 ? WHITE : hex(i ? 0xb8264e : 0xff5a78));
        }
    } else if (e.role == Enemy::Barrel) {
        fx.keg(e, t);
    } else if (e.role == Enemy::Block) {
        const float k = std::clamp(1 - e.cooldown / 5, 0.f, 1.f), s = e.radius * 1.2f, shake = k > .7f ? 2 * std::sin(t * 60) : 0;
        DrawCircleGradient(int(e.x), int(e.y), s * 2, Fade(hex(k > .7f ? 0xff5a4a : 0x7fd8ff), .5f), BLANK);
        DrawPoly({e.x + shake, e.y}, 6, s, 30, hex(0x1f4a86));
        DrawPoly({e.x + shake, e.y}, 6, s - 4, 30, e.flash > 0 ? WHITE : hex(0x8fdcff));
        DrawTriangle({e.x + shake - 3, e.y - s * .7f}, {e.x + shake - s * .6f, e.y}, {e.x + shake - 3, e.y + 4}, hex(0xe6fbff));
        DrawRing({e.x, e.y}, s + 5, s + 9, -90, -90 + 360 * k, 32, hex(0xff8a5a));
    } else
        return false;
    if (e.hp < e.maxHp) {
        DrawRectangle(int(e.x) - 15, int(e.y - e.radius * 1.7f), 30, 5, hex(0x35181c));
        DrawRectangle(int(e.x) - 14, int(e.y - e.radius * 1.7f) + 1, int(28 * std::max(0.f, e.hp / e.maxHp)), 3, hex(0xff9075));
    }
    return true;
}

// How the boss feels, around its drawing.
void Art::mood(const Enemy &e, float y, float h, float t) const {
    if (e.tell > 0) { // It gathers. The last quarter second is the honest sign.
        const float k = 1 - e.tell / e.tellSpan;
        const bool now = e.tell < .25f;
        for (int i = 0; i < 10; ++i) {
            const float a = tau * float(i) / 10 + t, far = h * (.95f - .5f * std::fmod(k * 2 + float(i) * .1f, 1.f));
            DrawCircleV({e.x + far * std::cos(a), y + far * std::sin(a)}, now ? 5.f : 3.f, now ? WHITE : hex(0xff9a5a));
        }
        if (now) DrawRing({e.x, y}, h * .56f, h * .56f + 7, 0, 360, 48, Fade(WHITE, .9f));
    }
    if (e.tired > 0) // Drops of sweat, and a ring that asks to be used.
        for (int i = 0; i < 3; ++i) {
            const float k = std::fmod(t * 1.6f + float(i) * .33f, 1.f), x = e.x + (float(i) - 1) * h * .3f;
            DrawCircleV({x, y - h * .5f + 16 * k * k - 8 * k}, 4, Fade(hex(0x9fe6ff), 1 - k));
            if (i == 0) DrawRing({e.x, y + h * .42f}, h * .5f, h * .5f + 4, t * 200, t * 200 + 300, 40, Fade(hex(0x8dffb0), .85f));
        }
    if (e.guard > 0) {
        DrawRing({e.x, y}, h * .55f, h * .6f, 0, 360, 48, Fade(hex(0xffd86a), .55f + .3f * std::sin(t * 20)));
        DrawCircleGradient(int(e.x), int(y), h * .6f, Fade(hex(0xffd86a), .25f), BLANK);
    }
    if (e.armor > 0) // One plate less for each eighth.
        for (int i = 0; i < int(std::ceil(8 * e.armor / e.maxArmor)); ++i) {
            const float a = 45.f * float(i) + t * 25;
            DrawRing({e.x, y}, h * .54f, h * .54f + 9, a, a + 36, 12, hex(0x4a5a78));
            DrawRing({e.x, y}, h * .54f + 2, h * .54f + 6, a + 2, a + 34, 12, hex(0xb9cbe6));
        }
}

void Art::bossSky(const Run &r, float t) const {
    const Vec c = r.cameraCenter();
    if (r.gusty()) {
        const Vec w = r.wind();
        for (int i = 0; i < 46; ++i) {
            const float k = std::fmod(t * 1.5f + float(i) * .619f, 1.f), side = float((i * 197) % 1500) - 750;
            const float x = c.x - w.y * side + w.x * (1500 * k - 750), y = c.y + w.x * side + w.y * (1500 * k - 750);
            DrawLineEx({x, y}, {x - w.x * 70, y - w.y * 70}, 3, Fade(hex(0xdff4ff), .5f * std::sin(k * 3.14f)));
        }
    }
    if (r.dark > 0) { // Only near the hero is there light. Eyes and shots still glow.
        const float k = std::min({1.f, r.dark * 1.5f, (7 - r.dark) * 2 + .2f});
        const Vector2 at{r.player.x, r.player.y};
        DrawRing(at, 330, 1500, 0, 360, 64, Fade(hex(0x05030d), .9f * k));
        for (int i = 0; i < 8; ++i)
            DrawRing(at, 190 + 17 * float(i), 330, 0, 360, 64, Fade(hex(0x05030d), .16f * k));
        for (const auto &s : r.shots)
            if (s.hostile && !s.soul && std::hypot(s.x - at.x, s.y - at.y) > 260) DrawCircleV({s.x, s.y}, s.radius * .8f, hex(0xff7a5a));
        for (const auto &w : r.warnings) DrawRing({w.x, w.y}, w.radius - 3, w.radius, 0, 360, 40, Fade(hex(0xff6650), .8f * k));
        if (const Enemy *lord=r.boss(); lord && lord->veil<=0) reaperEyes(r,*lord);
    }
    reaperSky(r,t);
}
} // namespace arena
