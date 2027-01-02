#include "arena/Run.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace arena {
namespace {
using S=Run::Scorpion;
constexpr float dt=1.f/60, tau=2*std::numbers::pi_v<float>;
Vec along(Vec a,Vec b,float k) { return {a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k}; }
Vec offset(Vec a,float angle,float len) { return {a.x+len*std::cos(angle),a.y+len*std::sin(angle)}; }
float angleTo(Vec a,Vec b) { return std::atan2(b.y-a.y,b.x-a.x); }
float dist(Vec a,Vec b) { return std::hypot(a.x-b.x,a.y-b.y); }
}

Vec Run::Scorpion::crabAt(float time) const {
    time=(time-crabTell)*pace;
    return time<.45f+.3f*pace ? along(start,elbow,std::clamp(time/.45f,0.f,1.f))
                     : along(elbow,end,std::clamp((time-.45f-.3f*pace)/.45f,0.f,1.f));
}

bool Run::Scorpion::Trace::covers(float x,float y,float margin,float future) const {
    const float t=future-wait;
    if (t<-.051f || t>(kind==Sink ? .85f : .051f)) return false;
    if (kind==Needles) {
        const float a=std::abs(x-from.x), b=std::abs(y-from.y);
        return std::min(a,b)<=radius+margin && std::max(a,b)<=190+margin;
    }
    if (kind==Sink) return dist({x,y},along(from,to,std::clamp(t/.85f,0.f,1.f)))<=radius+margin;
    if (kind==Sting) {
        const float u=(x-from.x)/260,v=(y-from.y)/260;
        const float k=(u*(to.x-from.x)+v*(to.y-from.y))/260;
        return dist({x,y},along(from,to,std::clamp(k,0.f,1.f)))<=radius+margin;
    }
    return dist({x,y},from)<=radius+margin;
}

void Run::sandSound(Vec at,S::Move move,bool release) {
    cue({Cue::SandSound,at.x,at.y,1,0,0,2*int(move)+int(release)});
}

void Run::sandVolley(Vec at) {
    const Vec p{player.x,player.y};
    const Vec aim=roll(0,1)<.6f ? ahead(std::min(1.2f,dist(at,p)/480)) : p;
    const int count=dist(at,p)>330 ? 5 : 3;
    // At range one needle crosses the predicted position before planting beyond it.
    const float a=dist(at,p)>180 ? angleTo(at,aim) : roll(0,tau);
    for (int i=0;i<count;++i) {
        const Vec end=offset(aim,a+i*tau/count,roll(110,170));
        const float time=std::max(dt,dist(at,end)/480);
        Shot s{at.x,at.y,(end.x-at.x)/time,(end.y-at.y)/time,10,
               std::max(1.f,std::floor(bossOf(*boss()).damage/2)),time,true};
        s.needle=true;
        s.landing=end;
        shots.push_back(s);
    }
}

void Run::sandSting(Vec at,float delay) {
    Vec aim=roll(0,1)<.6f ? ahead(delay) : Vec{player.x,player.y};
    sand.traces.push_back({S::Sting,at,offset(at,angleTo(at,aim),260),delay,delay,25});
}

void Run::sandMove(Enemy &e,S::Move m) {
    auto &q=sand;
    const Vec at{e.x,e.y}, p{player.x,player.y}, center{arena.x,arena.y};
    const float pace=q.pace;
    const float extra=(e.wrath==0 ? .1f : 0.f)+(q.paired ? .3f : 0.f);
    sandSound(at,m,false);
    auto trace=[&](S::Move kind,Vec a,Vec b,float delay,float radius) {
        q.traces.push_back({kind,a,b,delay,delay,radius});
    };
    float span=0;
    switch (m) {
    case S::Needles:
        span=.45f+extra;
        // The tail keeps the rhythm of its volleys, as one attack.
        for (int i=e.wrath>=2 ? 3 : 2;;span+=.6f) {
            later(span,[](Run &r,Enemy &self){r.sandVolley({self.x,self.y});});
            if (!--i) break;
        }
        break;
    case S::Shift:
        e.armor=0;
        q.diving=q.resting=true;
        trace(S::Burrow,center,{},1.5f,105);
        break;
    case S::Burrow:
        q.diving=true;
        q.lead=roll(0,1)<.6f;
        span=2.f+.7f+extra; // Keep the full escape window even on the last bar.
        break;
    case S::Sting:
        sandSting(at,.5f+extra);
        span=.5f+extra;
        if (e.armor<=0) {
            later(span,[](Run &r,Enemy &self){r.sandSting({self.x,self.y},.4f);});
            later(span+.4f,[](Run &r,Enemy &self){r.sandSting({self.x,self.y},.5f);});
            span+=.9f;
        }
        break;
    case S::Crab: {
        // Intersection of two 360-unit circles. Prefer the bend farther from the rim.
        q.start=at;
        const Vec target=roll(0,1)<.6f ? ahead(1.2f) : p;
        const float angle=angleTo(at,target), bend=std::acos(std::min(1.f,dist(at,target)/720));
        Vec a=offset(at,angle+bend,360), b=offset(at,angle-bend,360);
        q.elbow=dist(a,center)<dist(b,center) ? a : b;
        q.end=offset(q.elbow,angleTo(q.elbow,target),360);
        q.crabTell=.55f+extra;
        span=q.crabTell+.9f/pace+.3f;
        later(q.crabTell,[](Run &r,Enemy &self){r.sandSound({self.x,self.y},S::Crab,true);});
        break;
    }
    case S::Balls: {
        float delay=(roll(0,1)<.5f ? .8f : 1.1f)+extra;
        for (Vec target:{p,ahead(delay),inside(offset(p,angleTo(at,p),175),15)}) {
            trace(m,target,at,delay,75);
            span=delay;
            delay+=.25f;
        }
        break;
    }
    case S::Claws: {
        const auto first=warnings.size();
        perform(Skill::Pincer,e);
        if (warnings.size()>=first+10) {
            for (int i=0;i<10;++i) {
                auto &w=warnings[first+i];
                w.duration=w.remaining=.85f+extra+.08f*(i%5);
            }
            const auto &a=warnings[first+2], &b=warnings[first+7];
            trace(m,{a.x,a.y},{b.x,b.y},a.remaining,0);
            span=a.remaining+.2f;
        }
        break;
    }
    case S::Shell:
        perform(Skill::Armor,e);
        span=.4f;
        sandSound(at,m,true);
        break;
    case S::Forest: {
        float gap=std::clamp(p.x-center.x,-240.f,240.f);
        for (int j=0;j<4;++j) {
            gap=std::clamp(gap+roll(-160,160),-280.f,280.f);
            for (int side:{-1,1}) for (int i=0;i<17;++i) {
                Vec v{center.x+gap+side*(85+60.f*i),center.y+150*(j-1.5f)};
                if (dist(v,center)<=arena.radius) trace(m,v,{},.7f+.35f*j,30);
            }
        }
        span=1.75f;
        break;
    }
    case S::Sink:
        trace(S::Sink,offset(center,angleTo(center,p),arena.radius),center,.7f,45);
        later(1.3f,[center](Run &r,Enemy &){
            Vec edge=offset(center,angleTo(center,{r.player.x,r.player.y}),r.arena.radius);
            r.sand.traces.push_back({S::Sink,edge,center,.7f,.7f,45});
        });
        trace(S::Sink,center,center,3,130);
        span=3;
        break;
    case S::Tail: {
        Vec target=offset(at,angleTo(at,center),300);
        helper(Enemy::Stinger,target,1,36);
        span=q.tail=10;
        q.next=9;
        sandSound(target,m,true);
        break;
    }
    default: break;
    }
    if (span>=q.duration) {
        q.duration=span;
        q.age=0;
        q.move=m;
        e.bodily=m==S::Sting || m==S::Crab || m==S::Claws;
        e.tell=e.tellSpan=m==S::Crab ? q.crabTell : std::min(span,.8f+extra);
    }
}

float Run::scuttle(Enemy &e,Vec &toward) {
    auto &q=sand;
    const float gap=std::hypot(player.x-e.x,player.y-e.y);
    q.pace=e.wrath==4 ? 1.3f : 1.2f;
    auto circle=[&] {
        const float side=std::sin(e.age*1.25f)>0 ? .4f : -.4f;
        const float radial=std::clamp((gap-230)/105,-1.f,1.f);
        toward={toward.x*radial-toward.y*side,toward.y*radial+toward.x*side};
        return player.speed*1.15f;
    };
    if (q.duration>0) {
        e.tell=std::max(0.f,e.tell-dt);
        q.age+=dt;
        if (q.tail>0) return circle();
        if (q.age<q.duration || q.diving) return 0;
        q.duration=0;
        e.strike=e.strikeSpan=.25f;
    }
    if (q.move!=S::Idle) {
        // Wait for the last planted cross, including the eight from a bar change.
        if (!script_.empty() || !warnings.empty() ||
            std::any_of(shots.begin(),shots.end(),[](const Shot &s){return s.needle;}) ||
            // The last crosses are already bright when he moves on.
            std::any_of(q.traces.begin(),q.traces.end(),[&](const S::Trace &v){return v.wait>(q.move==S::Needles && !q.special ? .8f : 0.f);}))
            return q.move==S::Shift ? 0 : circle();
        const auto done=q.move;
        q.move=S::Idle;
        q.paired=false;
        if (q.resting || (done==S::Burrow && !q.chase)) {
            e.tired=done==S::Tail ? 1.1f : q.resting ? .75f : .5f;
            q.resting=false;
            bossClock_=0;
            std::erase_if(shots,[](const Shot &s){return s.hostile;});
            return 0;
        }
        bossClock_=.25f/q.pace;
    }
    bossClock_-=dt;
    if (e.armor>0) {
        if (bossClock_>0 || gap>220) return gap>110 ? player.speed*1.12f : 0;
        sandMove(e,S::Sting);
    } else if (bossClock_>0) return circle();
    else if (q.chase>0) {
        --q.chase;
        sandMove(e,S::Burrow);
    } else if (q.special) {
        const auto &cast=special(q,e,true,q.singles<3 ? std::optional{Skill::Sandballs} : std::nullopt);
        q.paired=cast.size()>1;
        q.singles=q.paired ? 0 : q.singles+1;
        q.resting=cast.front()!=Skill::Armor;
        for (Skill skill:cast) {
            const auto m=skill==Skill::Pincer ? S::Claws : skill==Skill::Armor ? S::Shell :
                         skill==Skill::Pillars ? S::Forest : skill==Skill::Pull ? S::Sink :
                         skill==Skill::Twin ? S::Tail : S::Balls;
            sandMove(e,m);
        }
    } else {
        if (!q.left) q.left=3;
        const bool chase=q.distant>1.6f && q.sinceChase>=5;
        const bool near=gap<=280;
        std::vector<float> weights{4,!near ? 2.f : e.wrath ? 0.f : 1.5f,near ? 9.f : 0.f,gap<=720 ? 4.f : 0.f,3.f};
        weights.resize(std::min(5,2+e.wrath));
        // Early bars can have only one legal attack at this distance.
        if (e.wrath==0 || (!near && (e.wrath==1 || (e.wrath==2 && gap>720)))) q.repeats=0;
        const auto move=S::Move(basic(q,weights,q.preview!=S::Idle ? int(q.preview) : chase ? int(S::Burrow) : -1));
        if (move==S::Burrow) q.chase=e.wrath>=2 ? 1 : 0;
        sandMove(e,move);
    }
    return 0;
}

void Run::sandTick(Enemy &e) {
    auto &q=sand;
    auto &p=player;
    const Vec center{arena.x,arena.y}, here{p.x,p.y};
    const float hit=bossOf(e).damage;
    q.slow=false;
    q.distant=dist({e.x,e.y},here)>420 ? q.distant+dt : 0;
    q.sinceChase=q.move==S::Burrow ? 0 : q.sinceChase+dt;
    if (q.move==S::Shift && q.diving) {
        q.age+=dt;
        if (q.age>=.4f) e.x=center.x,e.y=center.y;
    }
    if (q.move==S::Burrow && q.diving) {
        const float t=q.age;
        if (t>=.4f && t<2) {
            Vec pos{e.x,e.y};
            constexpr float speed=500;
            const Vec target=q.lead ? ahead(std::min(1.2f,dist(pos,here)/speed+.2f)) : here;
            Vec next=inside(along(pos,target,std::min(1.f,speed*dt/std::max(1.f,dist(pos,target)))),e.radius);
            e.x=next.x;
            e.y=next.y;
            if (dist(next,inside(target,e.radius))<5) q.age=2;
        }
        if (q.age>=2 && std::none_of(q.traces.begin(),q.traces.end(),[](auto &v){return v.kind==S::Burrow && v.wait>0;}))
            q.traces.push_back({S::Burrow,{e.x,e.y},{},q.duration-2,q.duration-2,105});
    }
    if (q.move==S::Crab) {
        const Vec pos=q.crabAt(q.age+dt);
        e.x=pos.x;
        e.y=pos.y;
    }
    if (q.move==S::Sink && p.dash<=0) {
        Vec pos=along(here,center,std::min(1.f,120*dt/std::max(1.f,dist(here,center))));
        p.x=pos.x;
        p.y=pos.y;
    }
    q.tail=std::max(0.f,q.tail-dt);
    for (auto &m:enemies) {
        if (m.role==Enemy::Pillar) {
            if (m.age>=2.5f-dt*.5f) m.hp=0;
            else if (dist({m.x,m.y},{p.x,p.y})<m.radius+p.radius) {
                Vec pos=inside(offset({m.x,m.y},angleTo({m.x,m.y},{p.x,p.y}),m.radius+p.radius),p.radius);
                p.x=pos.x;
                p.y=pos.y;
            }
        }
        if (m.role!=Enemy::Stinger) continue;
        if (q.tail<=0) m.hp=0;
        else if (q.tail<=q.next) {
            Vec at{m.x,m.y};
            q.next-=1.5f;
            if (dist(at,here)<270 && roll(0,1)<.65f) {
                sandSound(at,S::Sting,false);
                sandSting(at,.5f);
            } else {
                sandSound(at,S::Needles,false);
                later(.45f,[at](Run &r,Enemy &){r.sandVolley(at);});
            }
        }
    }
    bool forest=false, burst=false;
    std::erase_if(q.traces,[&](S::Trace &v){
        v.wait-=dt;
        const bool stream=v.kind==S::Sink && v.radius<100;
        if (v.wait>0) return false;
        if (v.wait>-dt) {
            if (v.kind!=S::Claws && !stream && v.covers(p.x,p.y,p.radius))
                hurt(v.kind==S::Balls ? std::max(1.f,std::floor(hit/2)) : hit);
            if (v.kind==S::Forest) {
                helper(Enemy::Pillar,v.from,0,30);
                auto &rock=stones_.back();
                rock.x=v.from.x;
                rock.y=v.from.y;
                rock.hp=rock.maxHp=3;
            }
            if (v.kind==S::Burrow) {
                q.diving=false;
                if (q.move==S::Shift) {
                    sandSound(center,S::Shift,true);
                    for (int i=0;i<8;++i)
                        later(dt,[i,center](Run &r,Enemy &){
                            r.sand.traces.push_back({S::Needles,offset(center,i*tau/8,300),{},1,1,18});
                        });
                }
            }
            if ((v.kind!=S::Forest || !forest) && (v.kind!=S::Needles || !burst) && !stream)
                sandSound(v.from,v.kind,true);
            burst|=v.kind==S::Needles;
            forest|=v.kind==S::Forest;
        }
        if (stream && v.covers(p.x,p.y,p.radius)) hurt(hit);
        if (v.kind==S::Balls && dist(v.from,{p.x,p.y})<75+p.radius) q.slow=true;
        return v.wait<-(v.kind==S::Balls ? 3.f : stream ? .85f : .26f);
    });
}
} // namespace arena
