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

float Run::seaCast(Skill skill, Enemy &e) {
    const bool pair = sea.active(Skill::Arms) && sea.age == 0 && (skill == Skill::Tide || skill == Skill::Trident);
    const auto arms = sea;
    const float lash = sea.lash;
    sea = {};
    sea.lash = lash;
    sea.skill = skill;
    sea.origin = {e.x,e.y};
    sea.tip = {player.x,player.y};
    auto sound = [&](Cue::Type type) { cue({type, e.x,e.y}); };
    switch (skill) {
    case Skill::Arms: {
        sound(Cue::SeaArms);
        const Vec center = inside(sea.tip, 135);
        const float a = roll(0,6.28f);
        for (int i=0;i<3;++i) {
            const float turn = a + i*2.094395f;
            sea.sites[i] = {center.x+100*std::cos(turn),center.y+100*std::sin(turn)};
        }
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
        sea.tip = ahead(.27f);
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
            // The three fans cannot reach into the gap, even at the arena rim.
            const float side = sea.gap > arena.y ? -1.f : 1.f;
            for (int i=0;i<3;++i) {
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
    if (e.age > 3.85f) return;
    if ((e.cooldown -= dt) <= 0) {
        const float angle = std::atan2(player.y-e.y,player.x-e.x);
        swings.push_back({e.x,e.y,angle,.83f,204,.76f,.76f,bossOf(*lord).damage,Style::Abyss});
        e.heading = {std::cos(angle),std::sin(angle)};
        e.cooldown = 1.46f;
    }
}

void Run::seaTick(Enemy &e) {
    auto &p = player;
    const float dmg = bossOf(e).damage;
    const float dx = e.x-p.x, dy = e.y-p.y, gap = std::max(1.f,std::hypot(dx,dy));
    sea.lash -= dt;
    if (gap < 152 && sea.lash <= 0 && e.tired <= 0 && e.shift <= 0 && e.tell <= 0 && sea.span <= 0) {
        swings.push_back({e.x,e.y,0,3.15f,182,.72f,.72f,dmg,Style::Abyss});
        sea.lash = 4.3f;
        hold_ = e.swing = e.swingSpan = .72f;
        cue({Cue::SeaLash,e.x,e.y});
    }
    if (sea.span <= 0) return;
    const float old = sea.age;
    const float t = sea.age += dt;
    auto crosses = [&](float at){return old < at && t >= at;};
    if (sea.active(Skill::Arms)) {
        if (crosses(.68f)) {
            for (const auto &site : sea.sites) {
                helper(Enemy::Tentacle,site,.0025f,26);
                stones_.back().cooldown = sea.active(Skill::Trident) ? 1.12f : .32f;
            }
        }
        if (sea.broken == 3) {
            swings.clear();
            e.tired = 2;
            sea.span = bossClock_ = 0;
            announce("Ba xúc tu đã gãy! Nữ vương choáng!");
        }
    }
    if (sea.active(Skill::Tide)) {
        if (t >= .72f && std::abs(p.x-sea.wall()) < 19+p.radius &&
            std::abs(p.y-sea.gap) > Sea::gapHalf && p.dash <= 0) hurt(dmg);
    } else if (sea.active(Skill::Maelstrom)) {
        if (t >= .65f && p.dash <= 0) {
            const float pull = 110+48*t;
            const auto at = inside({p.x+dt*(dx*pull-dy*114)/gap,p.y+dt*(dy*pull+dx*114)/gap},p.radius);
            p.x = at.x;
            p.y = at.y;
            if (gap < 90) hurt(dmg);
        }
    } else if (sea.active(Skill::Trident)) {
        if (crosses(.68f) && std::hypot(p.x-sea.tip.x,p.y-sea.tip.y)<62) hurt(dmg);
        if (crosses(1.61f) && sea.spearDistance(p.x,p.y)<25+p.radius) hurt(dmg);
    } else if (sea.active(Skill::Flood)) {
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
            e.tired = 2.2f;
            announce("Nước rút! Nữ vương mắc cạn!");
        }
    }
    if (t >= sea.span) sea.span = 0;
}
} // namespace arena
