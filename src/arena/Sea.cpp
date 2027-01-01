#include "arena/Run.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
namespace { constexpr float dt = 1.f/60; }
// The queen keeps her distance. Danger comes from the water, not contact pursuit.
float Run::drift(Enemy &e, Vec &toward) {
    if (sea.active(Skill::Trident) || sea.active(Skill::Maelstrom) || sea.active(Skill::Flood)) return 0;
    const float gap = std::hypot(player.x-e.x, player.y-e.y);
    const float radial = std::clamp((gap-210)/130, -.62f, .76f);
    const float side = .55f*std::cos(e.age*.68f);
    toward = {radial*toward.x-side*toward.y, radial*toward.y+side*toward.x};
    return e.speed*1.3f;
}

void Run::spray(Vec at, Water kind, float angle, int count, float spread, float speed, float damage) {
    const float light = std::max(1.f,std::floor(damage/2));
    if (kind==Water::Eel || kind==Water::Bubble || kind==Water::Jet)
        cue({kind==Water::Eel ? Cue::Splash : kind==Water::Jet ? Cue::Spit : Cue::Gurgle,at.x,at.y});
    for (int i=0;i<count;++i) {
        auto *s=cast(at,angle+(i-(count-1)*.5f)*spread,speed,light,kind==Water::Drop ? 9 : 12);
        if (!s) break;
        s->water=kind;
        s->style=Style::Abyss;
        s->sway=kind==Water::Eel ? 1.f : 0.f;
        if (kind==Water::Bubble) s->life=2.2f;
    }
}

void Run::pop(Shot &s) {
    s.life=0;
    cue({Cue::Pop,s.x,s.y});
}

Vec Run::seaAim(const Enemy &e,float speed) {
    float time=std::hypot(player.x-e.x,player.y-e.y)/speed;
    return roll(0,1)<.65f ? ahead(std::min(1.2f,time)) : Vec{player.x,player.y};
}

void Run::surge(Enemy &e,int passes,const Vec *target) {
    auto &q=queen;
    q.warning=q.delay>0 ? .32f : .45f;
    q.passes=passes;
    q.delay=q.travel=q.since=q.distant=0;
    q.nextDrop=.5f/3;
    q.start={e.x,e.y};
    auto aim=target ? *target : seaAim(e,680);
    const float a=std::atan2(aim.y-e.y,aim.x-e.x);
    q.end=inside({e.x+540*std::cos(a),e.y+540*std::sin(a)},e.radius);
    e.bodily=true;
    cue({Cue::Fin,e.x,e.y});
}

void Run::volley(Enemy &e,Queen::Move move) {
    const float hit=bossOf(e).damage;
    if (move==Queen::Lash) {
        for (int i=0;i<2;++i)
            later(.3f*i,[i,hit](Run &r,Enemy &b){
                r.spray({b.x,b.y},Water::Drop,i*.261799f,12,.523599f,230,hit);
            });
        return;
    }
    const bool jet=move==Queen::Jet, bubble=move==Queen::Bubbles;
    const int waves=bubble ? 1 : jet ? (e.wrath==2 ? 7 : 5) : (e.wrath==2 ? 4 : 3);
    const float step=jet ? .18f : .35f;
    for (int i=0;i<waves;++i)
        later(i*step,[=](Run &r,Enemy &b) {
            const auto aim=r.seaAim(b,jet ? 740 : bubble ? 150 : 340);
            const float a=jet && !i && !r.sea.span ? r.queen.angle : std::atan2(aim.y-b.y,aim.x-b.x);
            if (jet) r.spray({b.x,b.y},Water::Jet,a,1,0,740,hit);
            else if (bubble) r.spray({b.x,b.y},Water::Bubble,a,4,.43f,150,hit);
            else r.spray({b.x,b.y},Water::Eel,a+(i%2)*.10472f,b.wrath ? 4+b.wrath : 7,.20944f,340,hit);
        });
    bossClock_+=(waves-1)*step;
}

float Run::swim(Enemy &e, Vec &toward) {
    auto &q=queen;
    const auto &moves=bossOf(e).phases.at(e.wrath);
    const float hit=bossOf(e).damage;
    if (q.passes) return 0;
    if (sea.span>0) return sea.active(Skill::Spiral) ? 0 : drift(e,toward);
    if (q.slide>0) {
        q.slide=std::max(0.f,q.slide-dt);
        const auto at=inside(q.onArc(.8f-q.slide),e.radius);
        e.x=at.x;
        e.y=at.y;
        if (ticks_%2==0) q.wake.push_back({at,2.5f});
        if ((q.nextDrop-=dt)<=0) {
            spray(at,Water::Drop,std::atan2(q.center.y-e.y,q.center.x-e.x),1,0,240,hit);
            q.nextDrop+=.07f;
        }
        return 0;
    }
    if (e.tell>0) {
        e.tell=std::max(0.f,e.tell-dt);
        if (q.move==Queen::Slide) {
            const float radius=230+(q.startRadius-230)*e.tell/e.tellSpan;
            e.x=q.center.x+radius*std::cos(q.angle);
            e.y=q.center.y+radius*std::sin(q.angle);
        }
        if (e.tell>0) return 0;
        e.strike=e.strikeSpan=.32f;
        bossClock_=roll(.1f,.2f);
        if (q.move==Queen::Slide) {
            q.slide=.8f;
            q.nextDrop=0;
            cue({Cue::Wake,e.x,e.y});
        } else volley(e,q.move);
        q.move=Queen::Idle;
        return 0;
    }
    if ((bossClock_-=dt)>0) return drift(e,toward);
    if (moves.size()!=1 && q.preview==Queen::Idle && (q.since>=5-e.wrath || q.distant>=1.2f)) {
        surge(e,2+e.wrath);
        bossClock_=roll(.1f,.2f);
        return 0;
    }
    if (q.special || moves.size()==1) {
        const int previous=cast_;
        const auto *chosen=&special(q,e,true);
        if (e.wrath==2 && moves.size()>1 && chosen->size()==1 && q.singles<3) {
            std::vector<int> pairs;
            for (int i=0;i<int(moves.size());++i)
                if (moves[i].size()==2 && i!=previous) pairs.push_back(i);
            if (!pairs.empty()) {
                cast_=pairs[std::uniform_int_distribution<int>(0,int(pairs.size())-1)(brawl_)];
                chosen=&moves[cast_];
            }
        }
        q.singles=chosen->size()==1 ? 0 : q.singles+1;
        e.bodily=false;
        sea={};
        for (auto skill:*chosen) seaCast(skill,e);
        e.strike=e.strikeSpan=sea.span;
        return 0;
    }
    const float gap=std::hypot(player.x-e.x,player.y-e.y);
    std::vector<float> weights;
    for (int i=0;i<3+e.wrath;++i)
        weights.push_back((i==Queen::Lash ? gap<200 : gap>330) ? 2 : 1);
    if (!q.left) q.left=std::uniform_int_distribution<int>(1,2)(brawl_);
    q.move=Queen::Move(basic(q,weights,q.preview==Queen::Idle ? -1 : int(q.preview)));
    if (q.move==Queen::Surge) {
        q.move=Queen::Idle;
        surge(e,2+e.wrath);
        return 0;
    }
    const auto aim=seaAim(e,q.move==Queen::Jet ? 740 : 340);
    q.angle=std::atan2(aim.y-e.y,aim.x-e.x);
    e.bodily=q.move==Queen::Lash || q.move==Queen::Eels;
    float wind=.45f;
    Cue::Type sound=Cue::Fin;
    if (q.move==Queen::Jet) wind=.4f,sound=Cue::Inhale;
    if (q.move==Queen::Bubbles) wind=.5f,sound=Cue::Gurgle;
    if (q.move==Queen::Lash) {
        wind=.55f;
        sound=Cue::SeaLash;
        swings.push_back({e.x,e.y,0,3.15f,182,wind,wind,hit,Style::Abyss});
    }
    if (q.move==Queen::Slide) {
        wind=.55f;
        sound=Cue::Skim;
        q.center={player.x,player.y};
        q.startRadius=gap;
        q.angle=std::atan2(e.y-player.y,e.x-player.x);
        q.turn=std::sin(std::atan2(arena.y-player.y,arena.x-player.x)-q.angle)>0 ? 2.617994f : -2.617994f;
    }
    e.tell=e.tellSpan=wind;
    cue({sound,e.x,e.y});
    return 0;
}

float Run::seaCast(Skill skill, Enemy &e) {
    if (sea.span>0) {
        sea.companion=skill;
        sea.companionSpan=sea.span;
    } else {
        sea.skill=skill;
        sea.origin={e.x,e.y};
        sea.tip={player.x,player.y};
    }
    auto sound = [&](Cue::Type type) { cue({type, e.x,e.y}); };
    switch (skill) {
    case Skill::Spiral:
        sea.curl=roll(0,6.283185f);
        sea.span=std::max(sea.span,4.2f);
        sea.companionSpan=4.2f;
        break;
    case Skill::Rain:
        sea.rings=e.wrath==2 ? 6 : 4;
        sea.opening=roll(0,6.283185f);
        sea.span=std::max(sea.span,.6f*sea.rings);
        sea.companionSpan=.6f*sea.rings;
        break;
    case Skill::Rush: surge(e,2+e.wrath); break;
    case Skill::Fan: volley(e,Queen::Eels); break;
    case Skill::Beam: volley(e,Queen::Jet); break;
    case Skill::Bubbles: volley(e,Queen::Bubbles); break;
    case Skill::Arms: {
        sound(Cue::SeaArms);
        const Vec center = inside(sea.tip, 135);
        const float a = std::atan2(player.y-e.y,player.x-e.x);
        for (int i=0;i<3;++i) {
            const float turn = a + i*2.094395f;
            sea.sites[i] = {center.x+100*std::cos(turn),center.y+100*std::sin(turn)};
        }
        sea.sites[0] = inside({player.x+150*std::cos(a),player.y+150*std::sin(a)},26);
        sea.span = 4.8f;
        break;
    }
    case Skill::Tide:
        sound(Cue::SeaTide);
        sea.direction = player.x < arena.x ? -1.f : 1.f;
        sea.edge = arena.x - sea.direction * arena.radius;
        sea.gap = std::clamp(player.y+roll(-154,154),arena.y-arena.radius*.65f,arena.y+arena.radius*.65f);
        sea.origin.x=arena.x;
        sea.walls=e.wrath==2 ? 3 : 2;
        sea.offset=roll(150,190)*(sea.gap>arena.y ? -1 : 1);
        sea.span=.72f+.75f*(sea.walls-1)+2*arena.radius/Sea::speed;
        break;
    case Skill::Maelstrom:
        sound(Cue::SeaPull);
        sea.span = 3.3f;
        break;
    case Skill::Trident:
        sound(Cue::SeaSpear);
        sea.tip=inside(seaAim(e,800),e.radius);
        sea.throws=e.wrath ? 3 : 2;
        sea.span=10; // Ends on the final impact.
        break;
    case Skill::Flood: {
        sound(Cue::SeaFlood);
        const float angle = std::atan2(player.y-arena.y,player.x-arena.x);
        for (int i=0;i<3;++i) {
            const float a = angle+(i-1)*1.37f;
            sea.sites[i] = {arena.x+211*std::cos(a),arena.y+211*std::sin(a)};
        }
        sea.span = 3*Sea::pulse;
        break;
    }
    default: break;
    }
    return sea.span;
}

void Run::armTick(Enemy &e) {
    if (!sea.active(Skill::Arms)) return;
    const auto *lord = boss();
    if (e.age > 4.21f) return;
    if ((e.cooldown -= dt) <= 0) {
        const float angle = std::atan2(player.y-e.y,player.x-e.x);
        swings.push_back({e.x,e.y,angle,1.05f,204,.61f,.61f,bossOf(*lord).damage,Style::Abyss});
        e.heading = {std::cos(angle),std::sin(angle)};
        e.cooldown = .95f;
    }
}

void Run::seaTick(Enemy &e) {
    auto &p = player;
    const float dmg = bossOf(e).damage;
    const float dx = e.x-p.x, dy = e.y-p.y, gap = std::max(1.f,std::hypot(dx,dy));
    auto &q = queen;
    std::erase_if(q.wake, [&](Queen::Wake &w) {
        if (std::hypot(p.x-w.at.x,p.y-w.at.y)<32+p.radius) p.snare = std::max(p.snare,2*dt);
        return (w.life-=dt)<=0;
    });
    q.rest -= dt;
    q.eruption -= dt;
    if (q.eruption>0 && q.eruption<=dt) cue({Cue::Breach,q.ambush.x,q.ambush.y});
    if (gap<=360 || e.shift>0) q.far=0;
    else if ((q.far+=dt)>=2 && q.rest<=0) {
        q.far=0;
        q.rest=3.7f;
        q.eruption=.7f;
        q.ambush={p.x,p.y};
        cue({Cue::Boil,p.x,p.y});
        mark(p.x,p.y,70,.7f,dmg);
    }
    q.rise=std::max(0.f,q.rise-dt);
    q.since+=dt;
    q.distant=gap>360 ? q.distant+dt : 0;
    if (q.passes) {
        q.since=q.distant=0;
        if (q.delay>0) {
            if (q.delay<=dt) surge(e,q.passes);
            else q.delay-=dt;
        } else if (q.warning>0) q.warning=std::max(0.f,q.warning-dt);
        else {
            if (q.travel==0) cue({Cue::SeaSurge,e.x,e.y});
            q.travel+=dt;
            auto at=q.fin();
            e.x=at.x;
            e.y=at.y;
            if (std::hypot(p.x-e.x,p.y-e.y)<55+p.radius) hurt(dmg);
            if (q.travel*680>=q.length()*q.nextDrop && q.nextDrop<.99f) {
                const float a=std::atan2(q.end.y-q.start.y,q.end.x-q.start.x);
                spray(at,Water::Drop,a,2,3.141593f,220,dmg);
                q.nextDrop+=1.f/3;
            }
            if (q.travel*680>=q.length()) {
                if (--q.passes) q.delay=.15f;
                else {
                    q.rise=.26f;
                    cue({Cue::SeaRise,e.x,e.y});
                    spray(at,Water::Drop,0,12,6.283185f/12,260,dmg);
                }
            }
        }
    }
    if (sea.span <= 0) return;
    const float old = sea.age;
    const float t = sea.age += dt;
    auto crosses = [&](float at){return old < at && t >= at;};
    if (sea.active(Skill::Spiral)) {
        const float start=sea.shifting ? .48f : 0;
        if (t>=start+sea.next && sea.next<(sea.shifting ? .99f : 4.19f)) {
            if (sea.next==0) cue({sea.shifting ? Cue::Wake : Cue::SeaCoil,e.x,e.y});
            const float u=sea.next;
            const float turn=u<1.4f ? u : u<2.8f ? 2.8f-u : u-2.8f;
            const int n=sea.shifting ? 8 : e.wrath==2 ? 6 : 5;
            spray(sea.origin,Water::Coil,sea.curl+.75f*turn,n,6.283185f/n,210,dmg);
            sea.next+=sea.shifting ? .1f : .12f;
        }
        if (!sea.shifting && t>=sea.jet) {
            const auto aim=seaAim(e,740);
            spray(sea.origin,Water::Jet,std::atan2(aim.y-e.y,aim.x-e.x),1,0,740,dmg);
            sea.jet+=.9f;
        }
    }
    if (sea.active(Skill::Rain)) {
        if (sea.rings && t>=sea.rainAt) {
            cue({Cue::SeaRain,p.x,p.y});
            sea.rainCenter={p.x,p.y};
            const float inward=std::atan2(arena.y-p.y,arena.x-p.x);
            const float turn=roll(1.571f,2.443f);
            auto fits=[&](float a) {
                return std::hypot(p.x+340*std::cos(a)-arena.x,p.y+340*std::sin(a)-arena.y)<arena.radius-p.radius;
            };
            sea.opening+=turn;
            if (!fits(sea.opening)) sea.opening-=2*turn;
            if (!fits(sea.opening)) sea.opening=inward;
            sea.launch=t+.5f;
            sea.rainAt+=.6f;
            --sea.rings;
        }
        if (crosses(sea.launch)) {
            for (int i=0;i<19;++i) {
                const float a=sea.opening+.48f+i*5.323185f/(19-1);
                Vec at{sea.rainCenter.x+340*std::cos(a),sea.rainCenter.y+340*std::sin(a)};
                spray(at,Water::Column,a+3.141593f,1,0,200,dmg);
            }
        }
    }
    if ((sea.active(Skill::Arms) || sea.active(Skill::Tide)) && !sea.active(Skill::Spiral)
        && t>=sea.follow && sea.span-t>1.15f) {
        if (sea.follow>0 || sea.companionSpan==0)
            volley(e,roll(0,1)<.5f ? Queen::Jet : Queen::Eels);
        sea.follow+=1.8f;
    }
    if (sea.active(Skill::Arms)) {
        if (crosses(.68f)) {
            for (const auto &site : sea.sites) {
                helper(Enemy::Tentacle,site,.0025f,26);
                stones_.back().cooldown = .16f;
            }
        }
        if (sea.broken == 3) {
            swings.clear();
            sea.span = bossClock_ = e.strike = 0;
            if (!q.stunned) {
                q.stunned = true;
                e.tired = 2;
                announce("Ba xúc tu đã gãy! Nữ vương choáng!");
            }
            return;
        }
    }
    if (sea.active(Skill::Tide)) {
        for (int i=0;i<sea.walls;++i)
            if (t>=.72f+i*.75f && std::abs(p.x-sea.wall(0,i))<19+p.radius &&
                std::abs(p.y-sea.gate(i))>Sea::gapHalf && p.dash<=0) hurt(dmg);
    } else if (sea.active(Skill::Maelstrom)) {
        if (t>=.65f+sea.next) {
            const float a=roll(0,6.283185f);
            for (int i=0;i<8;++i) {
                float u=a+i*.785398f;
                Vec at{arena.x+(arena.radius-4)*std::cos(u),arena.y+(arena.radius-4)*std::sin(u)};
                float dir=std::atan2(e.y-at.y,e.x-at.x);
                float bias=roll(60,120)/std::max(120.f,std::hypot(e.x-at.x,e.y-at.y));
                spray(at,Water::Eel,dir+(i%2 ? bias : -bias),1,0,230,dmg);
            }
            sea.next+=.6f;
        }
        if (t >= .65f && p.dash <= 0) {
            const float pull = (110+165*t)*(gap>400 ? 1.2f : 1.f);
            const auto at = inside({p.x+dt*(dx*pull-dy*114)/gap,p.y+dt*(dy*pull+dx*114)/gap},p.radius);
            p.x = at.x;
            p.y = at.y;
            if (gap < 90) hurt(dmg);
        }
    } else if (sea.active(Skill::Trident)) {
        sea.spearAge+=dt;
        if (sea.spearAge>=.5f && sea.spearAge-dt<.5f && std::hypot(p.x-sea.tip.x,p.y-sea.tip.y)<62) hurt(dmg);
        if (sea.spearAge>=.85f) {
            float len=std::max(1.f,std::hypot(sea.tip.x-sea.origin.x,sea.tip.y-sea.origin.y));
            float k=std::min(1.f,(sea.spearAge-.85f)*800/len);
            e.x=sea.origin.x+k*(sea.tip.x-sea.origin.x);
            e.y=sea.origin.y+k*(sea.tip.y-sea.origin.y);
            if (std::hypot(e.x-p.x,e.y-p.y)<e.radius+p.radius) hurt(dmg);
            if (k==1) {
                spray(sea.tip,Water::Drop,0,12,6.283185f/12,260,dmg);
                if (--sea.throws) {
                    sea.origin=sea.tip;
                    sea.tip=inside(seaAim(e,800),e.radius);
                    sea.spearAge=0;
                    cue({Cue::SeaSpear,e.x,e.y});
                } else sea.span=t;
            }
        }
    } else if (sea.active(Skill::Flood)) {
        for (int i=0;i<3;++i) {
            if (crosses(.45f+i*Sea::pulse)) {
                auto aim=seaAim(e,340);
                spray({e.x,e.y},Water::Eel,std::atan2(aim.y-e.y,aim.x-e.x),6,.20944f,340,dmg);
            }
            if (i && crosses(i*Sea::pulse)) surge(e,1,&sea.sites[i]);
        }
        for (int pulse=0;pulse<3;++pulse) {
            if (!crosses((pulse+1)*Sea::pulse)) continue;
            bool safe = false;
            for (int j=pulse;j<3;++j)
                safe |= std::hypot(p.x-sea.sites[j].x,p.y-sea.sites[j].y) <= Sea::island;
            if (!safe) hurt(dmg);
        }
        if (t >= sea.span) {
            e.tired = 1.5f;
            announce("Nước rút! Nữ vương mắc cạn!");
        }
    }
    if (t >= sea.span) {
        sea.span = bossClock_ = 0;
        if (sea.shifting) surge(e,2+e.wrath);
        else if (e.tired<=0) e.tired=.6f-.15f*e.wrath;
    }
}
} // namespace arena
