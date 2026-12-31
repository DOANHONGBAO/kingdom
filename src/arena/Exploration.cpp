#include "arena/Run.hpp"

#include <cmath>
#include <numbers>

namespace arena {
void Run::beginExploration() {
    fort = {};
    supplies.clear();
    if (bossRoom()) return;
    auto between = [&](int a, int b) { return std::uniform_int_distribution<int>(a, b)(mapRng_); };
    // A campaign room holds one chest of each kind, the first before the middle of the span and the second
    // after it. A trial rolls once for a single chest.
    const bool lucky = std::bernoulli_distribution(exploration_.chance)(mapRng_);
    supplyTick_ = !trial() ? between(60 * exploration_.earliest, supplyMiddle())
                  : lucky  ? between(60 * exploration_.earliest, 60 * exploration_.latest) : -1;
    supplyMagnet_ = between(0, 1) != 0;
    // Anywhere with a safe approach from spawn and space for dodging on all four sides.
    do {
        fort = {float(between(int(left) + 350, int(right) - 350)), float(between(int(top) + 350, int(bottom) - 350)), FortState::Sealed};
    } while (std::hypot(fort.x - player.x, fort.y - player.y) < 1000);
}

int Run::supplyMiddle() const { return 30 * (exploration_.earliest + exploration_.latest); }

void Run::openSupply(bool magnet) {
    if (!magnet) {
        const float before = player.hp;
        heal(std::ceil(player.maxHp * exploration_.heal));
        announce("Bình máu   + " + std::to_string(int(std::round(player.hp - before))) + " HP");
        return;
    }
    int xp = 0, gold = 0;
    for (const auto &g : gems) xp += g.value;
    gems.clear();
    std::erase_if(drops, [&](const Drop &d) {
        if (d.chest) return false;
        ++gold;
        return true;
    });
    journal.shards += gold;
    gainXp(xp);
    announce("Nam châm   +" + std::to_string(xp) + " EXP   +" + std::to_string(gold) + " vàng");
}

void Run::tickExploration() {
    auto distance = [&](float x, float y) { return std::hypot(player.x - x, player.y - y); };
    if (ticks_ == 3 * 60 && progress.stage == 1 && !trial() && fort.state == FortState::Sealed)
        announce("Có pháo đài giấu kho báu. Tìm thành đỏ trên bản đồ nhỏ");
    if (ticks_ == supplyTick_ && ticks_ < limit_ - 10 * 60) {
        const bool magnet = supplyMagnet_;
        if (!trial() && ticks_ <= supplyMiddle()) { // The other kind follows.
            supplyTick_ = std::uniform_int_distribution<int>(supplyMiddle() + 1, 60 * exploration_.latest)(mapRng_);
            supplyMagnet_ = !magnet;
        }
        // Reflect at the world edges. A chest never lands on top of the player or inside a fort.
        auto place = [](float at, float delta, float low, float high) {
            return at + delta < low + 45 || at + delta > high - 45 ? at - delta : at + delta;
        };
        for (int i = 0; i < 12; ++i) {
            float a = std::uniform_real_distribution<float>(0, 2 * std::numbers::pi_v<float>)(mapRng_);
            float x = place(player.x, 590 * std::cos(a), left, right);
            float y = place(player.y, 360 * std::sin(a), top, bottom);
            if (fort.state != FortState::Absent && std::hypot(x - fort.x, y - fort.y) < 380) continue;
            supplies.push_back({x, y, magnet});
            announce(magnet ? "Rương gỗ chứa nam châm xuất hiện" : "Rương gỗ chứa bình máu xuất hiện");
            break;
        }
    }
    std::erase_if(supplies, [&](const Supply &s) {
        if (distance(s.x, s.y) > player.radius + 24) return false;
        if (!s.magnet && player.hp >= player.maxHp) return false;
        if (s.magnet && gems.empty() && std::none_of(drops.begin(), drops.end(),
                [](const Drop &d) { return !d.chest; })) return false;
        openSupply(s.magnet);
        return true;
    });

    const float gap = distance(fort.x, fort.y);
    if (fort.state == FortState::Sealed && gap <= Fort::trigger) {
        fort.state = FortState::Fighting;
        fort.guards = 3;
        // Spawn on the inside of the activation circle. Give each cast a different start time.
        for (int i = 0; i < fort.guards; ++i) {
            spawnElite(i == 0 ? Affix::Ember : Affix::Fury);
            auto &e = enemies.back();
            e.sentinel = true;
            e.x = fort.x + (i == 0 ? 0 : i == 1 ? -138 : 138);
            e.y = fort.y + (i == 0 ? -92 : 65);
            e.cooldown = 1 + i * .65f;
            e.hp = e.maxHp *= progress.stage == 1 && !trial() ? exploration_.firstHp : exploration_.hp;
            e.power *= exploration_.damage;
        }
        announce("Pháo đài   ·   Hạ cả 3 hộ vệ để mở rương vàng");
    } else if (fort.state == FortState::Fighting && gap > Fort::retreat) {
        std::erase_if(enemies, [](const Enemy &e) { return e.sentinel; });
        fort.guards = 0;
        fort.state = FortState::Sealed;
        announce("Đã rút lui   ·   Hộ vệ trở lại pháo đài");
    } else if (fort.state == FortState::Unlocked && gap <= player.radius + 30) {
        fort.state = FortState::Cleared;
        const int boon = pick(boonCount);
        grant(boon);
        journal.shards += exploration_.gold;
        std::string loot = std::string("Chiếm thành   ·   ") + boonInfo[boon].name + "   +" +
                           std::to_string(exploration_.gold) + " vàng";
        if (!trial()) { // Trials have a fort every night, so theirs stay modest.
            loot += "   +" + std::to_string(exploration_.levels) + " cấp";
            for (int i = 0; i < exploration_.levels; ++i) {
                const int had = journal.xp; // Whole levels, on top of the experience already gathered.
                gainXp(xpNeeded() - had);
                if (journal.level < maxLevel) journal.xp = had;
            }
            const int item = shapeCard(hero);
            if (shapeOf(item) >= 0 && !ownsShape(hero) && std::bernoulli_distribution(exploration_.item)(mapRng_)) {
                progress.shapes |= 1 << hero;
                progress.worn |= 1 << hero;
                loot += "   ·   " + catalog[item].name;
            }
        }
        announce(loot);
    }
}
} // namespace arena
