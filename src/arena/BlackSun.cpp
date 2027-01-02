#include "arena/Run.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace arena {
namespace {
using S=Run::BlackSun;
constexpr float diveSpeed=1900.f;
constexpr float dt=1.f/60, pi=std::numbers::pi_v<float>, deg=pi/180;
float distanceTo(Vec a,Vec b) { return std::hypot(a.x-b.x,a.y-b.y); }
float bearing(Vec a,Vec b) { return std::atan2(b.y-a.y,b.x-a.x); }
Vec polar(Vec p,float a,float r) { return {p.x+r*std::cos(a),p.y+r*std::sin(a)}; }
Vec moon(Vec c,float age,int i) { return polar(c,age+2*pi*i/3,130); }
}

Vec Run::BlackSun::Zone::point(float future,int bead) const {
    const float t=std::clamp(future-wait,0.f,duration), f=t/duration;
    switch (kind) {
    case Orbit: return polar(at,angle+turn*t+bead*pi/3,90+470*std::min(t/3.2f,(5.6f-t)/2.4f));
    case Rings: return polar(at,angle+turn*t+pi*(bead/8)+(24+132*(bead%8)/7.f)*deg,
                             length+40*std::sin(2*pi*t/2.5f));
    case Core: return polar(at,angle+(30+300*bead/19.f)*deg,60+length*f);
    case Whip: return polar(at,angle+turn*f+.045f*std::sin(bead*.55f-8*f),bead*20.f);
    case Glide: return polar(at,angle+turn*f,length);
    default: return polar(at,angle,length*f);
    }
}

bool Run::BlackSun::Zone::covers(float x,float y,float margin,float future) const {
    const float t=future-wait;
    if (kind==Eclipse || t<0 || t>duration) return false;
    const Vec p{x,y};
    const float r=radius+margin;
    if (kind==Whip) {
        const int n=std::clamp(int(distanceTo(at,p)/20+.5f),0,24);
        for (int i=std::max(0,n-2);i<=std::min(24,n+2);++i)
            if (distanceTo(point(future,i),p)<=r) return true;
        return false;
    }
    if (kind==Orbit || kind==Rings || kind==Core) {
        // Only the closest bead can hit. The two half-rings share the same gaps.
        const float d=distanceTo(at,p);
        if (std::abs(d-distanceTo(at,point(future)))>r) return false;
        float a=std::fmod(bearing(at,p)-angle-turn*t+6*pi,2*pi)/deg;
        int i=int(a/60+.5f);
        if (kind==Rings) i=(a>=180 ? 8 : 0)+std::clamp(int((std::fmod(a,180.f)-24)*7/132+.5f),0,7);
        if (kind==Core) i=std::clamp(int((a-30)*19/300+.5f),0,19);
        return distanceTo(point(future,i),p)<=r;
    }
    return distanceTo(point(future),p)<=r;
}

void Run::sunDive(Enemy &e,float tell) {
    auto &q=sun;
    const Vec c{e.x,e.y}, p{player.x,player.y};
    int i=q.satellite++%3;
    if (!q.pair) {
        for (int j=0;j<3;++j) if (distanceTo(moon(c,e.age,j),p)<distanceTo(moon(c,e.age,i),p)) i=j;
    }
    const bool near=distanceTo(c,p)<175;
    const float width=near ? 74.f : 120.f;
    const Vec from=moon(c,e.age,i);
    const Vec to=inside(roll(0,1)<.75f ? ahead(.55f) : p,35);
    const float len=distanceTo(from,to);
    const float land=tell+len/diveSpeed, back=land+.8f;

    q.zones.push_back({S::Dive,from,bearing(from,to),width,tell,std::max(dt,len/diveSpeed),len,i});
    q.zones.push_back({S::Impact,to,0,70,land,.12f,0,i});
    q.zones.push_back({S::Return,to,0,near ? 65.f : 120.f,back,dt,0,i});
    if (!q.pair) q.span=back;
}

void Run::sunMove(Enemy &e,S::Move m) {
    auto &q=sun;
    q.move=m;
    q.age=0;
    q.next=0;
    const Vec p{player.x,player.y}, c{arena.x,arena.y}, b{e.x,e.y};
    const float a=bearing(b,roll(0,1)<.75f ? ahead(.65f) : p);
    const float sign=roll(0,1)<.5f ? 1.f : -1.f;
    const float w=q.tell=e.tell=e.tellSpan=m==S::Shift ? .9f : m==S::Dive ? .55f :
        (m==S::Orbit ? .5f : m==S::Pulse ? .65f : m<S::Rings ? .6f : .7f)+(e.wrath ? 0 : .1f)+(q.pair ? .3f : 0);
    auto &z=q.zones;
    e.bodily=m==S::Glide || m==S::Whip || m==S::Pulse;
    switch (m) {
    case S::Orbit:
        z.push_back({m,b,a,23,w,5.6f,0,0,sign*55*deg});
        q.span=w+5.6f;
        break;
    case S::Dive: sunDive(e,w); break;
    case S::Pulse: case S::Shift:
        if (m==S::Pulse) z.push_back({m,b,0,210,w,.13f});
        q.span=w+(m==S::Pulse ? 1.2f : 0);
        z.push_back({m,b,0,300,q.span,.14f});
        q.span+=.14f;
        break;
    case S::Whip:
        z.push_back({m,b,a-sign*55*deg,17,w,.9f,0,0,sign*110*deg});
        z.push_back({m,b,a+sign*55*deg,17,w+1.25f,.65f,0,1,-sign*110*deg});
        q.span=w+1.9f;
        break;
    case S::Glide: {
        S::Zone arc{m,c,bearing(c,p)-sign*60*deg,104,w,1.1f,430,0,sign*120*deg};
        z.push_back(arc);
        for (int i=0;i<8;++i) {
            const float t=w+1.1f*i/7;
            z.push_back({S::Ember,arc.point(t),0,34,t,2.5f});
        }
        q.span=w+3.6f;
        break;
    }
    case S::Rings:
        z.push_back({m,c,a,17,w,5,230,0,35*deg});
        z.push_back({m,c,a+pi/2,17,w,5,400,1,-28*deg});
        q.span=w+5;
        break;
    case S::Spears:
        q.span=w+2*(.36f+.35f)+.36f+1.45f;
        break;
    case S::Eclipse: {
        const Vec site=inside(polar(p,a,180),240);
        q.direction=bearing(site,c)+sign*pi/3;
        z.push_back({m,site,bearing(site,c),105,w,3.4f});
        havens.push_back({site.x,site.y,105,w+3.4f,w+3.4f,bossOf(e).damage});
        q.span=w+3.4f;
        break;
    }
    case S::Star:
        for (int i=0;i<=5;++i)
            z.push_back({m,i==5 ? p : polar(p,a+4*pi*i/5,270),0,i==5 ? 90.f : 115.f,w+1.5f+.35f*i,.16f,0,i});
        q.span=w+3.41f;
        break;
    case S::Core:
        for (int i=0;i<3;++i) z.push_back({m,b,a+35*deg*i,17,w+1.5f+.45f*i,2,1200,i});
        q.span=w+4.4f;
        break;
    default: break;
    }
    cue({Cue::SunSound,e.x,e.y,1,0,0,2*int(m)});
}

float Run::driftSun(Enemy &e,Vec &toward) {
    auto &q=sun;
    q.exposed=false;
    const float gap=distanceTo({e.x,e.y},{player.x,player.y});
    q.far=gap>420 ? q.far+dt : 0;
    q.chase-=dt;
    auto circle=[&] {
        toward=polar({},bearing({},toward)+std::acos(std::clamp((gap-320)/100,-1.f,1.f)),1);
        return player.speed*1.15f;
    };
    if (q.move!=S::Idle) {
        if (q.age<q.span) {
            if (q.move==S::Orbit && q.age>q.tell) return circle();
            if (q.move==S::Dive && q.zones.back().wait>.4f && q.age>q.tell) return circle();
            return 0;
        }
        const auto done=q.move;
        if (done==S::Dive && rushes_<e.wrath/2) {
            q.zones.clear();
            ++rushes_;
            sunMove(e,done);
            return 0;
        }
        rushes_=0;
        q.move=S::Idle;
        q.pair=false;
        q.zones.clear();
        bossClock_=.1f;
        if (done>=S::Rings && done!=S::Shift) {
            q.exposed=done==S::Core;
            e.tired=q.exposed ? 2.f : done==S::Rings ? 1.1f : .75f;
            bossClock_=0;
        }
        return 0;
    }
    if ((bossClock_-=dt)>0) return circle();
    if (q.special) {
        const auto &cast=special(q,e,true);
        q.pair=cast.size()>1 && e.wrath==4 && q.singles>=3;
        if (!q.pair) ++q.singles;
        const auto k=cast.front();
        sunMove(e,k==Skill::Swirl ? S::Rings : k==Skill::Spears ? S::Spears :
                  k==Skill::Eclipse ? S::Eclipse : k==Skill::Shatter ? S::Star : S::Core);
    } else {
        if (!q.left) q.left=3;
        const bool chase=q.far>1.6f && q.chase<=0;
        if (chase) q.chase=5;
        const int preview=q.preview!=S::Idle ? int(q.preview) : chase ? int(S::Dive) : -1;
        sunMove(e,S::Move(basic(q,{gap>=210 ? 2.f : 0.f,(gap<175 ? 18.f : 36.f),gap<260 ? 4.f : 0.f,
                                   e.wrath>=2 && gap>=210 ? 4.f : 0.f,e.wrath>=3 && gap>=210 ? 2.f : 0.f},preview)));
    }
    return 0;
}

void Run::sunTick(Enemy &e) {
    auto &q=sun;
    q.age+=dt;
    e.tell=std::max(0.f,q.tell-q.age);
    const float t=q.age-q.tell;
    auto sound=[&](int n,Vec p){ cue({Cue::SunSound,p.x,p.y,1,0,0,n}); };
    const Vec b{e.x,e.y}, c{arena.x,arena.y}, p{player.x,player.y};
    if (q.move!=S::Idle && t>=0 && t<dt) {
        if (q.move!=S::Star && q.move!=S::Core && q.move!=S::Spears) sound(2*int(q.move)+1,b);
        e.strike=e.strikeSpan=.35f;
    }
    if (q.move==S::Glide || q.move==S::Rings) {
        const Vec goal=q.move==S::Glide && t<0 ? q.zones.front().point() : c;
        const float f=t<0 ? dt/(dt-t) : t>1.1f ? std::min(1.f,dt/std::max(dt,2.1f-t)) : 0;
        e.x+=(goal.x-e.x)*f; e.y+=(goal.y-e.y)*f;
    }
    if (q.move==S::Orbit) q.zones.front().at=b;
    // Track the orbit until the return warning locks its endpoint.
    for (auto &v:q.zones) if (v.kind==S::Return && v.wait>.4f) {
        Vec end=moon(b,e.age+v.wait,v.index);
        for (int j=0;j<4;++j) end=moon(b,e.age+v.wait+distanceTo(v.at,end)/diveSpeed,v.index);
        v.angle=bearing(v.at,end);
        v.length=distanceTo(v.at,end);
        v.duration=std::max(dt,v.length/diveSpeed);
        if (!q.pair) q.span=q.age+v.wait+v.duration;
    }
    if (q.pair && q.next<3 && t>=1.6f*q.next) {
        ++q.next;
        sunDive(e,.55f);
        sound(2,b);
    }
    if (q.move==S::Spears && q.next<3 && q.age>=.71f*q.next) {
        ++q.next;
        const Vec aheadOf=ahead(.75f);
        const float a=distanceTo(aheadOf,p)>1 ? bearing(p,aheadOf) : bearing(b,p);
        const Vec start=polar(p,a,-350);
        for (int i=0;i<4;++i) q.zones.push_back({S::Spears,start,a,19,q.tell+.12f*i,1.45f,1305,i});
    }
    if (q.move==S::Eclipse && !havens.empty() && t>=0) {
        auto &h=havens.front();
        const float a=t<1.7f ? q.zones.front().angle : q.direction;
        h.vx=75*std::cos(a); h.vy=75*std::sin(a);
    }
    if (q.move==S::Core && t>=0 && t<1) {
        const Vec to=inside(polar(p,bearing(p,b),90*dt),player.radius);
        player.x=to.x; player.y=to.y;
    }
    int i=0;
    for (auto &m:enemies) if (m.role==Enemy::Satellite) {
        Vec at=moon({e.x,e.y},e.age,i);
        for (const auto &v:q.zones) if (v.index==i) {
            if (v.kind==S::Dive) at=v.point(dt);
            if (v.kind==S::Return && v.wait<=dt)
                at=v.wait+v.duration>=dt ? v.point(dt) : moon({e.x,e.y},e.age,i);
        }
        m.x=at.x; m.y=at.y;
        ++i;
    }
    for (;i<3;++i) helper(Enemy::Satellite,moon(b,e.age,i),0,26);
    for (auto &v:q.zones) {
        v.wait-=dt;
        if (v.wait>0) continue;
        if (v.wait>-dt) {
            if (v.kind==S::Glide) e.strike=e.strikeSpan=1.1f;
            if (v.kind==S::Return || (q.pair && v.kind==S::Dive)) sound(3,v.at);
            if (v.kind==S::Whip && v.index) sound(7,v.at);
            if (v.kind==S::Pulse && v.radius==300) sound(5,v.at);
            if (v.kind==S::Star || v.kind==S::Core || v.kind==S::Spears) sound(2*int(v.kind)+1,v.at);
        }
        if (v.kind==S::Glide && -v.wait<=v.duration) {
            const Vec at=v.point();
            e.x=at.x; e.y=at.y;
        }
        if (v.covers(player.x,player.y,player.radius)) {
            const bool light=v.kind==S::Orbit || v.kind==S::Rings || v.kind==S::Ember;
            hurt(bossOf(e).damage*(light ? .5f : 1.f));
        }
    }
}
}
