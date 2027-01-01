#include "arena/Run.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float dt = 1.f/60;
Vec unit(float x,float y) {
    const float far = std::hypot(x,y);
    return far>.001f ? Vec{x/far,y/far} : Vec{1,0};
}
} // namespace

float Run::drum(float x, float y) const {
    int rank = 0;
    for (const Ally &a : allies)
        if (a.card == Drummer && std::hypot(x-a.x,y-a.y) <= Ally::drumRange(a.star))
            rank = std::max(rank,a.star);
    return rank ? 1.14f + .06f*rank : 1.f;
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

// In a crowd the bearer plants its shield and the nearest foes leave the hero for it. The call ends with a slam
// that throws them back. Bosses and their helpers never listen. True while it holds its ground.
bool Run::taunt(Ally &a, float power) {
    a.rest = std::max(0.f, a.rest-dt);
    if (a.taunt > 0) {
        a.taunt -= dt;
        if (a.taunt > 0 && std::hypot(player.x-a.x,player.y-a.y) < 420) return true;
        a.taunt = 0;
        a.rest = 8.5f-.5f*a.star;
        a.cooldown = 1.2f;
        a.action = .36f;
        cue({Cue::RecruitAction,a.x,a.y,std::cos(a.facing),std::sin(a.facing),36,Shieldman});
        effects.push_back({a.x,a.y,105,.32f,.32f,false,Style::None});
        for (Enemy &e : enemies) {
            if (e.hp<=0 || e.veil>0 || e.hop>0 || std::hypot(e.x-a.x,e.y-a.y) > 105+e.radius) continue;
            wound(e,2.5f*power,Shieldman);
            if (e.kind!=Kind::Boss && !e.role && !e.ward) shove(e,unit(e.x-a.x,e.y-a.y),a.star);
        }
        return false;
    }
    if (a.rest > 0 || a.guard > 0) return false;
    int around = 0;
    std::vector<std::pair<float,Enemy *>> near;
    for (Enemy &e : enemies) {
        const float d = std::hypot(e.x-a.x,e.y-a.y);
        if (e.hp<=0 || e.kind==Kind::Boss || e.role || e.ward || e.orbit>=0 || d>Ally::callRange) continue;
        ++around;
        // One in the middle of an attack finishes it first.
        if (e.lure!=0 || e.cast>0 || e.charge>0 || e.hop>0 || e.veil>0 || e.slash>0 || e.tell>0) continue;
        near.push_back({d,&e});
    }
    if (around < Ally::crowd || near.size() < 3) return false;
    const auto last = near.begin()+std::min<std::ptrdiff_t>(Ally::drawn,std::ssize(near));
    std::partial_sort(near.begin(),last,near.end(),[](auto &l,auto &r) { return l.first<r.first; });
    a.taunt = 2.6f+.4f*a.star;
    a.moving = false;
    for (auto it=near.begin();it!=last;++it) {
        Enemy &e = *it->second;
        e.lure = a.taunt*(e.affix==Affix::None ? 1.f : .5f);
        e.bait = {a.x,a.y};
    }
    a.action = .36f;
    cue({Cue::RecruitAction,a.x,a.y,std::cos(a.facing),std::sin(a.facing),36,Shieldman});
    return true;
}

void Run::shove(Enemy &e,Vec way,int star) {
    const float step=(52+24*star)*(e.affix==Affix::None?1.f:.5f);
    e.x=std::clamp(e.x+way.x*step,left+e.radius,right-e.radius);
    e.y=std::clamp(e.y+way.y*step,top+e.radius,bottom-e.radius);
}

void Run::recruit(Ally &a,float power,float haste) {
    const bool holds = a.card==Shieldman && taunt(a,power);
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
    if (holds || a.cooldown>0 || a.guard>0) return;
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
            shove(e,{x,y},a.star);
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
