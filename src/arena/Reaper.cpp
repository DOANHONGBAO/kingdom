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
    auto tip=along(start,dir,520*x,length*std::sin(a)*std::sqrt(x)*1.299038f);
    const float back=v<.9f ? 0 : 1-x;
    return {tip.x+(home.x-start.x)*back,tip.y+(home.y-start.y)*back};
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
    r.lead=roll(0,1)<.65f;
    const float gap=std::hypot(player.x-e.x,player.y-e.y);
    const auto aim=ahead(r.lead ? std::min(1.2f,.35f+gap/600) : 0);
    r.angle=std::atan2(aim.y-e.y,aim.x-e.x);
    const Vec d=heading(r.angle);
    const float heavy=bossOf(e).damage, light=std::max(1.f,std::floor(heavy/2));
    r.move=m;
    e.bodily=m!=R::Souls;
    reapSound(e,m,false);
    if (m==R::Blink) {
        r.chase=r.distant=0;
        if (!r.remaining) {
            r.remaining=2+int(e.wrath>=2)+int(e.wrath==4);
            r.bearing=std::atan2(direction_.y,direction_.x)+roll(-.7f,.7f);
            e.veil=.75f/r.pace;
        } else {
            r.bearing+=roll(1.7f,3.8f);
            e.veil=.35f;
        }
        // Keep the fourth cut within melee reach on the smaller final arena.
        const float offset=e.wrath==4 ? 112.f : 115.f;
        for (int i=0;i<3;++i)
            r.shades[i]=inside(along({player.x,player.y},heading(r.bearing+i*2.094395f),offset),e.radius);
        for (int i=1;i<3;++i)
            if (std::hypot(r.shades[0].x-player.x,r.shades[0].y-player.y)<100)
                std::swap(r.shades[0],r.shades[i]);
        e.goal=r.shades[0];
        return;
    }
    const float wind=m==R::Dash && r.remaining ? .35f : (m==R::Souls ? .45f : m==R::Moon ? .55f : .5f)/r.pace;
    e.tell=e.tellSpan=wind;
    if (m==R::Throw) {
        for (float side:{-130.f,130.f})
            r.paths.push_back({Path::Loop,p,d,-wind,1.7f/r.pace,side,25,light,p});
        if (e.wrath>=2) {
            const auto to=ahead(1.2f);
            r.paths.push_back({Path::Loop,p,heading(std::atan2(to.y-p.y,to.x-p.x)),-wind-.35f,1.7f/r.pace,0,25,light,p});
        }
    } else if (m==R::Dash) {
        if (!r.remaining) r.remaining=e.wrath==4 ? 3 : 2;
        r.paths.push_back({Path::Rush,p,d,-wind,.35f/r.pace,440,30,heavy});
        r.paths.push_back({Path::Echo,p,d,-wind-.6f/r.pace,.35f/r.pace,440,30,light});
    } else if (m==R::Moon) {
        for (int sign:{-1,1}) {
            const auto dir=heading(r.angle+sign*.45f);
            const Vec start=along(p,d,0,sign*125);
            const float x=start.x-arena.x,y=start.y-arena.y,proj=x*dir.x+y*dir.y;
            const float far=std::sqrt(std::max(0.f,arena.radius*arena.radius-x*x-y*y+proj*proj))-proj;
            if (far>1) r.paths.push_back({Path::Crescent,start,dir,-wind,far/190,far,10,light});
        }
    } else {
        r.wave=0;
        r.remaining=e.wrath>=2 ? 3 : 2;
        r.fans.push_back({p,r.angle,.279253f,280,wind,5});
    }
}

float Run::reap(Enemy &e,Vec &toward) {
    auto &r=reaper;
    r.pace=e.wrath==4 ? 1.12f : 1;
    const float gap=std::hypot(player.x-e.x,player.y-e.y);
    auto drift=[&] {
        const float radial=std::clamp((gap-205)/70,-.9f,.9f);
        const float side=std::sqrt(1-radial*radial);
        toward={radial*toward.x-side*toward.y,radial*toward.y+side*toward.x};
        return e.speed*1.3f;
    };
    if (r.move==R::Blink) {
        const bool last=--r.remaining==0;
        const float delay=last ? (e.wrath>=3 ? .54f : .58f) : .32f;
        swing(e,0,.22f,225,delay,r.lead ? .26f : 0);
        swings.back().damage=bossOf(e).damage;
        later(delay,[](Run &w,Enemy &b){w.reapSound(b,R::Blink,true);});
        if (last) r.fans.push_back({{e.x,e.y},swings.back().angle,.32f,260,delay,5});
        r.move=R::Idle;
        r.chained=!last;
        hold_=delay;
        r.recovery=delay+(last ? .5f : .05f);
        bossClock_=0;
        return 0;
    }
    if (r.chained) {
        r.chained=false;
        reapMove(e,R::Blink);
        return 0;
    }
    if (r.recovery>0) return 0;
    if (e.tell>0) {
        e.tell=std::max(0.f,e.tell-dt);
        if (e.tell>0) return 0;
        reapSound(e,r.move,true);
        e.strike=e.strikeSpan=.32f;
        bossClock_=r.skill==R::Night ? .35f : roll(.1f,.2f)/r.pace;
        if (r.move==R::Souls && --r.remaining) {
            const auto aim=ahead(roll(0,1)<.65f ? .7f : 0);
            r.angle=std::atan2(aim.y-e.y,aim.x-e.x)+(++r.wave%2)*.139626f;
            e.tell=e.tellSpan=.4f;
            r.fans.push_back({{e.x,e.y},r.angle,.279253f,280,.4f,5});
        } else if (r.move!=R::Dash) {
            if (r.move==R::Throw) {
                r.fans.push_back({{e.x,e.y},r.angle,.40f,280,.65f,3});
                bossClock_=(r.skill==R::Night ? .35f : 1.55f/r.pace);
            }
            r.move=R::Idle;
        }
        return 0;
    }
    if (r.move==R::Dash) return 0;
    if (r.skill==R::Copies || r.skill==R::Spin || r.skill==R::Doom) return drift();
    if (r.shiftBlink || (r.preview==R::Idle && r.skill!=R::Night && (r.distant>=1.2f || r.chase>=5-.5f*e.wrath))) {
        r.shiftBlink=false;
        reapMove(e,R::Blink);
        return 0;
    }
    if ((bossClock_-=dt)>0) return drift();
    const auto &moves=bossOf(e).phases.at(e.wrath);
    const auto moons=std::count_if(r.paths.begin(),r.paths.end(),[](auto &p){return p.kind==Path::Crescent;});
    if (r.skill==R::Night || r.skill==R::Hunt) {
        const R::Move night[]={R::Throw,R::Blink,R::Dash,R::Moon};
        auto m=r.skill==R::Night ? night[r.body++%4] : R::Souls;
        if (m==R::Moon && moons>2) m=R::Throw;
        reapMove(e,m);
        return 0;
    }
    if (r.special || moves.size()==1) {
        const int previous=cast_;
        const auto skip=r.judged ? std::optional{Skill::Doom} : std::nullopt;
        const Cast *chosen=&special(r,e,true,skip);
        if (e.wrath==4 && moves.size()>1 && roll(0,1)<.8f) {
            for (int i=0;i<24 && chosen->size()==1;++i) {
                cast_=previous;
                chosen=&special(r,e,true,skip);
            }
        }
        r.age=r.next=r.huntClock=0;
        r.body=0;
        const Skill s=chosen->front();
        r.skill=s==Skill::Reap ? R::Spin : s==Skill::Ritual ? R::Copies : s==Skill::Hunt ? R::Hunt :
                s==Skill::Dark ? R::Night : R::Doom;
        r.hunting=std::find(chosen->begin(),chosen->end(),Skill::Hunt)!=chosen->end();
        if (r.hunting) r.blade={e.x,e.y};
        reapSound(e,r.skill,false);
        e.bodily=false;
        if (s==Skill::Reap) {
            const Vec d=heading(std::atan2(toward.y,toward.x));
            for (int sign:{-1,1})
                r.paths.push_back({Path::Mill,along({player.x,player.y},d,220*sign),{},-.8f/r.pace,3,float(sign),150,bossOf(e).damage});
            r.span=.8f/r.pace+3+.4f/r.pace+.6f;
            r.next=1;
        } else if (s==Skill::Hunt) r.span=8;
        else {
            perform(s,e);
            r.span=s==Skill::Dark ? 7 : s==Skill::Doom ? 2.6f : 6.8f;
            if (s==Skill::Doom) r.judged=true;
        }
        if (chosen->size()>1) {
            const auto second=chosen->at(1);
            if (second==Skill::Return) { reapMove(e,R::Throw); ++r.body; }
            if (second==Skill::Crescent && moons<=2) reapMove(e,R::Moon);
            if (second==Skill::Volley) reapMove(e,R::Souls);
        }
        return 0;
    }
    const float far=gap>330 ? 2 : 1;
    std::vector<float> weights{far,1,far,far,moons<=2 ? 1.f : 0.f};
    weights.resize(std::min(5,2+e.wrath));
    if (!r.left) r.left=roll(0,1)<.5f ? 1 : 2;
    reapMove(e,R::Move(basic(r,weights,r.preview==R::Idle ? -1 : int(r.preview))));
    return 0;
}

void Run::reapTick(Enemy &e) {
    auto &r=reaper;
    const float heavy=bossOf(e).damage;
    r.recovery=std::max(0.f,r.recovery-dt);
    if (!r.chained && r.move!=R::Blink && r.recovery<=0) r.chase+=dt;
    r.distant=std::hypot(player.x-e.x,player.y-e.y)>340 ? r.distant+dt : 0;
    auto fan=[&](Vec p,int n) {
        const auto aim=ahead(roll(0,1)<.65f ? .75f : 0);
        r.fans.push_back({p,std::atan2(aim.y-p.y,aim.x-p.x),.279253f,280,.35f,n});
    };
    if (r.skill!=R::Idle) {
        r.age+=dt;
        if (r.skill==R::Copies || r.skill==R::Night || r.skill==R::Doom) {
            const float when=r.skill==R::Copies ? .7f : r.skill==R::Doom ? 2.6f : .45f;
            if (r.age>=when && r.age-dt<when) reapSound(e,r.skill,true);
        }
        if (r.skill==R::Spin && r.age>=r.next) {
            fan({e.x,e.y},5);
            r.next+=1;
        }
        if (r.skill==R::Doom && r.body<2 && r.age>=.2f+r.body*1.1f) {
            fan({e.x,e.y},5);
            ++r.body;
        }
        if (r.skill==R::Copies && r.age>=.7f+.5f*r.body && rite_>0) {
            int index=0;
            for (const auto &m:enemies) if (m.role==Enemy::Decoy && m.hp>0 && index++%3==r.body%3)
                fan({m.x,m.y},3);
            ++r.body;
        }
        if (r.hunting && r.age>=r.huntClock && r.huntClock+.5f<r.span) {
            const auto aim=ahead(roll(0,1)<.65f ? .75f : 0);
            const Vec d=heading(std::atan2(aim.y-r.blade.y,aim.x-r.blade.x));
            r.paths.push_back({Path::Chase,r.blade,d,-.5f,.5f/r.pace,700,25,1});
            r.blade=along(r.blade,d,700);
            if (r.huntClock>0) reapSound(e,R::Hunt,false);
            r.huntClock+=1.1f;
        }
        if (r.skill==R::Copies && e.veil<=0 && rite_<=0 && e.tired>0) r.span=0;
        if (r.age>=r.span && r.move==R::Idle && !r.chained && hold_<=0) {
            constexpr float rest[]={.65f,.6f,.5f,.4f,.35f};
            if (e.tired<=0) e.tired=rest[e.wrath];
            r.skill=R::Idle;
            r.hunting=false;
            bossClock_=0;
        }
    }
    for (auto &p:r.paths) {
        if (p.kind==Path::Loop) p.home=e.veil>0 && e.veil<=.3f ? e.goal : Vec{e.x,e.y};
        p.age+=dt;
        if (p.age<0) continue;
        if (p.age<dt && p.kind==Path::Echo) {
            reapSound(e,R::Dash,true);
            for (int side:{-1,1})
                r.fans.push_back({p.at(p.duration*.5f),std::atan2(p.dir.y,p.dir.x)+side*1.570796f,.35f,280,.32f,3});
        }
        if (p.age<dt && p.kind==Path::Chase) reapSound(e,R::Hunt,true);
        if (p.kind==Path::Mill) {
            if (p.age<dt && p.length<0) reapSound(e,R::Spin,true);
            const float x=player.x-p.start.x,y=player.y-p.start.y;
            const auto next=along(p.start,heading(std::atan2(y,x)),55*dt);
            const bool clear=std::none_of(r.paths.begin(),r.paths.end(),[&](auto &other){
                return &p!=&other && other.kind==Path::Mill && std::hypot(next.x-other.start.x,next.y-other.start.y)<390;
            });
            if (clear) p.start=next;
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
    // Only a completed rush leaves a follow-up pending outside a blink chain.
    if (r.move==R::Idle && r.remaining && !r.chained && --r.remaining) reapMove(e,R::Dash);
    for (auto &f:r.fans) if ((f.wait-=dt)<=0) {
        // The fan opens beyond the handle, leaving room to step inside it.
        for (int i=0;i<f.count;++i) {
            const float a=f.angle+(i-(f.count-1)*.5f)*f.step;
            if (auto *s=cast(along(f.origin,heading(a),f.count==5 ? 105.f : 0.f),a,f.speed,1,8)) {
                s->soul=true;
                s->sway=0;
            }
        }
    }
    std::erase_if(r.fans,[](auto &f){return f.wait<=0;});
}
} // namespace arena
