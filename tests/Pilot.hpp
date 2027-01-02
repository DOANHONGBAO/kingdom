// Dodges by reading the warnings a player sees. Used to check that fights can be won, and how hard they are.
#pragma once
#include "arena/Run.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <random>
#include <vector>

namespace pilot {
using namespace arena;
constexpr float circle = 2 * std::numbers::pi_v<float>;

// Set for a pilot that also walks to forts, gates and chests, as a player after every reward would.
inline bool looting = false;

// The nearest reward on the field, or nothing.
inline bool prize(const Run &r, Vec &at) {
    float best = 1e9f;
    auto offer = [&](float x, float y, float bias) {
        const float gap = std::hypot(x - r.player.x, y - r.player.y) + bias;
        if (gap < best) best = gap, at = {x, y};
    };
    if (r.fort.state == FortState::Unlocked) offer(r.fort.x, r.fort.y, -2000);
    if (r.portal.open) offer(r.portal.x, r.portal.y, -1000);
    for (const auto &d : r.drops)
        if (d.chest) offer(d.x, d.y, -1000);
    for (const auto &s : r.supplies)
        if (s.magnet || r.player.hp < r.player.maxHp) offer(s.x, s.y, 0);
    // Wait for a few levels before the guards.
    if (r.fort.state == FortState::Fighting || (r.fort.state == FortState::Sealed && r.journal.level >= 6)) offer(r.fort.x, r.fort.y, 1000);
    return best < 1e8f;
}

struct Move {
    float dx{}, dy{};
    bool dash{};
};

// Where a boss's shot will be, every tenth of a second. The pilot knows how each boss's shots fly.
struct Track {
    float radius{};
    std::array<Vec, 9> at{};
};
inline std::vector<Track> tracks(const Run &r) {
    std::vector<Track> all;
    for (const auto &s : r.shots) {
        if (!s.hostile || s.style == Style::None) continue;
        Track &t = all.emplace_back();
        t.radius = s.water==Water::Bubble ? std::min(30.f,s.radius+8) : s.radius;
        t.at[0] = {s.x, s.y};
        const float len = std::max(.001f, std::hypot(s.vx, s.vy));
        const bool hangs = s.wait > 0 || len < 30;
        for (int i = 1; i < 9; ++i) {
            Vec go{1, 0};
            if (!hangs) {
                const Vec a = Run::flight(s.style, s.age + .1f * float(i) - .075f), b = Run::flight(s.style, s.age + .1f * float(i) - .025f);
                go = {(a.x + b.x) / 2, (a.y + b.y) / 2 * s.sway};
            }
            t.at[i] = {t.at[i - 1].x + (s.vx * go.x - s.vy / len * go.y) * .1f, t.at[i - 1].y + (s.vy * go.x + s.vx / len * go.y) * .1f};
        }
    }
    return all;
}

// How bad it is to walk (vx, vy) for the next moments.
inline float danger(const Run &r, const std::vector<Track> &flying, float vx, float vy, float reach) {
    const auto &p = r.player;
    float cost = 0;
    const Enemy *lord = r.boss();
    for (const auto &s : r.shots) { // Nearest pass within the next moments.
        if (!s.hostile || s.style != Style::None) continue;
        const float x = s.x - p.x, y = s.y - p.y, u = s.vx - vx, v = s.vy - vy, uv = u * u + v * v;
        const float t = uv > 1 ? std::clamp(-(x * u + y * v) / uv, 0.f, .8f) : 0;
        const float room = std::hypot(x + u * t, y + v * t) - s.radius - p.radius;
        if (room < 9) cost += (room < 2 ? 190.f : 60.f) * (1.2f - t);
    }
    // The orange fan marks the launch point and heading before the souls appear.
    for (const auto &f:r.reaper.fans) if (f.wait<=.55f) {
        for (int i=0;i<f.count;++i) {
            const float a=f.angle+(i-(f.count-1)*.5f)*f.step;
            const float offset=f.count==5 ? 105.f : 0.f;
            const float x=f.origin.x+offset*std::cos(a)-p.x-vx*f.wait;
            const float y=f.origin.y+offset*std::sin(a)-p.y-vy*f.wait;
            const float u=f.speed*std::cos(a)-vx,v=f.speed*std::sin(a)-vy;
            const float t=std::clamp(-(x*u+y*v)/std::max(1.f,u*u+v*v),0.f,.85f-f.wait);
            if (std::hypot(x+t*u,y+t*v)<p.radius+17) cost+=85*(1-f.wait-t);
        }
    }
    for (const auto &s : flying) {
        float room = 1e9f, when = 0;
        for (int i = 0; i < 8; ++i) {
            const float from = .1f * float(i), x = s.at[i].x - p.x - vx * from, y = s.at[i].y - p.y - vy * from;
            const float u = s.at[i + 1].x - s.at[i].x - vx * .1f, v = s.at[i + 1].y - s.at[i].y - vy * .1f, uv = u * u + v * v;
            const float t = uv > .01f ? std::clamp(-(x * u + y * v) / uv, 0.f, 1.f) : 0;
            const float gap = std::hypot(x + u * t, y + v * t) - s.radius - p.radius;
            if (gap < room) room = gap, when = from + .1f * t;
        }
        if (room < 9) cost += (room < 2 ? 190.f : 60.f) * (1.2f - when);
    }
    for (int i = 1; i <= 9; ++i) {
        const float t = .1f * float(i), k = 1.2f - t * .8f;
        const float x = std::clamp(p.x + vx * t, r.left + p.radius, r.right - p.radius);
        const float y = std::clamp(p.y + vy * t, r.top + p.radius, r.bottom - p.radius);
        if (lord && r.reaper.move==Run::Reaper::Blink && lord->veil<=.3f && t>=lord->veil &&
            std::hypot(x-lord->goal.x,y-lord->goal.y)<lord->radius+p.radius+10) cost+=45*k;
        for (const auto &path:r.reaper.paths)
            if (path.covers(x,y,p.radius+5,path.age+t)) cost+=105*k;
        for (const auto &v:r.sun.zones) {
            using S=Run::BlackSun;
            if ((v.kind==S::Return && v.wait>.4f) || (v.kind==S::Whip && v.index && v.wait>.36f) ||
                (v.kind==S::Pulse && v.radius==300 && v.wait>.71f) || (v.kind==S::Core && v.wait>.44f)) continue;
            if (v.wait>t || v.wait+v.duration<t-.05f) continue;
            if (v.covers(x,y,p.radius+6,t) || v.covers(x-.05f*vx,y-.05f*vy,p.radius+4,t-.05f))
                cost+=105*k;
        }
        for (const auto &v:r.slime.zones) {
            if (v.kind==Run::Slime::Trail || v.wait>t+.05f || v.wait+v.duration<t-.05f) continue;
            if (v.covers(x,y,p.radius+6,t) ||
                v.covers(x-.05f*vx,y-.05f*vy,p.radius+4,t-.05f)) cost+=105*k;
        }
        for (const auto &v:r.dragon.zones) {
            using D=Run::Dragon;
            if (v.kind==D::Ice || v.wait>t+.05f || v.wait+v.duration<t-.1f) continue;
            // Fast passes can cross a whole hero between two samples.
            const float margin=p.radius+(v.kind==D::Fly ? 12.f : 5.f);
            if (v.covers(x,y,margin,t) ||
                (v.kind==D::Fly && v.covers(x-.05f*vx,y-.05f*vy,margin,t-.05f))) cost+=105*k;
            else if (v.kind==D::Fly) {
                const float side=std::abs((x-v.at.x)*std::sin(v.angle)-(y-v.at.y)*std::cos(v.angle));
                if (side<v.radius+margin && t<v.wait+.22f) cost+=22*k;
            }
        }
        for (const auto &v:r.sand.traces)
            if (v.covers(x,y,p.radius+5,t)) cost+=105*k;
        if (lord && r.sand.move==Run::Scorpion::Crab) {
            const auto pos=r.sand.crabAt(r.sand.age+t);
            if (std::hypot(x-pos.x,y-pos.y)<lord->radius+p.radius+6) cost+=95*k;
        }
        const auto &sea = r.sea;
        const auto &q=r.queen;
        if (q.slide>0 || q.move==Run::Queen::Slide) {
            const float at=q.slide>0 ? .8f-q.slide+t : t-(lord ? lord->tell : 0);
            const auto point=q.onArc(at);
            if (at>=0 && at<=.8f && std::hypot(x-point.x,y-point.y)<78) cost+=110*k;
        }
        if (q.move==Run::Queen::Jet && lord && t>=lord->tell &&
            std::hypot(x-lord->x-740*(t-lord->tell)*std::cos(q.angle),
                       y-lord->y-740*(t-lord->tell)*std::sin(q.angle))<54) cost+=70*k;
        if (q.passes && t>=q.warning && q.delay<=0 && (q.travel+t-q.warning)*680<=q.length()+35) {
            auto at=q.fin(t);
            if (std::hypot(x-at.x,y-at.y)<83) cost+=120*k;
        }
        if (sea.active(Skill::Tide))
            for (int w=0;w<sea.walls;++w)
                if (std::abs(y-sea.gate(w))>Run::Sea::gapHalf-12 && std::abs(x-sea.wall(t,w))<42)
                    cost+=105*k;
        if (sea.active(Skill::Trident)) {
            if (sea.spearAge+t < sea.wind+.1f && std::hypot(x-sea.tip.x,y-sea.tip.y)<78) cost += 65*k;
            if (sea.spearAge+t > sea.tether() && sea.spearDistance(x,y)<74) cost += 80*k;
        }
        if (sea.active(Skill::Maelstrom) && lord) {
            const float gap=std::hypot(x-lord->x,y-lord->y);
            if (gap<148) cost+=85*k;
            if (gap<285) cost+=(285-gap)*.05f*k;
        }
        for (const auto &w : r.warnings) {
            const float in = w.radius + p.radius + 8 - std::hypot(x - w.x, y - w.y);
            if (in > 0 && std::abs(w.remaining - t) < .06f) cost += 100 * k;
            else if (in > 0 && w.remaining > t) cost += (2 + in * .05f) / (1 + 2 * (w.remaining - t));
        }
        for (const auto &w : r.swings) {
            if (!w.covers(x, y, p.radius * .6f + 8)) continue;
            if (std::abs(w.remaining - t) < .06f) cost += 100 * k;
            else if (w.remaining > t) cost += 8 / (1 + 2 * (w.remaining - t));
        }
        for (const auto &w : r.waves) {
            const float wx = x - w.x, wy = y - w.y;
            if (std::abs(std::hypot(wx, wy) - w.radius - w.speed * t) < Wave::edge + 16 &&
                std::abs(std::remainder(std::atan2(wy, wx) - w.door, circle)) > w.half - .05f)
                cost += 70 * k;
        }
        for (const auto &q : r.pools)
            if (std::hypot(x - q.x, y + 12 - q.y) < q.radius + 6) cost += 5;
        for (const auto &b : r.beams) {
            const float a = b.angle + b.spin * std::max(0.f, t - b.warn), c = std::cos(a), s = std::sin(a);
            const float bx = x - b.x, by = y - b.y;
            if (bx * c + by * s > 0 && std::abs(by * c - bx * s) < b.half + p.radius + 12) cost += b.warn > t ? 6 : 90 * k;
        }
        for (const auto &e : r.enemies) {
            if (e.role==Enemy::Satellite || (e.kind==Kind::Boss && r.bossOf(e).style==Style::Sun) || e.role==Enemy::Mirror || e.role==Enemy::Half || (e.kind==Kind::Boss && r.bossOf(e).style==Style::Crystal) || e.role==Enemy::IceWall || e.role==Enemy::ShadowDragon || (e.kind==Kind::Boss && r.bossOf(e).style==Style::Frost) || e.role==Enemy::Stinger || (e.kind==Kind::Boss && r.sand.diving) || e.ward || e.veil > 0 || e.hop > 0 || e.tired > 0) continue;
            const float gap = std::hypot(e.x - x, e.y - y) - e.radius - p.radius;
            if (gap < 14 && !(e.kind==Kind::Boss && r.reaper.recovery>t)) cost += 40 * k;
            if (e.slash > 0 && e.slash < t + .12f) { // The marked line of a foe that blinked.
                const float ex = x - e.x, ey = y - e.y;
                const float along = ex * e.heading.x + ey * e.heading.y, off = std::abs(ey * e.heading.x - ex * e.heading.y);
                if (along > -30 && along < e.slashReach() + p.radius && off < e.slashHalf() + p.radius) cost += 60 * k;
            }
            if (e.cast > 0 || e.charge > 0) {
                const float ex = x - e.x, ey = y - e.y;
                const float along = ex * e.heading.x + ey * e.heading.y, off = std::abs(ey * e.heading.x - ex * e.heading.y);
                if (along > -20 && along < 520 && off < e.radius + p.radius + 8) cost += 25 * k;
            }
        }
    }
    const float x = p.x + vx * .6f, y = p.y + vy * .6f;
    if (r.sea.active(Skill::Flood)) {
        float best = 1e9f;
        for (int j=std::min(2,r.sea.sunk()+1);j<3;++j)
            best = std::min(best,std::hypot(x-r.sea.sites[j].x,y-r.sea.sites[j].y));
        cost += std::max(0.f,best-58)*.85f;
    } else if (!r.havens.empty()) {
        float best = 1e9f;
        for (const auto &h : r.havens)
            best = std::min(best, std::max(0.f, std::hypot(x - h.x, y - h.y) - h.radius * .7f));
        cost += best * .5f;
    } else {
        // Stay within reach of a stone, or else of the boss.
        float tx = p.x, ty = p.y, near = 1e9f;
        for (const auto &e : r.enemies)
            if ((e.ward || e.role == Enemy::Tentacle) && std::hypot(e.x - p.x, e.y - p.y) < near) {
                near = std::hypot(e.x - p.x, e.y - p.y);
                tx = e.x;
                ty = e.y;
            }
        if (near > 1e8f && lord) {
            const bool eyes=r.reaper.move==Run::Reaper::Blink && lord->veil<=.3f;
            tx = eyes ? lord->goal.x : lord->x;
            ty = eyes ? lord->goal.y : lord->y;
        }
        Vec goal;
        if (looting && !lord && !r.bossRoom() && prize(r, goal)) {
            const float gap = std::hypot(goal.x - x, goal.y - y);
            // Circle the guards instead of standing between them.
            cost += .05f * (r.fort.state == FortState::Fighting && goal.x == r.fort.x && goal.y == r.fort.y ? std::abs(gap - 260) : gap);
        } else if (near < 1e8f || lord) cost += .06f * std::abs(std::hypot(tx - x, ty - y) - reach);
        else if (!r.gems.empty()) { // Nobody to fight up close, so gather experience.
            float best = 1e9f;
            for (const auto &g : r.gems)
                best = std::min(best, std::hypot(g.x - x, g.y - y));
            cost += .03f * std::min(best, 900.f);
        }
    }
    const float edge = std::min({x - r.left, r.right - x, y - r.top, r.bottom - y});
    if (edge < 300) cost += (300 - edge) * .1f;
    return cost;
}

inline Move dodge(const Run &r) {
    float reach = Run::melee(r.hero) ? 105.f : 230.f;
    if (r.boss() && r.bossOf(*r.boss()).style==Style::Abyss && Run::melee(r.hero)) {
        if (r.queen.move==Run::Queen::Lash || r.queen.move==Run::Queen::Eels ||
            r.queen.move==Run::Queen::Surge || r.queen.move==Run::Queen::Jet) reach=235;
        else reach=r.hero==3 ? 88.f : r.hero==5 ? 130.f : 110.f;
    }
    // Follow the red eyes and use the half-second opening after the last cut.
    if (r.reaper.recovery>0 && Run::melee(r.hero)) reach=75;
    if (r.boss() && r.bossOf(*r.boss()).style==Style::Sand && Run::melee(r.hero)) {
        // Stay inside the volley threshold, then leave enough room to sidestep the mound.
        if (r.hero==1) reach=r.sand.diving ? 140.f : 105.f;
        else if (r.hero==5) reach=r.sand.diving ? 165.f : 95.f;
        else reach=r.sand.diving ? 160.f : 90.f;
    }
    if (r.boss() && r.bossOf(*r.boss()).style==Style::Abyss && !Run::melee(r.hero)) reach=r.hero==0 ? 155.f : 185.f;
    Move best;
    const auto flying = tracks(r);
    float least = danger(r, flying, 0, 0, reach);
    for (int i = 0; i < 16; ++i) {
        const float a = circle * float(i) / 16, c = std::cos(a), s = std::sin(a);
        const float cost = danger(r, flying, c * r.player.speed, s * r.player.speed, reach);
        if (cost < least) {
            least = cost;
            best = {c, s};
        }
    }
    best.dash = least > 75 && r.player.dashCooldown == 0;
    return best;
}

// An ordinary player: sees the field late and carries on in the mind what was already moving, without knowing what the
// boss picks next. Changes course a few times a second, misses some cues and forgets some dashes.
// The yardstick for "a normal player wins about 30%" of a boss.
struct Human {
    inline static int late = 30, pause = 10, miss = 30; // Ticks between event and answer, ticks between looks, looks missed in a hundred.
    std::vector<Run> seen; // The newest first, one for each look.
    std::array<Move, 64> walked{};
    Move move;
    int n{};
    std::mt19937 slip;
    explicit Human(unsigned seed) : slip(seed * 7 + 5) {}
    Move step(const Run &r) {
        if (n % pause == 0) {
            const std::size_t back = std::size_t(late / pause) + 1;
            if (seen.size() == back) seen.pop_back();
            seen.insert(seen.begin(), r);
            move.dash = false;
            if (seen.size() == back && int(slip() % 100) >= miss) {
                Run guess = seen.back();
                guess.stir(slip());
                for (int i = n - late / pause * pause; i < n && guess.phase == Phase::Playing; ++i) {
                    const Move &m = walked[std::size_t(i % 64)];
                    guess.tick(m.dx, m.dy, m.dash);
                }
                guess.player.x = r.player.x;
                guess.player.y = r.player.y;
                guess.player.dashCooldown = r.player.dashCooldown;
                move = dodge(guess);
                if (slip() % 4 == 0) move.dash = false;
            }
        }
        walked[std::size_t(n++ % 64)] = move;
        return move;
    }
};

// Worth of each card below 33 to the pilot, for picking between two skills.
constexpr int preference[] = {4, 0, 3, 3, 5, 1, 8, 7, 6, 5, 2, 6, 1, 4, 3, 4, 0, 4, 0, 4, 0,
                              4, 4, 4, 4, 5, 4, 5, 4, 5, 4, 5, 4};
inline int favorite(const Run &r) {
    // The kind closest to a merge at the star on offer, then the stronger kind.
    auto worth = [&](int i) {
        const int id = r.choices[i], star = r.stars[i];
        int same = 0, any = 0;
        for (const auto &p : r.cards)
            if (p.card == id) { ++any; same += p.star == star; }
        constexpr std::array kinds{3, 4, 5, 43, 44, 45, 46, 42, 41};
        const auto rank = std::find(kinds.begin(), kinds.end(), id) - kinds.begin();
        return 100 * std::min(same, 2) + 20 * std::min(any, 3) - int(rank);
    };
    int slot = 0;
    for (int i = 1; i < 3; ++i)
        if (worth(i) > worth(slot)) slot = i;
    return slot;
}

// Spends a spell on a boss or a crowd.
inline void cast(Run &r) {
    if (r.ritual || (r.enemies.size() < 40 && !r.boss())) return;
    for (int i = 0; i < spellCount; ++i)
        if (r.spells[std::size_t(i)] > 0) {
            r.castSpell(Spell(i));
            return;
        }
}

// Takes every step of the tree at hand, along the way that adds the most for its length.
inline void grow(Run &r) {
    // Worth of a small node of each Upgrade.
    constexpr std::array<float, upgradeCount> taste{1, .3f, .2f, .5f, .5f, .6f, .4f, .8f, .3f, .05f, .05f, .2f};
    for (bool more = true; more;) {
        more = false;
        float best = 0;
        std::vector<int> way;
        for (int i = 0; i < int(r.tree.size()); ++i) {
            auto to = r.wayTo(i);
            if (to.empty() || int(to.size()) > std::max(1, r.budget())) continue;
            float sum = 0;
            for (int n : to) sum += taste[r.statOf(n)] * r.gain(n) / r.stats[r.statOf(n)].gain[0];
            if (sum / float(to.size()) > best) best = sum / float(to.size()), way = std::move(to);
        }
        if (!way.empty()) more = r.upgrade(way.front());
    }
}
} // namespace pilot
