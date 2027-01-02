// Risky cases behind docs/GAME_RULES.md. Every case runs, then the test fails if any did.
#include "arena/Records.hpp"
#include "arena/Save.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <numeric>
#include <random>
#include <stdexcept>
#include <thread>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef near
#undef far
#endif

namespace {
using namespace arena;
namespace fs = std::filesystem;
fs::path data, folder;
int failures = 0;

void rule(bool ok, const char *text) {
    if (!ok) ++failures;
    std::cout << (ok ? "ok    " : "FAIL  ") << text << '\n';
}
Run playing(unsigned seed = 1) {
    Run run(data, seed);
    if (!run.start()) throw std::runtime_error("Could not start a room");
    return run;
}
// Tests play every hero, so the price is of no concern here.
void take(Run &run, int hero) {
    run.progress.heroes = {3, 4, 5, 6};
    if (!run.setHero(hero)) throw std::runtime_error("Could not choose the hero");
}
Run atBoss() {
    Run run(data, 2);
    run.progress.bestRoom = 2;
    if (!run.resume({}, 3)) throw std::runtime_error("Could not enter the boss room");
    return run;
}
void settle(Run &run) {
    while (run.phase == Phase::Cards && run.midRoom())
        run.choose(0);
}
void lose(Run &run) {
    settle(run);
    run.player.hp = 0;
    run.tick();
    run.start();
}
void felled(Run &run) {
    for (auto &e : run.enemies)
        e.hp = 0;
}
// Puts a gem worth this many levels under the hero.
void levelUp(Run &run, int levels = 1) {
    Run ahead = run;
    int xp = -run.journal.xp;
    for (int i = 0; i < levels; ++i, ++ahead.journal.level)
        xp += ahead.xpNeeded();
    run.gems = {{run.player.x, run.player.y, xp}};
    run.tick();
}
// Levels up until the dice come out, however many levels that takes.
void draft(Run &run) {
    for (int i = 0; i < 40 && run.phase == Phase::Playing; ++i)
        levelUp(run);
    if (run.phase != Phase::Cards) throw std::runtime_error("Levels gave no roll");
}
// Takes every waiting card and tells whether there were as many as the levels earned.
bool allRolls(Run &run) {
    int waiting = run.journal.rolls + 1, taken = 0;
    for (; run.phase == Phase::Cards && run.midRoom() && taken < 99; ++taken)
        run.choose(0);
    return taken == waiting && run.journal.rolls == 0;
}
int slotOf(const Run &run, int card) {
    return int(std::find(run.choices.begin(), run.choices.end(), card) - run.choices.begin());
}

void levels() {
    Run run = playing();
    levelUp(run, 12);
    const int level = run.journal.level;
    rule(level == 13 && run.journal.rolls > 0 && allRolls(run) && run.journal.level == level && !run.cards.empty(),
         "X3 many levels at once give every roll they earned");

    Run boss = atBoss();
    felled(boss);
    levelUp(boss, 12);
    const bool every = allRolls(boss);
    boss.tick();
    settle(boss); // The boss's own experience may add one more.
    boss.tick();
    rule(every && boss.phase == Phase::Artifacts, "X3 levels won with the last hit still lead to the artifacts");

    Run both = atBoss();
    felled(both);
    both.player.hp = 0;
    both.tick();
    rule(both.phase == Phase::Lost, "T3 dying together with the boss is a loss");
}

void retries() {
    Run run(data, 1);
    run.locked = 4;
    run.lockedStar = 4;
    run.start();
    draft(run);
    const int slot = slotOf(run, 4);
    const bool taken = slot < 3 && run.choose(slot);
    lose(run);
    rule(taken && run.cards.empty() && run.locked == 4 && run.lockedStar == 4,
         "S1 a retry gives back the card held at the entrance");

    Run held = playing();
    draft(held);
    const bool locked = held.lock(1) && held.choose(0);
    lose(held);
    rule(locked && held.locked == -1, "S1 a retry drops a card held in the lost attempt");

    Run counted = playing();
    Enemy e; // No health, so the next tick counts it.
    e.x = e.y = 900;
    counted.enemies.push_back(e);
    counted.tick();
    const int kills = counted.kills;
    lose(counted);
    rule(kills > 0 && counted.kills == 0, "S1 a retry resets the kill counter");

    Run chest = playing();
    chest.phase = Phase::Chest;
    chest.journal.shards = 50;
    chest.journal.level = 7;
    chest.menu();
    rule(chest.journal.shards == 50 && chest.journal.level == 7, "S2 the lobby keeps what a finished room paid");
}

void rewards() {
    Run run = atBoss();
    run.progress.artifacts = {9, 10, 11, 12, 13, 14};
    felled(run);
    run.tick();
    settle(run);
    run.tick();
    const bool open = run.phase == Phase::Artifacts;
    const int coins = run.progress.points;
    run.choose(0);
    rule(open && run.progress.artifacts.size() == 6 && run.progress.points == coins + run.spareCoins,
         "P5 an artifact already owned turns into coins");

    // Leave at the artifacts, load, choose and load again: the boss pays once.
    Run boss = atBoss();
    const int pay = boss.bossCoins[0];
    felled(boss);
    boss.tick();
    settle(boss);
    boss.tick();
    Save save, back;
    save.file = back.file = folder / "save.json";
    const bool wrote = save.write(boss) && boss.progress.points == pay;
    Run later(data, 5);
    const bool same = back.read(later);
    back.enter(later);
    later.tick();
    rule(wrote && same && later.phase == Phase::Artifacts && later.choices == boss.choices &&
             later.progress.points == pay,
         "P4 a reloaded boss chest does not pay again");
    later.choose(0);
    back.write(later);
    Run next(data, 6);
    rule(save.read(next) && next.progress.stage == 2 && next.progress.points == pay && next.progress.artifacts.size() == 1,
         "P4 the next stage opens with the same coins");
    save.restart(next);
    rule(next.progress.stage == 1 && next.progress.points == pay && next.progress.artifacts.empty() && !next.progress.merits &&
             save.picks.empty() && save.untouched(next.progress),
         "S10 a new campaign in place of an unfinished one keeps only the coins");

    next.progress.points = 0;
    const auto trees = next.progress.trees;
    rule(!next.upgrade(0) && next.progress.points == 0 && next.progress.trees == trees, "P6 nothing is sold on credit");

}

// Every node of the tree for the hero of this run.
void wholeTree(Run &run) {
    for (int id = 0; id < int(run.tree.size()); ++id)
        for (int step : run.wayTo(id)) run.progress.trees[run.hero].push_back(step);
}
bool loads(const std::string &text) {
    Run run(data, 1);
    Save save;
    save.file = folder / "save.json";
    std::ofstream(save.file) << text;
    return save.read(run);
}
std::string reward(const char *bestRoom) {
    return R"({"version":3,"hero":1,"room":1,"banned":[],"locked":-1,"picks":[],"phase":3,"offers":[6,1,7],
        "dice":[0,0],"rolled":false,"stars":[],"offerStars":[2,2,2],"lockedStar":1,"reroll":true,"stage":1,
        "points":0,"skills":[0,0,0],"artifacts":[],"bestRoom":)" + std::string(bestRoom) + "}";
}
bool totals(Run &run, const char *elites, const char *xp, const char *shards) {
    run = Run(data, 1);
    Records records;
    records.file = folder / "records.json";
    std::ofstream(records.file)
        << R"({"kills":0,"elites":0,"damage":0,"bossTime":[0,0,0],"run":{"stage":1,"deck":0,"phase":0,
        "boons":[0,0,0,0,0],"bossTime":[0,0,0],"dealt":[],"kills":0,"secrets":0,"level":2,"rolls":0,"elites":)"
        << elites << R"(,"xp":)" << xp << R"(,"shards":)" << shards << "}}";
    return records.read(run, 0, Phase::Menu);
}

void files() {
    rule(loads(reward("1")), "S3 a waiting reward loads");
    rule(!loads(reward("0")), "S5 the reward of a room never cleared is refused");
    // An offer of the two-dice days: a double six was worth four stars.
    auto pair = [&](const char *dice) {
        std::string text = reward("1");
        text.replace(text.find("[0,0]"), 5, dice);
        text.replace(text.find("false"), 5, "true");
        text.replace(text.find("[6,1,7]"), 7, "[3,6,1]");
        text.replace(text.find("[2,2,2]"), 7, "[4,4,4]");
        return text;
    };
    rule(loads(pair("[6,6]")) && !loads(pair("[6,7]")) && !loads(pair("[6]")), "S3 an offer with two dice loads");
    Run rolling(data, 1), resumed(data, 1);
    Save offer;
    offer.file = folder / "save.json";
    std::ofstream(offer.file) << pair("[6,6]");
    offer.read(rolling);
    offer.enter(rolling);
    rule(rolling.phase == Phase::Cards && rolling.stars[0] == 4 && offer.write(rolling) && offer.read(resumed),
         "S3 such an offer keeps its stars and can be saved again");
    rolling.reroll();
    rule(std::ranges::min(rolling.dice) > 0 && rolling.stars[0] == Run::quality(rolling.dice), "X2 its reroll throws three dice");
    rule(!loads("{broken") && !loads("[]") && !loads(""), "S5 broken files are refused");
    // Bought heroes are saved. A save from before the locks keeps the hero it was played with.
    Run bought(data, 1), again(data, 1);
    Save purse;
    purse.file = folder / "save.json";
    bought.progress.points = 10;
    bought.unlockHero(6);
    purse.write(bought);
    rule(purse.read(again) && again.heroOpen(6) && !again.heroOpen(3) && again.progress.points == 10 - again.heroCost[6],
         "M2 an unlocked hero stays unlocked");
    auto old = [&](const char *extra) {
        std::ofstream(purse.file) << R"({"version":3,"hero":4,"room":1,"banned":[],"locked":-1,"picks":[],"phase":0,
            "offers":[0,0,0],"dice":[0,0],"rolled":false,"stars":[],"offerStars":[1,1,1],"lockedStar":1,)"
                                  << extra << R"("reroll":false,"stage":2,"bestRoom":0,"points":1,"skills":[0,0,0],"artifacts":[]})";
        Run r(data, 1);
        return purse.read(r) && r.hero == 4 && r.heroOpen(4) && !r.heroOpen(5);
    };
    rule(old(""), "M4 an old campaign keeps its hero");
    rule(!old(R"("heroes":[],)"), "S5 a save with a locked hero is refused");
    Run run(data, 1);
    Save save;
    save.file = folder / "save.json";
    std::ofstream(save.file) << R"({"version":99,"note":"newer game"})";
    const bool read = save.read(run);
    run.start();
    save.write(run);
    std::ifstream copy(folder / "save.json.bak");
    const std::string text(std::istreambuf_iterator<char>(copy), {});
    rule(!read && text.find("newer game") != std::string::npos, "S5 an unreadable save is kept as .bak");
    rule(totals(run, "0", "3", "1") && run.journal.xp == 3 && run.journal.shards == 1, "S3 valid totals load");
    rule(!totals(run, "-5", "3", "1") && fs::exists(folder / "records.json.bak"), "S5 negative totals are refused and kept");
    rule(totals(run, "0", "2147483647", "2147483647") && run.journal.xp < run.xpNeeded() &&
             run.journal.shards == Records::maxShards && run.entry.xp == run.journal.xp,
         "P6 oversized experience and gold are cut to their limits");
}

// Death is final within its tick, whatever heals afterwards.
void deaths() {
    Enemy near;
    near.radius = 17;
    near.hp = near.maxHp = 1e6f;
    near.age = 1;
    Run count(data, 4);
    take(count, 5);
    count.start();
    for (int i = 0; i < 5; ++i) {
        near.id = 100 + i;
        near.x = count.player.x + 20;
        near.y = count.player.y;
        count.enemies.push_back(near);
    }
    count.player.hp = .1f;
    count.player.shield = 0;
    count.tick();
    rule(count.phase == Phase::Lost, "T3 the blood count cannot drink himself back from death");

    Run gem = playing();
    gem.player.hp = .1f;
    gem.warnings.push_back({gem.player.x, gem.player.y, 80, .001f, 1, 50});
    gem.drops.push_back({gem.player.x, gem.player.y, 0, true});
    gem.gems = {{gem.player.x, gem.player.y, gem.xpNeeded()}};
    gem.tick();
    rule(gem.phase == Phase::Lost, "T3 a chest or level in the same tick does not undo a death");

    Run door = playing();
    door.player.hp = .1f;
    door.warnings.push_back({door.player.x, door.player.y, 80, .001f, 1, 50});
    door.portal = {door.player.x, door.player.y, 30, true};
    door.tick();
    rule(door.phase == Phase::Lost, "T3 a secret room is no way out of death");

    Run burnt = playing();
    near.x = burnt.player.x;
    near.y = burnt.player.y;
    near.hp = .001f;
    near.burn = 1;
    near.burnPower = 100;
    burnt.enemies = {near};
    const float hp = burnt.player.hp;
    burnt.tick();
    rule(burnt.player.hp >= hp, "T7 an enemy that burnt to death does not strike");

    // Corpses wait for the end of the tick. They must not feed skills that count their victims.
    auto feast = [&](bool corpses) {
        Run run(data, 4);
        take(run, 5);
        run.start();
        run.player.hp = run.player.maxHp * .5f;
        for (int i = 0; i < 120; ++i) {
            run.gems.clear();
            run.enemies.clear();
            for (int k = 0; k < 8 && corpses; ++k) {
                near.x = run.player.x + 60;
                near.hp = near.burn = 0;
                near.id = 1000 + 8 * i + k;
                run.enemies.push_back(near);
            }
            run.tick();
        }
        return run.player.hp;
    };
    rule(std::abs(feast(true) - feast(false)) < .01f, "T7 dead enemies feed no hero");
}

// Guards are the only soldiers here, so every loss of health is their work.
void swords() {
    for (const bool big : {false, true}) {
        Run run = big ? atBoss() : playing();
        run.addCard({5, 1});
        Enemy foe = atBoss().enemies.front();
        if (!big) {
            foe.kind = Kind::Walker;
            foe.affix = Affix::Caller;
            foe.radius = 32;
        }
        foe.hp = foe.maxHp = 1e6f;
        for (int i = 0; i < 300; ++i) {
            foe.x = run.player.x + 150; // Held in place, inside the watch of a guard behind the hero.
            foe.y = run.player.y;
            run.enemies = {foe};
            run.warnings.clear();
            run.shots.clear();
            run.tick();
        }
        rule(run.journal.damage[6] > 0, big ? "D3 guards reach a boss" : "D3 guards reach an elite");
    }
}

// Every haste at once, at the highest level planned. Somebody must still be able to hit the hero.
void immunity() {
    for (int game = 0; game < 2 * Run::heroCount; ++game) {
        const int hero = game % Run::heroCount, level = game < Run::heroCount ? 30 : 120;
        Run run(data, 3);
        take(run, hero);
        run.progress.artifacts = {12};
        wholeTree(run);
        run.journal.level = level;
        run.start();
        int open = 0;
        for (int i = 0; i < 1200; ++i) {
            run.enemies.clear();
            Enemy weak; // Dies to anything, which is what shortens the dash of the assassin.
            weak.id = 5000 + i;
            weak.radius = 17;
            weak.hp = weak.maxHp = .01f;
            weak.x = run.player.x;
            weak.y = run.player.y + 60; // Out of touch, since a hit also gives a moment of immunity.
            run.enemies.push_back(weak);
            run.gems.clear();
            run.player.hp = run.player.maxHp;
            run.tick(i / 60 % 2 ? 1.f : -1.f, 0, true);
            if (run.phase == Phase::Event) run.decide(2);
            open += run.player.dash <= 0 && run.player.invulnerable <= 0;
        }
        std::cout << "      level " << level << ", hero " << hero << ": open to attack " << open / 12 << "%\n";
        rule(open > 240, "A5 no hero stays immune by dashing");
    }
}

// Another program may hold a save for a moment. Curses hold through a level-up.
void meetings() {
#ifdef _WIN32
    Run run = playing();
    Save save;
    save.file = folder / "held.json";
    rule(save.write(run), "S6 a first save");
    const HANDLE hold = CreateFileW(save.file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    std::thread scanner([&] {
        Sleep(60);
        CloseHandle(hold);
    });
    const bool written = save.write(run);
    scanner.join();
    rule(written, "S6 a save outlasts a program that holds the file for a moment");
    fs::remove(save.file);
#endif
    for (const Mode mode : {Mode::Rush, Mode::Endless, Mode::Daily}) {
        Run trial(data, 1);
        trial.enter(mode, 0, 20261230);
        while (trial.phase == Phase::Playing && trial.elapsed < 1) trial.tick();
        rule(trial.phase == Phase::Cards && trial.rollLevel() == 0, "X1 a gift of dice in a trial names no level");
    }
    Run fast(data, 1);
    fast.progress.stage = 3;
    fast.progress.bestRoom = 1;
    fast.progress.curses = 4;
    fast.progress.artifacts = {12};
    wholeTree(fast);
    fast.journal.level = 100;
    fast.resume({}, 2);
    fast.gems = {{fast.player.x, fast.player.y, 5000}};
    fast.tick();
    const float leveled = fast.dashPeriod;
    fast.addCard({3, 1});
    rule(fast.journal.level > 105 && std::abs(leveled - fast.dashPeriod) < .001f, "C3 a level-up does not wear down a curse");
}

// Plays short campaigns with random input, and loads the save at random moments.
void randomPlay() {
    std::ifstream in(data / "arena.json");
    auto cfg = nlohmann::json::parse(in);
    cfg["room_seconds"] = 24; // Also the time for five bars of a boss.
    cfg["spawn"]["surge_seconds"] = 4;
    cfg["levels"]["first"] = 4;
    cfg["levels"]["curve"] = .0001;
    cfg["levels"]["step"] = .1; // Fast enough to pass every evolution.
    const fs::path quick = folder / "quick";
    fs::create_directories(quick);
    std::ofstream(quick / "arena.json") << cfg.dump();
    int loads = 0, wins = 0, losses = 0, broken = 0, trials = 0, repeats = 0, top = 0;
    struct Entrance { // What the hero brings into a room, and the upgrades and gear behind it.
        std::array<float, 5> stats{};
        HeroTrees trees;
        int stage{}, room{};
        std::size_t soldiers{};
    };
    auto entrance = [](const Run &r) {
        return Entrance{{r.player.maxHp, r.player.damage, r.player.speed, r.player.firePeriod, r.dashPeriod},
                        r.progress.trees, r.progress.stage, r.room, r.allies.size()};
    };
    auto expect = [&](bool ok, const char *what) {
        if (!ok && ++broken < 6) std::cout << "      random play: " << what << '\n';
    };
    for (int game = 0; game < Run::heroCount; ++game) {
        std::mt19937 rng(game + 1);
        auto pick = [&](int n) { return int(rng() % unsigned(n)); };
        Run run(quick, game + 1);
        Save save;
        save.file = folder / "play.json";
        Records records;
        records.file = folder / "play-records.json";
        run.progress.heroes = {3, 4, 5, 6};
        save.setHero(run, game);
        auto keep = [&] {
            expect(save.write(run), "save refused");
            expect(records.write(run, save.picks.size(), save.waiting), "records refused");
        };
        run.progress.eclipseOpen = run.progress.eclipse = game % 3;
        run.start();
        keep();
        Entrance door = entrance(run);
        auto same = [&](const Run &r) {
            const Entrance now = entrance(r);
            if (now.stage != door.stage || now.room != door.room || now.trees != door.trees) return;
            ++repeats;
            bool equal = now.soldiers == door.soldiers;
            for (int i = 0; i < 5; ++i) equal &= std::abs(now.stats[i] - door.stats[i]) <= .001f * door.stats[i];
            expect(equal, "a retry or reload changed the hero");
        };
        Phase last = run.phase;
        float dx = 1, dy = 0;
        for (int step = 0; step < 150000 && run.phase != Phase::Victory; ++step) {
            switch (run.phase) {
            case Phase::Playing:
                if (step % 40 == 0) dx = float(pick(3) - 1), dy = float(pick(3) - 1);
                if (pick(400)) run.player.hp = run.player.maxHp;
                if (pick(3000) == 0) run.player.hp = 0;
                if (run.bossRoom() && run.elapsed > 6)
                    for (auto &e : run.enemies)
                        if (e.kind == Kind::Boss) e.hp = std::min(e.hp, 1.f);
                if (pick(600) == 0) run.useStone();
                if (pick(200) == 0) run.castSpell(Spell(pick(spellCount)));
                run.tick(dx, dy, pick(30) == 0);
                break;
            case Phase::Cards:
                if (pick(4) == 0) run.lock(pick(3));
                if (pick(3) == 0) run.reroll();
                if (pick(3) == 0) run.upgrade(pick(int(run.tree.size())));
                for (int i = 0; i < 3; ++i) {
                    expect(run.canTake(run.choices[i]), "offered a card that cannot be taken");
                    expect(run.stars[i] >= 1 && run.stars[i] <= 4, "offered an impossible star");
                    expect(run.choices[i] != run.choices[(i + 1) % 3], "offered a card twice");
                }
                expect(run.choose(pick(3)), "card refused");
                keep();
                break;
            case Phase::Chest:
                run.trade();
                if (pick(2) == 0 || !run.openChest(true)) run.openChest();
                keep();
                break;
            case Phase::Artifacts: run.choose(pick(3)); keep(); break;
            case Phase::Event: if (!run.decide(pick(3))) run.decide(2); break;
            case Phase::Lost: ++losses; run.start(); same(run); keep(); break;
            case Phase::Menu:
                if (pick(2)) run.claim(pick(int(goals.size())));
                run.weapon = Weapon(pick(5));
                if (pick(2)) { // A trial on the way changes nothing.
                    const Progress before = run.progress;
                    const int level = run.journal.level, gold = run.journal.shards;
                    const Weapon weapon = run.weapon;
                    if (run.enter(Mode(1 + pick(3)), run.hero, 20261230 + pick(9))) {
                        for (int i = 0; i < 3000; ++i) {
                            if (run.phase == Phase::Playing) run.tick(float(pick(3) - 1), float(pick(3) - 1), pick(30) == 0);
                            else if (run.phase == Phase::Cards) run.choose(pick(3));
                            else if (run.phase == Phase::Event) run.decide(2);
                            else if (run.phase == Phase::Lost) run.start();
                        }
                        keep();
                        run.menu();
                        keep();
                        ++trials;
                        expect(run.progress.stage == before.stage && run.progress.points == before.points && run.progress.curses == before.curses &&
                                   run.progress.milestones == before.milestones && run.progress.eclipse == before.eclipse && run.progress.artifacts == before.artifacts &&
                                   run.journal.level == level && run.journal.shards == gold && run.weapon == weapon,
                               "a trial changed the campaign");
                    }
                }
                save.enter(run);
                keep();
                break;
            default: break;
            }
            const auto &p = run.player;
            expect(std::isfinite(p.hp) && std::isfinite(p.damage) && std::isfinite(p.x) && p.hp <= p.maxHp + .01f, "impossible stats");
            expect(run.phase != Phase::Playing || p.hp > 0, "fighting on after death");
            expect(run.journal.shards >= 0 && run.progress.points >= 0 && run.journal.rolls >= 0, "negative purse");
            expect(int(run.allies.size()) <= run.maxSoldiers && run.turrets.size() <= 5 && run.shots.size() < 1500,
                   "too much on the field");
            top = std::max(top, run.journal.level);
            if (run.phase == Phase::Playing && run.elapsed == 0) door = entrance(run);
            const bool changed = run.phase != last && run.phase != Phase::Cards && run.phase != Phase::Event && run.phase != Phase::Playing;
            last = run.phase;
            if (changed) keep();
            if ((changed || pick(700) == 0) && run.phase != Phase::Menu && run.phase != Phase::Victory) {
                keep();
                Run copy(quick, step);
                Save again;
                again.file = save.file;
                Records totals;
                totals.file = records.file;
                const bool read = again.read(copy) && totals.read(copy, again.written, again.waiting);
                expect(read, "own save refused");
                if (!read) break;
                again.enter(copy);
                const Deck a = run.kept(), b = copy.kept();
                const bool inside = !run.freeze().empty(); // The fight itself is kept, not only its entrance.
                expect(inside == !again.field.empty(), "a fight was not taken back");
                if (inside) expect(run.cards == copy.cards && run.spells == copy.spells && run.phase == copy.phase && run.elapsed == copy.elapsed && run.kills == copy.kills, "fight changed by a reload");
                const Journal &x = run.midRoom() && !inside ? run.entry : run.journal, &y = copy.journal;
                expect(a.cards == b.cards && a.spells == b.spells && a.locked == b.locked && (a.locked < 0 || a.lockedStar == b.lockedStar),
                       "deck changed by a reload");
                expect(x.shards == y.shards && x.level == y.level && x.xp == y.xp && x.rolls == y.rolls && x.boons == y.boons,
                       "totals changed by a reload");
                expect(run.room == copy.room && run.hero == copy.hero && run.progress.stage == copy.progress.stage &&
                           run.progress.points == copy.progress.points &&
                           run.progress.trees == copy.progress.trees && run.progress.curses == copy.progress.curses &&
                           run.progress.milestones == copy.progress.milestones && run.progress.claimed == copy.progress.claimed && run.progress.heroes == copy.progress.heroes && run.progress.artifacts == copy.progress.artifacts,
                       "progress changed by a reload");
                expect(run.progress.stones == copy.progress.stones && run.progress.merits == copy.progress.merits && run.weapon == copy.weapon &&
                           run.progress.eclipse == copy.progress.eclipse && run.progress.eclipseOpen == copy.progress.eclipseOpen,
                       "gear or eclipse level changed by a reload");
                if (run.midRoom() && !inside) same(copy);
                if (!run.midRoom()) expect(run.phase == copy.phase, "a waiting reward was lost by a reload");
                ++loads;
                if (pick(3) == 0) run = std::move(copy), save = std::move(again), last = run.phase;
            }
        }
        wins += run.phase == Phase::Victory;
    }
    std::cout << "      random play: " << wins << " campaigns finished, " << losses << " losses, " << loads << " loads, " << trials << " trials, " << repeats << " equal entrances, level " << top << " at most\n";
    rule(broken == 0 && wins == Run::heroCount && losses > 0 && loads > 50 && trials > 0 && repeats > 50 && top == 120, "S2 random play and reloads keep every rule");
    fs::remove(quick / "arena.json");
    fs::remove(quick);
}

void milestones() {
    Run r = playing(42);
    r.journal.elites = 1;
    r.journal.secrets = 1;
    lose(r);
    rule(r.progress.milestones[1] == 0 && r.progress.milestones[3] == 0, "N1 loss never banks a mission");
    r.journal.elites = 2;
    r.journal.secrets = 1;
    r.progress.milestones[0] = 2;
    r.player.invulnerable = 600;
    for (int i = 0; i < 18000; ++i) {
        r.enemies.clear();
        r.tick();
    }
    rule(r.ready(0) && r.progress.milestones[1] == 2 && r.progress.milestones[3] == 1 &&
         !r.claim(0) && !r.wear(1), "N1 victory banks only this room, no claiming in combat or at the chest");
    r.menu();
    const int coins = r.progress.points;
    rule(r.heroCost[6] > 0 && r.heroPrice(6) == 0 && !r.heroOpen(6) && r.claim(0) && r.heroOpen(6) &&
         r.progress.points == coins && !r.claim(0), "N2 normal hero gate, one free unlock");
    r.progress.milestones[1] = goals[1].target;
    rule(r.unlockHero(5) && !r.ready(1) && !r.claim(1) && r.progress.points == coins,
         "N2 choosing a hero directly consumes the same reward");
    r.progress.milestones[3] = goals[3].target;
    rule(r.claim(3) && r.count(10) == 1 && !r.claim(3), "N2 permanent relic once");
    r.progress.milestones[2] = goals[2].target;
    r.progress.heroes.push_back(4);
    r.progress.points = Run::maxPoints;
    rule(!r.claim(2) && r.ready(2), "N3 do not discard duplicate compensation at coin cap");
    r.progress.points = 0;
    rule(r.claim(2) && r.progress.points == Run::spareCoins && !r.claim(2),
         "N3 duplicate reward pays once");

    Run boss = atBoss();
    boss.progress.curses = 1;
    felled(boss);
    boss.tick();
    rule(boss.phase == Phase::Artifacts && boss.ready(4) && boss.ready(5) && boss.ready(6) &&
         !boss.ready(7) && boss.pending() == 3, "N1 boss achievements respect stage, time and curse");
    boss.menu();
    rule(!boss.wear(2) && boss.claim(6) && boss.progress.style == 1 && boss.wear(0) && boss.wear(1),
         "N4 only a claimed style can be worn");
    Save save;
    save.file = folder / "save.json";
    Run restored(data, 83);
    rule(boss.newCampaign() && save.write(boss) && save.read(restored) && restored.pending() == 2 &&
         restored.progress.style == 1 && !restored.claim(6) && !restored.progress.curses,
         "N4 goals and appearance survive restart and reload");
    Run copy(data, 11);
    rule(save.write(r) && save.read(copy) && copy.heroOpen(6) && copy.heroOpen(5) && copy.heroOpen(4) &&
         copy.count(10) == 1 && !copy.claim(0), "N2 one shared saved hero list");
    auto bad = reward("1");
    bad.insert(1, R"("style":2,)");
    rule(!loads(bad) && loads(reward("1")), "N4 reject unearned styles, accept legacy saves");
}

void terrainHazards() {
    // Find representative interior texels from the same sampler used by the art.
    const auto findSpot = [](Run &r, Hazard type) {
        for (float y = r.top + 96; y < r.bottom - 96; y += 12)
            for (float x = r.left + 96; x < r.right - 96; x += 12)
                if (r.hazardAt(x, y) == type && r.hazardAt(x + 16, y) == type &&
                    r.hazardAt(x - 16, y) == type && r.hazardAt(x, y + 12) == type)
                    return Vec{x, y};
        throw std::runtime_error("Could not find a hazard");
    };
    bool acrossMaps = true;
    auto bare = [](Run &r, float hp) { // Health alone, without the shield.
        r.player.maxHp = 100;
        r.player.hp = hp;
        r.player.shield = r.player.maxShield = 0;
        r.arena.radius = 0; // The ground alone, without a boss or its wall.
        for (auto &e : r.enemies) e.daze = 1e6f;
    };
    for (int stage = 1; stage <= 6; ++stage) {
        for (int room : {1, 3}) {
            bool all = true;
            Run r(data, 202);
            r.progress.stage = stage;
            r.progress.bestRoom = room - 1;
            all &= r.resume({}, room);
            const auto type = hazardFor(mapFor(stage, room));
            const auto spot = findSpot(r, type);
            if (type == Hazard::Ash) {
                r.menu();
                r.progress.artifacts = {13}; // Passive regeneration provides a measurable comparison.
                all &= r.resume({}, room);
            }
            all &= r.hazardAt(640, 400) == Hazard::None && r.hazardAt(r.left - 1, r.top) == Hazard::None;
            const int x = int((spot.x - r.left) / 4), y = int((spot.y - r.top) / 4);
            const auto tile = sampleTerrain(mapFor(stage, room), stage, room, int((r.right - r.left) / 4),
                                           int((r.bottom - r.top) / 4), x, y);
            all &= tile.hazard == type;
            r.player.x = spot.x;
            r.player.y = spot.y;
            r.player.dashCooldown = 1.f;
            bare(r, 80);
            const float hp = r.player.hp;
            r.tick(1, 0);
            const float moved = r.player.x - spot.x, nominal = r.player.speed / 60.f;
            switch (type) {
            case Hazard::Brambles: {
                all &= r.player.hp == hp && std::abs(moved / nominal - .85f) < .002f;
                // Stay in the patch longer than a damage interval. Also compare a dash with safe ground.
                for (int i = 0; i < 85; ++i) {
                    r.enemies.clear();
                    r.tick();
                }
                all &= r.player.hp == hp;
                Run safe = r;
                safe.player.x = 640;
                safe.player.y = 400;
                safe.player.dashCooldown = r.player.dashCooldown = 0;
                const float before = r.player.x;
                safe.tick(1, 0, true);
                r.tick(1, 0, true);
                all &= std::abs(r.player.x - before - (safe.player.x - 640)) < .002f;
                break;
            }
            case Hazard::Graves: all &= r.player.dashCooldown > .99f; break;
            case Hazard::Bog: all &= std::abs(moved / nominal - .65f) < .002f; break;
            case Hazard::Wind: all &= moved > nominal + .7f; break;
            case Hazard::Ice: all &= moved < nominal * .1f; break;
            case Hazard::Ash: { // Three points a minute on safe ground, about one here.
                int first = 0;
                for (int i = 0; i < 4000 && !first; ++i) {
                    r.enemies.clear();
                    r.warnings.clear();
                    r.shots.clear();
                    r.portal = {};
                    r.player.x = spot.x;
                    r.player.y = spot.y;
                    r.tick();
                    if (r.player.hp > hp) first = i;
                }
                all &= first > 3300 && first < 3550;
                break;
            }
            case Hazard::Heat: {
                Run safe = r;
                safe.player.x = 640;
                safe.player.y = 400;
                safe.player.dashCooldown = r.player.dashCooldown = 0;
                const float before = r.player.x;
                safe.tick(1, 0, true);
                r.tick(1, 0, true);
                all &= std::abs((r.player.x - before) / (safe.player.x - 640.f) - .72f) < .002f;
                break;
            }
            case Hazard::Rift: {
                Run safe = r;
                safe.player.x = 640;
                safe.player.y = 400;
                const float before = r.player.hp;
                for (Run *test : {&safe, &r}) {
                    const auto &p = test->player;
                    test->shots.push_back({p.x, p.y, 0, 0, 5, 10, 1, true});
                    test->tick();
                }
                const float ordinary = before - safe.player.hp;
                all &= ordinary > 0 && before - r.player.hp > ordinary && before - r.player.hp <= ordinary * 1.15f + 1;
                break;
            }
            case Hazard::Lava: {
                all &= std::abs(hp - r.player.hp - 1.f) < .001f && r.terrainBurn > 2 &&
                    r.player.invulnerable == 0;
                auto atLava = [&] {
                    Run attempt = r;
                    attempt.menu();
                    if (!attempt.resume({}, room)) throw std::runtime_error("Could not reenter lava map");
                    attempt.player.x = spot.x;
                    attempt.player.y = spot.y;
                    bare(attempt, 80);
                    return attempt;
                };
                Run shielded = atLava();
                shielded.player.invulnerable = 2;
                const float shieldedHp = shielded.player.hp;
                shielded.tick(1, 0, true);
                all &= shielded.player.dash > 0 && std::abs(shieldedHp - shielded.player.hp - 1) < .001f &&
                    shielded.player.invulnerable < 2;
                Run exposed = r;
                exposed.enemies.clear();
                const auto &p = exposed.player;
                exposed.shots.push_back({p.x, p.y, 0, 0, 5, 10, 1, true});
                const float beforeHit = p.hp;
                exposed.tick();
                all &= beforeHit - p.hp >= 9 && p.invulnerable > 0;
                r.player.x = 640;
                r.player.y = 400;
                const float burning = r.player.hp;
                for (int i = 0; i < 45; ++i) r.tick();
                all &= r.player.hp == burning;
                for (int i = 0; i < 30; ++i) r.tick();
                all &= std::abs(burning - r.player.hp - 1.f) < .001f;
                r.player.hp = 0;
                r.tick();
                all &= r.start() && r.terrainBurn == 0;
                break;
            }
            default: break;
            }
            if (!all)
                std::cout << "      terrain stage " << stage << ", room " << room << ", hazard " << int(type)
                          << ", moved " << moved << " instead of " << nominal << ", health " << hp << " -> "
                          << r.player.hp << ", cooldown " << r.player.dashCooldown << '\n';
            acrossMaps &= all;
        }
    }
    rule(acrossMaps, "DH1-DH3 each map has matching texels, a safe spawn and its terrain mechanics");
}

void heroTrees() {
    const auto file = folder / "save.json";
    // Ranks from before the constellation: three skills, nine perks, and per hero a copy of them that grew on.
    auto handed = [&](const std::string &extra) {
        auto raw = reward("1");
        raw.replace(raw.find("[0,0,0]"), 7, "[2,1,0]");
        raw.insert(1, extra);
        std::ofstream(file) << raw;
        Run r(data, 75);
        Save old;
        old.file = file;
        return old.read(r) && r.progress.trees == HeroTrees{} ? r.progress.merits : -1;
    };
    const std::string same = "[2,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0]", more = "[4,1,0,1,0,0,0,0,0,0,0,0,1,0,0,0,0,0]";
    const std::string copies = R"("perks":[1,0,0,0,0,0,0,0,0],"trees":[)" + same + "," + more + "," + same + "," + same + "," + same + "," + same + "," + same + "],";
    rule(handed("") == 3 && handed(R"("merits":4,"perks":[1,0,0,0,0,0,0,0,0],)") == 8 && handed(copies) == 7,
         "U5 every step of an older tree is handed back once, without its copies on the other heroes");

    Save save, next;
    save.file = next.file = file;
    Run r(data, 75);
    r.progress.merits = 25;
    const auto way = r.wayTo(8); // The large node of the first arm.
    bool branches = way.size() > 2 && !r.upgrade(8);
    for (int node : way) branches = branches && r.upgrade(node);
    const int left = r.progress.merits;
    const bool apart = left == 25 - int(way.size()) && r.setHero(0) && !r.owned(8) && !r.upgrade(8) && r.upgrade(way[0]) && r.setHero(1) && r.owned(8);
    Run loaded(data, 75);
    const bool roundTrip = save.write(r) && next.read(loaded) && loaded.progress.trees == r.progress.trees && loaded.progress.merits == left - 1;
    rule(branches && apart && roundTrip, "U1 U2 a node opens beside an owned one, heroes grow apart, and the save keeps it");
    // A tree with other nodes gives its steps back.
    std::ifstream in(file);
    auto old = nlohmann::json::parse(in);
    in.close();
    old["tree"]["layout"] = 99;
    std::ofstream(file) << old.dump();
    Run changed(data, 75);
    rule(next.read(changed) && changed.progress.trees == HeroTrees{} && changed.progress.merits == 25, "U5 a new layout hands back every step");
    r.setHero(1);
    r.progress.trees[1].clear();
    for (int i = 0; i < int(r.tree.size()); ++i)
        if (r.statOf(i) == Vitality)
            for (int node : r.wayTo(i)) r.progress.trees[1].push_back(node);
    Run knight(data, 75);
    auto immunity = [](Run &run) {
        run.enemies.clear();
        run.shots = {{run.player.x, run.player.y, 0, 0, 5, 1, 1, true}};
        run.tick();
        return run.player.invulnerable;
    };
    const bool begun = r.start() && knight.start();
    rule(begun && r.player.maxHp == 6 && r.player.maxShield == 5 && immunity(r) > 1.1f * immunity(knight),
         "U3 health nodes lengthen the pause after a blow and leaves health and shield alone");
    Run recovery(data, 77);
    for (int i = 0; i < int(recovery.tree.size()) && recovery.points(Mending) < 1; ++i)
        if (recovery.statOf(i) == Mending) recovery.progress.trees[1] = recovery.wayTo(i);
    recovery.start();
    recovery.player.hp -= 3;
    const float wounded = recovery.player.hp;
    for (int i = 0; i < 3590; ++i) {
        recovery.enemies.clear();
        recovery.portal = {};
        recovery.tick();
    }
    const bool noDrip = recovery.player.hp == wounded;
    for (int i = 0; i < 20; ++i) { // A minute, up to the rounding of the clock.
        recovery.enemies.clear();
        recovery.tick();
    }
    rule(noDrip && recovery.player.hp == wounded + 1.f, "U4 recovery heals one whole point on its configured cadence");
    auto malformed = reward("1");
    malformed.insert(1, R"("tree":{"layout":1,"nodes":[[]]},)");
    rule(!loads(malformed), "U1 corrupt tree dimensions are refused");
}

void pacts() {
    auto chest = [](int stage) {
        Run r(data, 45);
        r.setHero(0); // A gold knight skill also evolves the knight, adding 20% armor.
        r.progress.stage = stage;
        r.progress.bestRoom = 2;
        r.resume({}, 2);
        r.await(Phase::Chest);
        return r;
    };
    auto first = playing();
    rule(first.pactReward().card < 0 && !first.openChest(true), "C1 cannot take a pact in combat");
    for (int stage : {1, 2, 3}) {
        Run r = chest(stage);
        Run skip = r;
        const auto reward = r.pactReward();
        rule(reward.card >= 0 && skip.openChest(false) && !skip.progress.curses &&
             skip.phase == Phase::Cards && skip.cards.empty() && skip.progress.artifacts.empty(),
             "C1 declining keeps the ordinary reward");
        const int bit = 1 << (stage - 1);
        rule(r.openChest(true) && r.progress.curses == bit && r.phase == Phase::Cards &&
             r.choices == skip.choices && !r.openChest(true) && r.count(reward.card) == 1 &&
             (stage == 2 ? reward.card == 11 : r.star(reward.card) == reward.star && reward.star == 3),
             "C2 only the previewed bonus is added once, without changing the ordinary offer");
        rule(r.stars == std::array{2, 2, 2} && skip.stars == r.stars, "P1 a boss pays two stars, with or without the pact");
        Save save;
        save.file = folder / "save.json";
        Run fresh(data, 47);
        rule(save.write(r) && save.read(fresh), "C3 save and reload the decision");
        save.enter(fresh);
        rule(fresh.phase == Phase::Cards && fresh.progress.curses == bit && fresh.choices == r.choices &&
             fresh.count(reward.card) == 1 && !fresh.openChest(true), "C3 restored reward cannot pay twice");
        fresh.choose(0);
        skip.choose(0);
        auto checkPenalty = [&](Run &test) {
            if (stage == 2) return std::abs(test.player.speed - .88f * skip.player.speed) < .01f;
            if (stage == 3) return std::abs(test.dashPeriod - 1.30f * skip.dashPeriod) < .01f;
            test.player.hp = test.player.maxHp = 100;
            test.player.shield = 0;
            test.shots.push_back({test.player.x, test.player.y, 0, 0, 5, 10, 1, true});
            test.tick();
            return test.player.hp == 88;
        };
        bool effective = checkPenalty(fresh);
        fresh.player.hp = 0;
        fresh.tick();
        rule(effective && fresh.start() && checkPenalty(fresh), "C3 penalty remains exact on retry");
        fresh.menu();
        rule(fresh.newCampaign() && !fresh.progress.curses && (stage != 2 || fresh.count(11) == 1),
             "C4 restart clears curses but retains an artifact");
    }
    for (int stage : {4, 5, 6}) {
        Run r = chest(stage);
        rule(r.pactReward().card < 0 && !r.openChest(true) && r.openChest(), "C1 the last three stages offer no pact");
    }
    for (int star : {2, 3, 4}) { // A held card above silver waits for the next roll.
        Run r = chest(1);
        r.locked = 4;
        r.lockedStar = star;
        const bool opened = r.openChest();
        const bool shown = std::count(r.choices.begin(), r.choices.end(), 4) == 1;
        const auto paid = r.stars;
        r.choose(star == 2 ? slotOf(r, 4) : 0);
        rule(opened && shown == (star == 2) && paid == std::array{2, 2, 2} && r.cards.size() == 1 &&
             (star == 2 ? r.locked == -1 : r.locked == 4 && r.lockedStar == star),
             "L7 a boss never pays out a held card above two stars, nor takes it away");
        r.journal.rolls = 1;
        r.tick();
        if (star > 2)
            rule(r.phase == Phase::Cards && slotOf(r, 4) < 3 && r.stars[slotOf(r, 4)] == star, "L7 it comes back with the next roll");
    }
    auto full = chest(2);
    full.progress.artifacts = {9, 10, 11, 12, 13, 14};
    rule(full.pactReward().star == 3 && full.openChest(true) && full.progress.artifacts.size() == 6,
         "C2 full collection gets a gold soldier instead");
    auto malformed = reward("1");
    malformed.insert(1, R"("curses":8,)");
    rule(!loads(malformed) && loads(reward("1")), "C3 reject corrupt mask, read old saves");
}

void exploration() {
    for (int id : {3, 4, 5}) {
        Run r = playing();
        r.addCard(id);
        rule(r.allies.size() == 1 && r.stock(id)[0] == 1 && !r.merges(id), "L3 one recruit per pick");
        r.addCard(id);
        rule(r.allies.size() == 2 && r.merges(id) == 2, "L1 preview counts the third copy");
        r.addCard(id);
        rule(r.allies.size() == 1 && r.allies[0].star == 2, "L1 three recruits make one silver soldier");
    }
    int earliest = 300, latest = 0;
    bool valid = true;
    for (unsigned seed = 1; seed <= 12; ++seed) {
        Run run = playing(seed);
        int count = 0, kinds = 0, gates = 0;
        for (int i = 0; i < 18000; ++i) {
            run.enemies.clear();
            gates += run.portal.open;
            run.portal = {};
            run.tick();
            if (run.supplies.empty()) continue;
            const auto &s = run.supplies.front();
            valid &= run.fort.state == FortState::Sealed && s.x >= run.left && s.x <= run.right &&
                     s.y >= run.top && s.y <= run.bottom && run.supplies.size() == 1;
            earliest = std::min(earliest, int(run.elapsed));
            latest = std::max(latest, int(run.elapsed));
            ++count;
            kinds |= 1 << s.magnet;
            run.supplies.clear(); // Even an immediately opened chest must never respawn.
        }
        valid &= count == 2 && kinds == 3 && gates == 1;
    }
    rule(valid && earliest >= 60 && latest <= 255 && latest - earliest > 60,
         "K3 one supply of each kind at random times inside the arena, K4 one secret gate");
    Run r = playing();
    r.supplies = {{r.player.x, r.player.y, false}};
    r.tick();
    rule(r.supplies.size() == 1, "K3 do not waste healing at full health");
    r.player.hp = 3;
    r.tick();
    rule(r.supplies.empty() && r.player.hp == 5, "K3 heal a quarter once, in whole points");
    r.supplies = {{r.player.x, r.player.y, true}};
    r.tick();
    rule(r.supplies.size() == 1, "K3 unused magnet remains when the field is empty");
    r.journal.level = 4; // The next level rolls the dice.
    r.gems = {{r.left + 20, r.top + 20, r.xpNeeded()}, {r.right - 20, r.bottom - 20, 4}};
    r.drops = {{r.left + 20, r.top + 20}, {r.right - 20, r.top + 20, 0, true}};
    r.tick();
    rule(r.supplies.empty() && r.gems.empty() && r.journal.level == 5 && r.journal.xp == 4 &&
             r.phase == Phase::Cards && r.drops.size() == 1 && r.drops[0].chest && r.journal.shards == 1,
         "K3 magnet grants XP and loose gold, leaves elite chests alone");
    std::array<float, 2> guard{};
    for (int stage : {1, 2}) {
        r = Run(data, 2026);
        r.progress.stage = stage;
        rule(r.resume({}, 1) && r.fort.state == FortState::Sealed, "K1 guarded fort in every stage");
        r.player.x = r.fort.x;
        r.player.y = r.fort.y + 250;
        r.tick();
        guard[stage - 1] = r.enemies.empty() ? 0 : r.enemies.back().maxHp;
    }
    rule(guard[0] > 0 && guard[1] > 2 * guard[0], "K1 lighter guards in the first stage");
    r = Run(data, 2026);
    r.progress.stage = 2;
    rule(r.resume({}, 1), "K1 second stage opens");
    auto &f = r.fort;
    r.player.x = f.x;
    r.player.y = f.y + 250;
    r.tick();
    auto sentries = [&] {
        return std::count_if(r.enemies.begin(), r.enemies.end(), [](auto &e) { return e.sentinel; });
    };
    rule(sentries() == 3 && f.guards == 3 && f.state == FortState::Fighting, "K1 approaching wakes guards");
    r.player = Player{};
    r.player.maxHp = r.player.hp = 200;
    r.tick();
    rule(f.state == FortState::Sealed && sentries() == 0 && !r.kills, "K1 retreat resets the fight");
    r.player.x = f.x;
    r.player.y = f.y;
    r.tick();
    rule(f.guards == 3 && sentries() == 3 && !r.journal.shards, "K2 cannot claim a defended chest");
    for (auto &e : r.enemies)
        if (e.sentinel) e.hp = 0;
    r.tick();
    rule(f.state == FortState::Unlocked && !f.guards && r.drops.empty() && r.gems.empty(),
         "K2 last guard unlocks one chest, no separate drops");
    r.tick();
    r.tick();
    rule(f.state == FortState::Cleared && r.journal.shards == 30 &&
             std::accumulate(r.journal.boons.begin(), r.journal.boons.end(), 0) == 1, "K2 reward paid once");
    rule(r.journal.level == 6, "K2 five levels from the fort");
    bool whole = true;
    std::array<int, 4> corner{};
    for (unsigned seed = 1; seed <= 200; ++seed) {
        Run s(data, seed);
        rule(s.resume({}, 1), "K2 room opens");
        ++corner[(s.fort.x > (s.left + s.right) / 2) + 2 * (s.fort.y > (s.top + s.bottom) / 2)];
        whole &= std::hypot(s.fort.x - s.player.x, s.fort.y - s.player.y) >= 1000;
        s.journal.level = 7;
        s.journal.xp = 11;
        s.fort.state = FortState::Unlocked;
        s.player.x = s.fort.x;
        s.player.y = s.fort.y;
        s.tick();
        whole &= !s.ownsShape(s.hero) && s.journal.level == 12 && s.journal.xp == 11 && s.phase == Phase::Cards;
    }
    {
        // The rooted lord reaches for whoever stays away, and leaves whoever stands close alone.
        auto roots = [](float away) {
            Run s(data, 5);
            s.progress.bestRoom = 1;
            rule(s.resume({}, 2) && s.boss(), "K6 the sub-boss waits");
            int seen = 0;
            for (int i = 0; i < 20 * 60 && s.boss(); ++i) {
                s.player.hp = s.player.maxHp;
                s.player.x = s.boss()->x;
                s.player.y = s.boss()->y + away;
                std::erase_if(s.warnings, [](const Warning &) { return true; });
                s.tick();
                for (const auto &w : s.warnings) seen += w.radius == 72;
            }
            return seen;
        };
        rule(roots(400) >= 15 && roots(120) == 0, "K6 roots chase only those who keep away");
        Run s(data, 5);
        s.setHero(0);
        rule(s.resume({}, 1) && s.hunted(), "K5 the first stage presses a hero who shoots");
        Run close(data, 5);
        close.setHero(1);
        rule(close.resume({}, 1) && !close.hunted(), "K5 but not one who fights up close");
    }
    rule(whole, "K2 levels keep the experience and roll the dice, and the fort never gives the item");
    rule(*std::min_element(corner.begin(), corner.end()) > 25, "K1 the fort stands anywhere");
    while (r.phase == Phase::Cards) r.choose(0); // The five levels rolled the dice.
    r.player.hp = 0;
    r.tick();
    rule(r.start() && r.fort.state == FortState::Sealed && r.journal.shards == 0 &&
             r.supplies.empty(), "S1 retry discards fort loot");
    r = atBoss();
    r.player.invulnerable = 999;
    for (int i = 0; i < 81 * 60; ++i) {
        settle(r);
        r.tick();
    }
    rule(r.fort.state == FortState::Absent && r.supplies.empty(), "K3 no exploration in boss rooms");
}

Enemy target(const Run &run, int id, float dx, float dy, float hp = 1e6f) {
    Enemy e;
    e.id = id;
    e.x = run.player.x + dx;
    e.y = run.player.y + dy;
    e.radius = 15;
    e.hp = e.maxHp = hp;
    return e;
}

// The spells of the purple pit.
void spells() {
    for (int kind = 0; kind < spellCount; ++kind) {
        const Spell spell = Spell(kind);
        Run run = playing(3);
        run.enemies.clear();
        rule(!run.castSpell(spell), "V1 no spell without holding one");
        run.spells[kind] = 2;
        rule(!run.castSpell(spell) && run.spells[kind] == 2, "V2 an empty screen costs no spell");
        // Ten all over the screen, and one far outside it.
        for (int i = 0; i < 10; ++i) run.enemies.push_back(target(run, 900 + i, -540.f + 120 * float(i), i % 2 ? 240.f : -240.f));
        run.enemies.push_back(target(run, 950, 1500, 0));
        const bool cast = run.castSpell(spell), twice = run.castSpell(spell);
        rule(cast && !twice && run.spells[kind] == 1, "V1 a cast spends one, and the next waits for its end");
        std::size_t rocks = 0;
        int seen = 0, frozen = 0;
        for (int n = 0; n < 420; ++n) {
            std::erase_if(run.enemies, [](auto &e) { return e.id < 900 || e.id > 950; });
            for (auto &e : run.enemies)
                if (e.id == 950) e.x = run.player.x + 1500;
            run.player.hp = run.player.maxHp;
            const std::size_t before = run.rocks.size();
            run.tick();
            settle(run);
            if (run.rocks.size() > before) seen += int(run.rocks.size() - before);
            rocks = std::max(rocks, run.rocks.size());
            if (n == 10) frozen = int(std::count_if(run.enemies.begin(), run.enemies.end(), [](auto &e) { return e.ice > 0; }));
        }
        const float dealt = float(run.journal.damage[std::size_t(Run::spellCard(spell) + 1)]);
        const auto far = std::find_if(run.enemies.begin(), run.enemies.end(), [](auto &e) { return e.id == 950; });
        rule(dealt > 0 && far != run.enemies.end() && far->hp == far->maxHp && !run.ritual && run.rocks.empty(), "V3 a spell strikes the screen and nothing beyond it");
        if (spell == Spell::Freeze) rule(frozen == 10, "V4 the cold holds every foe on the screen");
        if (spell == Spell::Meteor) rule(seen >= 9 && rocks > 1, "V5 ten meteors fall");
        lose(run);
        rule(run.spells[kind] == 0, "V6 retry discards spells acquired after entering the room");
    }
    Run kept = playing(3);
    kept.menu();
    kept.spells = {1, 1, 0, 0};
    kept.start();
    kept.enemies = {target(kept, 900, 100, 0)};
    rule(kept.castSpell(Spell::Freeze), "V6 spend the entrance spell");
    lose(kept);
    rule(kept.spells == Spells{1, 1, 0, 0}, "V6 retry restores the entrance spell counts");

    for (int room : {1, 2, 3}) {
        Run before(data, 32), after(data, 33);
        const Spells initial{2, 1, 0, 0};
        before.progress.bestRoom = room - 1;
        before.spells = initial;
        rule(before.resume({}, room), "V6 enter room with spells");
        before.tick();
        before.enemies.push_back(target(before, 900, 100, 0));
        rule(before.castSpell(Spell::Freeze), "V6 cast before saving");
        ++before.spells[int(Spell::Quake)];
        Save disk, reopened;
        disk.file = reopened.file = folder / "save.json";
        rule(disk.write(before) && reopened.read(after), "V6 reload during a fight");
        reopened.enter(after);
        rule(after.phase == Phase::Playing && after.room == room &&
                 after.spells == (room == 1 ? Spells{1, 1, 0, 1} : initial),
             "V6 continue live stock in room one, restart boss with entrance stock");
        lose(after);
        rule(after.phase == Phase::Playing && after.spells == initial, "V6 retry after reload rolls back gains and casts");
        after.menu();
        reopened.restart(after, 0, true);
        rule(after.spells == Spells{} && reopened.spells == Spells{}, "V6 forfeiting clears spells");
    }

    // The pit: half of the health for a spell, or gold for half of all health.
    auto pit = [&] {
        Run run = playing(5);
        run.phase = Phase::Event;
        run.spellOffer = Spell::Quake;
        run.player.hp = run.player.maxHp;
        return run;
    };
    Run blood = pit();
    const float full = blood.player.maxHp;
    rule(blood.decide(0) && blood.player.hp == std::floor(full / 2) && blood.spells == Spells{0, 0, 0, 1} && blood.phase == Phase::Playing, "V7 half of the health buys the spell on offer");
    Run weak = pit();
    weak.player.hp = 1;
    rule(!weak.canDecide(0) && !weak.decide(0) && weak.phase == Phase::Event && weak.decide(2), "V7 the last point of health buys nothing");
    Run loaded = pit();
    loaded.spells[int(Spell::Quake)] = Run::maxSpells;
    rule(!loaded.decide(0), "V7 no more than nine of a kind");
    Run gold = pit();
    gold.journal.shards = gold.price(1);
    rule(!gold.decide(1), "V8 no healing at full health");
    gold.player.hp = 1;
    rule(gold.decide(1) && gold.journal.shards == 0 && gold.player.hp == std::min(gold.player.maxHp, 1 + std::ceil(gold.player.maxHp * .5f)), "V8 gold heals half of all health");
    Run poor = pit();
    poor.player.hp = 1;
    poor.journal.shards = poor.price(1) - 1;
    rule(!poor.decide(1), "V8 no healing on credit");

    // A save from before: a hero skill becomes a soldier, spell cards become spells, a held spell card is let go.
    Run run(data, 1);
    Save save;
    save.file = folder / "save.json";
    std::ofstream(save.file) << R"({"version":4,"weapon":0,"hero":1,"room":1,"rooms":3,"banned":[4,6],"locked":7,"picks":[3,6,7,7,17],
        "phase":3,"offers":[6,17,4],"dice":[1,2,3],"rolled":true,"stars":[2,1,1,1,3],"offerStars":[2,2,2],"lockedStar":3,"reroll":true,"stage":1,
        "points":0,"skills":[0,0,0],"artifacts":[],"bestRoom":1})";
    const bool read = save.read(run);
    save.enter(run);
    rule(read && run.phase == Phase::Cards && run.choices == std::array{3, 4, 5} && run.locked == -1 && run.spells == Spells{0, 2, 0, 1} &&
             run.cards == std::vector<Pick>{{3, 2}, {3, 3}} && run.choose(1), "V9 an old deck opens with its hero cards as soldiers and its spells as spells");
    run.menu();
    Run again(data, 2);
    rule(save.write(run) && save.read(again) && save.spells == Spells{0, 2, 0, 1}, "V9 spells are saved");
}

// The richest deck in the last survival room, with enemies that hardly die.
void crowd() {
    for (int hero = 0; hero < Run::heroCount; ++hero) {
        Run run(data, 9);
        run.progress.heroes = {3, 4, 5, 6};
        run.setHero(hero);
        run.progress.stage = 3;
        run.progress.bestRoom = 2;
        run.journal.level = std::min(29, run.maxLevel - 1);
        std::vector<Pick> deck;
        for (int i = 0; i < 12; ++i)
            deck.push_back({3 + i % 3, 4});
        if (!run.resume(deck, 2)) throw std::runtime_error("Could not enter the crowded room");
        std::size_t shots = 0, foes = 0;
        bool sound = true;
        for (int i = 0; i < 40000 && run.elapsed < 299; ++i) {
            settle(run);
            if (run.phase == Phase::Event) run.decide(2);
            if (run.phase != Phase::Playing) break;
            run.player.hp = run.player.maxHp = 1e6f;
            run.player.damage = .5f;
            run.tick(std::cos(i * .01f), std::sin(i * .01f), i % 60 == 0);
            run.cues.clear();
            shots = std::max(shots, run.shots.size());
            foes = std::max(foes, run.enemies.size());
            sound &= run.gems.size() <= 120 && run.drops.size() <= 82 && int(run.allies.size()) <= run.maxSoldiers;
            for (const auto &e : run.enemies)
                sound &= e.x >= run.left && e.x <= run.right && e.y >= run.top && e.y <= run.bottom;
        }
        std::cout << "      hero " << hero << ": " << foes << " enemies, " << shots << " shots at most\n";
        rule(run.elapsed >= 299 && sound && foes <= 116 && shots <= 900, "G1-G4 a full late room stays within its limits");
    }
}
} // namespace

void evolution() {
    Run run = playing();
    bool rolls = true;
    for (int level = 2; level <= 10; ++level) {
        levelUp(run);
        rolls = rolls && (run.phase == Phase::Cards) == (level % 5 == 0);
        settle(run);
    }
    rule(rolls, "X1 the dice come out every five levels");

    bool grows = true, steady = true;
    for (int hero = 0; hero < Run::heroCount; ++hero) {
        Run r(data, 4);
        for (int i = 3; i < Run::heroCount; ++i)
            if (r.heroCost[i]) r.progress.heroes.push_back(i);
        grows = grows && r.setHero(hero) && r.looks[hero].forms.size() == 4;
        r.journal.level = 29;
        r.start();
        for (int i = 0; i < 4; ++i) {
            const float hp = r.player.maxHp, damage = r.player.damage;
            const std::string before = r.title();
            r.player.hp = 1;
            levelUp(r);
            grows = grows && r.form() == i + 1 && r.evolveTime > 0 && r.player.maxHp == hp + 1 &&
                    r.player.damage > damage * 1.05f && r.title() != before && r.player.hp > r.player.maxHp * .9f;
            settle(r);
            if (i < 3) levelUp(r, 29);
            settle(r);
        }
        levelUp(r);
        steady = steady && r.journal.level == 120 && r.journal.xp == 0 && r.phase == Phase::Playing;
        // The same numbers must come back from a fresh start at this level.
        Run again(data, 4);
        again.progress = r.progress;
        again.setHero(hero);
        again.journal.level = 120;
        again.start();
        const Player &a = r.player, &b = again.player;
        steady = steady && again.resume({}, 1) == false && std::abs(a.damage / b.damage - 1) < .35f && b.maxHp <= a.maxHp + 1;
    }
    rule(grows, "X6 every hero grows and is healed at 30, 60, 90 and 120");
    rule(steady, "X5 level 120 is the last one");
    bool plain = true;
    for (int hero = 0; hero < Run::heroCount; ++hero) {
        auto at = [&](int level) {
            Run r(data, 4);
            r.progress.heroes = {3, 4, 5, 6};
            r.setHero(hero);
            r.journal.level = level;
            r.start();
            return r;
        };
        const Run low = at(1), high = at(120);
        plain = plain && high.player.speed == low.player.speed && high.dashPeriod == low.dashPeriod &&
                high.player.firePeriod == low.player.firePeriod && high.player.maxShield == low.player.maxShield &&
                high.player.maxHp == low.player.maxHp + 8 && high.player.damage > low.player.damage * 2.2f;
    }
    rule(plain, "X7 levels raise damage and health, never speed, dash or shield");
    {
        Run plainRun(data, 4), blessed(data, 4);
        blessed.journal.boons[1] = 10;
        plainRun.start();
        blessed.start();
        rule(std::abs(plainRun.player.firePeriod / blessed.player.firePeriod - 2) < .01f, "X10 ten blessings of +10% attack speed double it, and never multiply");
    }

    Run back = playing(6);
    back.journal.level = back.entry.level = 29;
    levelUp(back);
    const bool evolved = back.form() == 1;
    lose(back);
    rule(evolved && back.form() == 0 && back.phase == Phase::Playing, "S1 an evolution is lost with its room");

    // The stone: only the last main boss gives one, once, for the hero who beat it.
    auto beaten = [](int stage, int hero) {
        Run r(data, 5);
        r.setHero(hero);
        r.progress.stage = stage;
        r.progress.bestRoom = 2;
        r.resume({}, 3);
        felled(r);
        r.tick();
        settle(r);
        r.tick();
        return r;
    };
    bool early = true;
    for (int stage = 1; stage < stageCount; ++stage) {
        const Run r = beaten(stage, 1);
        early = early && r.phase == Phase::Artifacts && r.progress.stones == Progress{}.stones && r.progress.merits == 1 &&
                std::none_of(r.choices.begin(), r.choices.end(), [&](int c) { return r.shapeOf(c) >= 0; });
    }
    Run last = beaten(stageCount, 1);
    rule(early && last.progress.stones[1] == 1 && last.progress.merits == 1, "B1 only the last main boss gives a stone, every main boss one step of the tree");
    Save save, later;
    save.file = later.file = folder / "save.json";
    save.write(last);
    Run owner(data, 7);
    const bool waits = later.read(owner);
    later.enter(owner);
    owner.tick();
    rule(waits && owner.phase == Phase::Artifacts && owner.progress.stones[1] == 1 && owner.progress.merits == 1, "B1 a reload before the chest gives no second stone");

    // Beating all six stages is no surrender. Leaving the next campaign halfway is.
    owner.choose(0);
    later.write(owner); // As the game does whenever the phase changes.
    owner.menu();
    owner.progress.points = 9;
    owner.progress.heroes = {6};
    const bool step = owner.upgrade(0) && !owner.upgrade(0) && owner.progress.points == 9;
    later.write(owner);
    later.restart(owner, 1);
    rule(step && owner.progress.stage == 1 && owner.progress.stones[1] == 1 && owner.owned(0) && owner.progress.artifacts.size() == 1,
         "S10 a finished campaign hands the tree, the stone and the artifact to the next one");
    later.enter(owner);
    owner.player.hp = 0;
    owner.tick();
    const bool again = owner.phase == Phase::Lost && owner.start() && owner.progress.stones[1] == 1 && owner.owned(0);
    lose(owner);
    owner.menu();
    later.restart(owner, 0, true);
    bool bare = owner.progress.stones == Progress{}.stones && owner.progress.artifacts.empty() && !owner.progress.merits;
    for (const auto &mine : owner.progress.trees) bare = bare && mine.empty();
    bare = bare && !owner.owned(0);
    later.write(owner);
    Run reread(data, 7);
    rule(again && bare && owner.progress.points == 9 && owner.heroOpen(6) && owner.progress.eclipseOpen == 1 && save.read(reread) && !reread.owned(0),
         "S10 a retry costs nothing, giving up costs tree, stones and artifacts but no coins and heroes");
    // An artifact won from a mission can be lost, and the save still opens.
    reread.progress.milestones[3] = goals[3].target;
    const bool claimed = reread.claim(3) && reread.count(10);
    reread.newCampaign(0, true);
    save.write(reread);
    Run poorer(data, 7);
    rule(claimed && save.read(poorer) && !poorer.count(10) && poorer.progress.claimed == reread.progress.claimed, "S10 a save without its mission artifact opens");
    { // An item from before stones were spent.
        std::ifstream in(save.file);
        auto j = nlohmann::json::parse(in);
        in.close();
        j.erase("stones");
        j["shapes"] = 2;
        std::ofstream(save.file) << j;
        Run r(data, 7);
        rule(save.read(r) && r.progress.stones[1] == 1 && !r.progress.stones[0], "B2 an owned item becomes one stone");
    }

    // One stone, ten seconds, in the player's own time.
    bool filled = true;
    for (int hero = 0; hero < Run::heroCount; ++hero) {
        Run r(data, 9);
        for (int i = 3; i < Run::heroCount; ++i)
            if (r.heroCost[i]) r.progress.heroes.push_back(i);
        r.setHero(hero);
        filled = filled && !r.useStone();
        r.start();
        filled = filled && !r.useStone();
        r.progress.stones[hero] = 2;
        for (int i = 0; i < 6000; ++i) {
            r.enemies.clear();
            r.tick();
            filled = filled && !r.shifted();
        }
        const Element own = r.element(Run::heroCard(hero));
        filled = filled && r.useStone() && !r.useStone() && r.progress.stones[hero] == 1;
        float on = 0;
        for (int i = 0; i < 1200; ++i) {
            r.enemies.clear();
            r.tick();
            if (!r.shifted()) continue;
            on += 1.f / 60;
            if (r.looks[hero].element != Element::None) filled = filled && r.element(Run::heroCard(hero)) == r.looks[hero].element;
        }
        filled = filled && std::abs(on - 10) < .1f && r.element(Run::heroCard(hero)) == own && r.form() == 0;
        filled = filled && r.useStone();
        lose(r);
        filled = filled && !r.shifted() && !r.progress.stones[hero] && !r.useStone();
    }
    rule(filled, "X9 a stone turns every hero for ten seconds, by the key alone, and is gone");
    // Leaving in the middle neither returns the stone nor cuts the shape short.
    Run half(data, 9);
    half.setHero(1);
    half.start();
    half.progress.stones[1] = 1;
    for (int i = 0; i < 60; ++i) half.tick();
    const bool used = half.useStone();
    for (int i = 0; i < 180; ++i) {
        half.player.hp = half.player.maxHp;
        half.tick();
    }
    save.write(half);
    Run rest(data, 9);
    const bool open = save.read(rest);
    save.enter(rest);
    rule(used && open && !rest.progress.stones[1] && std::abs(rest.shapeTime - half.shapeTime) < .1f && rest.shapeTime > 6, "B3 leaving a fight neither returns nor wastes a stone");
    Run contest(data, 9);
    contest.progress.stones.fill(1);
    contest.enter(Mode::Endless, 1);
    rule(!contest.useStone() && !contest.canShift(), "B3 a trial takes no stone");

    // What each form adds.
    bool strikes = true, circles = true, dashes = true, darkens = true;
    for (int hero = 0; hero < Run::heroCount; ++hero) {
        auto fight = [&](int level) {
            Run r(data, 9);
            for (int i = 3; i < Run::heroCount; ++i)
                if (r.heroCost[i]) r.progress.heroes.push_back(i);
            r.setHero(hero);
            r.journal.level = level;
            r.start();
            settle(r);
            return r;
        };
        auto put = [](Run &r, float dx) {
            r.enemies.clear();
            Enemy e;
            e.id = 900000;
            e.radius = 17;
            e.hp = e.maxHp = 1e7f;
            e.x = r.player.x + dx;
            e.y = r.player.y;
            r.enemies.push_back(e);
        };
        auto harm = [&](int level, float dx, int ticks, bool dash, int crowd = 1) {
            Run r = fight(level);
            float lost = 0;
            for (int i = 0; i < ticks; ++i) {
                put(r, dx);
                for (int k = 1; k < crowd; ++k) { // More around, the first one stays the nearest.
                    Enemy e = r.enemies[0];
                    e.id += k;
                    const float a = .3f * float(k % 2 ? k : -k);
                    e.x = r.player.x + (dx + 12) * std::cos(a);
                    e.y = r.player.y + (dx + 12) * std::sin(a);
                    r.enemies.push_back(e);
                }
                r.tick(0, 0, dash && i == 0);
                for (auto &e : r.enemies)
                    if (e.id >= 900000) lost += e.maxHp - e.hp;
            }
            return lost / r.player.damage;
        };
        strikes = strikes && harm(30, 90, 240, false, 5) > harm(29, 90, 240, false, 5) * 1.1f;
        circles = circles && fight(59).guards().empty() && fight(60).guards().size() == 2 && fight(120).guards().size() == 4;
        dashes = dashes && harm(90, -60, 30, true) > harm(89, -60, 30, true) + .3f;
        Run last = fight(120);
        bool dark = false;
        for (int i = 0; i < 400; ++i) {
            put(last, 400);
            last.tick();
            dark = dark || last.eclipseTime > 0;
        }
        darkens = darkens && dark;
    }
    rule(strikes, "X8 the first form adds a strike to every attack");
    rule(circles, "X8 guards circle the hero from the second form on");
    rule(dashes, "X8 the third form blasts where a dash begins and ends");
    rule(darkens, "X8 the last form brings the eclipse");
}

// Q: foes, chiefs and the phases of a boss.
void recruits(const std::filesystem::path &root) {
    Run draft(root,11);
    rule(draft.resume({{Lancer,1},{Lancer,1}},1) && draft.shapeCard(0)==34, "L7 old shape slots unchanged");
    for (int i=0;i<24;++i) {
        draft.phase=Phase::Chest;
        draft.journal.rolls=i%2;
        draft.locked=Smith;
        draft.lockedStar=3;
        draft.openChest();
        const auto &c=draft.choices;
        rule(std::count(c.begin(),c.end(),Lancer)==1 && std::count(c.begin(),c.end(),Smith)==1 &&
             std::all_of(c.begin(),c.end(),troop) && c[0]!=c[1] && c[1]!=c[2] && c[2]!=c[0],
             "X1 locked and mergeable troops in drafts and room rewards");
    }
    for (int id=Shieldman;id<=Smith;++id) {
        Run r(root,5);
        r.setHero(0); // The hero projectile has not yet reached the raider’s target.
        r.resume({{id,1}},1);
        rule(r.addCard({id,1}) && r.addCard({id,1}) && r.allies.size()==1 && r.allies.front().star==2,
             "L7 new soldiers merge");
        auto &a=r.allies.front();
        a.x=r.player.x+36;
        a.y=r.player.y;
        Enemy e{};
        e.id=125;
        e.radius=14;
        e.hp=e.maxHp=id==Raider ? 1 : 10000;
        e.x=a.x+48;
        e.y=a.y;
        r.enemies={e};
        if (id==Shieldman)
            for (int i=0;i<10;++i) r.shots.push_back({a.x+27,a.y,-40,0,5,1,1,true});
        r.tick();
        if (id==Shieldman) rule(a.guard>0 && r.enemies.front().x>e.x+50, "L7 shield breaks and shoves");
        if (id==Drummer) rule(r.journal.damage.at(Drummer+1)==0, "L7 drum does not attack");
        if (id==Mortar) {
            rule(r.shells.empty(), "L7 mortar blind spot");
            r.enemies.front().x=a.x+290;
            for (int j=0;j<20;++j) r.tick();
            rule(!r.shells.empty() && r.journal.damage.at(Mortar+1)==0, "L7 mortar shell travels before blast");
        }
        if (id==Lancer) rule(r.journal.damage.at(id+1)>0,"L7 spear strikes");
        if (id==Raider) rule(a.fury>0,"L7 killing blow grants frenzy");
        if (id==Smith) rule(r.enemies.front().daze>0,"L7 hammer stuns");
    }
}

void calls(const std::filesystem::path &root) {
    Run r(root, 5);
    r.setHero(0);
    rule(r.resume({{Shieldman, 1}}, 1) && r.allies.size() == 1, "L8a shield bearer in the field");
    r.player.damage = 0;
    auto &a = r.allies.front();
    auto crowd = [&](int n, Kind kind = Kind::Walker) {
        r.enemies.clear();
        for (int i = 0; i < n; ++i) {
            Enemy e{};
            e.kind = kind;
            e.id = 500 + i;
            e.radius = 14;
            e.hp = e.maxHp = 10000;
            e.speed = 60;
            e.x = a.x + 120 + 12 * float(i);
            e.y = a.y + 20 * float(i % 3);
            r.enemies.push_back(e);
        }
    };
    auto drawn = [&] { return std::count_if(r.enemies.begin(), r.enemies.end(), [](auto &e) { return e.lure > 0; }); };
    crowd(4);
    r.tick();
    rule(drawn() == 0, "L8a no call without a crowd");
    crowd(8);
    r.enemies.front().kind = Kind::Boss;
    r.enemies.front().radius = 40;
    r.tick();
    rule(drawn() == 5 && r.enemies.front().lure == 0, "L8a draws five and never a boss");
    const Vec post{a.x, a.y};
    for (int i = 0; i < 90; ++i) r.tick();
    int close = 0;
    for (const auto &e : r.enemies)
        if (e.lure > 0) close += std::hypot(e.x - a.x, e.y - a.y) < 60;
    rule(close == 5 && a.x == post.x && a.y == post.y, "L8a drawn foes stand at the planted shield");
    const auto &held = *std::find_if(r.enemies.begin(), r.enemies.end(), [](auto &e) { return e.lure > 0; });
    r.player.x = held.x;
    r.player.y = held.y;
    r.player.invulnerable = 0;
    std::erase_if(r.enemies, [](const Enemy &e) { return e.lure <= 0; });
    r.shots.clear();
    const float hp = r.player.hp, shield = r.player.shield;
    for (int i = 0; i < 20; ++i) r.tick();
    rule(r.player.hp == hp && r.player.shield >= shield, "L8a drawn foes do not hurt the hero");
    r.player.damage = 6;
    for (int i = 0; i < 120 && a.taunt > 0; ++i) r.tick();
    rule(a.taunt == 0 && a.rest > 7 && r.journal.damage.at(Shieldman + 1) > 0 && drawn() == 0, "L8a ends with a slam and rests");
}

void foes(const std::filesystem::path &data) {
    using Sun=Run::BlackSun;
    auto blackSun=[](Run &q,int bar) {
        q.progress.stage=6;
        q.progress.bestRoom=2;
        rule(q.resume({},3) && q.boss(),"Q14 setup");
        q.player.damage=0;
        q.player.invulnerable=60;
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.wrath=bar;
    };
    {
        Run q(data,630);
        blackSun(q,0);
        const auto &b=q.bossOf(*q.boss());
        rule(b.hp==1250000 && b.damage==5 && b.phases.size()==5 &&
             b.phases.front()==std::vector<Cast>{{Skill::Swirl},{Skill::Spears}} &&
             b.phases.back().back()==Cast{Skill::Swirl,Skill::Moons},"Q14 sun phases");
        for (int i=0;i<5;++i) q.tick();
        rule(std::count_if(q.enemies.begin(),q.enemies.end(),[](const Enemy &e){
            return e.role==Enemy::Satellite;
        })==3,"Q14 three orbiting targets");
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.hp=e.maxHp*.8f;
        q.tick();
        rule(q.sun.move==Sun::Shift && q.sun.tell==.9f && q.sun.zones.size()==1 &&
             q.sun.zones.front().radius==300 && q.dark>0,"Q14 one flash per break");
        Sun::Zone ring{Sun::Rings,{},0,17,.8f,5,230};
        const Vec bead=ring.point(.8f,0);
        rule(!ring.covers(bead.x,bead.y,1,.79f) && ring.covers(bead.x,bead.y,1,.8f) &&
             !ring.covers(230,0,15,.8f) && !ring.covers(-230,0,15,.8f) &&
             !ring.covers(bead.x,bead.y,1,5.9f),"Q14 opposite gaps and timing");
    }
    for (int singles:{2,3,4}) {
        Run q(data,631);
        blackSun(q,4);
        q.sun.special=true;
        q.sun.singles=singles;
        for (auto &b:q.bosses) if (b.style==Style::Sun)
            b.phases.back()=singles==4 ? std::vector<Cast>{{Skill::Pull}} :
                                         std::vector<Cast>{{Skill::Swirl,Skill::Moons}};
        int dives=0;
        for (int i=0;i<540 && q.boss()->tired<=0;++i) {
            q.tick();
            if (q.sun.move==Sun::Idle) continue;
            rule(q.sun.pair==(singles==3),"Q14 only after three solo casts");
            dives=std::max(dives,int(std::count_if(q.sun.zones.begin(),q.sun.zones.end(),
                [](const auto &v){return v.kind==Sun::Dive;})));
        }
        rule(dives==(singles==3 ? 3 : 0) && q.sun.zones.empty() &&
             q.boss()->tired>(singles==4 ? 1.95f : 1.f) && q.sun.exposed==(singles==4),
             "Q14 clean recovery and exposed core");
    }
    using Jelly=Run::Slime;
    auto slimeKing=[](Run &q,int bar) {
        q.progress.stage=5;
        q.progress.bestRoom=1;
        rule(q.resume({},2) && q.boss(),"Q13 setup");
        q.player.damage=0;
        q.player.invulnerable=40;
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.wrath=bar;
    };
    {
        Run q(data,520);
        slimeKing(q,0);
        const auto &b=q.bossOf(*q.boss());
        rule(b.hp==330000 && b.damage==3 && b.phases.size()==2 &&
             b.phases.front()==std::vector<Cast>{{Skill::Cage},{Skill::Twin}} &&
             b.phases.back()==std::vector<Cast>{{Skill::Cage},{Skill::Twin},{Skill::Pillars}},
             "Q13 single specials and unlocks");
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.hp=e.maxHp*.5f;
        q.tick();
        rule(q.slime.move==Jelly::Shift && q.slime.zones.size()==1 &&
             q.slime.zones.front().radius==200 && q.slime.tell==.7f,"Q13 break");
        for (int i=0;i<65;++i) q.tick();
        rule(q.boss()->tired>0 && q.slime.zones.empty(),"Q13 clear recovery");
        Jelly::Zone ring{Jelly::Ring,{0,0},0,18,0,1.9f};
        rule(!ring.covers(200,0,15,.95f) && ring.covers(-200,0,15,.95f) &&
             !ring.covers(-330,0,15,.95f),"Q13 fixed opening");
        Jelly::Zone drop{Jelly::Drop,{120,0},0,34,.55f,.15f};
        rule(!drop.covers(120,0,1,.5f) && drop.covers(120,0,1,.6f) &&
             !drop.covers(120,0,1,.75f),"Q13 only the landing hurts");
    }
    for (const auto skill:{Skill::Twin,Skill::Pillars}) {
        Run q(data,521);
        slimeKing(q,1);
        for (auto &b:q.bosses) if (&b==&q.bossOf(*q.boss())) b.phases[1]={{skill}};
        q.slime.special=true;
        const bool split=skill==Skill::Twin;
        bool active=false, valid=true;
        for (int i=0;i<710 && q.boss()->tired<=0;++i) {
            q.tick();
            int helpers=0;
            for (const auto &m:q.enemies) if (m.role==(split ? Enemy::Half : Enemy::Mirror)) {
                ++helpers;
                if (!split) valid&=m.maxHp==3;
                else valid&=std::abs(std::hypot(m.x-q.boss()->x,m.y-q.boss()->y)-400)<1;
            }
            active|=helpers==(split ? 1 : 4);
            if (helpers && split) valid&=q.slime.move==Jelly::Split;
        }
        rule(valid,split ? "Q13 split spacing and no slides" : "Q13 three hits per mirror");
        rule(active && q.boss()->tired>0 && q.slime.zones.empty(),"Q13 end of special");
    }
    using D=Run::Dragon;
    auto dragon=[](Run &q,int bar=0) {
        q.progress.stage=5;
        q.progress.bestRoom=2;
        rule(q.resume({},3) && q.boss(),"Q12 setup");
        q.player.damage=0;
        q.player.invulnerable=40;
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.wrath=bar;
    };
    {
        Run q(data,510);
        dragon(q);
        const auto &b=q.bossOf(*q.boss());
        rule(b.hp==800000 && b.damage==4 && b.phases.size()==5 &&
             b.phases.front()==std::vector<Cast>{{Skill::Flyby},{Skill::Breath}} &&
             b.phases.back()==std::vector<Cast>{{Skill::Flyby},{Skill::Breath},{Skill::Frost},
                 {Skill::Gale},{Skill::Twin},{Skill::Frost,Skill::Breath}},"Q12 health and unlocks");
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.hp=e.maxHp*.8f;
        q.tick();
        rule(q.dragon.move==D::Shift && q.dragon.zones.size()==10,"Q12 ten crystals");
        for (auto &v:q.dragon.zones)
            rule(std::abs(std::hypot(v.at.x-q.arena.x,v.at.y-q.arena.y)-320)<.01f &&
                v.covers(q.arena.x,q.arena.y,1,2.f),"Q12 ring converges");
        for (int i=0;i<130;++i) q.tick();
        rule(q.boss()->tired>0 && q.dragon.zones.empty(),"Q12 safe shift recovery");
    }
    {
        Run q(data,511);
        dragon(q,4);
        q.dragon.preview=D::Dive;
        int dives=0;
        for (int i=0;i<390 && q.boss()->tired<=0;++i) {
            q.tick();
            const auto &d=q.dragon;
            if (d.move==D::Dive && d.age==0) {
                rule(std::abs(d.tell-(dives ? .5f : .6f))<.001f,"Q12 dive tells");
                ++dives;
            }
            rule(std::count_if(d.zones.begin(),d.zones.end(),[](auto &v){
                return v.kind==D::Dive && v.wait>0;
            })<=1,"Q12 one lane at a time");
        }
        rule(dives==3 && q.boss()->tired>0,"Q12 three dives then exhaustion");
    }
    {
        Run q(data,512);
        dragon(q,4);
        q.dragon.special=true;
        for (auto &b:q.bosses) if (&b==&q.bossOf(*q.boss())) b.phases.back()={{Skill::Frost,Skill::Breath}};
        bool covered=false,blast=false;
        for (int i=0;i<630 && q.boss()->tired<=0;++i) {
            q.tick();
            if (q.dragon.move==D::Breath)
                covered|=std::count_if(q.enemies.begin(),q.enemies.end(),[](auto &m){return m.role==Enemy::IceWall;})==4;
            blast|=q.dragon.move==D::Blast;
        }
        rule(covered && blast && q.boss()->tired>0,"Q12 shelter then explosion");
    }
    using S=Run::Scorpion;
    auto scorpion=[](Run &q) {
        q.progress.stage=4;
        q.progress.bestRoom=2;
        rule(q.resume({},3) && q.boss(),"Q11 scorpion setup");
        q.player.damage=0;
        q.player.invulnerable=40;
    };
    {
        Run q(data,47);
        scorpion(q);
        const auto &b=q.bossOf(*q.boss());
        rule(b.hp==560000 && b.damage==4 && b.phases.size()==5 &&
             b.phases.back()==std::vector<Cast>{{Skill::Pincer},{Skill::Armor},{Skill::Pillars},
                {Skill::Pull},{Skill::Twin},{Skill::Pincer,Skill::Sandballs}},
             "Q11 scorpion health and combinations");
        S::Trace cross{S::Needles,{0,0},{},0,1,18};
        rule(cross.covers(190,18,0) && cross.covers(0,-190,0) && !cross.covers(19,19,0)
             && !cross.covers(191,0,0),"Q11a four sand rays");
        S::Trace sting{S::Sting,{0,0},{260,0},.55f,.55f,25};
        rule(!sting.covers(120,0,0) && sting.covers(120,25,0,.55f)
             && !sting.covers(120,26,0,.55f),"Q11a sting timing and width");
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.hp=e.maxHp*.8f;
        for (int i=0;i<96;++i) q.tick();
        rule(q.boss()->wrath==1 && !q.sand.diving &&
            std::count_if(q.sand.traces.begin(),q.sand.traces.end(),[&](auto &v){
                return v.kind==S::Needles && std::abs(std::hypot(v.from.x-q.arena.x,v.from.y-q.arena.y)-300)<.01f;
            })==8,"Q11a eight planted needles on shift");
    }
    {
        Run q(data,48);
        scorpion(q);
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.wrath=4;
        for (auto &b:q.bosses) if (&b==&q.bossOf(*q.boss())) b.phases.back()={{Skill::Twin}};
        q.sand.special=true;
        for (int i=0;i<180;++i) q.tick();
        rule(q.sand.tail>0 && q.sand.move==S::Tail && !q.sand.diving && q.boss()->tired<=0,
             "Q11b only the detached tail attacks");
        for (int i=0;i<720 && q.boss()->tired<=0;++i) {
            q.tick();
            rule(!q.sand.diving && q.sand.move!=S::Crab,"Q11b no body chase with detached tail");
        }
        rule(q.boss()->tired>1 && q.sand.tail==0 &&
             std::none_of(q.shots.begin(),q.shots.end(),[](auto &s){return s.hostile;}) &&
             std::none_of(q.sand.traces.begin(),q.sand.traces.end(),[](auto &v){return v.wait>0;}),
             "Q11b tail ends with a clean opening");
    }
    {
        Run q(data,50);
        scorpion(q);
        q.player.invulnerable=0;
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) {
            e.age=1;
            e.x=q.player.x;
            e.y=q.player.y;
        }
        const float hp=q.player.hp;
        q.tick();
        rule(q.sand.move==S::Idle && q.player.hp==hp,"Q11 circling body does not hurt");
    }
    {
        Run q(data,49);
        scorpion(q);
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.wrath=1;
        for (auto &b:q.bosses) if (&b==&q.bossOf(*q.boss())) b.phases[1]={{Skill::Pillars}};
        q.sand.special=true;
        for (int i=0;i<240 && q.sand.move!=S::Forest;++i) q.tick();
        rule(q.sand.move==S::Forest && std::abs(q.sand.duration-1.75f)<.001f,"Q11b four rows at .35 s");
        for (int i=0;i<150 && q.boss()->tired<=0;++i) {
            q.tick();
            rule(std::none_of(q.shots.begin(),q.shots.end(),[](auto &s){return s.needle;}),
                 "Q11b no side volley during forest");
        }
        rule(q.boss()->tired>.7f && q.boss()->tired<=.75f &&
             std::any_of(q.enemies.begin(),q.enemies.end(),[](auto &e){return e.role==Enemy::Pillar && e.maxHp==3;}),
             "Q11b destructible forest and recovery");
    }
    using R=Run::Reaper;
    auto setup=[](Run &q) {
        q.progress.stage=3;
        q.progress.bestRoom=2;
        rule(q.resume({},3) && q.boss(),"Q10 reaper setup");
        q.player.damage=0;
        q.player.invulnerable=30;
    };
    {
        Run q(data,71);
        setup(q);
        const auto &b=q.bossOf(*q.boss());
        rule(b.hp==500000 && b.damage==3 && b.phases.size()==5 &&
             b.phases.back()==std::vector<Cast>{{Skill::Reap},{Skill::Ritual},{Skill::Hunt},{Skill::Dark},{Skill::Doom},
                 {Skill::Dark,Skill::Return}}, "Q10 health and allowed pairs");
        for (int i=0;i<4;++i)
            for (const auto &cast:b.phases[i]) rule(cast.size()==1,"Q10 no early pairs");
        q.reaper.preview=R::Throw;
        for (int i=0;i<125;++i) q.tick();
        rule(q.reaper.paths.size()==2 && q.reaper.paths[0].length==-q.reaper.paths[1].length,"Q10a mirrored blades");
        if (!q.reaper.paths.empty()) {
            const auto &p=q.reaper.paths.front();
            const auto tip=p.at(.9f),home=p.at(1.7f);
            rule(p.radius==25 && p.damage==1 && std::abs(std::hypot(tip.x-home.x,tip.y-home.y)-520)<.01f &&
                 p.covers(home.x,home.y,0,1.7f) && !p.covers(home.x,home.y,0,-.01f),"Q10a loop and warning");
        }
        for (auto &e:q.enemies) if (e.kind==Kind::Boss) e.hp=e.maxHp*.79f;
        q.tick();
        rule(q.reaper.paths.empty() && q.boss()->shift>1.4f && q.swings.size()==1 &&
             q.swings[0].reach==260 && q.swings[0].duration==.9f,"Q10a sweep replaces loop");
        for (int i=0;i<84;++i) q.tick();
        rule(std::count_if(q.shots.begin(),q.shots.end(),[](auto &s){return s.soul;})==16 && q.reaper.move==R::Idle,"Q10a two rings");
        for (int i=0;i<70;++i) q.tick();
        rule(q.boss()->tired>.7f && q.boss()->veil<=0 &&
             std::none_of(q.shots.begin(),q.shots.end(),[](auto &s){return s.hostile;}),"Q10a safe shift rest");
    }
    for (auto move:{R::Dash,R::Moon,R::Blink}) {
        Run q(data,54);
        setup(q);
        q.reaper.preview=move;
        for (int i=0;i<124;++i) q.tick();
        const auto &paths=q.reaper.paths;
        if (move==R::Dash)
            rule(paths.size()==2 && paths[0].length==440 && paths[0].radius==30 && paths[0].damage==3 &&
                 paths[1].damage==1 && std::abs(paths[0].age-paths[1].age-.6f)<.001f,"Q10a echo on same lane");
        if (move==R::Moon) rule(paths.size()==2,"Q10a crescent pair");
        if (move==R::Moon && !paths.empty()) {
            const auto &p=paths.front();
            const Vec tip=p.at(p.duration);
            rule(std::abs(std::hypot(tip.x-q.arena.x,tip.y-q.arena.y)-q.arena.radius)<.01f &&
                 std::abs(p.length/p.duration-190)<.01f,"Q10a crescent ends at arena edge");
        }
        if (move==R::Blink) {
            rule(q.boss()->veil>.8f && q.warnings.empty(),"Q10a harmless shadows");
            for (int i=0;i<65;++i) q.tick();
            rule(q.swings.size()==1 && q.swings[0].reach==225 && q.swings[0].damage==3,"Q10a heavy slash");
        }
    }
    for (int bar=0;bar<5;++bar) {
        Run q(data,54);
        setup(q);
        for (auto &m:q.enemies) if (m.kind==Kind::Boss) {
            m.wrath=bar;
            m.hp=m.maxHp*(1-.2f*bar);
        }
        q.reaper.preview=R::Blink;
        int cuts=0;
        bool finished=false, warned=true;
        for (int i=0;i<460 && !finished;++i) {
            q.cues.clear();
            q.tick();
            for (const auto &c:q.cues)
                if (c.type==Cue::ReaperSound && c.card==2*R::Blink+1) ++cuts;
            for (const auto &w:q.swings) warned &= w.duration>=.55f;
            finished=cuts>0 && !q.reaper.chained && q.reaper.move==R::Idle && q.reaper.recovery>.4f && q.swings.empty();
        }
        rule(warned && finished && cuts==1+(bar>=2)+(bar==4),"Q10a blink count and melee opening");
    }
    for (Skill skill:{Skill::Reap,Skill::Ritual,Skill::Hunt,Skill::Dark,Skill::Doom}) {
        Run q(data,93);
        setup(q);
        q.bosses.at(2).phases[0]={{skill}};
        for (int i=0;i<126;++i) q.tick();
        const auto &paths=q.reaper.paths;
        if (skill==Skill::Reap)
            rule(paths.size()==2 && paths[0].kind==R::Path::Mill && paths[0].radius==150 &&
                 std::hypot(paths[0].start.x-paths[1].start.x,paths[0].start.y-paths[1].start.y)>439,
                 "Q10b open lane");
        if (skill==Skill::Ritual)
            rule(std::count_if(q.enemies.begin(),q.enemies.end(),[](auto &e){return e.role==Enemy::Decoy;})==3,"Q10b three copies");
        if (skill==Skill::Dark) rule(q.dark>6.8f && q.dark<=7,"Q10b seven seconds");
        if (skill==Skill::Doom) rule(q.reaper.judged && !q.havens.empty() && q.havens.front().duration==2.6f,"Q10b haven");
        if (skill==Skill::Hunt) {
            int charges=0;
            bool cut=false,ghost=false;
            int previous=-1;
            for (int i=0;i<478;++i) {
                q.cues.clear();
                q.tick();
                for (auto &c:q.cues) if (c.type==Cue::ReaperSound && c.card==2*R::Hunt+1) {
                    if (charges>=2) rule(std::abs(i-previous-78)<=1,"Q10b hunt cadence");
                    previous=i;
                    ++charges;
                }
                cut|=!q.swings.empty();
                for (const auto &s:q.shots) ghost|=s.soul && s.sway==0 && s.damage==1;
            }
            rule(charges==6,"Q10b six passes");
            rule(!ghost && !cut,"Q10b no souls or slash during hunt");
        }
    }
    {
        Run q(data, 71);
        q.progress.stage=2;
        q.progress.bestRoom=2;
        rule(q.resume({},3) && q.boss(), "Q9 queen shift setup");
        q.player.damage=0;
        q.player.invulnerable=20;
        for (auto &e:q.enemies)
            if (e.kind==Kind::Boss) e.hp=e.maxHp*.65f;
        q.shots.push_back({q.player.x,q.player.y,0,0,9,1,6,true});
        q.tick();
        rule(q.boss()->shift>1.4f && std::none_of(q.shots.begin(),q.shots.end(),
             [](auto &s){return s.hostile;}), "Q9 clears old volley");
        std::vector<float> turns;
        for (int i=0;i<118;++i) {
            q.tick();
            for (const auto &s:q.shots)
                if (s.water==Water::Coil && s.age<.02f) {
                    turns.push_back(std::atan2(s.vy,s.vx));
                    rule(s.damage==1 && std::abs(std::hypot(s.vx,s.vy)-210)<.01f,"Q9 light spiral");
                }
        }
        rule(turns.size()==80 && !q.queen.passes && q.boss()->tired>.65f && q.boss()->tired<=.75f,
             "Q9 shift ends in a clean rest without pursuit");
    }
    for (bool early:{false,true}) {
        Run q(data, 91);
        q.progress.stage=2;
        q.progress.bestRoom=2;
        rule(q.resume({},3), "Q9 bubble setup");
        const float x=q.arena.x+300,y=q.arena.y;
        Shot bubble{x,y,0,0,30,1,.01f,true};
        bubble.water=Water::Bubble;
        bubble.style=Style::Abyss;
        bubble.age=2.19f;
        q.shots.push_back(bubble);
        if (early) q.shots.push_back({x,y,0,0,8,1,1,false});
        q.tick();
        rule(std::count_if(q.shots.begin(),q.shots.end(),[](auto &s){
            return s.water==Water::Drop && std::abs(std::hypot(s.vx,s.vy)-260)<.01f;
        })==(early ? 0 : 8),"Q9 only natural rupture throws eight drops");
    }
    for (auto other : {Skill::Trident, Skill::Tide}) {
        Run q(data, 11);
        q.progress.stage=2;
        q.progress.bestRoom=2;
        auto &moves=q.bosses.at(1).phases;
        const Cast pair{other,Skill::Fan};
        for (int bar=0;bar<2;++bar)
            rule(std::all_of(moves[bar].begin(),moves[bar].end(),[](auto &c){return c.size()==1;}),"Q9 solo opening");
        rule(std::find(moves.back().begin(),moves.back().end(),pair)!=moves.back().end(),"Q9 final pair");
        rule(std::count_if(moves.back().begin(),moves.back().end(),[](auto &c){return c.size()>1;})==2,"Q9 only two pairs");
        moves.front()={pair};
        q.resume({},3);
        q.player.damage=0;
        q.player.invulnerable=15;
        for (int i=0;i<360 && !q.sea.active(other);++i) q.tick();
        rule(q.sea.active(other) && q.sea.active(Skill::Fan) && q.sea.wind>(other==Skill::Trident ? 1.04f : 1.24f),"Q9 longer paired tell");
        const int tell=int(q.sea.wind*60);
        for (int i=0;i<tell-5;++i) q.tick();
        auto eel=[](const Shot &s){return s.water==Water::Eel;};
        rule(std::none_of(q.shots.begin(),q.shots.end(),eel),"Q9 no early eels");
        for (int i=0;i<20;++i) q.tick();
        rule(std::count_if(q.shots.begin(),q.shots.end(),eel)==7,"Q9 paired fan");
        for (int i=0;i<360 && q.sea.active(other);++i) q.tick();
        rule(q.boss()->tired>.7f && q.boss()->tired<=.75f && std::none_of(q.shots.begin(),q.shots.end(),
             [](auto &s){return s.hostile;}),"Q9 clean rest");
    }
    for (auto skill : {Skill::Arms, Skill::Tide, Skill::Maelstrom, Skill::Trident, Skill::Flood}) {
        Run r(data, 5);
        r.progress.stage = 2;
        r.progress.bestRoom = 2;
        r.bosses.at(1).phases[0] = {{skill}};
        rule(r.resume({}, 3) && r.boss(), "Q9 queen opens");
        auto &p = r.player;
        p.damage = 0;
        for (int i = 0; i < 360 && !r.sea.active(skill); ++i) r.tick();
        rule(r.sea.active(skill), "Q9 queen uses the selected water attack");
        if (!r.sea.active(skill)) continue;
        auto place = [&](float x, float y) {
            p.x = x;
            p.y = y;
            p.hp = p.maxHp;
            p.shield = p.invulnerable = 0;
        };
        if (skill == Skill::Arms) {
            p.invulnerable=10;
            for (int i=0;i<78;++i) r.tick();
            int arms=0;
            for (auto &arm:r.enemies)
                if (arm.role==Enemy::Tentacle) { ++arms; arm.hp=0; }
            r.tick();
            r.tick();
            rule(arms==3 && r.sea.broken==3 && r.boss()->tired>.7f && r.boss()->tired<=.75f && r.swings.empty(),"Q9 break arms for immediate rest");
        } else if (skill == Skill::Tide) {
            for (int frame = 0; frame < 90 && r.sea.age < 1.4f; ++frame) r.tick();
            place(r.sea.wall(), r.sea.gap);
            r.tick();
            rule(p.hp == p.maxHp, "Q9 gap is safe");
            place(r.sea.wall(), r.sea.gap + 100);
            r.tick();
            rule(p.hp < p.maxHp, "Q9 wave outside the gap");
        } else if (skill == Skill::Flood) {
            for (int i = 0; i < 3; ++i) {
                const auto site = r.sea.sites[0];
                // Isolate each pulse from other hits during the preceding 1.7 seconds.
                for (int frame = 0; frame < 120 && r.sea.active(skill) && r.sea.sunk() <= i; ++frame) {
                    place(site.x, site.y);
                    r.tick();
                }
                rule((p.hp == p.maxHp) == (i == 0), "Q9 sunken island no longer protects");
            }
            rule(r.boss() && r.boss()->tired >= 1.05f, "Q9 queen stranded");
        } else if (skill == Skill::Trident) {
            place(r.sea.tip.x, r.sea.tip.y);
            for (int i = 0; i < 48; ++i) r.tick();
            rule(p.hp < p.maxHp, "Q9 spear lands");
            rule(r.sea.tether() - r.sea.wind < .36f, "Q9 the tether pulls soon");
            place((r.sea.origin.x+r.sea.tip.x)/2, (r.sea.origin.y+r.sea.tip.y)/2);
            for (int i = 0; i < 56; ++i) r.tick();
            rule(p.hp < p.maxHp, "Q9 queen follows the tether");
        } else {
            const auto o = r.sea.origin;
            place(o.x + 200, o.y);
            for (int i = 0; i < 82; ++i) r.tick();
            rule(std::hypot(p.x-o.x,p.y-o.y) < 165 && p.y != o.y, "Q9 spiral pulls inwards");
        }
    }
    {
        Run r(data, 5);
        r.progress.stage = 2;
        r.resume({}, 1);
        auto count = [&](bool archers) {
            return int(std::count_if(r.enemies.begin(), r.enemies.end(), [&](const Enemy &e) {
                return e.hp > 0 && e.affix == Affix::None && r.escort(e) != Trait::Herald && (e.kind == Kind::Shooter) == archers;
            }));
        };
        bool half = true;
        int called = 0;
        while (r.elapsed < 90 && r.phase == Phase::Playing) {
            r.player.hp = r.player.maxHp;
            r.player.invulnerable = 1;
            const int archers = count(true), melee = count(false);
            r.tick();
            if (count(true) <= archers) continue;
            ++called;
            half &= 2 * count(true) <= std::max(melee, count(false)) + 1;
        }
        rule(called > 3 && half, "Q8 the archers of stage two are at most half as many as the melee foes");
    }
    Run run(data, 4);
    Progress p;
    p.stage = 6;
    p.bestRoom = 2;
    rule(run.restore(p) && run.resume({}, 3) && run.boss(), "T1 the sixth stage has a boss room");
    auto lord = [&]() -> Enemy & { return *std::find_if(run.enemies.begin(), run.enemies.end(), [](auto &e) { return e.kind == Kind::Boss; }); };
    const float full = lord().maxHp;
    auto blow = [&] { // A shot far stronger than the whole boss.
        run.player.hp = run.player.maxHp = 1e6f;
        run.shots.push_back({lord().x, lord().y, 0, 0, 5, full * 5, 1});
        run.tick();
    };
    blow();
    rule(lord().hp > full * .75f && lord().hp < full * .85f, "B1 one blow stops at the next phase");
    blow();
    rule(lord().shift > 0 && lord().hp > full * .75f, "B1 a boss cannot be hurt while it changes phase");
    for (int n = 0; n < 100; ++n) {
        run.player.hp = run.player.maxHp = 1e6f;
        run.tick();
    }
    rule(lord().wrath == 1 && lord().shift <= 0, "B1 the second phase begins");
    Enemy stone;
    stone.ward = stone.small = true;
    stone.radius = 26;
    stone.hp = stone.maxHp = 1e9f;
    stone.x = lord().x + 500;
    stone.y = lord().y;
    run.enemies.push_back(stone);
    const float before = lord().hp;
    run.shots.push_back({lord().x, lord().y, 0, 0, 5, 1000, 1});
    run.tick();
    rule(before - lord().hp < 1000, "B2 a ward shields its boss");
    run.player.hp = 0;
    run.tick();
    rule(run.phase == Phase::Lost && run.start() && run.beams.empty() && run.havens.empty() && lord().hp == full &&
             std::none_of(run.enemies.begin(), run.enemies.end(), [](auto &e) { return e.ward; }),
         "S1 a retry starts the boss afresh");

    // The first room has three elites and no boss of any kind.
    run.menu();
    p.stage = 1;
    rule(run.restore(p) && run.resume({}, 1), "a first room starts");
    bool alone = true;
    std::vector<int> strong;
    for (int n = 0; n < 20000 && run.phase != Phase::Chest; ++n) {
        if (run.phase == Phase::Event) run.decide(2);
        while (run.phase == Phase::Cards) run.choose(0);
        run.player.hp = run.player.maxHp = 1e6f;
        run.tick();
        alone &= !run.boss();
        for (auto &e : run.enemies)
            if (e.affix != Affix::None && std::find(strong.begin(), strong.end(), e.id) == strong.end()) strong.push_back(e.id);
    }
    rule(alone && strong.size() == 3 && run.phase == Phase::Chest, "T1 the first room belongs to foes and three elites");
    // In a trial a chief comes at half time, and the night ends whether it lives or not.
    run.menu();
    rule(run.enter(Mode::Endless, 1), "an endless night starts");
    bool met = false;
    for (int n = 0; n < 20000 && run.wave == 0; ++n) {
        if (run.phase == Phase::Event) run.decide(2);
        while (run.phase == Phase::Cards) run.choose(0);
        run.player.hp = run.player.maxHp = 1e6f;
        if (const Enemy *b = run.boss()) {
            if (!met) rule(run.elapsed >= run.duration / 2 - .1f && b->chief >= stageCount, "B4 a chief comes at half time");
            met = true;
            lord().hp = lord().maxHp;
        }
        run.tick();
    }
    rule(met && run.wave == 1 && run.journal.bossTime[0] == 0, "B4 a chief does not hold up the night");
    run.menu();
}

// What is shut for now, see "locks" in arena.json. The values here are the test's own, so lifting a lock breaks nothing.
void locks() {
    Run::Locks some;
    some.stages = 4;
    some.heroes = 1u << 3 | 1u << 4 | 1u << 5 | 1u << 6;
    some.modes = 15;
    Run r(data, 1);
    rule(r.locks.stages == stageCount && !r.locks.heroes && !r.locks.modes, "K1 nothing is shut before the game asks for it");
    r.applyLocks(); // The file itself is read.
    r.locks = some;
    r.progress.points = 20;
    r.progress.heroes = {4};
    r.progress.eclipseOpen = 3;
    rule(!r.unlockHero(6) && r.progress.points == 20 && !r.setHero(4) && r.setHero(2), "K2 a shut hero costs nothing and cannot be chosen");
    for (Mode m : {Mode::Rush, Mode::Endless, Mode::Daily})
        rule(!r.enter(m, 1, 20270101) && !r.trial(), "K3 a shut mode does not start");
    rule(r.newCampaign(3) && r.progress.eclipse == 0 && r.progress.eclipseOpen == 3, "K3 a shut eclipse level is not played, and stays won");

    // A campaign of a hero shut since goes on. The next one needs another hero.
    Save save, back;
    save.file = back.file = folder / "save.json";
    auto stored = [&](int stage, int bestRoom) {
        Run full(data, 2);
        full.progress.heroes = {4};
        full.progress.points = 7;
        full.progress.stones[4] = 2;
        full.progress.merits = 9;
        full.progress.artifacts = {9};
        full.progress.stage = stage;
        full.progress.bestRoom = bestRoom;
        full.setHero(4);
        save = {};
        save.file = back.file;
        save.hero = 4;
        save.picks = {{3, 2}, {4, 3}};
        save.room = bestRoom + 1;
        return save.write(full);
    };
    auto kept = [](const Run &x) {
        return x.progress.points == 7 && x.progress.stones[4] == 2 && x.progress.merits == 9 && x.progress.artifacts.size() == 1 && x.heroOwned(4);
    };
    Run on(data, 3);
    on.locks = some;
    rule(stored(4, 1) && back.read(on) && on.hero == 4 && kept(on) && !on.stageShut(), "K4 a campaign of a shut hero loads");
    back.enter(on);
    rule(on.phase == Phase::Playing && on.room == 2 && on.hero == 4 && on.cards.size() == 2, "K4 and goes on");
    on.menu();
    back.restart(on);
    rule(back.hero == 1 && on.hero == 1 && !on.progress.stones[4] && on.heroOwned(4), "K4 giving it up costs the usual, and the next hero is an open one");

    // A campaign at a shut stage waits, in full, and is not given up by starting over.
    Run far(data, 4), later(data, 5);
    far.locks = some;
    rule(stored(5, 1) && back.read(far) && far.stageShut() && kept(far) && back.picks.size() == 2, "K5 a campaign at a shut stage loads");
    back.enter(far);
    rule(far.phase == Phase::Menu && !far.start(), "K5 it cannot go on for now");
    rule(back.write(far) && back.read(later) && later.progress.stage == 5 && later.hero == 4 && back.picks.size() == 2 && back.room == 2 && !later.stageShut(),
         "K5 it is all there once the stage opens");
    rule(back.read(far), "K5 read again");
    back.restart(far);
    rule(far.progress.stage == 1 && back.hero == 1 && kept(far) && back.picks.empty(), "K5 starting over keeps the tree, the stones and the artifacts");

    // The boss of the last open stage leads to the hall, where the next stage is shut.
    Run last(data, 6);
    last.locks = some;
    last.progress.stage = 4;
    last.progress.bestRoom = 2;
    last.resume({}, 3);
    last.phase = Phase::Artifacts;
    last.choices = {9, 10, 11};
    rule(last.choose(0) && last.phase == Phase::Menu && last.progress.stage == 5 && last.stageShut() && !last.start(), "K6 after the last open stage the campaign waits");
}

int main(int argc, char **argv) try {
    if (argc != 2) throw std::runtime_error("Usage: rules_tests <dataDir>");
    data = argv[1];
    folder = fs::temp_directory_path() / ("kingdom-rules-" + std::to_string(std::random_device{}()));
    fs::create_directories(folder);
    levels();
    retries();
    rewards();
    files();
    deaths();
    swords();
    immunity();
    meetings();
    randomPlay();
    milestones();
    terrainHazards();
    heroTrees();
    pacts();
    exploration();
    spells();
    crowd();
    evolution();
    locks();
    recruits(data);
    calls(data);
    foes(data);
    Progress old; // A campaign won while there were only three stages.
    old.stage = 3;
    old.bestRoom = 2;
    rule(Save{}.finished(old), "S4 an old victory stays a victory");
    for (const char *name : {"save.json", "save.json.bak", "records.json", "records.json.bak", "play.json", "play-records.json"})
        fs::remove(folder / name);
    fs::remove(folder);
    std::cout << failures << " rules broken\n";
    return failures ? 1 : 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
