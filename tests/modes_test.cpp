// Eclipse levels and the trials: laws, isolation from the campaign, records and the daily seed.
#include "arena/Save.hpp"
#include "arena/Modes.hpp"

#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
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
Run level(int eclipse, int room = 1) {
    Run run(data, 3);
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
    rule(!run.newCampaign(1), "N1 a locked level cannot be started");
    // Win the last boss and take an artifact.
    run.progress.stage = run.stages();
    run.progress.bestRoom = 3;
    run.resume({}, 4);
    fell(run);
    const int paid = run.progress.points;
    rule(run.phase == Phase::Artifacts && run.choose(0) && run.phase == Phase::Victory && run.progress.eclipseOpen == 1,
         "N1 winning the campaign opens the next level");
    Save save, back;
    save.file = back.file = folder / "save.json";
    save.write(run);
    run.menu();
    save.restart(run, 1);
    run.start();
    save.write(run);
    Run later(data, 2);
    rule(back.read(later) && later.progress.eclipse == 1 && later.progress.eclipseOpen == 1, "N2 the level is saved with the campaign");
    back.enter(later);
    rule(later.laws == 1 && later.law(Law::LongNight) && !later.law(Law::Swarm), "N2 level one has exactly the first law");
    rule(!Run(level(0)).laws && level(lawCount).laws == (1u << lawCount) - 1, "N2 the last level has every law");
    Run rich = level(0);
    rich.menu();
    rich.progress.eclipse = rich.progress.eclipseOpen = 3;
    rich.progress.bestRoom = 3;
    rich.progress.points = 0;
    rich.resume({}, 4);
    fell(rich);
    rule(rich.progress.points == rich.bossCoins[0] + 3 && paid == run.bossCoins[run.stages() - 1], "N4 a boss pays one more coin per level");
    Run bad(data, 1);
    bad.progress.eclipse = 0;
    Progress p = bad.progress;
    p.eclipse = 2;
    p.eclipseOpen = 1;
    rule(!bad.restore(p), "S5 a level above the unlocked one is refused");
    std::ofstream(save.file) << R"({"version":3,"hero":1,"room":1,"banned":[],"locked":-1,"picks":[],"phase":0,"offers":[0,0,0],
        "dice":[0,0],"rolled":false,"stars":[],"offerStars":[1,1,1],"lockedStar":1,"reroll":false,"stage":)" << run.stages() << R"(,
        "points":0,"skills":[0,0,0],"artifacts":[9],"bestRoom":3})";
    Run old(data, 1);
    rule(back.read(old) && old.progress.eclipseOpen == 1 && old.progress.eclipse == 0, "S4 a campaign won before the levels existed opens level one");
}

void lawEffects() {
    Run day = level(0), night = level(1);
    day.elapsed = night.elapsed = day.duration * .2f;
    rule(day.darkness() == 0 && night.darkness() > 0, "N3 the long night starts at once");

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
    rule(packs(2) >= packs(0) + 6, "N3 a swarm is larger");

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
    rule(elites(2) == 1 && elites(3) == 2, "N3 elites come in pairs");

    auto casts = [](int eclipse) {
        Run run = level(eclipse, 4);
        int n = 0;
        for (int i = 0; i < 1800; ++i) {
            run.player.hp = run.player.maxHp;
            run.cues.clear();
            run.tick();
            settle(run);
            for (auto &c : run.cues)
                n += c.type == Cue::Cast;
        }
        return n;
    };
    const int calm = casts(3), mad = casts(4);
    rule(mad > calm * 1.2f, "N3 an enraged boss casts more often");

    Run hurt = level(5), fine = level(4);
    for (Run *run : {&hurt, &fine}) {
        run->addCard({8, 4});
        run->enemies.clear();
        run->player.hp = 20;
        run->tick();
    }
    rule(std::abs((fine.player.hp - 20) - 2 * (hurt.player.hp - 20)) < .01f && hurt.player.hp > 20, "N3 deep wounds halve healing");

    auto corpses = [](int eclipse) {
        Run run = level(eclipse);
        for (int i = 0; i < 60; ++i)
            run.enemies.push_back(dummy(run, 400.f + i, 0));
        run.tick();
        return run.warnings.size();
    };
    rule(corpses(5) == 0 && corpses(6) > 5 && corpses(6) <= 30, "N3 some corpses burst, within a limit");

    Run rain = level(7);
    std::size_t falling = 0;
    for (int i = 0; i < 330; ++i) {
        rain.enemies.clear();
        rain.tick();
        falling = std::max(falling, rain.warnings.size());
    }
    rule(falling == 4, "N3 meteors fall");

    Run twice = level(8, 4);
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
    rule(risen && !twice.boss() && twice.phase == Phase::Artifacts, "N3 a boss with two lives rises exactly once");
    rule(level(5, 4).boss()->maxHp > 1.4f * level(0, 4).boss()->maxHp, "N4 levels raise the health of a boss");
}

// Everything a trial could spoil in the campaign.
bool same(const Run &a, const Run &b) {
    return a.progress.stage == b.progress.stage && a.progress.points == b.progress.points && a.progress.artifacts == b.progress.artifacts &&
           a.progress.bestRoom == b.progress.bestRoom && a.progress.skills == b.progress.skills && a.progress.eclipse == b.progress.eclipse &&
           a.journal.level == b.journal.level && a.journal.shards == b.journal.shards && a.journal.kills == b.journal.kills &&
           a.hero == b.hero && a.weapon == b.weapon && a.cards == b.cards && a.banned == b.banned && a.locked == b.locked;
}

void trials() {
    Run home(data, 4);
    home.progress.stage = 2;
    home.progress.points = 7;
    home.progress.skills = {4, 2, 0};
    home.progress.eclipse = home.progress.eclipseOpen = 2;
    home.progress.artifacts = {9, 12};
    home.progress.heroes = {5};
    home.journal.level = 9;
    home.journal.shards = 33;
    home.setHero(2);
    home.weapon = Weapon::Spear;
    home.cards = {3, {6, 2}};
    home.locked = 7;
    for (Mode mode : {Mode::Rush, Mode::Endless, Mode::Daily}) {
        Run run = home;
        const bool in = run.enter(mode, 5, 20261230);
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
             "C1 a trial leaves the campaign as it was");
    }

    Run poor = home;
    poor.progress.heroes.clear();
    int lent = 20261230;
    while (poor.heroOpen(poor.daily(lent).hero))
        ++lent;
    rule(!poor.enter(Mode::Rush, 5) && poor.enter(Mode::Daily, 0, lent) && poor.hero == poor.plan.hero && (poor.menu(), !poor.heroOpen(poor.daily(lent).hero)),
         "C4 only the daily challenge lends a locked hero");

    Run rush = home;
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
         "C2 a rush is every boss in turn, timed");
    Board board;
    board.file = folder / "trials.json";
    board.submit(rush, 20261230);
    rule(board.rank == 0 && board.rush.size() == 1, "C5 the first full rush is the record");
    rush.clock += 50;
    board.submit(rush, 20261231);
    rule(board.rank == 1 && board.rush[0].time < board.rush[1].time, "C5 a slower rush ranks below");
    rush.phase = Phase::Lost;
    rush.clock = 0;
    board.submit(rush, 20261231);
    rule(board.rank == -1 && board.rush.size() == 2, "C5 an unfinished rush does not count");

    Run endless = home;
    endless.enter(Mode::Endless, 1);
    endless.player.hp = endless.player.maxHp;
    for (int i = 0; i < 3; ++i)
        pass(endless);
    const bool bossNight = endless.bossRoom() && endless.wave == 3 && endless.boss() && !endless.laws;
    const float first = endless.boss() ? endless.boss()->maxHp : 0;
    fell(endless);
    rule(bossNight && endless.wave == 4 && endless.room == 1 && endless.progress.stage == 2 && endless.laws == 1,
         "C3 three nights, a boss, then a new law and the next stage");
    const float night = endless.survived();
    rule(night > 3 * endless.duration && night < 3 * endless.duration + 5, "C3 the time adds up over the nights");
    // Jump to the end of the last stage twice.
    float later = 0, later2 = 0;
    for (float *hp : {&later, &later2}) {
        for (int i = 0; i < 30 && !(endless.bossRoom() && endless.progress.stage == endless.stages() && (hp == &later || endless.lap == 1)); ++i)
            endless.bossRoom() ? fell(endless) : pass(endless);
        *hp = endless.boss() ? endless.boss()->maxHp : 0;
        if (hp == &later) fell(endless);
        settle(endless);
    }
    rule(later > first && later2 > later * 1.3f, "C3 after the last stage it repeats, harder");
    board.submit(endless, 20261230);
    rule(board.rank == 0 && board.endless[0].waves == endless.wave, "C5 endless records the time survived");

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
        if (offers == 2) equal &= a.reroll() && a.choices != b.choices && b.reroll() && a.choices == b.choices;
        a.choose(offers % 3);
        b.choose(offers % 3);
        ++offers;
    }
    rule(equal && offers >= 5, "C4 two players of one day get the same hero, laws and offers");
    int different = 0;
    unsigned heroes = 0;
    for (int d = 1; d <= 28; ++d) {
        const auto p = a.daily(20270100 + d), q = a.daily(20270101 + d);
        different += p.hero != q.hero || p.cards != q.cards || p.laws != q.laws || p.artifact != q.artifact;
        heroes |= 1u << p.hero;
        if (Run::ownerOf(p.cards[1]) >= 0 && Run::ownerOf(p.cards[1]) != p.hero) different = -99;
    }
    rule(different >= 26 && std::popcount(heroes) >= 5, "C4 days differ and use the whole cast");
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
         "C5 the best score of a day stays, under the day it began");
    Board read;
    read.file = board.file;
    rule(board.write() && read.read() && read.rush.size() == 2 && read.endless.size() == 1 && read.day(20261230)->score == best,
         "C5 the board survives a restart");
    std::ofstream(board.file) << "{broken";
    rule(!read.read() && fs::exists(folder / "trials.json.bak"), "S5 a broken board is kept as .bak");
}

// A bot that kites around the nearest foes. Prints how far it comes, for tuning only.
void bots(int rounds, int only) {
    for (Mode mode : {Mode::Rush, Mode::Endless, Mode::Daily})
        for (int hero = 0; hero < Run::heroCount && int(mode) == only; ++hero) {
            float time = 0;
            int waves = 0, wins = 0, score = 0;
            for (int seed = 0; seed < rounds; ++seed) {
                Run run(data, unsigned(100 + seed));
                run.progress.heroes = {3, 4, 5, 6};
                run.enter(mode, hero, 20270101 + seed * 7 + hero);
                for (int i = 0; i < 60 * 3600 && run.phase != Phase::Lost && run.phase != Phase::Victory; ++i) {
                    if (run.phase == Phase::Cards) run.choose(i % 3);
                    if (run.phase == Phase::Event) run.decide(2);
                    float dx = 0, dy = 0;
                    bool danger = false;
                    for (auto &e : run.enemies) {
                        const float x = run.player.x - e.x, y = run.player.y - e.y, d = std::hypot(x, y) + 1;
                        const float reach = e.kind == Kind::Boss ? 200.f : 110.f;
                        if (d < reach + e.radius) dx += x / d * (reach + e.radius - d) / 40, dy += y / d * (reach + e.radius - d) / 40;
                    }
                    for (auto &w : run.warnings) {
                        const float x = run.player.x - w.x, y = run.player.y - w.y, d = std::hypot(x, y) + 1;
                        if (d < w.radius + 30) dx += 4 * x / d, dy += 4 * y / d, danger |= w.remaining < .15f;
                    }
                    for (auto &s : run.shots)
                        if (s.hostile && std::hypot(run.player.x - s.x, run.player.y - s.y) < 90) {
                            const float side = (run.player.x - s.x) * -s.vy + (run.player.y - s.y) * s.vx > 0 ? 1.f : -1.f, v = std::hypot(s.vx, s.vy);
                            dx += 2 * side * -s.vy / v, dy += 2 * side * s.vx / v;
                        }
                    dx += .5f * std::cos(run.elapsed * .4f) - (run.player.x - 640) / 4000;
                    dy += .5f * std::sin(run.elapsed * .4f) - (run.player.y - 400) / 2500;
                    run.tick(dx, dy, danger);
                    run.cues.clear();
                }
                time += run.survived();
                waves += run.wave;
                wins += run.phase == Phase::Victory;
                score += run.score();
            }
            std::cout << "mode " << int(mode) << " hero " << hero << ": " << int(time / float(rounds)) << " s, " << float(waves) / float(rounds)
                      << " rooms, " << wins << " wins, score " << score / rounds << std::endl;
        }
}
} // namespace

int main(int argc, char **argv) try {
    if (argc < 2) throw std::runtime_error("Usage: modes_tests <dataDir> [--bots rounds mode]");
    data = argv[1];
    if (argc > 4 && !std::strcmp(argv[2], "--bots")) {
        bots(std::atoi(argv[3]), std::atoi(argv[4]));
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
