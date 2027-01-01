#include "arena/Run.hpp"
#include "arena/Save.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {
using namespace arena;
using Path = std::filesystem::path;
constexpr int roomTicks = 300 * 60;

void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

// Ticks once and takes the card of any level-up, so that a room plays through.
// Boosted health survives the pick, which recomputes stats.
void step(Run &run, float dx = 0, float dy = 0, bool dash = false) {
    run.tick(dx, dy, dash);
    while (run.phase == Phase::Cards && run.midRoom()) {
        const float hp = run.player.hp;
        check(run.rolled && run.choose(int(run.cards.size()) % 3), "Level-up card refused");
        if (hp > 500) run.player.hp = run.player.maxHp = hp;
    }
}

// The node of this stat beside the portrait, or -1.
int opening(const Run &run, int stat) {
    for (int i = 0; i < int(run.tree.size()); ++i)
        if (run.unlocked(i) && !run.owned(i) && run.statOf(i) == stat) return i;
    return -1;
}

// Every node, in an order that can be taken.
std::vector<int> everything(const Run &run) {
    Run rich = run;
    for (int id = 0; id < int(rich.tree.size()); ++id)
        for (int step : rich.wayTo(id)) rich.progress.trees[rich.hero].push_back(step);
    return rich.progress.trees[rich.hero];
}

void checkMenu(const Path &data) {
    Run run(data, 1);
    check(run.phase == Phase::Menu && run.progress.stage == 1 && run.duration == 300,
          "Expected a fresh menu and five-minute rooms");
    check(!run.choose(0) && !run.upgrade(0) && !run.reroll() && !run.openChest(),
          "Accepted an unavailable menu action");
    Progress save;
    save.stage = stageCount + 1;
    check(!run.restore(save), "Invalid stage restored");
    save.stage = 1;
    save.artifacts = {0};
    check(!run.restore(save), "Hero card restored as artifact");
    save.artifacts = {9, 9};
    check(!run.restore(save), "Duplicate artifacts restored");
    save.artifacts.clear();
    save.trees[1] = {int(run.tree.size())};
    check(!run.restore(save), "Unknown node restored");
    save.trees = {};
    save.merits = 3;
    check(run.restore(save) && !run.upgrade(-1) && !run.upgrade(int(run.tree.size())), "Invalid node accepted");
    const std::array<int, 3> firsts{opening(run, Power), opening(run, Vitality), opening(run, Tempo)};
    for (int node : firsts)
        check(node >= 0 && run.upgrade(node) && run.owned(node) && !run.upgrade(node), "A node beside the portrait did not open");
    check(run.progress.merits == 0 && !run.upgrade(opening(run, Drill)), "Spent a boss twice");
    Run base(data, 1);
    check(base.start() && run.start() && !run.start() && !run.restore(save),
          "Start or restore bypassed an active room");
    check(run.player.damage > base.player.damage && run.player.maxShield == base.player.maxShield &&
              run.player.firePeriod < base.player.firePeriod,
          "Skills did not change player stats");
    run.menu();
    check(run.phase == Phase::Menu && run.owned(firsts[2]), "Returning to menu lost skills");

    Run relic(data, 1);
    save.trees = {};
    save.artifacts = {9, 10, 11, 12};
    check(relic.restore(save) && relic.start() && !relic.upgrade(firsts[0]), "Changed skills mid-fight");
    check(relic.player.maxShield == base.player.maxShield && relic.player.damage > base.player.damage &&
              relic.player.firePeriod < base.player.firePeriod && relic.dashPeriod < base.dashPeriod,
          "Restored artifacts did not affect combat");
}

void upgrades(const Path &data) {
    Run plain(data, 3), run(data, 3);
    Progress save;
    save.merits = Run::maxPoints;
    check(run.restore(save), "Could not hold steps");
    const int first = opening(run, Power);
    const auto way = run.wayTo(int(run.tree.size()) - 1);
    check(way.size() > 2 && !run.upgrade(way.back()) && run.upgrade(way.front()) && run.wayTo(way.back()).size() == way.size() - 1,
          "The way to a node is wrong");
    check(run.upgrade(first) && std::abs(run.bonus(Power) - 3) < .001f, "A small node gives three points of power");
    int spent = 2;
    for (bool more = true; more;) {
        more = false;
        for (int id = 0; id < int(run.tree.size()); ++id)
            if (run.upgrade(id)) ++spent, more = true;
        run.progress.merits = Run::maxPoints; // More than one purse is needed for all of it.
    }
    for (int id = 0; id < int(run.tree.size()); ++id) check(run.owned(id), "Could not finish the tree");
    check(spent == int(run.tree.size()) && run.progress.points == 0, "Every node costs one step and no coins");
    Run copy(data, 3);
    check(copy.restore(run.progress) && copy.progress.trees == run.progress.trees, "Upgrades not restored");
    save.trees[1] = {way.back()};
    check(!copy.restore(save), "A node out of reach was restored");
    save.trees[1] = {first, first};
    check(!copy.restore(save), "A node was restored twice");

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
    relic.trees[1] = everything(refined);
    check(refined.restore(relic) && stone.start() && refined.start(), "Could not refine an artifact");
    auto blocked = [](Run &r) { // Blows that the stone heart stops in a minute and a half.
        int n = 0;
        for (int i = 0; i < 5400; ++i) {
            r.enemies.clear();
            r.warnings.clear();
            r.portal = {};
            r.player.hp = r.player.maxHp = 1000;
            r.player.shield = r.player.invulnerable = 0;
            r.shots = {{r.player.x, r.player.y, 0, 0, 5, 9, 1, true}};
            r.tick();
            n += r.player.hp == 1000;
        }
        return n;
    };
    check(blocked(stone) == 4 && blocked(refined) == 5,
          "Refining did not strengthen the artifact");

    // Armor stops its exact share, summed up over many blows of whole points.
    Progress plated;
    Run armored(data, 3), bare(data, 3);
    plated.trees[1] = everything(armored);
    check(armored.restore(plated) && armored.start() && bare.start(), "Could not wear armor");
    std::array<float, 2> lost{};
    for (int i = 0; i < 2; ++i) {
        Run &r = i ? armored : bare;
        r.player.hp = r.player.maxHp = 1000;
        r.player.shield = 0;
        for (int n = 0; n < 100; ++n) {
            r.enemies.clear();
            r.player.invulnerable = r.player.calm = 0;
            r.shots = {{r.player.x, r.player.y, 0, 0, 5, 1, 1, true}};
            r.tick();
            check(r.player.hp == std::floor(r.player.hp), "Health is not a whole number");
        }
        lost[i] = 1000 - r.player.hp;
    }
    check(lost[0] > 0 && std::abs(lost[1] / lost[0] - (1 - armored.bonus(Plating))) < .011f,
          "Armor share is wrong");

    run.menu();
    run.progress.stage = 3;
    run.progress.bestRoom = 2;
    run.progress.artifacts = {9, 12};
    const auto trees = run.progress.trees;
    check(run.newCampaign() && run.progress.stage == 1 && run.progress.bestRoom == 0 &&
              run.progress.trees == trees && run.progress.artifacts.size() == 2 && run.journal.shards == 0,
          "New campaign lost permanent progress");
    check(run.start() && !run.newCampaign(), "Restarted during a fight");

    // A full collection turns the boss chest into coins.
    run.progress.artifacts = {9, 10, 11, 12, 13, 14};
    run.phase = Phase::Artifacts;
    run.choices = {9, 10, 11};
    const int coins = run.progress.points;
    check(run.choose(0) && run.progress.points == coins + run.spareCoins && run.progress.artifacts.size() == 6,
          "A spare artifact paid nothing");
}

void stationary(const Path &data) {
    Run run(data, 42);
    check(run.start(), "Could not start survival");
    for (int n = 0; n < roomTicks && run.phase == Phase::Playing; ++n)
        step(run);
    std::cout << "Idle: " << run.elapsed << "s, " << run.kills << " kills\n";
    check(run.phase == Phase::Lost && run.player.hp <= 0 && run.elapsed < run.duration,
          "Standing still should lose this encounter");
    const auto time = run.elapsed;
    step(run, 1, 0, true);
    check(run.elapsed == time && !run.openChest(), "Loss continued to simulate or pay out");
    check(run.start() && run.phase == Phase::Playing && run.room == 1 && run.elapsed == 0 &&
              run.player.hp == run.player.maxHp && run.shots.empty() && run.warnings.empty(),
          "Retry inherited room damage or hazards");
    const auto x = run.player.x;
    step(run, 1, 0, true);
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
            step(run, static_cast<float>(sign), static_cast<float>(sign), true);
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
                if (e.age > 1.f / 60 || e.small) continue; // Halves appear where their parent fell.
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
    step(run, dx, dy);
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
    // Foes are meant to catch somebody who only walks in circles, but not at once. balance_test clears the room by dodging.
    check(run.elapsed > 30 && run.kills > 30, "The first room is over too soon");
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
    for (int i = 0; i < 3; ++i)
        check(run.canTake(run.choices[i]), "Offered a card that cannot be used");
    check(std::all_of(ids.begin(),ids.end(),troop) && ids[0]!=ids[1] && ids[1]!=ids[2], "The roll must offer the three soldiers and nothing else");
    int star = 2;
    if (run.rolled) {
        for (int d : run.dice)
            check(d >= 1 && d <= 6, "Not three d6");
        star = Run::quality(run.dice);
    } else
        check(run.dice == std::array<int, 3>{} && !run.canReroll, "A cleared room must pay a silver soldier without dice");
    for (int i = 0; i < 3; ++i)
        check(run.stars[i] == (run.choices[i] == run.locked ? run.lockedStar : star), "Star does not match the dice");
}

void effect(Run &run, Pick pick) {
    const int card = pick.card;
    check(run.star(card) == pick.star && run.allies.size() == 1, "Card lost its star or its soldier");
    for (auto ally : run.allies)
        check(ally.card == card && ally.star == pick.star, "Wrong soldier type");
}

void dice(const Path &data) {
    int rolls[4]{};
    for (int a = 1; a <= 6; ++a)
        for (int b = 1; b <= 6; ++b)
            for (int c = 1; c <= 6; ++c)
                ++rolls[Run::quality({a, b, c}) - 1];
    check(rolls[0] == 186 && rolls[1] == 24 && rolls[2] == 6 && rolls[3] == 0, "Wrong odds for the stars");
    check(Run::quality({6, 6, 6}) == 3 && Run::quality({3, 1, 2}) == 2 && Run::quality({6, 5, 4}) == 2 &&
              Run::quality({5, 6, 1}) == 1 && Run::quality({6, 6, 5}) == 1,
          "Wrong star for a roll");
    std::array<bool, Smith+1> cards{};
    cards.fill(true); // Spells come from the pit, artifacts from bosses, and heroes grow by level.
    for (int id : troopIds) cards[id]=false;
    std::array<bool, 3> stars{}; // Platinum comes from merging only.
    for (int hero = 0; hero < Run::heroCount; ++hero) {
        Run source(data, 7 + hero);
        source.progress.heroes = {3, 4, 5, 6};
        check(source.setHero(hero) && source.start(), "Could not set up chest fixture");
        source.phase = Phase::Chest; // Real transition is covered in campaign().
        for (int i = 0; i < 128; ++i) {
            source.journal.rolls = 1;
            check(source.openChest() && source.rolled && source.phase == Phase::Cards && source.canReroll &&
                      !source.openChest() && !source.choose(-1) && !source.choose(3),
                  "Invalid chest action");
            offers(source, false);
            for (int slot = 0; slot < 3; ++slot) {
                const Pick pick{source.choices[slot], source.stars[slot]};
                stars.at(pick.star - 1) = true;
                if (cards.at(pick.card)) continue;
                Run branch = source;
                check(branch.choose(slot) && branch.room == 1 && branch.phase == Phase::Cards && !branch.rolled &&
                          branch.cards == std::vector<Pick>{pick},
                      "The room reward should follow the last level-up");
                branch.menu();
                check(branch.resume({pick}, 1), "Could not carry the card into a room");
                effect(branch, pick);
                cards.at(pick.card) = true;
            }
            check(source.reroll() && !source.canReroll && !source.reroll(), "Allowed more than one reroll");
            offers(source, false);
            source.phase = Phase::Chest;
        }
    }
    check(std::find(cards.begin(), cards.end(), false) == cards.end(), "Unreachable card");
    check(std::find(stars.begin(), stars.end(), false) == stars.end(), "Unreachable star");
}

Run chest(const Path &data, int hero, const std::vector<Pick> &deck, unsigned seed = 5) {
    Run run(data, seed);
    Progress save;
    save.bestRoom = 1;
    save.heroes = {3, 4, 5, 6};
    check(run.restore(save) && run.setHero(hero) && run.resume(deck, 1) && !run.setHero(0),
          "Could not set up squad fixture");
    run.phase = Phase::Chest;
    return run;
}

void squads(const Path &data) {
    // Three equal soldiers merge into one of the next star, up to platinum.
    const auto held = [&](const std::vector<Pick> &deck) { return chest(data, 1, deck).stock(3); };
    check(held({3}) == Stock{1, 0, 0, 0} && held({3, 3}) == Stock{2, 0, 0, 0} &&
              held({3, 3, 3}) == Stock{0, 1, 0, 0} && held({{3, 2}, {3, 2}, 3, 3, 3}) == Stock{0, 0, 1, 0},
          "Soldiers merged into the wrong stars");
    check(held({{3, 3}, {3, 3}, {3, 3}}) == Stock{0, 0, 0, 1} && held(std::vector<Pick>(9, {3, 4})) == Stock{0, 0, 0, 9},
          "Platinum must be the last star");
    Run pair = chest(data, 1, {3, 3});
    check(pair.allies.size() == 2 && pair.allies[0].star == 1 && !pair.evolved(3) && pair.merges(3) == 2 &&
              pair.merges({3, 2}) == 0 && pair.merges(4) == 0 && pair.merges({3, 4}) == 0,
          "Merge preview is wrong");
    for (int star = 1; star < 4; ++star) {
        Run three = chest(data, 2, {{3, star}, {3, star}, {3, star}});
        check(three.star(3) == star + 1 && three.allies.size() == 1 && three.allies[0].star == star + 1, "Merging did not raise the soldier");
    }
    // The best soldiers follow, and no deck can exceed the soldier limit.
    Run crowd = chest(data, 1, {{3, 4}, {4, 4}, {5, 3}, {5, 4}, {3, 1}, {3, 2}, {3, 3}, {4, 1}, {4, 2}, {4, 3}, {5, 1}, {5, 2}, {5, 4}});
    check(int(crowd.allies.size()) == crowd.maxSoldiers && crowd.maxSoldiers == 10, "Soldier cap failed");
    check(crowd.allies.front().star == 4 && crowd.allies.back().star == 2, "Weak soldiers took a place");
    for (int c : {3, 4, 5})
        check(std::any_of(crowd.allies.begin(), crowd.allies.end(), [&](auto &a) { return a.card == c; }),
              "A soldier type was squeezed out of the squad");
    // Heroes take no cards. A deck with one is refused, and Save.cpp converts those of old saves.
    Run mage = chest(data, 2, {});
    check(!mage.addCard({19, 3}) && !mage.addCard({2, 3}) && !mage.addCard(6) && !mage.evolved(2) && mage.allies.empty(), "A hero or spell card was taken");
    mage.menu();
    check(!mage.resume({{19, 2}}, 1) && !mage.resume({8}, 1) && !mage.resume({2}, 1), "Resumed with a hero or spell card");
    check(mage.setHero(0) && mage.hero == 0 && !mage.setHero(Run::heroCount) && !mage.setHero(-1), "Could not change hero in the lobby");
    std::vector<Pick> old{{0, 2}, {15, 3}, 3, {6, 2}, 7, 7, 8, 26};
    Spells magic{1, 0, 0, 0};
    Run::modernize(old, magic);
    check(magic == Spells{2, 2, 0, 1} && old == std::vector<Pick>{{3, 2}, {4, 3}, 3, 5}, "An old deck was converted wrongly");
    Run other = chest(data, 0, {{3, 3}});
    for (int c = 0; c < 34; ++c) {
        const auto text = other.blurb({c, 1}), best = other.blurb({c, 4});
        check((text + best).find('{') == std::string::npos && !text.empty(), "Card text kept a placeholder");
    }
    Run bag = chest(data, 1, {{3, 1}, {3, 2}});
    check(bag.holding(3) == bag.blurb({3, 2}) && bag.holding(9) == bag.catalog[9].description && bag.holding(6) == bag.catalog[6].description,
          "The bag shows a wrong strength");
    const float before = other.player.maxHp;
    other.phase = Phase::Playing;
    check(other.addCard(4) && other.allies.size() == 2 && other.player.maxHp == before && !other.addCard(9),
          "Card granted mid-room was not applied");
}

// Melee heroes cut everyone around them at once. The knight cuts only where he looks.
void blades(const Path &data) {
    for (int hero = 0; hero < Run::heroCount; ++hero) {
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
        step(run);
        const bool both = run.enemies[0].hp < 500 && run.enemies[1].hp < 500;
        const bool oneSide = hero == 1 || hero == 3;
        check((oneSide ? (run.enemies[0].hp < 500) != (run.enemies[1].hp < 500) : both == Run::melee(hero)) && (hero == 6 || run.enemies[2].hp == 500), "Spinning slash hit the wrong enemies");
        check(std::any_of(run.cues.begin(), run.cues.end(),
                          [hero](auto &c) { return c.type == (hero == 3 ? Cue::Stab : Cue::Slash); }) == Run::melee(hero),
              "Slash effect cue missing");
        for (int n = 0; n < 600; ++n) {
            run.player.hp = run.player.maxHp;
            step(run);
        }
        check(std::none_of(run.shots.begin(), run.shots.end(),
                           [](auto &s) { return s.card == 5 || (!s.hostile && Run::melee(Run::ownerOf(s.card))); }),
              "A melee fighter fired a shot");
        check(run.cues.size() <= Run::maxCues, "Undrained cues grew without limit");
    }
}

Enemy dummy(const Run &run, int id, float dx, float dy = 0, float hp = 1e6f);

// The knight: half of 45 degrees to each side of the nearest foe, out to the reach of the blade.
void arcs(const Path &data) {
    Run run = chest(data, 1, {});
    run.phase = Phase::Playing;
    auto at = [&](int id, float degrees, float far) {
        const float a = degrees * 3.14159265f / 180;
        return dummy(run, id, far * std::cos(a), far * std::sin(a));
    };
    run.enemies = {at(1, 0, 60), at(2, 18, 100), at(3, -18, 100), at(4, 60, 100), at(5, -90, 80), at(6, 180, 70)};
    step(run);
    for (int i = 0; i < 6; ++i)
        check((run.enemies[i].hp < 1e6f) == (i < 3), "The knight did not cut 45 degrees to the front");
    check(run.player.aimX > .9f && std::any_of(run.cues.begin(), run.cues.end(), [](auto &c) {
              return c.type == Cue::Slash && std::abs(c.arc - 3.14159265f / 8) < .001f;
          }), "The cut does not show its arc");
}

// Whole points of health, a shield before them, and a push from every shot.
void shields(const Path &data) {
    Run run = chest(data, 1, {});
    check(run.player.maxHp == 6 && run.player.maxShield == 5 && run.player.shield == run.player.maxShield, "Wrong health at level 1");
    run.phase = Phase::Playing;
    auto quiet = [&](int ticks) {
        for (int n = 0; n < ticks; ++n) {
            run.enemies.clear();
            run.portal = {};
            step(run);
        }
    };
    run.enemies = {dummy(run, 900, 0)};
    run.enemies[0].age = 1; // A body that has just arrived does no harm yet.
    const float full = run.player.maxShield;
    step(run);
    check(run.player.shield == full - 1 && run.player.hp == 6, "An ordinary foe must cost one point of shield");
    run.enemies = {dummy(run, 901, 0)};
    step(run);
    check(run.player.shield == full - 1, "A second blow came at once");
    quiet(290);
    check(run.player.shield == full - 1, "The shield came back too early");
    quiet(15);
    check(run.player.shield == full, "The shield did not come back");
    const float x = run.player.x;
    run.shots.push_back({x, run.player.y, 200, 0, 5, full + 2, 1, true});
    step(run);
    check(run.player.shield == 0 && run.player.hp == 4, "A strong blow must go through the shield");
    quiet(30);
    check(run.player.x > x + 30 && run.player.x < x + 90, "The shot did not push the hero back");
    quiet(2000);
    check(run.player.hp == 4 && run.player.shield == full, "Health came back by itself");
    Run last(data, 3);
    last.journal.level = last.maxLevel;
    check(last.start() && last.player.maxHp == 14, "The knight must end with fourteen points of health");
}

// One hero goes through the whole campaign. His level stays after a stage and after a reload.
void loyalty(const Path &data) {
    Run run(data, 3);
    Save save;
    save.file = std::filesystem::temp_directory_path() / "kingdom-loyalty.json";
    run.progress.heroes = {3, 4, 5, 6};
    check(save.setHero(run, 0) && save.setHero(run, 1), "A new campaign must let the player choose");
    run.start();
    run.journal.level = 40;
    run.phase = Phase::Artifacts;
    run.choices = {9, 10, 11};
    check(run.choose(0) && run.phase == Phase::Menu && run.progress.stage == 2, "Could not finish the stage");
    check(save.write(run) && !save.setHero(run, 2) && run.hero == 1 && run.journal.level == 40, "The hero changed during a campaign");
    Run later(data, 4);
    check(save.read(later) && !save.setHero(later, 2), "The hero changed after a reload");
    check(save.setHero(run, 2, true) && run.hero == 2, "A new campaign must allow another hero");
    std::filesystem::remove(save.file);
}

Enemy dummy(const Run &run, int id, float dx, float dy, float hp) {
    Enemy e;
    e.id = id;
    e.x = run.player.x + dx;
    e.y = run.player.y + dy;
    e.radius = 15;
    e.hp = e.maxHp = hp;
    e.speed = 80;
    return e;
}

// What makes each of the later heroes special.
void traits(const Path &data) {
    for (int hero = 0; hero < Run::heroCount; ++hero)
        for (int kind = 0; kind < 3; ++kind) {
            const int c = Run::heroCard(hero, kind);
            check(Run::ownerOf(c) == hero && Run::kindOf(c) == kind,
                  "Hero card ids do not match");
        }
    for (int c : {-1, 3, 8, 9, 14, 33})
        check(Run::ownerOf(c) == -1 && Run::kindOf(c) == -1, "Other card taken for a hero card");
    auto arena = [&](int hero, std::vector<Pick> deck = {}) {
        Run run = chest(data, hero, deck);
        run.phase = Phase::Playing;
        run.enemies.clear();
        return run;
    };

    // Assassin: half of the health, and every fourth cut lands far harder.
    Run knight = arena(1), thin = arena(3);
    check(thin.player.maxHp <= knight.player.maxHp * .5f && thin.player.maxShield < knight.player.maxShield, "The assassin is not fragile");
    thin.enemies = {dummy(thin, 900, 60)};
    std::vector<float> cuts;
    for (int n = 0; n < 200 && cuts.size() < 8; ++n) {
        thin.enemies.resize(1);
        const float hp = thin.enemies[0].hp;
        thin.player.hp = thin.player.maxHp;
        step(thin);
        if (hp - thin.enemies[0].hp > 0) cuts.push_back(hp - thin.enemies[0].hp);
    }
    check(cuts.size() == 8 && cuts[3] > 1.9f * cuts[0] && cuts[7] > 1.9f * cuts[4] && cuts[1] == cuts[0],
          "Critical cuts are out of rhythm");

    // Assassin: stab line pierces enemies behind, ignores side/back/out-of-range, parries shield, pops bubbles.
    {
        Run stabRun = arena(3);
        stabRun.enemies = {dummy(stabRun, 901, 80, 0), dummy(stabRun, 902, 190, 0),
                           dummy(stabRun, 903, 80, 40), dummy(stabRun, 904, -120, 0), dummy(stabRun, 905, 250, 0)};
        step(stabRun);
        check(stabRun.enemies[0].hp < 1e6f && stabRun.enemies[1].hp < 1e6f, "Stab did not pierce to second enemy behind");
        check(stabRun.enemies[2].hp == 1e6f && stabRun.enemies[3].hp == 1e6f && stabRun.enemies[4].hp == 1e6f,
              "Stab hit side, behind, or out-of-range enemy");

        Run shieldRun = arena(3);
        const auto guardIt = std::find_if(shieldRun.breeds.begin(), shieldRun.breeds.end(),
                                          [](const Breed &b) { return b.trait == Trait::Guard; });
        check(guardIt != shieldRun.breeds.end(), "No guard breed for stab parry test");
        Enemy guard = dummy(shieldRun, 910, 80, 0);
        guard.breed = int(guardIt - shieldRun.breeds.begin());
        guard.bulwark = guard.maxBulwark = 500;
        guard.facing = 3.14159265f;
        shieldRun.enemies = {guard};
        step(shieldRun);
        check(shieldRun.enemies[0].hp == 1e6f && shieldRun.enemies[0].bulwark < 500 &&
                  std::any_of(shieldRun.cues.begin(), shieldRun.cues.end(), [](const Cue &c) { return c.type == Cue::Block; }),
              "Front shield did not parry stab");
        shieldRun.enemies[0].facing = 0;
        for (int i = 0; i < 30; ++i) {
            shieldRun.player.hp = shieldRun.player.maxHp;
            step(shieldRun);
        }
        check(shieldRun.enemies[0].hp < 1e6f, "Stab from behind did not bypass shield");

        Run bubbleRun = arena(3);
        Shot bubble{bubbleRun.player.x + 120, bubbleRun.player.y, 0, 0, 30, 1, .01f, true};
        bubble.water = Water::Bubble;
        bubble.style = Style::Abyss;
        bubble.age = 2.19f;
        bubbleRun.shots.push_back(bubble);
        step(bubbleRun);
        check(std::none_of(bubbleRun.shots.begin(), bubbleRun.shots.end(),
                           [](const Shot &s) { return s.water == Water::Drop || s.water == Water::Bubble; }) &&
                  std::any_of(bubbleRun.cues.begin(), bubbleRun.cues.end(), [](const Cue &c) { return c.type == Cue::Pop; }),
              "Stab did not pop water bubble");

        // Level 30: shadow stab echoes after 0.12s up to 240 reach.
        Run lv30(data, 4);
        lv30.progress.heroes = {3, 4, 5, 6};
        lv30.setHero(3);
        lv30.journal.level = 30;
        lv30.start();
        lv30.enemies = {dummy(lv30, 920, 200, 0), dummy(lv30, 921, 230, 0)};
        lv30.tick();
        check(lv30.enemies[0].hp < 1e6f && lv30.enemies[1].hp == 1e6f, "Main stab should not reach 230");
        for (int i = 0; i < 10; ++i) lv30.tick();
        check(lv30.enemies[1].hp < 1e6f, "Shadow echo stab did not hit at 230");

        // Level 60: bleed stacks up to 5, ticks via strike without re-triggering Ice chill, expires after 3s.
        Run lv60(data, 4);
        lv60.progress.heroes = {3, 4, 5, 6};
        lv60.setHero(3);
        lv60.journal.level = 60;
        lv60.start();
        lv60.enemies = {dummy(lv60, 930, 80, 0)};
        lv60.tick();
        check(lv60.enemies[0].bleed == 1 && lv60.enemies[0].bleedTime > 2.9f, "First stab did not apply 1 bleed stack");
        for (int i = 0; i < 180; ++i) {
            lv60.player.hp = lv60.player.maxHp;
            lv60.enemies.resize(1);
            lv60.tick();
        }
        check(lv60.enemies[0].bleed == 5, "Bleed stacks exceeded or missed cap of 5");
        lv60.enemies[0].x = lv60.player.x + 500;
        lv60.enemies[0].chill = lv60.enemies[0].slow = 0;
        const float hpBeforeBleed = lv60.enemies[0].hp;
        for (int i = 0; i < 60; ++i) {
            lv60.enemies.resize(1);
            lv60.tick();
        }
        check(lv60.enemies[0].hp < hpBeforeBleed && lv60.enemies[0].chill == 0,
              "Bleed did not deal damage via strike or re-triggered Ice chill");
        for (int i = 0; i < 150; ++i) {
            lv60.enemies.resize(1);
            lv60.tick();
        }
        check(lv60.enemies[0].bleed == 0, "Bleed did not expire after 3 seconds");

        // Level 90: dash hits each enemy along dash once, no start/end explosions.
        Run lv90(data, 4);
        lv90.progress.heroes = {3, 4, 5, 6};
        lv90.setHero(3);
        lv90.journal.level = 90;
        lv90.start();
        lv90.enemies = {dummy(lv90, 940, -100, 0), dummy(lv90, 941, 80, 0)};
        lv90.tick(1, 0, true); // tick 1: normal stab hits +80, dash starts (hasn't reached +80 yet).
        const float afterStab = lv90.enemies[1].hp;
        for (int i = 0; i < 15; ++i) {
            lv90.enemies.resize(2);
            lv90.player.hp = lv90.player.maxHp;
            lv90.tick(1, 0, false);
        }
        const float dashDealt = afterStab - lv90.enemies[1].hp;
        // During those 15 ticks (0.25s < 0.34s firePeriod), only the 1 dash hit (and 1 echo stab at +0.12s) hit +120.
        // Verify behind enemy (-60) took 0 damage (no dash explosions) and dash hit was applied only once.
        check(lv90.enemies[0].hp == 1e6f, "Dash should not explode behind assassin");
        const float expectedDashAndEcho = lv90.player.damage * 3.6f * (1.5f + 0.4f);
        check(dashDealt > expectedDashAndEcho * .95f && dashDealt < expectedDashAndEcho * 1.15f,
              "Dash stab hit enemy more than once or dealt wrong damage");

        // Shadow Demon stone: 3 blades at +/-18 deg (60% side), no attack speed boost.
        Run stoneRun(data, 4);
        stoneRun.progress.heroes = {3, 4, 5, 6};
        stoneRun.setHero(3);
        stoneRun.start();
        const float normalPeriod = stoneRun.player.firePeriod;
        stoneRun.progress.stones[3] = 1;
        check(stoneRun.useStone() && stoneRun.shifted(), "Assassin could not use evolution stone");
        stoneRun.enemies = {dummy(stoneRun, 950, 100, 0), dummy(stoneRun, 951, 95, 31)};
        stoneRun.enemies[1].radius = 10; // Outside center strip (31 > 17 + 10), inside +18 deg strip.
        stoneRun.tick();
        const float centerDmg = 1e6f - stoneRun.enemies[0].hp, sideDmg = 1e6f - stoneRun.enemies[1].hp;
        check(stoneRun.player.firePeriod == normalPeriod && sideDmg > 0 && std::abs(sideDmg / centerDmg - .6f) < .05f,
              "Shadow Demon stone changed attack speed or missed 18-deg 60% side blade");
    }
    Run guarded = arena(3, {5});
    guarded.shots.push_back({guarded.player.x, guarded.player.y, 0, 0, 5, 9999, 1, true});
    step(guarded);
    check(guarded.phase == Phase::Playing && guarded.player.hp > 0, "The guard did not take the blow");
    guarded.player.invulnerable = 0;
    guarded.shots.push_back({guarded.player.x, guarded.player.y, 0, 0, 5, 9999, 1, true});
    step(guarded);
    check(guarded.phase == Phase::Lost, "The guard took a second blow at once");

    // Warlord: struck enemies stand still, harm nobody, and wake up again.
    Run hammer = arena(4);
    hammer.enemies = {dummy(hammer, 900, 100)};
    step(hammer);
    check(hammer.enemies[0].daze > 0, "The hammer did not stun");
    const float held = hammer.enemies[0].x;
    int asleep = 0, longest = 0, streak = 0;
    for (int n = 0; n < 300; ++n) {
        hammer.enemies.resize(1);
        hammer.player.hp = hammer.player.maxHp;
        step(hammer);
        const bool out = hammer.enemies[0].daze > 0;
        asleep += out;
        streak = out ? streak + 1 : 0;
        longest = std::max(longest, streak);
        if (n < 20) check(hammer.enemies[0].x == held, "A stunned enemy moved");
    }
    check(asleep > 60 && asleep < 200 && longest <= 121, "Stuns must come and go");

    // Count: bleeds down to a floor, hits harder when hurt, and heals by cutting.
    Run count = arena(5);
    const float full = count.player.hp;
    for (int n = 0; n < 9000; ++n) {
        count.enemies.clear();
        count.shots.clear();
        count.portal = {};
        step(count);
    }
    check(count.player.hp <= full * .4f && count.player.hp > full * .3f, "Bleeding ignored its floor");
    count.enemies = {dummy(count, 900, 80)};
    const float low = count.player.hp;
    step(count);
    const float wounded = 1e6f - count.enemies[0].hp;
    for (int n = 0; n < 3000 && count.player.hp <= low; ++n) {
        count.enemies.clear();
        for (int i = 0; i < 5; ++i)
            count.enemies.push_back(dummy(count, 900 + i, 80, 6.f * float(i)));
        count.player.invulnerable = 1;
        step(count);
    }
    check(count.player.hp > low, "The scythe did not heal");
    Run fresh = arena(5);
    fresh.enemies = {dummy(fresh, 900, 80)};
    step(fresh);
    check(wounded > 1.4f * (1e6f - fresh.enemies[0].hp), "Low health did not feed the scythe");

    // Engineer: a limited number of turrets that fight by themselves.
    {
        Run smith = arena(6);
        for (int n = 0; n < 1200; ++n) {
            smith.player.hp = smith.player.maxHp;
            step(smith);
            check(smith.turrets.size() <= 2u, "Too many turrets");
        }
        check(smith.turrets.size() == 2u && smith.journal.damage[25] > 0, "Turrets missing");
    }
}

// Guards cut what stands beside them and ignore what stays far away.
void guards(const Path &data) {
    for (float gap : {60.f, 260.f}) {
        Run run = chest(data, 1, {5});
        run.phase = Phase::Playing;
        run.enemies.clear();
        Enemy e;
        e.id = 1000;
        e.x = run.player.x + 54 + gap;
        e.y = run.player.y;
        e.radius = 15;
        e.hp = e.maxHp = 500;
        run.enemies.push_back(e);
        bool cut = false;
        for (int n = 0; n < 90; ++n) {
            run.cues.clear();
            step(run);
            for (const auto &c : run.cues)
                if (c.type == Cue::Slash && c.card == 5) {
                    cut = true;
                    check(std::hypot(c.x - e.x, c.y - e.y) < 100, "A guard cut from afar");
                }
        }
        check(cut == (gap < 100) && run.shots.empty(), "Guards did not keep to melee");
    }
}

// Soldiers stand still with the hero, follow him when he leaves, and fire only while standing.
void formation(const Path &data) {
    Run run = chest(data, 1, {{3, 3}, {3, 2}, {4, 3}, {4, 2}, {5, 2}});
    run.phase = Phase::Playing;
    int fired = 0;
    auto go = [&](int ticks, float dx) {
        for (int n = 0; n < ticks; ++n) {
            std::erase_if(run.enemies, [](auto &e) { return e.id < 5000; });
            run.enemies.resize(std::min<std::size_t>(run.enemies.size(), 1));
            if (run.enemies.empty()) run.enemies.push_back(dummy(run, 5000, 0));
            run.enemies[0].x = run.player.x + 520; // Shooters see it, guards do not go there.
            run.enemies[0].y = run.player.y;
            run.enemies[0].daze = 1;
            run.gems.clear();
            run.cues.clear();
            step(run, dx);
            for (const auto &c : run.cues) {
                if (c.type != Cue::Shot || (c.card != 3 && c.card != 4)) continue;
                ++fired;
                check(std::any_of(run.allies.begin(), run.allies.end(), [&](auto &a) { return !a.moving && a.x == c.x && a.y == c.y; }),
                      "A soldier fired on the run");
            }
            for (const auto &a : run.allies)
                check(std::hypot(a.x - run.player.x, a.y - run.player.y) < 420, "A soldier was left behind");
        }
    };
    auto places = [&] {
        std::vector<float> out;
        for (const auto &a : run.allies) {
            check(!a.moving, "A soldier did not settle");
            out.insert(out.end(), {a.x, a.y});
        }
        return out;
    };
    go(120, 0);
    const auto still = places();
    fired = 0;
    go(120, 0);
    std::cout << "Standing squad: " << fired << " shots in 2 s, " << (places() == still ? "nobody moved" : "someone moved") << "\n";
    check(places() == still && fired > 10, "Soldiers did not stand and fire");
    go(400, 1);
    go(120, 0);
    const auto moved = places();
    for (std::size_t i = 0; i < moved.size(); i += 2)
        check(moved[i] > still[i] + 1000 && std::hypot(moved[i] - run.player.x, moved[i + 1] - run.player.y) < 260,
              "Soldiers did not follow the hero");
    // A post the player picks, no farther than 260 from the hero, and back again.
    run.placeSquad(run.player.x - 900, run.player.y);
    check(std::abs(run.post.x + 260) < .1f && run.post.y == 0, "The post is too far away");
    go(180, 0);
    for (std::size_t i = 0; i < run.allies.size(); ++i)
        check(std::hypot(run.allies[i].x - run.station(int(i)).x, run.allies[i].y - run.station(int(i)).y) < 140 &&
                  run.allies[i].x < run.player.x - 100, "Soldiers ignored the chosen post");
    const Ally first = run.allies[0];
    check(run.addCard({3, 1}) && run.allies[0].x == first.x && run.allies[0].y == first.y, "A new card called the soldiers back");
    run.placeSquad(run.player.x + 10, run.player.y);
    check(run.post.x == 0 && run.post.y == 0, "The post did not reset");
}

void unlocking(const Path &data) {
    Run run(data, 1);
    int open = 0, price = 0;
    for (int i = 0; i < Run::heroCount; ++i) {
        open += run.heroOpen(i);
        price += run.heroCost[i];
        check(run.setHero(i) == (i < 3), "Only the first three heroes start open");
    }
    check(open == 3 && !run.heroOpen(-1) && !run.heroOpen(Run::heroCount), "Wrong open heroes");
    check(!run.unlockHero(0) && !run.unlockHero(3) && !run.unlockHero(7), "Unlocked without coins");
    run.progress.points = price;
    for (int i = 3; i < Run::heroCount; ++i)
        check(run.unlockHero(i) && !run.unlockHero(i) && run.setHero(i), "Could not unlock a hero");
    check(run.progress.points == 0 && run.newCampaign() && run.heroOpen(6), "A new campaign locked a hero again");
    Progress bad;
    bad.heroes = {3, 3};
    check(!run.restore(bad), "Hero unlocked twice");
    bad.heroes = {9};
    check(!run.restore(bad), "Unknown hero unlocked");
    run.progress.points = 9;
    run.progress.heroes.clear();
    check(run.setHero(1) && run.start() && !run.unlockHero(3), "Unlocked during a fight");
}

void synergies(const Path &data) {
    for (int i = 0; i < int(Run(data, 1).pairs.size()); ++i) {
        Run probe(data, 1);
        const auto [a, b] = probe.pairs[i].cards;
        // One card may be the hero himself. Otherwise avoid a second pair with b.
        const int own = Run::ownerOf(a) >= 0 ? a : Run::ownerOf(b) >= 0 ? b : -1, other = own == b ? a : b;
        const int hero = own >= 0 ? Run::ownerOf(own) : 1;
        Run half = chest(data, hero, own >= 0 ? std::vector<Pick>{} : std::vector<Pick>{a});
        check(!half.active(i) && half.completes(other) == i, "Half a pair opened a synergy");
        Run full = chest(data, hero, own >= 0 ? std::vector<Pick>{other} : std::vector<Pick>{a, b});
        check(full.active(i) && full.completes(other) == -1, "Pair did not open its synergy");
    }
}

void drafting(const Path &data) {
    for (unsigned seed = 1; seed <= 60; ++seed) {
        Run run = chest(data, seed % 3, {3, 3, 5}, seed);
        run.journal.rolls = seed % 2 == 0;
        check(!run.lock(0) && run.openChest(), "Draft tool worked outside a draft");
        offers(run, false);
        check(run.rolled == (seed % 2 == 0), "Wrong kind of draft");
        const int kept = run.choices[seed % 3], star = run.stars[seed % 3];
        check(run.lock(seed % 3) && run.locked == kept, "Could not hold a card");
        check(run.reroll() == run.rolled, "Only a roll may be thrown again");
        offers(run, false);
        auto shown = [&](int c) {
            return std::find(run.choices.begin(), run.choices.end(), c) != run.choices.end();
        };
        check(shown(kept) && run.stars[std::find(run.choices.begin(), run.choices.end(), kept) - run.choices.begin()] == star, "Reroll dropped the held card or its star");
        const int slot = run.choices[0] == kept ? 1 : 0;
        check(run.choose(slot) && run.locked == kept, "Another pick released the held card");
        run.phase = Phase::Chest;
        run.journal.rolls = 1;
        check(run.openChest() && shown(kept), "Held card missing from the next roll");
        for (int n = 0; n < 12; ++n) {
            run.phase = Phase::Chest;
            check(run.openChest(), "Draft ran out of cards");
            offers(run, false);
            check(run.choose(0), "Could not take a card");
        }
    }
}

// Foes look at the player. A shooter that backs off turns around instead of walking backwards.
void facing(const Path &data) {
    Run run(data, 5);
    check(run.start(), "Could not start the facing run");
    int seen = 0, retreats = 0;
    for (int n = 0; n < 90 * 60; ++n) {
        for (auto &e : run.enemies)
            if (e.kind == Kind::Shooter) e.hp = 1e6f; // Long enough to see it back off.
        const auto before = run.enemies;
        const Player p = run.player;
        run.player.hp = run.player.maxHp;
        step(run, std::sin(n * .004f), 0);
        for (const auto &e : run.enemies) {
            const auto old = std::find_if(before.begin(), before.end(),
                                          [&](const Enemy &b) { return b.id == e.id; });
            const float dx = run.player.x - e.x;
            if (old == before.end() || e.affix != Affix::None || std::abs(dx) < 20) continue;
            const float step = e.x - old->x;
            if (e.cast > 0 || e.charge > 0 || e.hop > 0 || old->charge > 0 || old->hop > 0) continue; // Looks where it leaps or lunges.
            if (run.escort(e) == Trait::Herald || e.tired > 0) continue; // Runs back and forth and looks ahead, or reels.
            if (std::abs(step) > 40) continue; // Moved back to the edge of the view.
            const bool away = step * (p.x - old->x) < 0;
            if (e.kind != Kind::Shooter || !away) {
                if (e.kind == Kind::Shooter && std::hypot(dx, run.player.y - e.y) < 445) continue; // It may circle.
                check(e.faceLeft == (dx < 0), "Enemy faces away from the player");
                ++seen;
            } else if (std::abs(step) > .1f && e.cooldown > .6f && e.cooldown < 2.7f) {
                check(e.faceLeft == (step < 0), "Shooter walks backwards");
                ++retreats;
            }
        }
        if (run.phase != Phase::Playing) break;
    }
    std::cout << "Facing: " << seen << " advancing, " << retreats << " retreating, " << run.elapsed << "s\n";
    check(seen > 1000 && retreats > 30, "Facing run met too few enemies");
}
void campaign(const Path &data) {
    Run run(data, 2026);
    std::vector<Pick> deckBefore;
    for (int stage = 1; stage <= stageCount; ++stage) {
        check(run.progress.stage == stage && run.start() && run.room == 1 &&
                  (stage == 1 ? run.cards.empty() : run.cards == deckBefore),
              "Deck did not carry over to the next stage");
        for (int room = 1; room < Run::lastRoom; ++room) {
            check(run.room == room && run.elapsed == 0 && run.bossRoom() == (room > 1) && bool(run.boss()) == (room > 1),
                  "Wrong room after transition");
            const int points = run.progress.points;
            // Isolate transition timing from balance. movement() uses unmodified HP.
            run.player.hp = run.player.maxHp = 100000;
            if (room == 1) {
                for (int n = 0; n < roomTicks - 1; ++n)
                    orbit(run, n);
                check(run.phase == Phase::Playing && run.elapsed < 300, "Survival ended too soon");
                step(run);
                check(run.elapsed == 300, "Expected the end on tick 18000");
            } else { // The sub-boss has two bars, and its fall opens the chest.
                check(run.bossOf(*run.boss()).phases.size() == 2, "A sub-boss needs two bars");
                for (int n = 0; n < roomTicks && run.phase == Phase::Playing; ++n) {
                    orbit(run, n);
                    for (auto &e : run.enemies)
                        if (e.kind == Kind::Boss && n > 600) e.hp -= e.maxHp / 1800;
                }
            }
            check(run.phase == Phase::Chest && run.progress.points == points + 1, "Expected one reward for the room");
            const float ended = run.elapsed;
            step(run);
            check(run.phase == Phase::Chest && run.elapsed == ended && run.progress.points == points + 1,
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
            check(run.progress.merits == 2 * stage - (room == 1 ? 2 : 1) && run.openChest(), "Every boss and sub-boss opens a step of the tree");
            while (run.rolled) check(run.choose(0), "Could not take a level-up card");
            offers(run, false);
            const auto size = run.cards.size();
            check(run.choose(0) && run.cards.size() == size + 1 && run.cards == run.kept().cards,
                  "Deck lost cards");
            Run resumed(data, 99);
            check(resumed.restore(run.progress) && !resumed.resume({9}, 1) &&
                      !resumed.resume(run.cards, room + 2) && !resumed.resume(run.cards, 0),
                  "Accepted invalid checkpoint");
            check(resumed.resume(run.cards, room + 1) && resumed.room == room + 1 && resumed.cards == run.cards &&
                      resumed.allies.size() == run.allies.size() && resumed.bossRoom() && resumed.finalRoom() == (room == Run::lastRoom - 1),
                  "Could not resume saved deck and room");
        }
        check(run.finalRoom() && run.boss() && run.bossOf(*run.boss()).phases.size() == (run.progress.stage < 3 ? 3 : 5) && run.phase == Phase::Playing,
              "Missing main boss with its three or five bars after the sub-boss");
        const auto deck = run.cards;
        const auto bossHealth = run.boss()->maxHp;
        // The stone heart may take a blow and an evolved spring may revive once.
        for (int blow = 0; blow < 4 && run.phase == Phase::Playing; ++blow) {
            run.player.invulnerable = 0;
            run.shots.push_back({run.player.x, run.player.y, 0, 0, 5, run.player.maxHp * 5, 1, true});
            step(run);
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
            // The queen of stage 2 shows most attacks by her own windup, with no circle on the ground.
            telegraph |= !run.warnings.empty() || !run.swings.empty() || (run.boss() && run.boss()->tell > 0);
            // Walking in circles ignores the wards, so the fight is helped along. balance_test plays it for real.
            for (auto &e : run.enemies)
                if (e.kind == Kind::Boss && ticks > 1200) e.hp -= e.maxHp / 3600;
        }
        std::cout << "Stage " << stage << ": " << bossHealth << " boss HP, " << ticks / 60.0
                  << "s against boss with boosted player HP\n";
        check(telegraph && run.phase == Phase::Artifacts, "Boss failed to warn or drop artifacts");
        offers(run, true);
        const int pick = run.choices[0];
        check(std::find(run.progress.artifacts.begin(), run.progress.artifacts.end(), pick) ==
                  run.progress.artifacts.end(),
              "Artifact already owned");
        deckBefore = run.cards;
        check(run.choose(0) && run.progress.points == purse + run.bossCoins[stage - 1] &&
                  static_cast<int>(run.progress.artifacts.size()) == stage && run.progress.merits == 2 * stage &&
                  run.progress.stones[run.hero] == (stage == stageCount) &&
                  run.progress.artifacts.back() == pick,
              "Missing persistent artifact");
        check(run.phase == (stage == stageCount ? Phase::Victory : Phase::Menu), "Incorrect post-boss phase");
        Run loaded(data, 2026);
        check(loaded.restore(run.progress) && loaded.progress.trees == run.progress.trees && loaded.progress.merits == run.progress.merits && loaded.progress.stones == run.progress.stones &&
                  loaded.progress.points == run.progress.points &&
                  loaded.progress.artifacts == run.progress.artifacts &&
                  loaded.progress.stage == run.progress.stage,
              "Could not restore permanent progress");
    }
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
    arcs(data);
    shields(data);
    loyalty(data);
    traits(data);
    guards(data);
    formation(data);
    unlocking(data);
    synergies(data);
    drafting(data);
    facing(data);
    campaign(data);
    movement(data);
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
