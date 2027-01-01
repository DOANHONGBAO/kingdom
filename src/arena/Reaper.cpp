#include "arena/Run.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float dt=1.f/60;
using R=Run::Reaper;
using Path=R::Path;
Vec along(Vec p, Vec d, float f, float side=0) {
    return {p.x+d.x*f-d.y*side,p.y+d.y*f+d.x*side};
}
Vec heading(float a) { return {std::cos(a),std::sin(a)}; }
}

Vec Path::at(float time) const {
    const float u=std::clamp(time/duration,0.f,1.f);
    if (kind!=Loop) return along(start,dir,length*u);
    // Both halves meet at the rounded tip. The mirrored blade goes the other way.
    const float v=u*1.7f;
    const float a=3.141593f*(v<.9f ? v/.9f : 1+(v-.9f)/.8f);
    const float x=.5f*(1-std::cos(a));
    return along(start,dir,520*x,length*std::sin(a)*std::sqrt(x)*1.299038f);
}

bool Path::covers(float x,float y,float margin,float time) const {
    if (time<0 || time>duration) return false;
    const auto p=at(time);
    x-=p.x;
    y-=p.y;
    if (kind==Crescent) {
        const float side=std::clamp(y*dir.x-x*dir.y,-115.f,115.f);
        const float back=52*side*side/(115*115);
        x+=side*dir.y+back*dir.x;
        y-=side*dir.x-back*dir.y;
    }
    return x*x+y*y<=(radius+margin)*(radius+margin);
}

void Run::reapSound(const Enemy &e,R::Move move,bool release) {
    cue({Cue::ReaperSound,e.x,e.y,1,0,0,2*int(move)+int(release)});
}

void Run::reapMove(Enemy &e,R::Move m) {
    auto &r=reaper;
    const Vec p{e.x,e.y};
    r.lead=roll(0,1)<.5f;
    const auto aim=r.lead ? ahead(.5f) : Vec{player.x,player.y};
    r.angle=std::atan2(aim.y-e.y,aim.x-e.x);
    const Vec d=heading(r.angle);
    const float heavy=bossOf(e).damage, light=std::max(1.f,std::floor(heavy/2));
    r.move=m;
    e.bodily=m!=R::Souls;
    reapSound(e,m,false);
    if (m==R::Blink) {
        const float a=std::atan2(direction_.y,direction_.x)+roll(-.65f,.65f);
        for (int i=0;i<3;++i)
            r.shades[i]=inside(along({player.x,player.y},heading(a+i*2.094395f),120),e.radius);
        e.goal=r.shades[0];
        e.veil=.75f/r.pace;
        return;
    }
    const float wind=(m==R::Souls ? .45f : m==R::Moon ? .55f : .5f)/r.pace;
    e.tell=e.tellSpan=wind;
    if (m==R::Throw) {
        for (int i=0;i<(e.wrath>=2 ? 2 : 1);++i)
            r.paths.push_back({Path::Loop,p,d,-wind,1.7f/r.pace,i ? -130.f : 130.f,34,light});
    } else if (m==R::Dash) {
        r.paths.push_back({Path::Rush,p,d,-wind,.35f/r.pace,440,30,heavy});
        r.paths.push_back({Path::Echo,p,d,-wind-.6f/r.pace,.35f/r.pace,440,30,light});
    } else if (m==R::Moon) {
        const float x=p.x-arena.x,y=p.y-arena.y,proj=x*d.x+y*d.y;
        const float far=std::sqrt(std::max(0.f,arena.radius*arena.radius-x*x-y*y+proj*proj))-proj;
        r.paths.push_back({Path::Crescent,p,d,-wind,far/(130*r.pace),far,10,light});
    }
}

float Run::reap(Enemy &e,Vec &toward) {
    auto &r=reaper;
    r.pace=e.wrath==4 ? 1.12f : 1;
    const float gap=std::hypot(player.x-e.x,player.y-e.y);
    const float drift=e.speed*std::clamp((gap-270)/50,-1.f,1.f);
    if (r.move==R::Blink) {
        r.move=R::Idle;
        bossClock_=roll(.3f,.6f)/r.pace;
        if (r.skill!=R::Hunt) {
            const float delay=(roll(0,1)<.90f ? .28f : .75f)/r.pace;
            swing(e,0,2.2f,225,delay,r.lead ? .14f : 0);
            swings.back().damage=bossOf(e).damage;
            later(delay,[](Run &w,Enemy &b){w.reapSound(b,R::Blink,true);});
            hold_=delay;
        }
        return 0;
    }
    if (e.tell>0) {
        e.tell=std::max(0.f,e.tell-dt);
        if (e.tell>0) return 0;
        reapSound(e,r.move,true);
        e.strike=e.strikeSpan=.32f;
        bossClock_=roll(.3f,.6f)/r.pace;
        if (r.move==R::Souls) {
            for (int i=-1;i<=1;++i)
                if (auto *s=cast({e.x,e.y},r.angle+i*.349066f,230*r.pace,std::max(1.f,std::floor(bossOf(e).damage/2)),12))
                    s->soul=true,s->sway=0;
        }
        if (r.move!=R::Dash) r.move=R::Idle;
        return 0;
    }
    if (r.move==R::Dash) return 0;
    if (r.skill==R::Copies || r.skill==R::Spin || r.skill==R::Doom) return 0;
    // Keep the origin of the telegraphed loop until it reaches the hand again.
    if (std::any_of(r.paths.begin(),r.paths.end(),[](const auto &p){return p.kind==Path::Loop;})) return 0;
    if (r.skill==R::Night) return drift;
    if ((bossClock_-=dt)>0) return drift;
    if (r.skill==R::Hunt) {
        if (r.span-r.age>.85f) reapMove(e,r.body++%3==1 ? R::Blink : R::Souls);
        return drift;
    }
    const auto &moves=bossOf(e).phases.at(e.wrath);
    const auto moons=std::count_if(r.paths.begin(),r.paths.end(),[](auto &p){return p.kind==Path::Crescent;});
    if (r.special || moves.size()==1) {
        const auto &chosen=special(r,e,true,r.judged ? std::optional{Skill::Doom} : std::nullopt);
        r.age=r.next=0;
        r.body=0;
        const Skill s=chosen.front();
        r.skill=s==Skill::Reap ? R::Spin : s==Skill::Ritual ? R::Copies : s==Skill::Hunt ? R::Hunt :
                s==Skill::Dark ? R::Night : R::Doom;
        reapSound(e,r.skill,false);
        e.bodily=false;
        if (s==Skill::Reap) {
            const Vec d=heading(std::atan2(toward.y,toward.x));
            for (int sign:{-1,1})
                r.paths.push_back({Path::Mill,along({player.x,player.y},d,220*sign),{},-.8f/r.pace,3,0,150,bossOf(e).damage});
            r.span=.8f/r.pace+3+.4f/r.pace+.6f;
        } else if (s==Skill::Hunt) {
            r.blade={e.x,e.y};
            r.span=8;
        } else {
            perform(s,e);
            r.span=s==Skill::Dark ? 7 : s==Skill::Doom ? 2.6f : 6.8f;
            if (s==Skill::Doom) r.judged=true;
        }
        if (chosen.size()>1 && (chosen[1]!=Skill::Crescent || moons<2))
            reapMove(e,chosen[1]==Skill::Return ? R::Throw : R::Moon);
        return 0;
    }
    const float far=gap>330 ? 2 : 1;
    std::vector<float> weights{far,3,far,far,moons<2 ? 1.f : 0.f};
    weights.resize(std::min(5,2+e.wrath));
    reapMove(e,R::Move(basic(r,weights,r.preview==R::Idle ? -1 : int(r.preview))));
    return 0;
}

void Run::reapTick(Enemy &e) {
    auto &r=reaper;
    const float heavy=bossOf(e).damage;
    if (r.skill!=R::Idle) {
        r.age+=dt;
        if ((r.skill==R::Copies || r.skill==R::Night || r.skill==R::Doom) && r.next==0) {
            const float when=r.skill==R::Copies ? .7f : r.skill==R::Doom ? 2.6f : .45f;
            if (r.age+dt>=when) {
                reapSound(e,r.skill,true);
                r.next=when;
            }
        }
        if (r.skill==R::Hunt && r.age>=r.next && r.next<7.9f) {
            const auto aim=roll(0,1)<.5f ? ahead(.6f) : Vec{player.x,player.y};
            const Vec d=heading(std::atan2(aim.y-r.blade.y,aim.x-r.blade.x));
            r.paths.push_back({Path::Chase,r.blade,d,-.6f/r.pace,.5f/r.pace,700,25,std::max(1.f,std::floor(heavy/2))});
            r.blade=along(r.blade,d,700);
            if (r.next>0) reapSound(e,R::Hunt,false);
            r.next+=1.6f;
        }
        if (r.skill==R::Copies && e.veil<=0 && rite_<=0 && e.tired>0) r.span=0;
        if (r.age>=r.span) {
            if (e.tired<=0) e.tired=roll(1.2f,1.5f);
            r.skill=R::Idle;
            bossClock_=0;
        }
    }
    for (auto &p:r.paths) {
        p.age+=dt;
        if (p.age<0) continue;
        if (p.age<dt && p.kind==Path::Echo) reapSound(e,R::Dash,true);
        if (p.age<dt && p.kind==Path::Chase) reapSound(e,R::Hunt,true);
        if (p.age<dt && p.kind==Path::Mill && r.next==0) {
            reapSound(e,R::Spin,true);
            r.next=1;
        }
        if (p.kind==Path::Rush) {
            const auto pos=inside(p.at(p.age),e.radius);
            e.x=pos.x;
            e.y=pos.y;
            if (p.age>=p.duration) r.move=R::Idle;
        }
        if (p.covers(player.x,player.y,player.radius,p.age)) hurt(p.damage);
        if (p.kind==Path::Mill && p.age>=p.duration) {
            const float dx=e.x-p.start.x,dy=e.y-p.start.y;
            p={Path::Recall,p.start,heading(std::atan2(dy,dx)),-.4f/r.pace,.6f,std::hypot(dx,dy),34,heavy};
        }
    }
    std::erase_if(r.paths,[](auto &p){return p.age>=p.duration;});
}
} // namespace arena
