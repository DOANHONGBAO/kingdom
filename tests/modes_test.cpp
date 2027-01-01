// Eclipse levels and the trials: laws, isolation from the campaign, records and the daily seed.
#include "Pilot.hpp"
#include "arena/Save.hpp"
#include "arena/Modes.hpp"

#include <cmath>
#include <cstring>
#include <fstream>
#include <future>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
using namespace arena;
namespace fs = std::filesystem;
fs::path data, folder;
int failures = 0;

void rule(bool ok, const char *text) {
    if (!ok) ++failures;
    std::cout << (ok ? "ok    " : "FAIL  ") << text << '\n';
}
void settle(Run &run, int slot = 0) {
    while (run.phase == Phase::Cards && run.midRoom())
        run.choose(slot);
}
void fell(Run &run) { // Kills the boss and takes the waiting cards.
    const int wave = run.wave;
    for (int i = 0; i < 5 && run.phase == Phase::Playing && run.boss() && run.wave == wave; ++i) {
        for (auto &e : run.enemies)
            if (e.kind == Kind::Boss) e.hp = 0;
        run.player.hp = run.player.maxHp;
        run.tick();
        settle(run);
    }
    if (run.phase == Phase::Playing && run.bossRoom() && !run.boss()) run.tick();
    settle(run);
}
// Stands still, unhurt and without foes, until the room is over.
void pass(Run &run) {
    const int wave = run.wave;
    for (int i = 0; i < 40000 && run.wave == wave && run.phase != Phase::Chest; ++i) {
        settle(run);
        if (run.phase == Phase::Event) run.decide(2);
        run.enemies.clear();
        run.warnings.clear();
        run.player.hp = run.player.maxHp;
        run.tick();
    }
    settle(run);
}
Run level(int eclipse, int room = 1, unsigned seed = 3) {
    Run run(data, seed);
    run.progress.eclipse = run.progress.eclipseOpen = eclipse;
    run.progress.bestRoom = room - 1;
    if (!run.resume({}, room)) throw std::runtime_error("Could not start");
    return run;
}
Enemy dummy(const Run &run, float dx, float hp = 1e6f) {
    Enemy e;
    e.id = 9000 + int(dx);
    e.radius = 17;
    e.hp = e.maxHp = hp;
    e.x = run.player.x + dx;
    e.y = run.player.y;
    return e;
}

void eclipse() {
    Run run(data, 1);
    rule(!run.newCampaign(1), "E1 a locked level cannot be started");
    // Win the last boss and take an artifact.
    run.progress.stage = run.stages();
    run.progress.bestRoom = 2;
    run.resume({}, 3);
    fell(run);
    const int paid = run.progress.points;
    rule(run.phase == Phase::Artifacts && run.choose(0) && run.phase == Phase::Victory && run.progress.eclipseOpen == 1,
         "E1 winning the campaign opens the next level");
    Save save, back;
    save.file = back.file = folder / "save.json";
    save.write(run);
    run.menu();
    save.restart(run, 1);
    run.start();
    save.write(run);
    Run later(data, 2);
    rule(back.read(later) && later.progress.eclipse == 1 && later.progress.eclipseOpen == 1, "E2 the level is saved with the campaign");
    back.enter(later);
    rule(later.laws == 1 && later.law(Law::LongNight) && !later.law(Law::Swarm), "E2 level one has exactly the first law");
    rule(!Run(level(0)).laws && level(lawCount).laws == (1u << lawCount) - 1, "E2 the last level has every law");
    Run rich = level(0);
    rich.menu();
    rich.progress.eclipse = rich.progress.eclipseOpen = 3;
    rich.progress.bestRoom = 2;
    rich.progress.points = 0;
    rich.resume({}, 3);
    fell(rich);
    rule(rich.progress.points == rich.bossCoins[0] + 3 && paid == run.bossCoins[run.stages() - 1], "E4 a boss pays one more coin per level");
    Run bad(data, 1);
    bad.progress.eclipse = 0;
    Progress p = bad.progress;
    p.eclipse = 2;
    p.eclipseOpen = 1;
    rule(!bad.restore(p), "S5 a level above the unlocked one is refused");
    std::ofstream(save.file) << R"({"version":3,"hero":1,"room":1,"banned":[],"locked":-1,"picks":[],"phase":0,"offers":[0,0,0],
        "dice":[0,0],"rolled":false,"stars":[],"offerStars":[1,1,1],"lockedStar":1,"reroll":false,"stage":3,
        "points":0,"skills":[0,0,0],"artifacts":[9],"bestRoom":3})";
    Run old(data, 1);
    rule(back.read(old) && old.progress.eclipseOpen == 1 && old.progress.eclipse == 0, "S4 a campaign won before the levels existed opens level one");
}

void lawEffects() {
    Run day = level(0), night = level(1);
    day.elapsed = night.elapsed = day.duration * .2f;
    rule(day.darkness() == 0 && night.darkness() > 0, "E3 the long night starts at once");

    auto packs = [](int eclipse) {
        Run run = level(eclipse);
        std::size_t most = 0;
        for (int i = 0; i < run.surgePeriod * 60 + 1; ++i) {
            if (i < run.surgePeriod * 60 - 1) run.enemies.clear();
            run.player.hp = run.player.maxHp;
            run.tick();
            settle(run);
            most = std::max(most, run.enemies.size());
        }
        return most;
    };
    rule(packs(2) >= packs(0) + 6, "E3 a swarm is larger");

    auto elites = [](int eclipse) {
        Run run = level(eclipse);
        int seen = 0;
        for (int i = 0; i < int(run.duration * 60 * .35f); ++i) {
            run.player.hp = run.player.maxHp;
            run.tick();
            settle(run);
            if (run.phase == Phase::Event) run.decide(2);
            for (auto &e : run.enemies)
                seen += e.affix != Affix::None;
            run.enemies.clear();
        }
        return seen;
    };
    rule(elites(2) == 1 && elites(3) == 2, "E3 elites come in pairs");

    auto casts = [](int eclipse) {
        int n = 0;
        for (unsigned seed = 1; seed <= 8; ++seed) { // The order of the attacks is random, so one fight says little.
            Run run = level(eclipse, Run::lastRoom, seed);
            for (int i = 0; i < 1800; ++i) {
                run.player.hp = run.player.maxHp;
                run.cues.clear();
                run.tick();
                settle(run);
                for (auto &c : run.cues)
                    n += (c.type == Cue::Cast || c.type == Cue::Tell);
            }
        }
        return n;
    };
    const int calm = casts(3), mad = casts(4);
    std::cout << "Attacks of a boss: " << calm << " calm, " << mad << " enraged\n";
    rule(mad > calm * 1.2f, "E3 an enraged boss casts more often");

    Run hurt = level(5), fine = level(4);
    for (Run *run : {&hurt, &fine}) {
        run->progress.artifacts = {13}; // Three points a minute.
        run->addCard({3, 1});
        run->player.maxHp = 1000;
        run->player.hp = 20;
        for (int n = 0; n < 12000 && run->phase == Phase::Playing; ++n) { // Two hundred seconds, away from every foe.
            run->enemies.clear();
            run->warnings.clear();
            run->portal = {};
            run->gems.clear();
            run->tick();
        }
    }
    rule(std::abs((fine.player.hp - 20) - 2 * (hurt.player.hp - 20)) <= 1 && hurt.player.hp > 22, "E3 deep wounds halve healing");

    auto corpses = [](int eclipse) {
        Run run = level(eclipse);
        for (int i = 0; i < 60; ++i)
            run.enemies.push_back(dummy(run, 400.f + i, 0));
        run.tick();
        return run.warnings.size();
    };
    rule(corpses(5) == 0 && corpses(6) > 5 && corpses(6) <= 30, "E3 some corpses burst, within a limit");

    Run rain = level(7);
    std::size_t falling = 0;
    for (int i = 0; i < 330; ++i) {
        rain.enemies.clear();
        rain.tick();
        falling = std::max(falling, rain.warnings.size());
    }
    rule(falling == 4, "E3 meteors fall");

    Run twice = level(8, Run::lastRoom);
    auto strike = [&] {
        for (auto &e : twice.enemies)
            if (e.kind == Kind::Boss) e.hp = 0;
        twice.player.hp = twice.player.maxHp;
        twice.tick();
        settle(twice);
    };
    strike();
    const bool risen = twice.boss() && twice.boss()->hp > .3f * twice.boss()->maxHp;
    strike();
    twice.player.hp = twice.player.maxHp;
    if (twice.phase == Phase::Playing) twice.tick();
    rule(risen && !twice.boss() && twice.phase == Phase::Artifacts, "E3 a boss with two lives rises exactly once");
    rule(level(5, Run::lastRoom).boss()->maxHp > 1.4f * level(0, Run::lastRoom).boss()->maxHp, "E4 levels raise the health of a boss");
}

// Everything a trial could spoil in the campaign.
bool same(const Run &a, const Run &b) {
    return a.progress.curses == b.progress.curses && a.progress.milestones == b.progress.milestones && a.progress.style == b.progress.style &&
           a.progress.stage == b.progress.stage && a.progress.points == b.progress.points && a.progress.artifacts == b.progress.artifacts &&
           a.progress.bestRoom == b.progress.bestRoom && a.progress.trees == b.progress.trees && a.progress.eclipse == b.progress.eclipse &&
           a.journal.level == b.journal.level && a.journal.shards == b.journal.shards && a.journal.kills == b.journal.kills &&
           a.hero == b.hero && a.weapon == b.weapon && a.cards == b.cards && a.spells == b.spells && a.locked == b.locked;
}

void trials() {
    Run home(data, 4);
    home.progress.stage = 2;
    home.progress.points = 7;
    home.progress.trees[2] = {0, 1};
    home.progress.eclipse = home.progress.eclipseOpen = 2;
    home.progress.artifacts = {9, 12};
    home.progress.heroes = {5};
    home.journal.level = 9;
    home.journal.shards = 33;
    home.setHero(2);
    home.weapon = Weapon::Spear;
    home.cards = {3, {5, 2}};
    home.locked = 4;
    home.spells = {0, 2, 1, 0};
    home.progress.curses = 1;
    home.progress.milestones[0] = 2;
    home.progress.style = 1;
    for (Mode mode : {Mode::Rush, Mode::Endless, Mode::Daily}) {
        Run run = home;
        const bool in = run.enter(mode, 5, 20261230) && !run.progress.curses && run.progress.style == 1;
        run.tick();
        settle(run);
        const bool guarded = !run.upgrade(0) && !run.enter(Mode::Rush, 0);
        Save save;
        save.file = folder / "none.json";
        save.write(run);
        run.player.hp = 0;
        run.tick();
        const bool lost = run.phase == Phase::Lost;
        run.start();
        const bool again = run.phase == Phase::Playing && run.clock == 0 && run.wave == 0;
        run.menu();
        rule(in && guarded && lost && again && !fs::exists(save.file) && same(run, home) && run.mode == Mode::Campaign,
             "R1 a trial leaves the campaign as it was");
    }

    Run poor = home;
    poor.progress.heroes.clear();
    int lent = 20261230;
    while (poor.heroOpen(poor.daily(lent).hero))
        ++lent;
    rule(!poor.enter(Mode::Rush, 5) && poor.enter(Mode::Daily, 0, lent) && poor.hero == poor.plan.hero && (poor.menu(), !poor.heroOpen(poor.daily(lent).hero)),
         "R4 only the daily challenge lends a locked hero");

    Run rush = home;
    for (Mode mode : {Mode::Rush, Mode::Endless}) {
        Run trial = home;
        trial.enter(mode, 1);
        if (mode == Mode::Endless) {
            pass(trial);
            fell(trial);
        }
        fell(trial);
        if (mode == Mode::Endless) {
            pass(trial);
            fell(trial);
        }
        auto opening = [&] {
            return trial.sea.active(Skill::Spiral) || trial.sea.active(Skill::Rain) || trial.sea.active(Skill::Trident);
        };
        for (int i = 0; i < 480 && !opening(); ++i) {
            trial.player.invulnerable = 1;
            trial.tick();
            settle(trial);
        }
        rule(trial.progress.stage == 2 && opening() && !trial.sea.active(Skill::Arms), "Q9 queen uses first-bar water attacks in trials");
    }
    rush.enter(Mode::Rush, 1);
    int bosses = 0;
    float total = 0;
    for (; rush.phase == Phase::Playing && bosses < 20; ++bosses) {
        for (int i = 0; i < 120; ++i) {
            rush.player.hp = rush.player.maxHp;
            rush.tick();
            settle(rush);
        }
        total += 2;
        if (!rush.boss()) break;
        fell(rush);
    }
    rule(rush.phase == Phase::Victory && bosses == rush.stages() && rush.wave == bosses && std::abs(rush.survived() - total) < 1,
         "R2 a rush is every boss in turn, timed");
    Board board;
    board.file = folder / "trials.json";
    board.submit(rush, 20261230);
    rule(board.rank == 0 && board.rush.size() == 1, "R5 the first full rush is the record");
    rush.clock += 50;
    board.submit(rush, 20261231);
    rule(board.rank == 1 && board.rush[0].time < board.rush[1].time, "R5 a slower rush ranks below");
    rush.phase = Phase::Lost;
    rush.clock = 0;
    board.submit(rush, 20261231);
    rule(board.rank == -1 && board.rush.size() == 2, "R5 an unfinished rush does not count");

    Run endless = home;
    endless.enter(Mode::Endless, 1);
    endless.player.hp = endless.player.maxHp;
    pass(endless);
    fell(endless);
    const bool bossNight = endless.bossRoom() && endless.wave == 2 && endless.boss() && !endless.laws;
    const float first = endless.boss() ? endless.boss()->maxHp : 0;
    fell(endless);
    rule(bossNight && endless.wave == 3 && endless.room == 1 && endless.progress.stage == 2 && endless.laws == 1,
         "R3 a night, two bosses, then a new law and the next stage");
    const float night = endless.survived();
    rule(night > endless.duration && night < endless.duration + 15, "R3 the time adds up over the nights");
    // Jump to the end of the last stage twice.
    float later = 0, later2 = 0;
    for (float *hp : {&later, &later2}) {
        for (int i = 0; i < 30 && !(endless.bossRoom() && endless.progress.stage == endless.stages() && (hp == &later || endless.lap == 1)); ++i)
            endless.bossRoom() ? fell(endless) : pass(endless);
        *hp = endless.boss() ? endless.boss()->maxHp : 0;
        if (hp == &later) fell(endless);
        settle(endless);
    }
    rule(later > first && later2 > later * 1.3f, "R3 after the last stage it repeats, harder");
    board.submit(endless, 20261230);
    rule(board.rank == 0 && board.endless[0].waves == endless.wave, "R5 endless records the time survived");

    // The day decides hero, cards, laws and every offer, whatever happens in between.
    Run a = home, b(data, 99);
    a.enter(Mode::Daily, 0, 20261230);
    b.enter(Mode::Daily, 3, 20261230);
    bool equal = a.hero == b.hero && a.weapon == b.weapon && a.weapon != Weapon::None && a.cards == b.cards && a.laws == b.laws && a.progress.artifacts == b.progress.artifacts &&
                 a.player.maxHp == b.player.maxHp && std::popcount(a.laws) == 2;
    int offers = 0;
    for (int i = 0; i < 4000 && offers < 6; ++i) {
        for (Run *run : {&a, &b}) {
            run->player.hp = run->player.maxHp;
            if (run->phase == Phase::Playing) run == &a ? run->tick(1, 0) : run->tick(0, 1, i % 90 == 0);
            if (run->phase == Phase::Event) run->decide(2);
            if (run->phase == Phase::Playing && i % 200 == 50) run->gems.push_back({run->player.x, run->player.y, run->xpNeeded()});
        }
        if (a.phase != Phase::Cards || b.phase != Phase::Cards) continue;
        equal &= a.choices == b.choices && a.dice == b.dice && a.stars == b.stars;
        if (offers == 2) equal &= a.reroll() && b.reroll() && a.dice == b.dice && a.stars == b.stars;
        a.choose(offers % 3);
        b.choose(offers % 3);
        ++offers;
    }
    rule(equal && offers >= 5, "R4 two players of one day get the same hero, laws and offers");
    int different = 0;
    unsigned heroes = 0;
    for (int d = 1; d <= 28; ++d) {
        const auto p = a.daily(20270100 + d), q = a.daily(20270101 + d);
        different += p.hero != q.hero || p.cards != q.cards || p.laws != q.laws || p.artifact != q.artifact;
        heroes |= 1u << p.hero;
        for (int c : p.cards)
            if (!troop(c)) different = -99;
    }
    rule(different >= 26 && std::popcount(heroes) >= 5, "R4 days differ and use the whole cast");
    // Pinned, so an accidental change of the draw is noticed. Update it when the cast changes.
    const auto pin = a.daily(20261230);
    std::cout << "      30/12/2026: hero " << pin.hero << ", cards " << pin.cards[0] << ' ' << pin.cards[1] << ", artifact "
              << pin.artifact << ", laws " << pin.laws << ", weapon " << pin.weapon << '\n';

    a.journal.kills = 100;
    board.submit(a, 20261231);
    const int best = board.day(20261230) ? board.day(20261230)->score : -1;
    a.journal.kills = 10;
    board.submit(a, 20261231);
    rule(best == a.score() + 900 && board.rank == -1 && board.daily.size() == 1 && board.day(20261230)->tries == 2 &&
             board.day(20261230)->score == best,
         "R5 the best score of a day stays, under the day it began");
    Board read;
    read.file = board.file;
    rule(board.write() && read.read() && read.rush.size() == 2 && read.endless.size() == 1 && read.day(20261230)->score == best,
         "R5 the board survives a restart");
    std::ofstream(board.file) << "{broken";
    rule(!read.read() && fs::exists(folder / "trials.json.bak"), "S5 a broken board is kept as .bak");
}

// Plays trials with the pilot of the balance test, reacting after lag ticks and owning this many coins of
// upgrades. Prints how far it comes, for tuning only.
std::string bot(Mode mode, int hero, int rounds, int lag, int coins) {
    float time = 0;
    int wins = 0, score = 0;
    std::string last;
    for (int seed = 0; seed < rounds; ++seed) {
        Run run(data, unsigned(100 + seed));
        run.progress.heroes = {3, 4, 5, 6};
        run.progress.merits = coins;
        pilot::grow(run);
        run.weapon = Weapon(1 + (hero + seed) % 4);
        run.enter(mode, hero, 20270101 + seed * 7 + hero);
        pilot::Move now, seen;
        for (int i = 0; i < 60 * 3600 && run.phase != Phase::Lost && run.phase != Phase::Victory; ++i) {
            if (run.phase == Phase::Cards) run.choose(pilot::favorite(run));
            if (run.phase == Phase::Event) run.decide(2);
            if (i % std::max(4, lag) == 0) { // Acts on what it saw a moment ago.
                if (lag) now = seen;
                seen = pilot::dodge(run);
                if (!lag) now = seen;
            }
            run.tick(now.dx, now.dy, now.dash);
            run.cues.clear();
        }
        time += run.survived();
        wins += run.phase == Phase::Victory;
        score += run.score();
        last += ' ' + std::to_string(run.wave);
    }
    std::ostringstream line;
    line << "mode " << int(mode) << " hero " << hero << ": " << int(time / float(rounds)) << " s, rooms" << last << ", " << wins
         << " wins, score " << score / rounds << '\n';
    return line.str();
}
void bots(int rounds, int only, int lag, int coins) {
    for (int first = 0; first < Run::heroCount; first += 4) { // Four at a time leave the computer usable.
        std::vector<std::future<std::string>> batch;
        for (int hero = first; hero < std::min(first + 4, int(Run::heroCount)); ++hero)
            batch.push_back(std::async(std::launch::async, bot, Mode(only), hero, rounds, lag, coins));
        for (auto &job : batch)
            std::cout << job.get();
    }
}
} // namespace

int main(int argc, char **argv) try {
    if (argc < 2) throw std::runtime_error("Usage: modes_tests <dataDir> [--bots rounds mode lag coins]");
    data = argv[1];
    if (argc > 4 && !std::strcmp(argv[2], "--bots")) {
        bots(std::atoi(argv[3]), std::atoi(argv[4]), argc > 5 ? std::atoi(argv[5]) : 15, argc > 6 ? std::atoi(argv[6]) : 0);
        return 0;
    }
    folder = fs::temp_directory_path() / ("kingdom-modes-" + std::to_string(std::random_device{}()));
    fs::create_directories(folder);
    eclipse();
    lawEffects();
    trials();
    for (const char *name : {"save.json", "save.json.bak", "trials.json", "trials.json.bak"})
        fs::remove(folder / name);
    fs::remove(folder);
    std::cout << failures << " rules broken\n";
    return failures ? 1 : 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
