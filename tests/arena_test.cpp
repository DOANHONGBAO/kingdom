#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace arena;
using Path = std::filesystem::path;
constexpr int roomTicks = 300 * 60;

void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

void checkMenu(const Path &data) {
    Run run(data, 1);
    check(run.phase == Phase::Menu && run.progress.stage == 1 && run.duration == 300,
          "Expected a fresh menu and five-minute rooms");
    check(!run.choose(0) && !run.upgrade(0) && !run.reroll() && !run.openChest(),
          "Accepted an unavailable menu action");
    Progress save;
    save.stage = 4;
    check(!run.restore(save), "Invalid stage restored");
    save.stage = 1;
    save.artifacts = {0};
    check(!run.restore(save), "Hero card restored as artifact");
    save.artifacts = {9, 9};
    check(!run.restore(save), "Duplicate artifacts restored");
    save.artifacts.clear();
    save.skills[0] = run.maxSkill + 1;
    check(!run.restore(save), "Skill cap bypassed");
    save.skills[0] = 0;
    save.points = 3;
    check(run.restore(save) && !run.upgrade(-1) && !run.upgrade(3), "Invalid skill branch accepted");
    for (int branch = 0; branch < 3; ++branch)
        check(run.upgrade(branch) && run.progress.skills[branch] == 1, "Skill did not advance");
    check(run.progress.points == 0 && !run.upgrade(0), "Spent skill points twice");
    Run base(data, 1);
    check(base.start() && run.start() && !run.start() && !run.restore(save),
          "Start or restore bypassed an active room");
    check(run.player.damage > base.player.damage && run.player.maxHp > base.player.maxHp &&
              run.player.speed > base.player.speed,
          "Skills did not change player stats");
    run.menu();
    check(run.phase == Phase::Menu && run.progress.skills[2] == 1, "Returning to menu lost skills");

    Run relic(data, 1);
    save.skills.fill(0);
    save.artifacts = {9, 10, 11, 12};
    check(relic.restore(save) && relic.start() && !relic.upgrade(0), "Changed skills mid-fight");
    check(relic.player.maxHp > base.player.maxHp && relic.player.damage > base.player.damage &&
              relic.player.firePeriod < base.player.firePeriod && relic.dashPeriod < base.dashPeriod,
          "Restored artifacts did not affect combat");
}

void upgrades(const Path &data) {
    Run plain(data, 3), run(data, 3);
    Progress save;
    save.points = 60;
    check(run.restore(save) && !run.upgrade(upgradeCount) && !run.upgrade(Drill), "Opened a locked upgrade");
    check(run.upgrade(Power) && !run.unlocked(Drill) && run.upgrade(Power) && run.unlocked(Drill),
          "Parent level did not open its child");
    int spent = 2;
    for (int id = 0; id < upgradeCount; ++id)
        while (run.upgrade(id))
            spent += run.tree[id].cost;
    for (int id = 0; id < upgradeCount; ++id)
        check(run.level(id) == run.tree[id].levels, "Could not finish the tree");
    check(run.progress.points == 60 - spent, "Upgrade prices do not add up");
    Run copy(data, 3);
    check(copy.restore(run.progress) && copy.progress.perks == run.progress.perks, "Upgrades not restored");
    save.perks[0] = run.tree[Drill].levels + 1;
    check(!copy.restore(save), "Upgrade cap bypassed");

    // Gold is granted once, however often the first room is entered.
    const int gold = int(run.bonus(Purse));
    check(run.start() && plain.start() && gold > 0 && run.journal.shards == gold && plain.journal.shards == 0,
          "Starting gold missing");
    run.menu();
    check(run.start() && run.journal.shards == gold, "Starting gold paid twice");
    check(run.dashPeriod < plain.dashPeriod && run.player.firePeriod < plain.player.firePeriod,
          "Speed upgrades had no effect");

    // Refined artifacts give their share more, and a mid-room refresh must not heal.
    Progress relic;
    relic.artifacts = {10};
    Run stone(data, 3), refined(data, 3);
    check(stone.restore(relic), "Could not hold an artifact");
    relic.perks[Refining - 3] = 3;
    check(refined.restore(relic) && stone.start() && refined.start(), "Could not refine an artifact");
    check(std::abs(refined.player.maxHp - stone.player.maxHp - 90 * refined.bonus(Refining)) < .01f,
          "Refining did not strengthen the artifact");

    // Armor softens a blow by its exact share.
    Progress plated;
    plated.perks[Plating - 3] = 3;
    Run armored(data, 3), bare(data, 3);
    check(armored.restore(plated) && armored.start() && bare.start(), "Could not wear armor");
    std::array<float, 2> lost{};
    for (int i = 0; i < 2; ++i) {
        Run &r = i ? armored : bare;
        r.shots.push_back({r.player.x, r.player.y, 0, 0, 5, 50, 1, true});
        r.tick();
        lost[i] = r.player.maxHp - r.player.hp;
    }
    check(lost[0] > 0 && std::abs(lost[1] / lost[0] - (1 - armored.bonus(Plating))) < .01f,
          "Armor share is wrong");

    run.menu();
    run.progress.stage = 3;
    run.progress.bestRoom = 2;
    run.progress.artifacts = {9, 12};
    const auto perks = run.progress.perks;
    check(run.newCampaign() && run.progress.stage == 1 && run.progress.bestRoom == 0 &&
              run.progress.perks == perks && run.progress.artifacts.size() == 2 && run.journal.shards == 0,
          "New campaign lost permanent progress");
    check(run.start() && !run.newCampaign(), "Restarted during a fight");
}

void stationary(const Path &data) {
    Run run(data, 42);
    check(run.start(), "Could not start survival");
    for (int n = 0; n < roomTicks && run.phase == Phase::Playing; ++n)
        run.tick();
    std::cout << "Idle: " << run.elapsed << "s, " << run.kills << " kills\n";
    check(run.phase == Phase::Lost && run.player.hp <= 0 && run.elapsed < run.duration,
          "Standing still should lose this encounter");
    const auto time = run.elapsed;
    run.tick(1, 0, true);
    check(run.elapsed == time && !run.openChest(), "Loss continued to simulate or pay out");
    check(run.start() && run.phase == Phase::Playing && run.room == 1 && run.elapsed == 0 &&
              run.player.hp == run.player.maxHp && run.shots.empty() && run.warnings.empty(),
          "Retry inherited room damage or hazards");
    const auto x = run.player.x;
    run.tick(1, 0, true);
    check(run.player.x > x && run.player.dashCooldown > 0, "Dash did not activate");
}

void roaming(const Path &data) {
    for (int sign : {-1, 1}) {
        Run run(data, 18);
        check(run.start() && run.right - run.left >= 3 * 1280 && run.bottom - run.top >= 3 * 650,
              "World should span several viewports");
        const auto &p = run.player;
        const float targetX = sign < 0 ? run.left + p.radius : run.right - p.radius;
        const float targetY = sign < 0 ? run.top + p.radius : run.bottom - p.radius;
        int farSpawns = 0;
        for (int n = 0; n < 1500; ++n) {
            run.tick(static_cast<float>(sign), static_cast<float>(sign), true);
            check(p.x >= run.left + p.radius && p.x <= run.right - p.radius &&
                      p.y >= run.top + p.radius && p.y <= run.bottom - p.radius,
                  "Dash escaped world bounds");
            const Vec c = run.cameraCenter();
            check(c.x == std::clamp(p.x, run.left + 640, run.right - 640) &&
                      c.y == std::clamp(p.y, run.top + 325, run.bottom - 325),
                  "Camera failed to follow player or clamp to map edge");
            for (const auto &e : run.enemies) {
                check(e.x >= run.left && e.x <= run.right && e.y >= run.top && e.y <= run.bottom,
                      "Enemy outside arena");
                if (e.age > 1.f / 60) continue;
                const auto dx = std::abs(e.x - c.x), dy = std::abs(e.y - c.y);
                check((dx > 640 || dy > 325) && std::hypot(dx, dy) < 1000,
                      "Enemies should spawn just outside the moving viewport");
                if (std::abs(p.x - 640) > 1500) ++farSpawns;
            }
        }
        check(p.x == targetX && p.y == targetY && farSpawns > 0 && run.phase == Phase::Playing,
              "Could not reach corner and keep fighting beyond the starting viewport");
    }
}

// A fixed clockwise movement pattern. The run uses ordinary damage and cooldowns.
void orbit(Run &run, int n) {
    const float angle = n * 0.008f;
    const float dx = 640 + 400 * std::cos(angle) - run.player.x;
    const float dy = 400 + 208 * std::sin(angle) - run.player.y;
    run.tick(dx, dy);
}

void movement(const Path &data) {
    Run run(data, 42), replay(data, 42);
    check(run.start() && replay.start(), "Could not start replay");
    for (int n = 0; n < roomTicks && run.phase == Phase::Playing; ++n) {
        orbit(run, n);
        orbit(replay, n);
        check(run.player.hp == replay.player.hp && run.kills == replay.kills &&
                  run.enemies.size() == replay.enemies.size() && run.phase == replay.phase,
              "Seeded replay diverged");
    }
    std::cout << "Orbit: " << run.elapsed << "s, " << run.kills << " kills, " << run.player.hp << '/'
              << run.player.maxHp << " HP\n";
    check(run.phase == Phase::Chest && run.kills > 0, "Orbit failed to reach chest");
}

void offers(const Run &run, bool artifacts) {
    auto ids = run.choices;
    std::sort(ids.begin(), ids.end());
    check(ids[0] >= 0 && ids[0] < ids[1] && ids[1] < ids[2] &&
              ids[2] < static_cast<int>(run.catalog.size()),
          "Repeated or invalid offer");
    for (int id : ids)
        check((run.catalog[id].category == Category::Artifact) == artifacts, "Wrong reward pool");
    if (artifacts) return;
    check(run.die >= 1 && run.die <= 6, "Not a d6");
    const auto expected = run.die <= 2   ? Category::Troop
                          : run.die <= 4 ? Category::Spell
                                         : Category::Hero;
    check(
        std::any_of(ids.begin(), ids.end(), [&](int i) { return run.catalog[i].category == expected; }),
        "Roll did not guarantee its category");
}

void effect(Run &run, int card) {
    if (card < 6) {
        check(run.allies.size() == (card < 3 ? 0u : 2u), "Incorrect soldier count");
        for (auto ally : run.allies)
            check(ally.card == card, "Wrong soldier type");
        check(run.count(card) == (card < 3 ? 2 : 1), "Card copy was not counted");
        return;
    }
    check(run.allies.empty(), "Spell summoned an ally");
    run.player.hp -= 10;
    const auto injured = run.player.hp;
    for (int n = 0; n < 300; ++n) {
        run.tick();
        if (card == 6 && std::any_of(run.effects.begin(), run.effects.end(),
                                     [](const Effect &e) { return !e.hostile && e.radius >= 200; }))
            return;
        if (card == 7 && std::count_if(run.shots.begin(), run.shots.end(),
                                       [](const Shot &s) { return !s.hostile; }) >= 12)
            return;
        if (card == 8 && run.player.hp > injured && run.player.hp <= run.player.maxHp) return;
    }
    throw std::runtime_error("Spell did not activate: " + run.catalog.at(card).name);
}

void dice(const Path &data) {
    Run source(data, 7);
    check(source.start(), "Could not set up chest fixture");
    source.phase = Phase::Chest; // Real transition is covered in campaign().
    std::array<bool, 6> faces{};
    std::array<bool, 9> cards{};
    cards[0] = cards[2] = true; // Only the chosen hero, card 1 by default, may be offered.
    for (int i = 0; i < 128; ++i) {
        check(source.openChest() && source.phase == Phase::Cards && source.canReroll &&
                  !source.openChest() && !source.choose(-1) && !source.choose(3),
              "Invalid chest action");
        offers(source, false);
        faces[source.die - 1] = true;
        for (int slot = 0; slot < 3; ++slot) {
            const int card = source.choices[slot];
            if (cards.at(card)) continue;
            Run branch = source;
            check(branch.choose(slot) && branch.room == 2 && branch.phase == Phase::Playing &&
                      branch.cards.size() == 1 && branch.cards.front() == card && !branch.choose(slot),
                  "Card choice missing, duplicated or not applied to next room");
            effect(branch, card);
            cards.at(card) = true;
        }
        const auto old = source.choices;
        check(source.reroll() && !source.canReroll && !source.reroll(), "Allowed more than one reroll");
        check(!std::is_permutation(old.begin(), old.end(), source.choices.begin()),
              "Reroll repeated offer");
        offers(source, false);
        source.phase = Phase::Chest;
    }
    check(std::find(faces.begin(), faces.end(), false) == faces.end(), "Missing die face");
    check(std::find(cards.begin(), cards.end(), false) == cards.end(), "Unreachable card");
}

Run chest(const Path &data, int hero, const std::vector<int> &deck, unsigned seed = 5) {
    Run run(data, seed);
    Progress save;
    save.bestRoom = 2;
    check(run.restore(save) && run.setHero(hero) && run.resume(deck, 3) && !run.setHero(0),
          "Could not set up squad fixture");
    run.phase = Phase::Chest;
    return run;
}

void squads(const Path &data) {
    // Three identical troop cards merge, and no deck can exceed the soldier limit.
    Run pair = chest(data, 1, {3, 3}), trio = chest(data, 1, {3, 3, 3});
    check(pair.allies.size() == 4 && !pair.evolved(3) && !pair.allies[0].evolved, "Evolved too early");
    check(trio.allies.size() == 3 && trio.evolved(3) && trio.allies[0].evolved && !trio.canTake(3),
          "Three copies did not evolve");
    Run crowd = chest(data, 1, {3, 3, 4, 4, 5, 5});
    check(int(crowd.allies.size()) == crowd.maxSoldiers && crowd.maxSoldiers == 10, "Soldier cap failed");
    for (int c : {3, 4, 5})
        check(std::any_of(crowd.allies.begin(), crowd.allies.end(), [&](auto &a) { return a.card == c; }),
              "A soldier type was squeezed out of the squad");
    // The chosen hero is the first of its three copies, and changing hero moves them all.
    Run mage = chest(data, 2, {2, 2});
    check(mage.evolved(2) && !mage.evolved(0) && mage.allies.empty(), "Hero did not evolve");
    mage.menu();
    check(mage.setHero(0) && mage.hero == 0 && !mage.setHero(3), "Could not change hero in the lobby");
    Run other = chest(data, 0, {2, 1});
    check(other.evolved(0) && other.cards == std::vector<int>{0, 0}, "Copies did not follow the hero");
    const float before = other.player.maxHp;
    other.phase = Phase::Playing;
    check(other.addCard(4) && other.allies.size() == 2 && other.player.maxHp == before && !other.addCard(9),
          "Card granted mid-room was not applied");
}

// The knight cuts every enemy around him at once, and only the knight does so.
void blades(const Path &data) {
    for (int hero = 0; hero < 3; ++hero) {
        Run run = chest(data, hero, {});
        run.phase = Phase::Playing;
        run.enemies.clear();
        for (float side : {-70.f, 70.f, 400.f}) {
            Enemy e;
            e.id = 1000 + int(side);
            e.x = run.player.x + side;
            e.y = run.player.y;
            e.radius = 15;
            e.hp = e.maxHp = 500;
            run.enemies.push_back(e);
        }
        run.tick();
        const bool both = run.enemies[0].hp < 500 && run.enemies[1].hp < 500;
        check(both == (hero == 1) && run.enemies[2].hp == 500, "Spinning slash hit the wrong enemies");
        check(std::any_of(run.cues.begin(), run.cues.end(),
                          [](auto &c) { return c.type == Cue::Slash; }) == (hero == 1),
              "Slash effect cue missing");
        for (int n = 0; n < 600; ++n) {
            run.player.hp = run.player.maxHp;
            run.tick();
        }
        check(run.cues.size() <= Run::maxCues, "Undrained cues grew without limit");
    }
}

void synergies(const Path &data) {
    for (int i = 0; i < 9; ++i) {
        Run probe(data, 1);
        const auto [a, b] = probe.pairs[i].cards;
        const int hero = a < 3 ? a : b == 8 ? 0 : 1; // Avoid a second pair with b.
        Run half = chest(data, hero, a < 3 ? std::vector<int>{} : std::vector<int>{a});
        check(!half.active(i) && half.completes(b) == i, "Half a pair opened a synergy");
        Run full = chest(data, hero, a < 3 ? std::vector<int>{b} : std::vector<int>{a, b});
        check(full.active(i) && full.completes(b) == -1, "Pair did not open its synergy");
    }
    // Meteor shower with the archer sets enemies on fire. Alone it does not.
    for (bool lit : {true, false}) {
        Run run = chest(data, lit ? 0 : 1, {7});
        run.phase = Phase::Playing;
        bool burned = false;
        for (int n = 0; n < 600 && run.phase == Phase::Playing; ++n) {
            run.tick();
            for (auto &e : run.enemies)
                burned |= e.burn > 0;
        }
        check(burned == lit, "Fire arrows did not match the synergy");
    }
    // The evolved spring revives once per room.
    Run spring = chest(data, 1, {8, 8, 8});
    spring.phase = Phase::Playing;
    auto kill = [&] {
        spring.player.invulnerable = 0;
        spring.shots.push_back({spring.player.x, spring.player.y, 0, 0, 5, 9999, 1, true});
        spring.tick();
    };
    kill();
    check(spring.phase == Phase::Playing && spring.player.hp > 0, "Evolved spring did not revive");
    kill();
    check(spring.phase == Phase::Lost, "Evolved spring revived twice");
}

void drafting(const Path &data) {
    for (unsigned seed = 1; seed <= 60; ++seed) {
        Run run = chest(data, seed % 3, {3, 3, 6}, seed);
        check(!run.lock(0) && !run.banish(0) && run.openChest(), "Draft tool worked outside a draft");
        offers(run, false);
        const int kept = run.choices[seed % 3];
        check(run.lock(seed % 3) && run.locked == kept, "Could not hold a card");
        check(run.reroll(), "Could not reroll");
        offers(run, false);
        auto shown = [&](int c) {
            return std::find(run.choices.begin(), run.choices.end(), c) != run.choices.end();
        };
        check(shown(kept), "Reroll dropped the held card");
        const int slot = run.choices[0] == kept ? 1 : 0;
        check(run.choose(slot) && run.locked == kept, "Another pick released the held card");
        run.phase = Phase::Chest;
        check(run.openChest() && shown(kept), "Held card missing from the next chest");
        int removed = 0;
        for (int tries = 0; tries < 9; ++tries)
            for (int i = 0; i < 3; ++i) {
                const int c = run.choices[i];
                if (!run.banish(i)) continue;
                ++removed;
                check(c >= 3 && !shown(c) && !run.canTake(c) && run.locked != c, "Banished card stayed");
            }
        check(removed == run.maxBanned, "Wrong number of banishes");
        for (int n = 0; n < 12; ++n) {
            run.phase = Phase::Chest;
            check(run.openChest(), "Draft ran out of cards");
            auto ids = run.choices;
            std::sort(ids.begin(), ids.end());
            check(ids[0] < ids[1] && ids[1] < ids[2], "Repeated card in an offer");
            int left = 0;
            for (int c = 0; c < 9; ++c)
                left += run.canTake(c);
            for (int c : ids)
                check(left < 3 || run.canTake(c), "Offered a card with no use");
            check(run.choose(0), "Could not take a card");
        }
    }
}

void campaign(const Path &data) {
    Run run(data, 2026);
    for (int stage = 1; stage <= 3; ++stage) {
        check(run.progress.stage == stage && run.start() && run.room == 1 &&
                  int(run.cards.size()) == 3 * (stage - 1),
              "Deck did not carry over to the next stage");
        for (int room = 1; room <= 3; ++room) {
            check(run.room == room && run.elapsed == 0 && !run.bossRoom() && !run.boss(),
                  "Wrong survival room after transition");
            const int points = run.progress.points;
            // Isolate transition timing from balance. movement() uses unmodified HP.
            run.player.hp = run.player.maxHp = 100000;
            for (int n = 0; n < roomTicks - 1; ++n)
                orbit(run, n);
            check(run.phase == Phase::Playing && run.elapsed < 300, "Survival ended too soon");
            run.tick();
            check(run.phase == Phase::Chest && run.elapsed == 300 && run.progress.points == points + 1,
                  "Expected one reward on tick 18000");
            run.tick();
            check(run.phase == Phase::Chest && run.elapsed == 300 && run.progress.points == points + 1,
                  "Chest did not pause combat and rewards");
            if (room == 1 && stage == 1) {
                Run repeat(data, 2026);
                check(repeat.restore(run.progress) && repeat.start(), "Cannot replay credited room");
                repeat.player.hp = repeat.player.maxHp = 100000;
                for (int n = 0; n < roomTicks; ++n)
                    orbit(repeat, n);
                check(repeat.phase == Phase::Chest && repeat.progress.points == run.progress.points,
                      "Reloading a credited room farmed extra skill points");
            }
            check(run.upgrade(room - 1) && run.openChest(), "Could not spend point or open chest");
            offers(run, false);
            check(run.choose(0) && int(run.cards.size()) == 3 * (stage - 1) + room,
                  "Deck lost cards");
            Run resumed(data, 99);
            check(resumed.restore(run.progress) && !resumed.resume({9}, 1) &&
                      !resumed.resume(run.cards, room + 2) && !resumed.resume(run.cards, 0),
                  "Accepted invalid checkpoint");
            check(resumed.resume(run.cards, room + 1) && resumed.room == room + 1 && resumed.cards == run.cards &&
                      resumed.allies.size() == run.allies.size() && resumed.bossRoom() == (room == 3),
                  "Could not resume saved deck and room");
        }
        check(run.bossRoom() && run.boss() && run.phase == Phase::Playing, "Missing boss after room 3");
        const auto deck = run.cards;
        const auto bossHealth = run.boss()->maxHp;
        // Armor may soften the blow and an evolved spring may revive once.
        for (int blow = 0; blow < 2 && run.phase == Phase::Playing; ++blow) {
            run.player.invulnerable = 0;
            run.shots.push_back({run.player.x, run.player.y, 0, 0, 5, run.player.maxHp * 5, 1, true});
            run.tick();
        }
        check(run.phase == Phase::Lost && run.start() && run.bossRoom() && run.boss() &&
                  run.boss()->hp == bossHealth && run.cards == deck,
              "Boss retry lost cards or room state");
        run.player.hp = run.player.maxHp = 100000;
        bool telegraph = false;
        int ticks = 0;
        const int purse = run.progress.points;
        while (ticks < roomTicks && run.phase == Phase::Playing) {
            orbit(run, ticks++);
            telegraph |= !run.warnings.empty();
        }
        std::cout << "Stage " << stage << ": " << bossHealth << " boss HP, " << ticks / 60.0
                  << "s against boss with boosted player HP\n";
        check(telegraph && run.phase == Phase::Artifacts, "Boss failed to warn or drop artifacts");
        offers(run, true);
        const int pick = run.choices[0];
        check(std::find(run.progress.artifacts.begin(), run.progress.artifacts.end(), pick) ==
                  run.progress.artifacts.end(),
              "Artifact already owned");
        check(run.choose(0) && run.progress.points == purse + run.bossCoins[stage - 1] &&
                  static_cast<int>(run.progress.artifacts.size()) == stage &&
                  run.progress.artifacts.back() == pick,
              "Missing persistent artifact");
        check(run.phase == (stage == 3 ? Phase::Victory : Phase::Menu), "Incorrect post-boss phase");
        Run loaded(data, 2026);
        check(loaded.restore(run.progress) && loaded.progress.skills == run.progress.skills &&
                  loaded.progress.points == run.progress.points &&
                  loaded.progress.artifacts == run.progress.artifacts &&
                  loaded.progress.stage == run.progress.stage,
              "Could not restore permanent progress");
    }
}

// Play with the public controls only, prioritizing damage skills, healing spells
// and the hourglass. Different standard libraries need not shuffle alike.
void balance(const Path &data) {
    constexpr int preference[] = {4, 0, 2, 3, 5, 1, 8, 7, 6, 5, 2, 6, 1, 4, 3};
    int victories = 0;
    for (unsigned seed = 1; seed <= 12; ++seed) {
        Run run(data, seed);
        run.setHero(seed % 3);
        for (int room = 0; room < 12; ++room) {
            if (run.phase == Phase::Menu) {
                if (run.progress.points && !run.upgrade(0)) run.upgrade(1);
                check(run.start(), "Balance run could not start a stage");
            }
            for (int n = 0; n < roomTicks && run.phase == Phase::Playing; ++n)
                orbit(run, n);
            if (run.phase == Phase::Lost) break;
            if (run.openChest() && std::all_of(run.choices.begin(), run.choices.end(),
                                               [&](int c) { return preference[c] < 3; }))
                check(run.reroll(), "Balance run could not reroll");
            int slot = 0;
            for (int i = 1; i < 3; ++i)
                if (preference[run.choices[i]] > preference[run.choices[slot]]) slot = i;
            if (!run.upgrade(0) && !run.upgrade(1)) run.upgrade(2);
            check(run.choose(slot), "Balance run could not claim reward");
        }
        if (run.phase == Phase::Victory) ++victories;
        std::cout << "  hero " << run.hero << " seed " << seed << ": stage " << run.progress.stage
                  << " room " << run.room << (run.phase == Phase::Victory ? " won" : " lost") << '\n';
    }
    std::cout << "Full campaigns with ordinary player stats and no retries: " << victories << "/12 won\n";
    check(victories > 0, "No full campaign victories across the twelve test seeds");
}
} // namespace

int main(int argc, char **argv) try {
    check(argc == 2, "Usage: arena_tests <dataDir>");
    const Path data(argv[1]);
    checkMenu(data);
    upgrades(data);
    stationary(data);
    roaming(data);
    dice(data);
    squads(data);
    blades(data);
    synergies(data);
    drafting(data);
    campaign(data);
    movement(data);
    balance(data);
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
