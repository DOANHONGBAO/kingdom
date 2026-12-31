// Experience: every kill leaves a gem, and levels raise health and damage, never speed or recovery.
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr std::size_t maxGems = 120; // Bounds the work per frame. No experience is lost to it.

float gap(const Gem &g, float x, float y) { return std::hypot(g.x - x, g.y - y); }
} // namespace

int Run::xpNeeded() const {
    const float n = float(journal.level - 1);
    return int(std::round(growth_.first + growth_.step * n + growth_.curve * n * n));
}

float Run::levelBonus(int stat) const {
    if (stat == 0) return float(journal.level / growth_.hpEvery);
    return float(journal.level - 1) * growth_.damage + float(form()) * evolution_.damage;
}

void Run::dropGem(const Enemy &e) {
    if (journal.level >= maxLevel) return;
    const int value = growth_.worth[e.kind == Kind::Boss ? 4 : e.affix != Affix::None ? 3 : int(e.kind)];
    for (auto &g : gems)
        if (gap(g, e.x, e.y) < 28) {
            g.value += value;
            return;
        }
    if (gems.size() < maxGems) {
        gems.push_back({e.x, e.y, value});
        return;
    }
    // Full: the gem farthest from the player moves here and keeps what it was worth.
    auto &far = *std::max_element(gems.begin(), gems.end(), [&](const Gem &a, const Gem &b) {
        return gap(a, player.x, player.y) < gap(b, player.x, player.y);
    });
    far = {e.x, e.y, far.value + value};
}

void Run::gainXp(int amount) {
    if (journal.level >= maxLevel) return;
    journal.xp += amount;
    const int level = journal.level;
    while (journal.level < maxLevel && journal.xp >= xpNeeded()) {
        journal.xp -= xpNeeded();
        const float health = levelBonus(0), damage = 1 + levelBonus(1);
        const int before = form();
        ++journal.level;
        // Scale in place, so blessings and soldiers already on the field stay as they are.
        player.damage *= (1 + levelBonus(1)) / damage;
        player.maxHp += levelBonus(0) - health;
        player.hp += levelBonus(0) - health;
        levelTime = 2;
        if (journal.level % rollEvery == 0) ++journal.rolls;
        if (form() > before) evolve();
    }
    if (journal.level >= maxLevel) journal.xp = 0;
    if (journal.level > level) cue({Cue::LevelUp, player.x, player.y});
}

void Run::tickGems() {
    levelTime = std::max(0.f, levelTime - dt);
    int gained = 0;
    std::erase_if(gems, [&](Gem &g) {
        const float d = gap(g, player.x, player.y);
        if (d < player.radius + 12) {
            gained += g.value;
            return true;
        }
        if (d < growth_.magnet) {
            const float step = std::min(d, 460 * dt);
            g.x += (player.x - g.x) / d * step;
            g.y += (player.y - g.y) / d * step;
        }
        return false;
    });
    if (gained) {
        cue({Cue::Gem, player.x, player.y});
        gainXp(gained);
    }
}
} // namespace arena
