// Leaving a fight and coming back: through the file, as after closing the game or the page.
#include "arena/Records.hpp"
#include "arena/Save.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>

#include <nlohmann/json.hpp>

namespace {
using namespace arena;
namespace fs = std::filesystem;
int failures = 0;
void rule(bool ok, const char *text) {
    if (!ok) ++failures;
    std::cout << (ok ? "ok    " : "FAIL  ") << text << '\n';
}
void play(Run &run, int ticks, bool stop = false) { // Walks in circles and takes the first card.
    for (int i = 0; i < ticks; ++i) {
        if (run.phase == Phase::Cards) {
            if (stop) return;
            run.choose(0);
        }
        if (run.phase == Phase::Event) run.decide(2);
        run.player.hp = run.player.maxHp;
        run.tick(std::cos(float(i) * .01f), std::sin(float(i) * .01f));
    }
}
bool same(const Run &a, const Run &b) {
    return a.journal.level == b.journal.level && a.journal.xp == b.journal.xp && a.journal.shards == b.journal.shards &&
           a.journal.boons == b.journal.boons && a.journal.kills == b.journal.kills && a.journal.rolls == b.journal.rolls &&
           a.cards == b.cards && a.spells == b.spells && a.locked == b.locked && a.kills == b.kills;
}
} // namespace

int main(int, char **argv) {
    const fs::path folder = fs::temp_directory_path() / ("kingdom-resume-" + std::to_string(std::random_device{}()));
    fs::create_directories(folder);
    const fs::path file = folder / "arena.json", totals = folder / "arena-records.json";
    const auto store = [&](const Run &run, Save &save) {
        Records records;
        records.file = totals;
        return save.write(run) && records.write(run, save.picks.size(), save.waiting);
    };
    const auto load = [&](Run &run, Save &save) {
        Records records;
        save.file = file;
        records.file = totals;
        return save.read(run) && records.read(run, save.written, save.waiting);
    };

    Run run(argv[1], 11);
    Save save;
    save.file = file;
    run.weapon = Weapon::Spear;
    run.start();
    play(run, 6000);
    run.player.hp = 4;
    rule(run.phase == Phase::Playing && run.journal.level > 1 && !run.cards.empty() && !run.enemies.empty(), "A fight is under way");
    rule(store(run, save), "It is written");
    {
        Run next(argv[1], 99);
        Save copy;
        rule(load(next, copy) && !copy.untouched(next.progress) && copy.underway(next.progress), "The first room counts as a campaign under way");
        rule(copy.picks.empty() && next.journal.level == 1, "The entrance of the room is kept beside it");
        rule(!copy.setHero(next, 0) && next.hero == run.hero, "The hero cannot be changed meanwhile");
        copy.enter(next);
        rule(next.phase == Phase::Playing && next.elapsed == run.elapsed && same(run, next), "Time, level, gold, blessings and cards return");
        rule(next.player.hp == 4 && next.player.maxHp == run.player.maxHp && std::abs(next.player.damage - run.player.damage) < .01f * run.player.damage,
             "So do health and strength");
        rule(std::abs(next.player.x - run.player.x) < 1 && std::abs(next.player.y - run.player.y) < 1, "The hero stands where it stood");
        rule(next.enemies.size() == run.enemies.size() && next.enemies[0].breed == run.enemies[0].breed && next.enemies[0].hp == run.enemies[0].hp &&
                 next.gems.size() == run.gems.size() && next.allies.size() == run.allies.size(),
             "Foes, gems and soldiers too");
        rule(next.shots.empty() && next.player.invulnerable > 1, "It begins with a moment of grace");
        rule(next.freeze().size() == run.freeze().size(), "Leaving again at once loses nothing");
        const Run entered = next;
        next.menu();
        rule(next.journal.level == 1 && next.journal.shards == entered.entry.shards, "The hall shows the entrance");
        copy.enter(next);
        rule(same(run, next), "And leads back into the fight");
        for (int i = 0; i < 1200 && next.phase == Phase::Playing; ++i) {
            next.player.hp = 0;
            next.tick();
        }
        rule(next.phase == Phase::Lost && store(next, copy) && copy.field.empty(), "A lost fight is not kept");
        next.start();
        rule(next.journal.level == 1 && next.cards.empty() && next.elapsed == 0, "Trying again starts at the entrance");
    }
    {
        Run on(argv[1], 5);
        Save copy;
        store(run, save);
        rule(load(on, copy), "Read again");
        copy.enter(on);
        play(on, 40000);
        rule(on.phase == Phase::Chest && on.progress.bestRoom == 1, "A resumed room can be cleared");
        rule(store(on, copy) && copy.field.empty() && copy.waiting == Phase::Chest, "Its chest replaces the fight");
        on.openChest();
        while (on.phase == Phase::Cards) on.choose(0);
        play(on, 60);
        rule(on.bossRoom() && on.freeze().empty(), "A boss room starts over");
    }
    {
        Run dice(argv[1], 21);
        Save copy;
        copy.file = file;
        dice.start();
        play(dice, 17000, true);
        rule(dice.phase == Phase::Cards && dice.rolled && store(dice, copy), "A roll is on the table");
        Run next(argv[1], 77);
        Save back;
        load(next, back);
        back.enter(next);
        rule(next.phase == Phase::Cards && next.midRoom() && next.choices == dice.choices && next.stars == dice.stars && next.dice == dice.dice &&
                 next.canReroll == dice.canReroll && next.rolled,
             "Closing the game does not throw it again");
        next.choose(1);
        rule(next.phase == Phase::Playing && next.cards.size() == dice.cards.size() + 1, "The fight goes on after the choice");
    }
    {
        Run event(argv[1], 31);
        Save copy;
        copy.file = file;
        event.start();
        play(event, 600);
        event.portal = {event.player.x, event.player.y, 10, true};
        event.tick();
        rule(event.phase == Phase::Event && store(event, copy), "The pit is open");
        Run next(argv[1], 78);
        Save back;
        load(next, back);
        back.enter(next);
        rule(next.phase == Phase::Event && next.spellOffer == event.spellOffer && next.decide(2), "It is still open");
    }
    { // Every stage, with forts, elites and every hero.
        bool ok = true;
        for (int stage = 1; stage <= stageCount; ++stage)
            for (int hero = 0; hero < Run::heroCount; ++hero) {
                Run a(argv[1], unsigned(100 * stage + hero)), b(argv[1], 3);
                a.progress.stage = b.progress.stage = stage;
                a.progress.heroes = b.progress.heroes = {3, 4, 5, 6};
                a.setHero(hero);
                b.setHero(hero);
                a.start();
                b.start();
                if (a.fort.state != FortState::Absent) {
                    a.player.x = a.fort.x;
                    a.player.y = a.fort.y;
                }
                play(a, 4000 + 700 * stage);
                const std::string kept = a.freeze();
                const bool back = b.thaw(kept);
                if (a.phase == Phase::Lost) {
                    ok &= kept.empty();
                    continue;
                }
                const bool right = kept.size() < 60000 && back && same(a, b) && b.fort.state == a.fort.state && b.fort.guards == a.fort.guards;
                if (!right)
                    std::cout << "stage " << stage << ", hero " << hero << ": " << kept.size() << " bytes, thaw " << back << ", phase " << int(a.phase)
                              << ", same " << same(a, b) << ", fort " << int(a.fort.state) << '/' << int(b.fort.state) << ", guards " << a.fort.guards
                              << '/' << b.fort.guards << '\n';
                ok &= right;
                play(b, 600);
            }
        rule(ok, "Every hero returns in every stage");
    }
    { // Assassin bleed state survives freeze/thaw, and old saves without bleed fields still open.
        Run a(argv[1], 19), b(argv[1], 19), old(argv[1], 19);
        a.progress.heroes = b.progress.heroes = old.progress.heroes = {3, 4, 5, 6};
        a.setHero(3);
        b.setHero(3);
        old.setHero(3);
        a.journal.level = b.journal.level = old.journal.level = 60;
        a.start();
        b.start();
        old.start();
        Enemy e{};
        e.kind = Kind::Walker;
        e.id = 777;
        e.breed = 0;
        e.radius = 17;
        e.hp = e.maxHp = 5000;
        e.speed = 80;
        e.x = a.player.x + 80;
        e.y = a.player.y;
        e.bleed = 4;
        e.bleedTime = 2.3f;
        a.enemies = {e};
        const std::string kept = a.freeze();
        rule(b.thaw(kept) && b.enemies.size() == 1 && b.enemies[0].bleed == 4 && std::abs(b.enemies[0].bleedTime - 2.3f) < .01f,
             "Assassin bleed state returns after resume");
        auto j = nlohmann::json::parse(kept);
        for (auto &foe : j["foes"])
            while (foe.size() > 14) foe.erase(foe.end() - 1);
        rule(old.thaw(j.dump()) && old.enemies.size() == 1 && old.enemies[0].bleed == 0 && old.enemies[0].bleedTime == 0,
             "Old frozen fights without bleed fields still open");
    }
    {
        store(run, save);
        std::ifstream in(file);
        auto j = nlohmann::json::parse(in);
        in.close();
        j["field"]["cards"] = "?";
        std::ofstream(file) << j.dump();
        Run next(argv[1], 8);
        Save copy;
        rule(load(next, copy), "A damaged fight does not cost the save");
        copy.enter(next);
        rule(next.phase == Phase::Playing && next.elapsed == 0 && next.journal.level == 1 && copy.field.empty(), "The room then starts at its entrance");
        j.erase("field");
        std::ofstream(file) << j.dump();
        Run old(argv[1], 8);
        rule(load(old, copy) && copy.field.empty() && copy.untouched(old.progress), "Older files still open");

        // A deck of old: a soldier, two copies of a spell and a card of the hero. Two of them stop being cards.
        j["picks"] = {3, 8, 8, 19};
        j["stars"] = {1, 2, 1, 3};
        j.erase("spells");
        std::ofstream(file) << j.dump();
        std::ifstream log(totals);
        auto sums = nlohmann::json::parse(log);
        log.close();
        sums["run"]["deck"] = 4;
        sums["run"]["level"] = 41;
        sums["run"]["shards"] = 324;
        std::ofstream(totals) << sums.dump();
        Run aged(argv[1], 8);
        rule(load(aged, copy) && copy.picks.size() == 2 && aged.journal.level == 41 && aged.journal.shards == 324, "Old decks keep their level and gold");
        rule(store(aged, copy) && load(aged, copy) && copy.picks.size() == 2 && aged.journal.level == 41 && aged.journal.shards == 324,
             "And still after the next save");
    }
    fs::remove_all(folder);
    std::cout << (failures ? "FAILED\n" : "Passed\n");
    return failures ? 1 : 0;
}
