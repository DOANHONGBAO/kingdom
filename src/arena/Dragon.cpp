#include "arena/Run.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace arena {
namespace {
using D=Run::Dragon;
constexpr float dt=1.f/60, pi=std::numbers::pi_v<float>, deg=pi/180;
float distance(Vec a,Vec b) { return std::hypot(a.x-b.x,a.y-b.y); }
float bearing(Vec a,Vec b) { return std::atan2(b.y-a.y,b.x-a.x); }
Vec offset(Vec a,float angle,float r) { return {a.x+std::cos(angle)*r,a.y+std::sin(angle)*r}; }
float steer(float a,float b,float limit) { return a+std::clamp(std::remainder(b-a,2*pi),-limit,limit); }
}

Vec Run::Dragon::Zone::point(float t) const {
    return offset(at,angle,length*std::clamp((t-wait)/duration,0.f,1.f));
}

bool Run::Dragon::Zone::covers(float x,float y,float margin,float future) const {
    const float t=future-wait;
    if (t<-(future>0 ? .05f : 0.f) || t>duration+.0001f) return false;
    const Vec p{x,y};
    if (half>0) {
        const float a=angle+(kind==Breath ? 130*deg*t/duration : 0);
        const float r=distance(p,at);
        return r<=radius+margin && (r<=margin || std::abs(std::remainder(bearing(at,p)-a,2*pi))<=half+std::asin(margin/r));
    }
    if (kind==Ice && length>0) {
        const float l=std::clamp((x-at.x)*std::cos(angle)+(y-at.y)*std::sin(angle),0.f,length);
        return distance(p,offset(at,angle,l))<=radius+margin;
    }
    return distance(p,point(future))<=radius+margin;
}

void Run::dragonMove(Enemy &e,D::Move move,int count) {
    auto &q=dragon;
    q.move=move;
    q.age=0;
    q.count=count;
    const Vec p{player.x,player.y}, center{arena.x,arena.y};
    Vec from{e.x,e.y};
    if (q.shadow) for (auto &m:enemies) if (m.role==Enemy::ShadowDragon) from={m.x,m.y};
    const float extra=(e.wrath==0 ? .1f : 0)+(q.paired ? .3f : 0);
    q.origin=from;
    q.target=roll(0,1)<.75f ? ahead(.65f) : p;
    float a=bearing(from,q.target);
    float tell=.5f+extra, active=.12f;
    auto &z=q.zones;
    switch (move) {
    case D::Hover: case D::Shift: {
        tell=1.3f;
        active=move==D::Shift ? .76f : .05f;
        const bool ring=move==D::Shift;
        const float gap=bearing(center,p);
        for (int i=0;i<(ring ? 10 : 6);++i) {
            Vec at=ring ? offset(center,gap+(40+i*280.f/9)*deg,320)
                        : inside(offset(from,a+(i-2.5f)*pi/5,155),12);
            z.push_back({move,at,bearing(at,ring ? center : p),11,tell,ring ? 320.f/450 : 2.5f,ring ? 320.f : 1125.f});
        }
        break;
    }
    case D::Dive:
        tell=count ? .5f : .6f+extra;
        active=.28f;
        z.push_back({move,from,a,58,tell,active,600});
        break;
    case D::Spikes:
        q.heading=a;
        active=.9f;
        for (int i=1;i<=9;++i) z.push_back({move,offset(from,a,i*65.f),a,38,tell+(i-1)*.09f,.16f});
        break;
    case D::Snow:
        q.heading=a;
        active=3.5f;
        z.push_back({move,from,a,22,tell,active,735});
        break;
    case D::Tail:
        tell+=.6f;
        q.target=p;
        q.heading=bearing(p,from);
        break;
    case D::Fly: {
        tell=(count ? .85f : 1.f)+extra;
        active=.6f;
        q.outside=true;
        a=count ? q.heading+pi*.5f : roll(0,pi);
        q.heading=a;
        const float side=(q.target.y-center.y)*std::cos(a)-(q.target.x-center.x)*std::sin(a);
        const float l=std::sqrt(std::max(0.f,arena.radius*arena.radius-side*side));
        from=offset(offset(center,a+pi/2,side),a,-l);
        z.push_back({move,from,a,95,tell,active,l*2});
        break;
    }
    case D::Breath:
        tell=.7f+extra;
        active=2.f;
        z.push_back({move,from,a-45*deg,620,tell,active,0,17*deg});
        break;
    case D::Blocks:
        tell=.7f+extra;
        for (int i=0;i<4;++i) z.push_back({move,inside(offset(p,bearing(p,from)+i*pi/2,148),32),0,32,tell,.1f});
        break;
    case D::Blast:
        tell=1;
        for (auto &m:enemies) if (m.role==Enemy::IceWall && m.hp>0)
            z.push_back({move,{m.x,m.y},0,120,tell,.1f});
        break;
    case D::Gale: case D::Twin:
        tell=.8f+extra;
        q.heading=roll(0,2*pi);
        active=0;
        break;
    default: break;
    }
    q.tell=e.tell=e.tellSpan=tell;
    q.span=tell+active;
    e.bodily=move==D::Tail || move==D::Dive;
    cue({Cue::DragonSound,from.x,from.y,1,0,0,2*int(move==D::Blast ? D::Blocks : move)});
}

float Run::soar(Enemy &e,Vec &toward) {
    auto &q=dragon;
    const float gap=std::hypot(player.x-e.x,player.y-e.y);
    q.far=gap>420 ? q.far+dt : 0;
    q.chase-=dt;
    auto circle=[&] {
        const float a=std::atan2(toward.y,toward.x)+std::acos(std::clamp((gap-300)/120,-1.f,1.f));
        toward=offset({},a,1);
        return player.speed*1.15f;
    };
    if (q.move!=D::Idle) {
        if (q.age<q.span) {
            if (q.move==D::Hover || q.move==D::Snow || q.shadow || q.move==D::Gale ||
                q.move==D::Twin || q.move==D::Blast || q.move==D::Blocks) return circle();
            return 0;
        }
        const auto done=q.move;
        if (done==D::Gale) q.storm=6;
        if (done==D::Twin) {
            q.twins=10;
            helper(Enemy::ShadowDragon,{2*player.x-e.x,2*player.y-e.y},1,e.radius);
        }
        if (q.skill==D::Twin && q.twins>1.1f) {
            q.shadow=done!=D::Twin && !q.shadow;
            dragonMove(e,D::Dive);
            return 0;
        }
        if (q.skill==D::Twin && q.twins>0) return circle();
        if (q.skill==D::Gale && q.storm>1.36f) {
            dragonMove(e,q.storm>4.1f && roll(0,1)<.5f ? D::Snow : D::Hover);
            return 0;
        }
        if (q.skill==D::Gale && q.storm>0) return circle();
        if (done==D::Blocks) {
            dragonMove(e,q.paired ? D::Breath : D::Hover);
            return 0;
        }
        if (q.skill==D::Blocks && done!=D::Blast) {
            if (q.blockTime>1) return circle();
            dragonMove(e,D::Blast);
            return 0;
        }
        if ((done==D::Dive && q.skill==D::Idle && q.count<(e.wrath+1)/2) ||
            ((done==D::Fly || done==D::Hover) && q.skill!=D::Gale && e.wrath>=1 && !q.count)) {
            dragonMove(e,done,q.count+1);
            return 0;
        }
        q.move=D::Idle;
        q.shadow=q.paired=false;
        e.tell=0;
        if (q.skill!=D::Idle || done==D::Shift) {
            e.tired=q.skill==D::Twin ? 1.1f : .75f;
            q.skill=D::Idle;
            std::erase_if(q.zones,[](auto &v){return v.kind!=D::Ice;});
            std::erase_if(shots,[](auto &s){return s.hostile;});
            return 0;
        }
        if (done==D::Dive) e.tired=.5f;
        bossClock_=done==D::Dive ? 0 : .1f;
        return 0;
    }
    if ((bossClock_-=dt)>0) return circle();
    if (q.special) {
        const auto &list=bossOf(e).phases.at(e.wrath);
        const auto &cast=special(q,e,true);
        // The combined cast is always last. A one-entry list is a developer preview.
        const auto &pick=cast.size()>1 && q.singles<3 && list.size()>1 ? list[cast_=0] : cast;
        q.paired=pick.size()>1;
        q.singles=q.paired ? 0 : q.singles+1;
        const auto s=pick.front();
        q.skill=s==Skill::Flyby ? D::Fly : s==Skill::Breath ? D::Breath :
                s==Skill::Gale ? D::Gale : s==Skill::Twin ? D::Twin : D::Blocks;
        dragonMove(e,q.skill);
    } else {
        if (!q.left) q.left=3;
        const bool chase=q.far>1.6f && q.chase<=0;
        if (chase) q.chase=5;
        const int preview=q.preview!=D::Idle ? int(q.preview) : chase ? int(D::Dive) : -1;
        dragonMove(e,D::Move(basic(q,{3,5,e.wrath ? 9.f : 0.f,e.wrath>=2 ? 1.f : 0.f,gap<280 ? 7.f : 0.f},preview)));
    }
    return 0;
}

// Advance the same zones used by the renderer and the dodge pilot.
void Run::dragonTick(Enemy &e) {
    auto &q=dragon;
    const Vec p{player.x,player.y}, center{arena.x,arena.y};
    const float hit=bossOf(e).damage;
    q.age+=dt;
    q.blockTime-=dt;
    e.tell=std::max(0.f,q.tell-q.age);
    q.wind={};
    q.slipping=false;
    if (q.storm>0 && (q.storm-=dt)>0)
        q.wind=offset({},q.windAngle,q.storm>3 ? 70 : -70);
    if (q.move==D::Gale) q.windAngle=q.heading;
    if (q.twins>0) q.twins-=dt;
    Enemy *shadow=nullptr,*ball=nullptr;
    for (auto &m:enemies) if (m.hp>0) {
        if (m.role==Enemy::Snowball) ball=&m;
        if (m.role==Enemy::ShadowDragon) {
            shadow=&m;
            if (q.twins<=0) m.hp=0;
            else if (!q.shadow || q.age>q.span) {
                const Vec at=inside({2*p.x-e.x,2*p.y-e.y},m.radius);
                m.x=at.x; m.y=at.y;
            }
        }
    }
    if (q.move==D::Tail && q.age<=.6f+dt) {
        const Vec at=inside(offset(q.target,q.heading+pi*std::min(1.f,q.age/.6f),160),e.radius);
        e.x=at.x; e.y=at.y;
        if (q.age>=.6f && q.age-dt<.6f)
            q.zones.push_back({D::Tail,at,bearing(at,q.target),260,q.tell-q.age+dt,.12f,0,85*deg});
    }
    auto sound=[&](D::Move m,Vec at) {
        cue({Cue::DragonSound,at.x,at.y,1,0,0,2*int(m==D::Blast ? D::Blocks : m)+1});
    };
    if (q.move!=D::Idle && q.age>=q.tell && q.age-dt<q.tell) {
        sound(q.move,{e.x,e.y});
        e.strike=e.strikeSpan=.3f;
    }
    std::vector<D::Zone> trails;
    for (auto &v:q.zones) {
        v.wait-=dt;
        const bool start=v.wait<=0 && v.wait>-dt;
        if (v.kind==D::Hover && v.wait>0) {
            v.at.x+=q.wind.x*dt;
            v.at.y+=q.wind.y*dt;
            v.angle=bearing(v.at,p);
        }
        if (v.kind==D::Hover && start) v.angle=bearing(v.at,p);
        if (v.kind==D::Blast) {
            auto it=std::find_if(enemies.begin(),enemies.end(),[&](const Enemy &m){
                return m.role==Enemy::IceWall && m.hp>0 && distance({m.x,m.y},v.at)<1;
            });
            if (it==enemies.end()) { v.duration=0; v.wait=-1; continue; }
            if (start) it->hp=0;
        }
        if (v.wait>0 || -v.wait>v.duration) continue;
        if (v.kind==D::Ice) {
            q.slipping|=v.covers(p.x,p.y,0);
            continue;
        }
        if (start && v.kind==D::Blocks) {
            helper(Enemy::IceWall,v.at,.005f,32);
            q.blockTime=6;
        }
        if (start && v.kind==D::Spikes) {
            sound(D::Spikes,v.at);
            q.heading=steer(v.angle,bearing(v.at,p),12*deg);
            int n=0;
            for (auto &next:q.zones) if (next.kind==D::Spikes && next.wait>0) {
                next.angle=q.heading;
                next.at=offset(v.at,q.heading,65.f*++n);
            }
        }
        if (v.kind==D::Dive || v.kind==D::Fly) {
            q.outside=false;
            Enemy &body=q.shadow && shadow ? *shadow : e;
            const Vec at=inside(v.point(0),body.radius);
            body.x=at.x; body.y=at.y;
            if (v.kind==D::Dive && start) trails.push_back({D::Ice,v.at,v.angle,58,0,3,v.length});
        }
        if (v.kind==D::Snow) {
            if (start) {
                helper(Enemy::Snowball,v.at,0,22);
                stones_.back().hp=stones_.back().maxHp=4;
                continue;
            }
            if (!ball) { q.span=q.age; v.wait=-10; continue; }
            const float size=std::min(1.f,-v.wait/2.2f);
            ball->radius=v.radius=22+38*size;
            v.angle=steer(v.angle,bearing(v.at,p),35*deg*dt);
            v.at=offset(v.at,v.angle,(190+130*size)*dt);
            v.at.x+=q.wind.x*dt; v.at.y+=q.wind.y*dt;
            ball->x=v.at.x; ball->y=v.at.y;
            v.length=0;
            if (distance(v.at,center)+v.radius>=arena.radius || -v.wait+dt>=v.duration) {
                ball->hp=0;
                for (int i=0;i<6;++i) trails.push_back({D::Hover,v.at,i*pi/3,11,0,2,900});
                sound(D::Snow,v.at);
                v.wait=-10;
                q.span=q.age;
                continue;
            }
        }
        bool blocked=false;
        if (v.kind==D::Breath || v.kind==D::Hover || v.kind==D::Snow) {
            for (auto &m:enemies) if (m.role==Enemy::IceWall && m.hp>0) {
                const Vec wall{m.x,m.y};
                if (v.kind==D::Breath) {
                    if (v.covers(m.x,m.y,m.radius) && m.cooldown<=0) {
                        m.cooldown=3;
                        if (++m.wrath>=3) m.hp=0;
                    }
                    const float a=bearing(v.at,p);
                    if (distance(v.at,p)>distance(v.at,wall) &&
                        distance(offset(v.at,a,distance(v.at,wall)),wall)<m.radius+player.radius) blocked=true;
                } else if (distance(v.point(0),wall)<m.radius+v.radius) {
                    if (++m.wrath>=3) m.hp=0;
                    v.wait=-10;
                    if (v.kind==D::Snow && ball) { ball->hp=0; q.span=q.age; }
                    blocked=true;
                    break;
                }
            }
        }
        if (v.kind==D::Breath && ticks_%4==0)
            trails.push_back({D::Ice,v.at,v.angle-130*deg*v.wait/v.duration,620,0,4,0,17*deg});
        if (!blocked && v.covers(p.x,p.y,player.radius)) {
            const bool shard=v.kind==D::Hover || v.kind==D::Shift;
            hurt(shard ? hit*.5f : hit);
            if (shard) v.wait=-10;
        }
    }
    std::erase_if(q.zones,[](auto &v){return -v.wait>=v.duration;});
    q.zones.insert(q.zones.end(),trails.begin(),trails.end());
}
} // namespace arena
