// Foes that help the others in the first room of a stage. A herald keeps away and drives those around it
// into a red frenzy. A shield bearer steps between the hero and a herald or a shooter and stops his shots.
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr float circle = 2 * std::numbers::pi_v<float>;
constexpr float callTime = .9f, brokenTime = 1.8f, turnSpeed = 1.9f;
} // namespace

void Run::readEscorts(const nlohmann::json &cfg) {
    auto within = [](float value, float low, float high) {
        if (!(value >= low && value <= high)) throw std::runtime_error("Invalid escort setting");
        return value;
    };
    for (int i = 0; i < stageCount; ++i)
        escorts_.stages[i] = {int(within(cfg.at("first_seconds").at(i), 0, 600)), int(within(cfg.at("every_seconds").at(i), 1, 600)),
                              int(within(cfg.at("heralds").at(i), 0, 20)), int(within(cfg.at("guards").at(i), 0, 20))};
    escorts_.time = within(cfg.at("fervor_seconds"), .1f, 60);
    escorts_.rest = within(cfg.at("fervor_rest"), .1f, 60);
    escorts_.range = within(cfg.at("fervor_range"), 10, 2000);
    escorts_.speed = within(cfg.at("fervor_speed"), 1, 3);
    escorts_.damage = within(cfg.at("fervor_damage"), 1, 5);
    escorts_.taken = within(cfg.at("fervor_taken"), .1f, 1);
    escorts_.shield = within(cfg.at("shield_health"), .1f, 50);
    escorts_.blade = within(cfg.at("shield_blade"), 1, 20);
    for (int stage = 1; stage <= stageCount; ++stage)
        for (Trait trait : {Trait::Herald, Trait::Guard})
            if (std::count_if(breeds.begin(), breeds.end(), [&](auto &b) { return b.stage == stage && b.trait == trait; }) != 1)
                throw std::runtime_error("Every stage needs one herald and one shield bearer");
}

bool Run::raging(const Enemy &e) const { return e.fervor > 0; }
Trait Run::escort(const Enemy &e) const {
    if (e.breed < 0 || e.affix != Affix::None || e.kind == Kind::Boss) return Trait::None;
    const Trait trait = breeds[std::size_t(e.breed)].trait;
    return trait == Trait::Herald || trait == Trait::Guard ? trait : Trait::None;
}

// Breed of a helper that takes the place of the next ordinary foe, or -1. They come one at a time,
// so the room never holds more bodies than before.
int Run::nextEscort() {
    const auto &plan = escorts_.stages[progress.stage - 1];
    if (bossRoom() || ticks_ < 60 * plan.first || ticks_ < escortTick_) return -1;
    int heralds = 0, guards = 0;
    for (const auto &e : enemies) {
        heralds += e.hp > 0 && escort(e) == Trait::Herald;
        guards += e.hp > 0 && escort(e) == Trait::Guard;
    }
    // They march in pairs: a herald, and at once somebody to protect it.
    const bool herald = !paired_ && heralds < plan.heralds;
    if (!herald && guards >= plan.guards) {
        paired_ = false;
        return -1;
    }
    paired_ = herald;
    if (herald && progress.stage == 1 && !trial() && ticks_ < 60 * (plan.first + 5))
        announce("Quái cầm cờ làm cả bầy nổi điên, quái mang khiên chặn đạn. Hạ kẻ cầm cờ trước!");
    escortTick_ = ticks_ + (herald ? 30 : 60 * plan.every);
    for (int i = 0; i < int(breeds.size()); ++i)
        if (breeds[i].stage == progress.stage && breeds[i].trait == (herald ? Trait::Herald : Trait::Guard)) return i;
    return -1;
}

void Run::rally(const Enemy &herald) {
    for (auto &e : enemies) {
        if (e.hp <= 0 || e.kind == Kind::Boss || e.affix != Affix::None || e.role || e.ward || e.sentinel || escort(e) == Trait::Herald) continue;
        if (std::hypot(e.x - herald.x, e.y - herald.y) > escorts_.range + e.radius) continue;
        e.fervor = escorts_.time;
        e.patron = herald.id;
    }
}

// The frenzy ends with the life of whoever called it.
void Run::calm() {
    for (auto &e : enemies)
        if (e.fervor > 0 && std::none_of(enemies.begin(), enemies.end(), [&](const Enemy &h) { return h.id == e.patron && h.hp > 0; })) e.fervor = 0;
}

// True if the raised shield takes the blow that comes from this point. A blade hits it much harder than a shot.
// Stunned, or from behind, the bearer is open like anybody else.
bool Run::parry(Enemy &e, Vec from, float power, int card, bool blade) {
    if (e.bulwark <= 0 || e.hp <= 0 || e.daze > 0 || e.tired > 0) return false;
    const float dx = from.x - e.x, dy = from.y - e.y;
    if (dx * dx + dy * dy < 16 || std::abs(std::remainder(std::atan2(dy, dx) - e.facing, circle)) > Enemy::shieldArc) return false;
    if (card >= 0 && card == heroCard(hero)) power *= foeFactor();
    e.bulwark = std::max(0.f, e.bulwark - power * (blade ? escorts_.blade : 1));
    e.clang = .15f;
    const float c = std::cos(e.facing), s = std::sin(e.facing), reach = e.radius + Enemy::shieldReach;
    cue({Cue::Block, e.x + c * reach, e.y + s * reach, c, s, e.bulwark > 0 ? 14.f : 40.f, -1, true});
    if (e.bulwark <= 0) e.tired = brokenTime, e.cast = e.charge = 0;
    return true;
}

void Run::driveEscort(Enemy &e, float power, Vec &toward, float &forward, float &strafe, float &look) {
    const float dx = player.x - e.x, dy = player.y - e.y, gap = std::max(1.f, std::hypot(dx, dy));
    e.clang = std::max(0.f, e.clang - dt);
    if (escort(e) == Trait::Herald) {
        e.shout = std::max(0.f, e.shout - dt);
        if (e.tell > 0) { // Stands still while it calls, the best moment to strike it down.
            forward = 0;
            if ((e.tell -= dt) <= 0) {
                rally(e);
                e.shout = Enemy::shoutTime;
            }
            return;
        }
        // It never attacks. It runs back and forth at the edge of the fight, slower than the hero.
        const float side = std::sin(e.age * .7f + float(e.id)) > 0 ? 1.f : -1.f;
        forward = gap > 560 ? player.speed * 1.12f : gap > 390 ? e.speed * .6f : gap < 310 ? -e.speed * .8f : 0;
        strafe = gap > 560 ? 0 : side * e.speed * (gap < 310 ? .5f : .9f);
        look = (forward * dx - strafe * dy) / gap;
        if (e.cooldown > 0 || gap > 560) return;
        const auto near = std::count_if(enemies.begin(), enemies.end(), [&](const Enemy &o) {
            return o.hp > 0 && o.kind != Kind::Boss && o.affix == Affix::None && !o.sentinel && escort(o) != Trait::Herald &&
                   std::hypot(o.x - e.x, o.y - e.y) < escorts_.range;
        });
        if (near < 2) return;
        e.tell = e.tellSpan = callTime;
        e.cooldown = escorts_.time + escorts_.rest;
        return;
    }
    if (e.cast > 0 || e.charge > 0) {
        driveCharge(e, toward, forward, look);
        return;
    }
    if (e.bulwark > 0) {
        // The shield follows the hero slowly, so that he can run or dash around it.
        const float off = std::remainder(std::atan2(dy, dx) - e.facing, circle);
        e.facing += std::clamp(off, -turnSpeed * dt, turnSpeed * dt);
        const Enemy *friendly = nullptr;
        float best = 1e9f;
        for (const auto &o : enemies) {
            if (o.hp <= 0 || o.kind != Kind::Shooter || o.affix != Affix::None || o.sentinel || o.small) continue;
            const float far = std::hypot(o.x - e.x, o.y - e.y);
            if (far > 520 || std::hypot(o.x - player.x, o.y - player.y) > 600) continue;
            const float worth = far - (escort(o) == Trait::Herald ? 220.f : 0.f);
            if (worth < best) best = worth, friendly = &o;
        }
        if (friendly) {
            const float hx = player.x - friendly->x, hy = player.y - friendly->y, len = std::max(1.f, std::hypot(hx, hy));
            const float ahead = std::min(92.f, len * .5f);
            const float x = friendly->x + hx / len * ahead - e.x, y = friendly->y + hy / len * ahead - e.y, far = std::hypot(x, y);
            if (far > 1) toward = {x / far, y / far};
            forward = std::min(std::max(e.speed, player.speed * .62f), far * 5);
            look = dx;
            return;
        }
    }
    driveFoe(e, gap, power, forward, strafe, look);
}
} // namespace arena
