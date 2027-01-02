#include "arena/Slime.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace arena {
namespace {
using S=Run::Slime;
constexpr float dt=1.f/60, pi=std::numbers::pi_v<float>, deg=pi/180;
float dist(Vec a,Vec b) { return std::hypot(a.x-b.x,a.y-b.y); }
float aim(Vec a,Vec b) { return std::atan2(b.y-a.y,b.x-a.x); }
Vec along(Vec a,float angle,float r) { return {a.x+r*std::cos(angle),a.y+r*std::sin(angle)}; }

// Intersect the inner edge of the arena and the outer edges of live mirrors.
}
SlimeImpact slimeTrace(const Run &r,Vec p,float a,float radius) {
    float best=1e5f, turn=a;
    auto test=[&](Vec c,float size,bool wall) {
        const float x=c.x-p.x,y=c.y-p.y;
        const float dot=x*std::cos(a)+y*std::sin(a);
        const float disc=size*size-x*x-y*y+dot*dot;
        if (disc<0) return;
        const float len=dot+(wall ? 1 : -1)*std::sqrt(disc);
        if (len>=best || (!wall && len<.01f)) return;
        best=std::max(.01f,len);
        turn=2*aim(c,along(p,a,best))+pi-a;
    };
    test({r.arena.x,r.arena.y},r.arena.radius-radius,true);
    for (const auto &m:r.enemies) if (m.role==Enemy::Mirror && m.hp>0)
        test({m.x,m.y},m.radius+radius,false);
    return {best,turn};
}

Vec Run::Slime::Zone::point(float future) const {
    return along(at,angle,length*std::clamp((future-wait)/duration,0.f,1.f));
}
bool Run::Slime::Zone::covers(float x,float y,float margin,float future) const {
    const float t=future-wait;
    if (t<0 || t>duration) return false;
    if (kind==Ring) return std::abs(dist(at,{x,y})-(330-260*t/duration))<=radius+margin &&
        std::abs(std::remainder(aim(at,{x,y})-angle,2*pi))>24*deg;
    return dist(point(future),{x,y})<=radius+margin;
}

void Run::slimeMove(Enemy &e,S::Move move) {
    auto &q=slime;
    q.move=move;
    q.age=0;
    const Vec p{player.x,player.y}, c{arena.x,arena.y}, from{e.x,e.y};
    const bool heavy=move==S::Slide || move==S::Stretch || move==S::Press;
    const float a=aim(from,roll(0,1)<.75f ? ahead(heavy ? .7f : .5f) : p);
        const float tell=(move>=S::Ring ? .7f : heavy ? (rushes_ ? .4f : .5f) : .5f)+(e.wrath ? 0 : .1f);
    q.tell=e.tell=e.tellSpan=tell;
    e.bodily=heavy;
    auto &z=q.zones;
    float span=.15f;
    switch (move) {
    case S::Gem:
        span=.6f;
        for (int i=-1;i<=1;++i) z.push_back({move,from,a+i*20*deg,18,tell,3,1140});
        break;
    case S::Slide: case S::Stretch: {
        const bool slide=move==S::Slide;
        const float speed=slide ? 1900 : 1500, radius=slide ? 115 : 75;
        const auto hit=slimeTrace(*this,from,a,e.radius);
        const float first=std::min(slide ? 800.f : 380.f,hit.length);
        z.push_back({move,from,a,radius,tell,first/speed,first});
        span=first/speed;
        if (slide && first<800) {
            const Vec bend=along(from,a,first);
            const float next=std::min(800-first,slimeTrace(*this,bend,hit.angle,e.radius).length);
            z.push_back({move,bend,hit.angle,radius,tell+span,next/speed,next,1});
            span+=next/speed;
        }
        break;
    }
    case S::Press: // It leaps and lands where the hero is running to.
        q.joint=inside(roll(0,1)<.75f ? ahead(.6f) : p,e.radius);
        z.push_back({move,q.joint,0,185,tell,span});
        break;
    case S::Shift:
        z.push_back({move,from,0,200,tell,span});
        break;
    case S::Drop:
        span=6*.4f+.15f;
        for (int i=-2;i<=2;++i) for (int j=1;j<=6;++j) {
            const float b=a+i*20*deg;
            const Vec at=along(from,b,120.f*j);
            if (dist(at,c)<=arena.radius+34) z.push_back({move,at,b,34,tell+.4f*j,.15f});
        }
        break;
    case S::Ring:
        span=1.5f;
        z.push_back({move,p,aim(p,c),18,tell,span});
        q.joint=along(p,dist(p,c)>205 ? aim(p,c) : aim(p,from),395);
        break;
    case S::Split: {
        z.clear();
        span=8;
        q.joint=inside(p,255);
        const float b=aim(q.joint,from);
        for (int i=0;i<5;++i)
            z.push_back({S::Pass,along(q.joint,b,i%2 ? -200 : 200),b+((i+1)%2)*pi,22,
                         tell+.55f+1.6f*i+(e.wrath ? 0 : .1f),.8f,400});
        break;
    }
    case S::Mirrors:
        span=0;
        for (int i=0;i<4;++i) z.push_back({move,along(c,a+pi/4+i*pi/2,245),0,30,tell,dt});
        break;
    default: break;
    }
    q.span=tell+span;
    cue({Cue::SlimeSound,e.x,e.y,1,0,0,2*int(move)});
}

float Run::crawl(Enemy &e,Vec &toward) {
    auto &q=slime;
    const float gap=dist({player.x,player.y},{e.x,e.y});
    q.far=gap>420 ? q.far+dt : 0;
    q.chase-=dt;
    auto circle=[&] {
        toward=along({},aim({},toward)+std::acos(std::clamp((gap-110)/90,-1.f,1.f)),1);
        return player.speed*1.15f;
    };
    if (q.move!=S::Idle) {
        if (q.age<q.span) return (q.move==S::Gem || q.move==S::Drop) && q.age>q.tell ? circle() : 0;
        const auto done=q.move;
        // One basic contains three consecutive passes. Only the current pass is armed.
        if ((done==S::Slide || done==S::Press) && q.mirrors<=0 && rushes_<2) {
            ++rushes_;
            slimeMove(e,done);
            return 0;
        }
        q.move=S::Idle;
        rushes_=0;
        q.previous=done;
        bossClock_=.1f;
        if (done==S::Mirrors) q.mirrors=7;
        else if (done>=S::Ring || done==S::Stretch) {
            if (done==S::Split) {
                for (auto &m:enemies) if (m.role==Enemy::Half) m.hp=0;
                e.x=q.joint.x; e.y=q.joint.y; e.radius=bossOf(e).radius;
            }
            q.zones.clear();
            e.tired=done==S::Split ? 1.1f : done==S::Stretch ? .8f : .75f;
            bossClock_=0;
        }
        return 0;
    }
    if ((bossClock_-=dt)>0) return circle();
    if (q.mirrors>0) slimeMove(e,q.previous==S::Gem ? S::Slide : S::Gem);
    else if (q.special) {
        const auto skill=special(q,e,true).front();
        slimeMove(e,skill==Skill::Cage ? S::Ring : skill==Skill::Twin ? S::Split : S::Mirrors);
    } else {
        if (!q.left) q.left=3;
        const bool chase=q.far>1.6f && q.chase<=0;
        if (chase) q.chase=5;
        const int preview=q.preview!=S::Idle ? int(q.preview) : chase ? int(S::Slide) : -1;
        slimeMove(e,S::Move(basic(q,{3,5,gap<420 ? 9.f : 0.f,e.wrath ? 4.f : 0.f,e.wrath && gap<400 ? 5.f : 0.f},preview)));
    }
    return 0;
}

void Run::slimeTick(Enemy &e) {
    auto &q=slime;
    const Vec p{player.x,player.y};
    q.age+=dt;
    q.slipping=false;
    e.tell=std::max(0.f,q.tell-q.age);
    auto sound=[&](int n,Vec at){cue({Cue::SlimeSound,at.x,at.y,1,0,0,n});};
    if (q.mirrors>0 && (q.mirrors-=dt)<=0) {
        for (auto &m:enemies) if (m.role==Enemy::Mirror) m.hp=0;
        q.zones.clear();
        q.move=S::Idle;
        q.tell=e.tell=bossClock_=0;
        e.tired=.75f;
        sound(17,{e.x,e.y});
        return;
    }
    if ((q.move==S::Ring || (q.move==S::Press && q.tell-q.age<.3f)) && q.age-dt<q.tell) {
        const float f=dt/std::max(dt,q.tell-q.age+dt);
        e.x+=(q.joint.x-e.x)*f; e.y+=(q.joint.y-e.y)*f;
    }
    if (q.move!=S::Idle && q.age>=q.tell && q.age-dt<q.tell) {
        sound(2*int(q.move)+1,{e.x,e.y});
        e.strike=e.strikeSpan=.3f;
        if (q.move==S::Split) {
            const auto &v=q.zones.front();
            e.radius*=.7f;
            e.x=v.at.x; e.y=v.at.y;
            helper(Enemy::Half,v.point(20),1,e.radius);
        }
    }
    std::vector<S::Zone> add;
    for (auto &v:q.zones) {
        v.wait-=dt;
        if (v.wait>0) {
            if (v.kind==S::Pass && v.wait<=.55f && v.wait>.55f-dt) sound(0,v.at);
            continue;
        }
        const bool start=v.wait>-dt;
        if (v.kind==S::Trail) { q.slipping|=v.covers(p.x,p.y,0); continue; }
        if (v.kind==S::Mirrors) {
            if (start) {
                helper(Enemy::Mirror,v.at,0,30);
                stones_.back().hp=stones_.back().maxHp=3;
            }
            continue;
        }
        if (start && v.kind==S::Pass) sound(1,v.at);
        if (start && v.kind==S::Drop) sound(7,v.at);
        if (v.kind==S::Slide || v.kind==S::Stretch) {
            const auto at=v.point();
            e.x=at.x; e.y=at.y;
            if (start && v.depth) sound(18,at);
        }
        if (v.covers(p.x,p.y,player.radius)) {
            const bool light=v.kind==S::Gem || v.kind==S::Pass || v.kind==S::Drop || v.kind==S::Ring;
            hurt(bossOf(e).damage*(light ? .5f : 1.f));
        }
        if (v.kind==S::Gem) {
            const Vec at=v.point(-dt);
            const auto hit=slimeTrace(*this,at,v.angle,v.radius);
            if (hit.length<=380.f*dt && v.depth<2) {
                const Vec bend=along(at,v.angle,hit.length);
                const float remaining=v.duration+v.wait;
                if (remaining>dt) for (int i:{-1,1})
                    add.push_back({S::Gem,bend,hit.angle+i*18*deg,v.depth ? 9.f : 13.f,0,remaining,380*remaining,v.depth+1});
                sound(19+v.depth,bend);
                v.duration=0;
            } else if (hit.length<=380.f*dt) v.duration=0;
        }
    }
    std::erase_if(q.zones,[](const auto &v){return v.wait+v.duration<=0;});
    if (ticks_%9==0 && e.tired<=0 && (q.move==S::Idle || q.move==S::Slide || q.move==S::Gem || q.move==S::Drop))
        add.push_back({S::Trail,{e.x,e.y},0,38,0,1.2f});
    q.zones.insert(q.zones.end(),add.begin(),add.end());

}
}
