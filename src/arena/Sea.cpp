#include "arena/Run.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
namespace { constexpr float dt = 1.f/60; }
// The queen keeps her distance. Danger comes from the water, not contact pursuit.
float Run::drift(Enemy &e, Vec &toward) {
    if (sea.active(Skill::Trident) || sea.active(Skill::Maelstrom) || sea.active(Skill::Flood)) return 0;
    const float gap = std::hypot(player.x-e.x, player.y-e.y);
    const float radial = std::clamp((gap-285)/130, -.62f, .76f);
    const float side = .55f*std::cos(e.age*.68f);
    toward = {radial*toward.x-side*toward.y, radial*toward.y+side*toward.x};
    return e.speed;
}

void Run::spray(Vec at, Water kind, float angle, int count, float spread, float speed, float damage) {
    const float light = std::max(1.f,std::floor(damage/2));
    if (kind != Water::Drop)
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

float Run::swim(Enemy &e, Vec &toward) {
    auto &q=queen;
    const auto &moves=bossOf(e).phases.at(e.wrath);
    const float hit=bossOf(e).damage;
    if (sea.span>0) return drift(e,toward);
    if (q.slide>0) {
        q.slide=std::max(0.f,q.slide-dt);
        const auto at=inside(q.onArc(.8f-q.slide),e.radius);
        e.x=at.x;
        e.y=at.y;
        if (ticks_%2==0) q.wake.push_back({at,2.5f});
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
        bossClock_=roll(.3f,.6f);
        if (q.move==Queen::Eels || q.move==Queen::Both) {
            const float speed=q.slow ? 200 : 250;
            spray({e.x,e.y},Water::Eel,q.angle,3,.244346f,speed,hit);
            if (e.wrath) {
                bossClock_+=.55f;
                later(.55f,[a=q.angle,speed,hit](Run &r,Enemy &b) {
                    r.spray({b.x,b.y},Water::Eel,a+.122173f,3,.244346f,speed,hit);
                });
            }
        }
        if (q.move==Queen::Bubbles || q.move==Queen::Both)
            spray({e.x,e.y},Water::Bubble,q.angle,2,.38f,95,hit);
        if (q.move==Queen::Jet) {
            spray({e.x,e.y},Water::Jet,q.angle,1,0,620,hit);
            if (roll(0,1)<.4f) {
                bossClock_+=.4f;
                later(.4f,[hit](Run &r,Enemy &b) {
                    r.spray({b.x,b.y},Water::Jet,std::atan2(r.player.y-b.y,r.player.x-b.x),1,0,620,hit);
                });
            }
        }
        if (q.move==Queen::Slide) {
            q.slide=.8f;
            cue({Cue::Wake,e.x,e.y});
        }
        q.move=Queen::Idle;
        return 0;
    }
    if ((bossClock_-=dt)>0) return drift(e,toward);
    // A single scripted cast is used by the duel viewer and the rule tests.
    if (q.special || moves.size()==1) {
        // Finish an already marked eruption before the water can cover the floor.
        if (q.eruption>0) return drift(e,toward);
        q.special=false;
        std::vector<int> options;
        for (int i=0;i<int(moves.size());++i) {
            bool repeat=false;
            if (cast_>=0)
                for (auto skill:moves[i])
                    repeat |= std::find(moves[cast_].begin(),moves[cast_].end(),skill)!=moves[cast_].end();
            if (!repeat) options.push_back(i);
        }
        cast_=fresh_ || options.empty() ? 0 : options[std::uniform_int_distribution<int>(0,int(options.size())-1)(brawl_)];
        fresh_=false;
        e.bodily=false;
        for (auto skill:moves[cast_]) seaCast(skill,e);
        e.strike=e.strikeSpan=sea.span;
        return 0;
    }
    if (!q.left) q.left=std::uniform_int_distribution<int>(1,3)(brawl_);
    q.special=--q.left==0;
    const float gap=std::hypot(player.x-e.x,player.y-e.y);
    std::vector<float> weights;
    for (int i=0;i<(e.wrath==2 ? 6 : 3+e.wrath);++i) {
        const bool near=i==Queen::Lash;
        weights.push_back(i==q.last && q.repeats>=2 ? 0 : (near ? gap<200 : gap>330) ? 2 : 1);
    }
    q.move=Queen::Move(std::discrete_distribution<int>(weights.begin(),weights.end())(brawl_));
    if (q.preview!=Queen::Idle) q.move=q.preview;
    q.repeats=q.last==q.move ? q.repeats+1 : 1;
    q.last=q.move;
    q.slow=roll(0,1)<.5f;
    const auto aim=q.move==Queen::Jet || roll(0,1)<.5f ? ahead(.5f) : Vec{player.x,player.y};
    q.angle=std::atan2(aim.y-e.y,aim.x-e.x);
    e.bodily=q.move==Queen::Lash || q.move==Queen::Eels || q.move==Queen::Both;
    float wind=q.slow ? .7f : .45f;
    Cue::Type sound=Cue::Fin;
    if (q.move==Queen::Jet) wind=.5f,sound=Cue::Inhale;
    if (q.move==Queen::Bubbles) wind=.5f,sound=Cue::Gurgle;
    if (q.move==Queen::Lash) {
        wind=.72f;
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
    const bool pair = sea.active(Skill::Arms) && sea.age == 0 && (skill == Skill::Tide || skill == Skill::Trident);
    const auto arms = sea;
    sea = {};
    sea.skill = skill;
    sea.origin = {e.x,e.y};
    sea.tip = {player.x,player.y};
    auto sound = [&](Cue::Type type) { cue({type, e.x,e.y}); };
    switch (skill) {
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
        sea.span = .72f + 2*arena.radius/Sea::speed;
        break;
    case Skill::Maelstrom:
        sound(Cue::SeaPull);
        sea.span = 3.3f;
        break;
    case Skill::Trident:
        sound(Cue::SeaSpear);
        if (roll(0,1)<.5f) sea.tip = ahead(.27f);
        sea.span = 1.96f;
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
    if (pair) {
        sea.companion = skill;
        sea.companionSpan = sea.span;
        sea.skill = Skill::Arms;
        sea.span = arms.span;
        sea.sites = arms.sites;
        if (skill == Skill::Tide) {
            // Move the passage away from the rear arm, not the arm away from the retreat.
            if (std::abs(sea.sites[0].y-sea.gap)<310)
                sea.gap = sea.sites[0].y + (sea.sites[0].y>arena.y ? -310 : 310);
            const float side = sea.gap > arena.y ? -1.f : 1.f;
            for (int i=1;i<3;++i) {
                const float sign = i == 1 ? side : -side;
                const float y = sea.gap + 320*sign;
                const float x = player.x + (i-1)*162;
                sea.sites[i] = inside({x,y}, 38);
                if (std::abs(sea.sites[i].y-sea.gap) < 310)
                    sea.sites[i] = {arena.x+(i-1)*172,sea.gap+320*side};
            }
        }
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
    if (gap<=420 || sea.active(Skill::Tide) || sea.active(Skill::Flood) || e.shift>0) q.far=0;
    else if ((q.far+=dt)>=3 && q.rest<=0) {
        q.far=0;
        q.rest=3.7f;
        q.eruption=.7f;
        q.ambush={p.x,p.y};
        cue({Cue::Boil,p.x,p.y});
        mark(p.x,p.y,70,.7f,dmg);
    }
    if (sea.span <= 0) return;
    const float old = sea.age;
    const float t = sea.age += dt;
    auto crosses = [&](float at){return old < at && t >= at;};
    if (sea.active(Skill::Arms)) {
        if (crosses(.68f)) {
            for (const auto &site : sea.sites) {
                helper(Enemy::Tentacle,site,.0025f,26);
                stones_.back().cooldown = sea.active(Skill::Trident) ? 1.12f : .16f;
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
        if (t >= .72f && std::abs(p.x-sea.wall()) < 19+p.radius &&
            std::abs(p.y-sea.gap) > Sea::gapHalf && p.dash <= 0) hurt(dmg);
    } else if (sea.active(Skill::Maelstrom)) {
        if (t >= .65f && p.dash <= 0) {
            const float pull = (110+165*t)*(gap>400 ? 1.2f : 1.f);
            const auto at = inside({p.x+dt*(dx*pull-dy*114)/gap,p.y+dt*(dy*pull+dx*114)/gap},p.radius);
            p.x = at.x;
            p.y = at.y;
            if (gap < 90) hurt(dmg);
        }
    } else if (sea.active(Skill::Trident)) {
        if (crosses(.68f) && std::hypot(p.x-sea.tip.x,p.y-sea.tip.y)<62) hurt(dmg);
        if (crosses(1.16f) && gap>400) {
            sea.hooked = true;
            sea.bend = {p.x,p.y};
        }
        if (crosses(1.61f) && sea.spearDistance(p.x,p.y)<25+p.radius) hurt(dmg);
    } else if (sea.active(Skill::Flood)) {
        for (int i=0;i<3;++i)
            if (crosses(.45f+i*Sea::pulse))
                spray({e.x,e.y},Water::Eel,std::atan2(-dy,-dx),2,.244346f,250,dmg);
        // One sweep outside the islands, with all three paths left open.
        if (crosses(.49f)) {
            const float angle = std::atan2(p.y-arena.y,p.x-arena.x);
            swings.push_back({arena.x,arena.y,angle,.88f,93,.78f,.78f,dmg,Style::Abyss});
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
        if (e.tired<=0) e.tired=roll(1.2f,1.5f);
    }
}
} // namespace arena
