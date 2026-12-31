// Eclipse, elites, loot, secret rooms, run totals and personal bests.
#include "arena/Records.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <numeric>
#include <stdexcept>

namespace {
using namespace arena;
using Path = std::filesystem::path;

void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}
// Ticks once and takes the card of any level-up, so that a room plays through.
// Boosted health survives the pick, which recomputes stats.
void step(Run &run, float dx = 0, float dy = 0, bool dash = false) {
    run.tick(dx, dy, dash);
    while (run.phase == Phase::Cards && run.midRoom()) {
        const float hp = run.player.hp;
        check(run.rolled && run.choose(1), "Level-up card refused");
        if (hp > 500) run.player.hp = run.player.maxHp = hp;
    }
}

Run fresh(const Path &data, unsigned seed) {
    Run run(data, seed);
    check(run.start(), "Could not start a room");
    return run;
}
int elitesIn(const Run &run) {
    return int(std::count_if(run.enemies.begin(), run.enemies.end(),
                             [](const Enemy &e) { return e.affix != Affix::None; }));
}

void eclipse(const Path &data) {
    Run run = fresh(data, 3);
    check(run.darkness() == 0, "Room should open in daylight");
    float last = 0, earlyHp = 0, lateHp = 0;
    int peak = 0, elites = 0, seen = 0, affixes = 0;
    while (run.phase == Phase::Playing) {
        run.player.hp = run.player.maxHp = 100000;
        run.portal = {};
        step(run, std::cos(run.elapsed), std::sin(run.elapsed));
        check(run.darkness() >= last, "Eclipse should only deepen");
        last = run.darkness();
        const int now = elitesIn(run);
        if (now > seen) elites += now - seen;
        seen = now;
        peak = std::max(peak, int(run.enemies.size()));
        for (auto &e : run.enemies)
            if (e.affix != Affix::None)
                affixes |= 1 << int(e.affix);
            else if (e.kind == Kind::Walker && !e.small)
                (run.elapsed < 60 ? earlyHp : lateHp) = e.maxHp;
    }
    check(last > .99f && lateHp > earlyHp * 1.04f, "Late enemies should be tougher");
    check(elites == 3 && affixes != 0, "Expected three elites in a survival room");
    check(peak <= 112, "Enemy cap exceeded");
    check(run.drops.empty() && run.journal.shards > 0, "Leftover loot should be collected at the end");
    std::cout << "Room peak " << peak << " enemies, " << run.journal.shards << " shards\n";

    Run boss(data, 3);
    boss.progress.bestRoom = 2;
    check(boss.resume({3, 5}, 3), "Could not enter boss room");
    for (int i = 0; i < 6000; ++i) {
        boss.player.hp = boss.player.maxHp = 100000;
        step(boss);
        check(boss.darkness() == 0 && elitesIn(boss) == 0 && !boss.portal.open, "Omens leaked into boss room");
        if (boss.phase != Phase::Playing) break;
    }
}

void elite(const Path &data) {
    Run run = fresh(data, 8);
    int affixes = 0;
    for (unsigned seed = 1; seed < 40 && affixes != 14; ++seed) {
        Run r = fresh(data, seed);
        bool warned = false, charged = false;
        while (r.phase == Phase::Playing && r.elapsed < 125) {
            r.player.hp = r.player.maxHp = 100000;
            r.player.damage = r.elapsed < 90 ? 35 : .01f;
            r.portal = {};
            step(r);
            for (auto &e : r.enemies) {
                if (e.affix == Affix::None) continue;
                affixes |= 1 << int(e.affix);
                charged |= e.charge > 0;
                warned |= e.affix == Affix::Ember && !r.warnings.empty();
                check(e.x >= r.left && e.x <= r.right && e.y >= r.top && e.y <= r.bottom, "Elite left the map");
            }
        }
        const bool fury = std::any_of(r.enemies.begin(), r.enemies.end(),
                                      [](const Enemy &e) { return e.affix == Affix::Fury; });
        const bool ember = std::any_of(r.enemies.begin(), r.enemies.end(),
                                       [](const Enemy &e) { return e.affix == Affix::Ember; });
        check(!fury || charged, "Fury never charged");
        check(!ember || warned, "Ember never marked the ground");
        run = r;
    }
    check(affixes == 14, "Not every affix appears");

    const auto at = std::find_if(run.enemies.begin(), run.enemies.end(),
                                 [](const Enemy &e) { return e.affix != Affix::None; });
    check(at != run.enemies.end(), "Missing elite");
    at->hp = 0;
    step(run);
    const auto box = std::find_if(run.drops.begin(), run.drops.end(), [](const Drop &d) { return d.chest; });
    check(run.journal.elites == 1 && box != run.drops.end(), "Elite did not drop a chest");
    const int shards = run.journal.shards;
    box->x = run.player.x;
    box->y = run.player.y;
    step(run);
    check(std::accumulate(run.journal.boons.begin(), run.journal.boons.end(), 0) == 1 &&
              run.journal.shards >= shards + 12,
          "Chest gave no boon or shards");
}

void secrets(const Path &data) {
    int kinds = 0, portals = 0;
    for (unsigned seed = 1; seed <= 60; ++seed) {
        Run run = fresh(data, seed);
        while (run.phase == Phase::Playing && !run.portal.open && run.elapsed < 200) {
            run.player.hp = run.player.maxHp = 1000;
            step(run);
        }
        if (!run.portal.open) continue;
        ++portals;
        check(std::hypot(run.portal.x - run.player.x, run.portal.y - run.player.y) > 700, "Portal in plain view");
        run.player.x = run.portal.x;
        run.player.y = run.portal.y;
        step(run);
        if (run.phase == Phase::Playing) step(run); // A level-up may have taken the first one.
        check(run.phase == Phase::Event && !run.portal.open, "Portal did not open the pit");
        const float time = run.elapsed;
        step(run, 1, 1);
        check(run.elapsed == time, "Room kept running behind the pit");
        check(!run.decide(-1) && !run.decide(3), "Accepted an invalid option");
        const int bit = 1 << int(run.spellOffer);
        if (kinds & bit) continue;
        kinds |= bit;
        for (int slot = 0; slot < 3; ++slot) {
            Run branch = run;
            branch.player.hp = branch.player.maxHp * .8f;
            const int cost = branch.price(slot);
            branch.journal.shards = cost - 1;
            if (cost) check(!branch.decide(slot), "Bought without enough shards");
            branch.journal.shards = cost;
            check(branch.decide(slot) && branch.phase == Phase::Playing && branch.player.hp > 0 &&
                      branch.journal.shards >= 0 && branch.player.invulnerable > 0,
                  "Option did not return safely to the fight");
            step(branch);
            check(branch.elapsed > time, "Fight did not continue");
            check(std::accumulate(branch.spells.begin(), branch.spells.end(), 0) == (slot == 0), "The pit gave the wrong thing");
        }
    }
    check(kinds == 15, "Not every spell is offered");
    std::cout << "Portals in " << portals << "/60 rooms\n";
}

void levels(const Path &data) {
    Run run = fresh(data, 4);
    check(run.journal.level == 1 && run.journal.xp == 0 && run.gems.empty(), "Run should open at level 1");
    // Every kill leaves its worth on the ground or in the pocket, even past the gem limit.
    auto held = [&] {
        int sum = run.journal.xp;
        for (auto &g : run.gems)
            sum += g.value;
        return sum;
    };
    const float hp = run.player.maxHp, damage = run.player.damage, dash = run.dashPeriod, speed = run.player.speed;
    for (int i = 0; i < 40; ++i) {
        Enemy e;
        e.x = run.player.x + 400 + 40 * (i % 8);
        e.y = run.player.y + 60 * (i / 8);
        run.enemies.push_back(e); // No health left, so the next tick removes it.
    }
    step(run);
    check(run.kills == 40 && held() == 40 * 2 && run.journal.level == 1, "Kills did not leave experience");
    for (int i = 0; i < 400; ++i) {
        Enemy e;
        e.x = run.player.x + 300 + 40 * (i % 40);
        e.y = run.player.y + 300 + 40 * (i / 40);
        run.enemies.push_back(e);
    }
    step(run);
    check(run.gems.size() <= 120 && held() == 440 * 2, "Gem limit lost experience");

    // One gem in reach flies in and lifts the hero, soldiers and blessings untouched.
    run.gems = {{run.player.x + 120, run.player.y, run.xpNeeded()}};
    run.addCard(3);
    const auto soldiers = run.allies.size();
    for (int i = 0; i < 60 && !run.gems.empty(); ++i) {
        run.enemies.clear();
        step(run);
    }
    check(run.journal.level == 2 && run.levelTime > 0 && run.allies.size() == soldiers, "Gem gave no level");
    check(run.player.maxHp == hp && run.player.damage > damage && run.dashPeriod == dash && run.player.speed == speed,
          "Level did not raise damage, raised health too early, or changed dash or speed");
    const float grownHp = run.player.maxHp, grownDamage = run.player.damage, grownDash = run.dashPeriod;
    run.addCard(4); // Rebuilding stats must agree with raising them in place.
    check(std::abs(run.player.maxHp - grownHp) < .01f && std::abs(run.player.damage - grownDamage) < .01f &&
              std::abs(run.dashPeriod - grownDash) < .001f,
          "Card pick changed level bonuses");
    run.gems = {{run.player.x, run.player.y, 1000000}};
    step(run);
    check(run.journal.level == run.maxLevel && run.journal.xp == 0, "Level cap failed");
    run.player.hp = 0;
    step(run);
    check(run.phase == Phase::Lost && run.start() && run.journal.level == 1 &&
              std::abs(run.player.damage - damage) < .01f,
          "Retry kept levels of the lost attempt");
}

void totals(const Path &data) {
    Run run(data, 5);
    run.progress.bestRoom = 2;
    run.journal.shards = 7;
    run.journal.level = 6;
    run.journal.xp = 9;
    check(run.resume({4}, 3) && run.entry.shards == 7, "Entrance snapshot missing");
    double before = run.boss()->hp;
    for (int i = 0; i < 300 && run.boss(); ++i) {
        run.player.hp = run.player.maxHp = 100000;
        step(run);
    }
    const auto &d = run.journal.damage;
    check(d[0] == 0 && d[2] > 0 && d[5] > 0 && d[8] == 0 && d[4] == 0, "Damage credited to the wrong card");
    if (run.boss()) {
        before -= run.boss()->hp;
        check(std::accumulate(d.begin(), d.end(), 0.) >= before - 1, "Boss damage missing from totals");
    }
    run.player.hp = 0;
    step(run);
    check(run.phase == Phase::Lost && run.journal.damage[2] > 0, "Summary lost its totals");
    const Path file = std::filesystem::temp_directory_path() /
                      ("kingdom-records-" + std::to_string(std::random_device{}()) + ".json");
    Records records;
    records.file = file;
    run.journal.kills = 12;
    records.submit(run);
    check((records.beaten & Records::Kills) && (records.beaten & Records::Damage) && records.kills == 12,
          "First run should set records");
    records.submit(run);
    check(records.beaten == 0, "Equal run beat its own record");
    check(records.write(run, 3, Phase::Menu), "Could not write records");
    Run loaded(data, 5);
    Records again;
    again.file = file;
    check(again.read(loaded, 3, Phase::Menu) && again.kills == 12 && loaded.journal.shards == 7 &&
              loaded.journal.level == 6 && loaded.journal.xp == 9 &&
              loaded.journal.kills == 0,
          "Records or entrance totals not restored");
    Run other(data, 5);
    check(again.read(other, 1, Phase::Menu) && other.journal.shards == 0, "Totals attached to another save");
    std::ofstream(file) << "{broken";
    check(!again.read(other, 1, Phase::Menu), "Accepted a broken records file");
    std::filesystem::remove(file);
    check(run.start() && run.journal.kills == 0 && run.journal.shards == 7, "Retry kept gains of the lost attempt");

    run.phase = Phase::Chest;
    check(!run.trade(), "Traded without shards");
    run.journal.shards = run.tradeCost();
    check(run.trade() && run.journal.shards == 0 &&
              std::accumulate(run.journal.boons.begin(), run.journal.boons.end(), 0) == 1,
          "Trade gave no boon");
}
} // namespace

int main(int argc, char **argv) try {
    check(argc == 2, "Usage: omens_tests <dataDir>");
    const Path data(argv[1]);
    eclipse(data);
    elite(data);
    secrets(data);
    levels(data);
    totals(data);
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
