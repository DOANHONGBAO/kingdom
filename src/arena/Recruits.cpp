#include "arena/Run.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
float Run::drum(float x, float y) const {
    int rank = 0;
    for (const Ally &a : allies)
        if (a.card == Drummer && std::hypot(x-a.x,y-a.y) <= Ally::drumRange(a.star))
            rank = std::max(rank,a.star);
    return rank ? 1.10f + .06f*rank : 1.f;
}

void Run::tickShells() {
    std::erase_if(shells, [&](Shell &s) {
        if ((s.age += 1.f/60) < .76f) return false;
        explode(s.to.x,s.to.y,s.radius,s.power,false,Mortar,false);
        return true;
    });
}

bool Run::intercept(const Shot &s) {
    for (auto &a : allies) {
        if (a.card != Shieldman || a.guard > 0) continue;
        const float dx = s.x-a.x, dy = s.y-a.y;
        if (std::hypot(dx,dy) > 37+s.radius) continue;
        const float x = std::cos(a.facing), y = std::sin(a.facing);
        if (dx*x+dy*y < 0 || s.vx*x+s.vy*y >= 0) continue;
        if (++a.blocks >= std::array{3,10,32,99}[a.star-1]) {
            a.blocks = 0;
            a.guard = 4.4f-.55f*a.star;
        }
        a.action = .31f;
        cue({Cue::RecruitAction,a.x,a.y,x,y,24,Shieldman});
        return true;
    }
    return false;
}

void Run::recruit(Ally &a,float power,float haste) {
    auto play = [&](float delay) {
        a.action = .36f;
        a.cooldown = delay;
        cue({Cue::RecruitAction,a.x,a.y,std::cos(a.facing),std::sin(a.facing),36,a.card});
    };
    if (a.card == Drummer) {
        play(1.42f);
        return;
    }
    const float range = 76 + 14*a.star;
    float best = 1e8f;
    Vec at{};
    int most = 0;
    for (const Enemy &e : enemies) {
        if (e.hp<=0 || e.veil>0 || e.hop>0) continue;
        float dist = std::hypot(e.x-a.x,e.y-a.y);
        if (a.card == Mortar) {
            if (dist < 160 || dist > 610) continue;
            int crowd = 0;
            for (const Enemy &other : enemies)
                if (other.hp>0 && std::hypot(e.x-other.x,e.y-other.y)<range) ++crowd;
            if (crowd < most || (crowd == most && dist >= best)) continue;
            most = crowd;
        } else if (dist >= best) continue;
        best = dist;
        at = {e.x,e.y};
    }
    if (a.card == Shieldman)
        for (const Shot &s : shots) {
            float d=std::hypot(s.x-a.x,s.y-a.y);
            if (s.hostile && d<best && (s.x-a.x)*s.vx+(s.y-a.y)*s.vy<0) {
                best=d;
                at={s.x,s.y};
            }
        }
    if (best >= 1e8f) {
        a.cooldown = .12f;
        return;
    }
    a.facing = std::atan2(at.y-a.y,at.x-a.x);
    a.faceLeft = at.x<a.x;
    if (a.cooldown>0 || a.guard>0) return;
    if (a.card == Mortar) {
        shells.push_back({{a.x,a.y},at,0,power,range});
        play(2.75f*haste);
        return;
    }
    bool hit = false;
    const float x=std::cos(a.facing), y=std::sin(a.facing);
    for (Enemy &e : enemies) {
        if (e.hp<=0 || e.veil>0 || e.hop>0) continue;
        const float dx=e.x-a.x, dy=e.y-a.y, d=std::hypot(dx,dy), front=x*dx+y*dy;
        if (a.card == Shieldman) {
            if (front<0 || d>73+e.radius || e.kind==Kind::Boss || e.role || e.ward) continue;
            const float step=(52+24*a.star)*(e.affix==Affix::None?1.f:.5f);
            e.x=std::clamp(e.x+x*step,left+e.radius,right-e.radius);
            e.y=std::clamp(e.y+y*step,top+e.radius,bottom-e.radius);
        } else {
            if (a.card == Lancer) {
                if (front<0 || front>129+22*a.star+e.radius || std::abs(y*dx-x*dy)>15+e.radius) continue;
            } else if (d > e.radius+(a.card==Smith ? range : 76.f)) continue;
            wound(e,power,a.card);
            if (a.card==Smith && e.kind!=Kind::Boss) stun(e);
            if (a.card==Raider && e.hp<=0) a.fury=1.1f+.7f*a.star;
        }
        hit=true;
    }
    if (hit) play(haste*(a.card==Shieldman ? 2.4f : a.card==Smith ? 1.6f : a.card==Lancer ? .7f : a.fury>0 ? .37f : .72f));
}
} // namespace arena
