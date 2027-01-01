// Whole campaigns played by a machine with the public controls only. In the survival rooms it walks in
// circles. Against a boss it reads the warnings, so every boss must be beatable by dodging, and hard.
#include "Pilot.hpp"

#include <array>
#include <cmath>
#include <cstdio>
#include <future>
#include <iostream>
#include <map>
#include <numeric>
#include <sstream>
#include <stdexcept>

using namespace arena;
using namespace pilot;
namespace {
constexpr int retries = 12;
constexpr int roomTries[] = {2, 4, 4, 4, 4, 4}; // Of a survival room. One campaign in ten gets through stage 4 within two, too few to count on among 21.
void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

void settle(Run &r) {
    while (r.phase == Phase::Cards && r.midRoom())
        r.choose(favorite(r));
}

struct Tally {
    std::array<int, 2 * stageCount> tries{}; // Of the win, or 0 without one. Sub-boss and main boss of each stage.
    int falls{};                         // Survival rooms lost.
    std::array<int, stageCount> lost{};  // Honest defeats in the survival room of each stage, at most roomTries.
    std::array<float, stageCount> pain{}, hits{}; // Health bars lost and hits taken per survival room.
    std::array<std::array<float, 3>, 2 * stageCount> reach{}; // Foes that came close, all of them, seconds lived. Elites after.
    std::string log;
};

// Lag is the reaction time in ticks: 0 for a perfect reader, 15 for somebody more like a person.
Tally play(const std::filesystem::path &data, unsigned seed, int lag) {
    Run run(data, seed);
    run.progress.heroes = {3, 4, 5, 6};
    run.setHero(int(seed) % Run::heroCount);
    run.weapon = Weapon(seed % 5); // One campaign in five goes without.
    Tally result;
    std::ostringstream log;
    log << (lag ? "slow" : "sharp") << " hero " << run.hero << " weapon " << int(run.weapon) << ':';
    for (int stage = 1; stage <= stageCount; ++stage) {
        pilot::grow(run);
        check(run.start(), "A stage did not start");
        while (!run.bossRoom()) {
            int falls = 0;
            Move move;
            int tick = 0;
            std::map<int, std::array<float, 3>> seen; // Nearest gap, age, elite.
            while (run.phase == Phase::Playing || run.phase == Phase::Event) {
                if (run.phase == Phase::Event) {
                    if (looting) run.decide(run.player.hp > run.player.maxHp * .7f ? 0 : 1); // Blood for a spell, or gold for health.
                    if (run.phase == Phase::Event) run.decide(2);
                }
                settle(run);
                if (looting) pilot::cast(run);
                // After enough honest defeats the room is walked with extra health, to reach the boss at all.
                if (falls >= roomTries[stage - 1]) run.player.hp = run.player.maxHp;
                if (tick++ % (lag ? 8 : 4) == 0) move = dodge(run);
                const float before = run.player.hp + run.player.shield;
                run.tick(move.dx, move.dy, move.dash);
                for (const auto &e : run.enemies)
                    if (e.kind != Kind::Boss && !e.small) {
                        auto &s = seen.try_emplace(e.id, std::array{1e9f, 0.f, float(e.affix != Affix::None)}).first->second;
                        s[0] = std::min(s[0], std::hypot(e.x - run.player.x, e.y - run.player.y) - e.radius - run.player.radius);
                        s[1] = e.age;
                    }
                if (run.player.hp + run.player.shield < before) {
                    result.pain[stage - 1] += (before - run.player.hp - run.player.shield) / run.player.maxHp;
                    result.hits[stage - 1] += 1;
                }
                settle(run);
                if (run.phase == Phase::Lost) {
                    ++falls;
                    log << "  r" << stage << " lost at " << int(run.elapsed) << 's';
                    run.start();
                }
            }
            for (const auto &[id, s] : seen) {
                auto &row = result.reach[stage - 1 + (s[2] > 0 ? stageCount : 0)];
                row[0] += s[0] < 8;
                ++row[1];
                row[2] += s[1];
            }
            log << "  r" << stage << " level " << run.journal.level << " gold " << run.journal.shards << " boons "
                << std::accumulate(run.journal.boons.begin(), run.journal.boons.end(), 0) << " fort " << int(run.fort.state) << " gates " << run.journal.secrets;
            result.falls += falls;
            result.lost[stage - 1] = falls;
            check(run.phase == Phase::Chest && run.openChest(), "No chest after a room");
            while (run.rolled) run.choose(favorite(run));
            pilot::grow(run);
            check(run.choose(favorite(run)), "No reward after a room");
        }
        for (const bool main : {false, true}) {
        const float health = run.player.maxHp;
        float low = 1; // Best honest attempt.
        int tries = 0;
        while (run.phase != (main ? Phase::Artifacts : Phase::Chest)) {
            if (run.phase == Phase::Lost) run.start();
            ++tries;
            const bool help = tries > retries;
            Move move, next;
            for (int n = 0; run.phase == Phase::Playing; ++n) {
                if (help) {
                    run.player.hp = run.player.maxHp = 1e6f;
                    if (run.elapsed > 295) // This deck is too weak for the clock. Let the campaign go on.
                        for (auto &e : run.enemies)
                            if (e.kind == Kind::Boss) e.hp = 0;
                }
                if (lag == 0 && n % 4 == 0) move = dodge(run);
                if (lag > 0 && n % lag == 0) { // Acts on what it saw a moment ago.
                    move = next;
                    next = dodge(run);
                }
                run.tick(move.dx, move.dy, move.dash);
                settle(run);
                if (const Enemy *b = run.boss()) (void)0, help ? (void)0 : (void)(low = std::min(low, b->hp / b->maxHp));
            }
        }
        if (tries <= retries) result.tries[2 * stage - 2 + main] = tries;
        log << "  " << stage << (main ? "main" : "sub") << (tries <= retries ? " try " + std::to_string(tries) : " none") << " (" << int(health)
            << " hp, level " << run.journal.level << ", " << int(run.elapsed) << "s" << (tries > retries ? ", left " + std::to_string(int(100 * low)) + "%" : "") << ")";
        if (main) {
            run.choose(0);
            break;
        }
        check(run.openChest(), "No chest after the sub-boss");
        while (run.rolled) run.choose(favorite(run));
        check(run.choose(favorite(run)), "No reward after the sub-boss");
        pilot::grow(run);
        }
    }
    check(run.phase == Phase::Victory, "The campaign did not end");
    for (int s = 0; s < stageCount; ++s) {
        char part[128];
        const auto &foe = result.reach[s], &elite = result.reach[s + stageCount];
        std::snprintf(part, sizeof part, " | r%d %.1f bars %.0f hits, %.0f%% of %.0f foes came close in %.1f s, elites %.0f%% in %.1f s", s + 1,
                      result.pain[s], result.hits[s], 100 * foe[0] / foe[1], foe[1], foe[2] / foe[1], 100 * elite[0] / elite[1], elite[2] / elite[1]);
        log << part;
    }
    log << "  rooms lost " << result.falls;
    result.log = log.str();
    return result;
}
} // namespace

int main(int argc, char **argv) try {
    check(argc >= 2, "Usage: balance_tests <dataDir> [campaigns] [loot]");
    looting = argc > 3; // Also walk to every reward.
    bool easy = false, hopeless = false, harsh = false;
    for (const int lag : {0, 15}) {
        // Three campaigns for each hero, or luck decides whether anybody beats a boss.
        const int games = lag ? Run::heroCount : argc > 2 ? std::stoi(argv[2]) : 3 * Run::heroCount;
        std::array<int, 2 * stageCount> wins{}, first{};
        std::array<int, stageCount> cleared{};
        for (int done = 0; done < games; done += 4) { // Four at a time leave the computer usable.
            std::vector<std::future<Tally>> batch;
            for (int i = done; i < std::min(games, done + 4); ++i)
                batch.push_back(std::async(std::launch::async, play, std::filesystem::path(argv[1]), unsigned(i + 7), lag));
            for (auto &job : batch) {
                const Tally r = job.get();
                std::cout << r.log << '\n';
                for (int s = 0; s < stageCount; ++s) cleared[s] += r.lost[s] < roomTries[s];
                for (int s = 0; s < 2 * stageCount; ++s) {
                    wins[s] += r.tries[s] > 0;
                    first[s] += r.tries[s] == 1;
                }
            }
        }
        for (int s = 0; s < stageCount; ++s) {
            std::cout << (lag ? "Slow" : "Sharp") << ", stage " << s + 1 << " survival room: cleared within " << roomTries[s] << " tries by " << cleared[s] << "/" << games << '\n';
            // Later rooms are meant to take many tries, but nobody may meet a wall. The first one stays fair.
            if (!lag) harsh |= s ? !cleared[s] : 2 * cleared[s] < games;
        }
        for (int s = 0; s < 2 * stageCount; ++s) {
            std::cout << (lag ? "Slow" : "Sharp") << ", stage " << s / 2 + 1 << (s % 2 ? " main boss" : " sub-boss") << ": beaten by " << wins[s] << "/" << games
                      << ", at the first try by " << first[s] << '\n';
            if (!lag) hopeless |= !wins[s];
            if (lag && s % 2) easy |= first[s] * 3 > games;
        }
    }
    check(!hopeless, "Nobody can dodge this boss with ordinary health");
    check(!harsh, "A survival room is out of reach even by dodging");
    check(!easy, "A boss falls too easily");
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
