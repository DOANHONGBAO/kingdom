// Whole campaigns played by a machine with the public controls only. In the survival rooms it walks in
// circles. Against a boss it reads the warnings, so every boss must be beatable by dodging, and hard.
#include "Pilot.hpp"

#include <array>
#include <cmath>
#include <future>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace arena;
using namespace pilot;
namespace {
constexpr int retries = 12;
void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

void settle(Run &r) {
    while (r.phase == Phase::Cards && r.midRoom())
        r.choose(favorite(r));
}

struct Tally {
    std::array<int, stageCount> tries{}; // Of the win, or 0 without one.
    int falls{}, chiefs{};               // Survival rooms lost, chiefs beaten.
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
        for (int i : {0, 1, 3, 4, 2, 7, 5, 6})
            while (run.upgrade(i)) {}
        check(run.start(), "A stage did not start");
        while (!run.bossRoom()) {
            int falls = 0;
            bool chief = false;
            while (run.phase == Phase::Playing || run.phase == Phase::Event) {
                if (run.phase == Phase::Event) run.decide(2);
                settle(run);
                // After two honest defeats the room is walked with extra health, to reach the boss at all.
                if (falls > 1) run.player.hp = run.player.maxHp;
                const float a = run.elapsed * .55f;
                run.tick(std::cos(a), std::sin(a));
                chief |= run.boss() != nullptr;
                settle(run);
                if (run.phase == Phase::Lost) {
                    ++falls;
                    run.start();
                }
            }
            result.falls += falls;
            result.chiefs += chief && !run.boss();
            check(run.phase == Phase::Chest && run.openChest(), "No chest after a room");
            while (run.rolled) run.choose(favorite(run));
            for (int i : {0, 1, 3, 4, 2, 7, 5, 6})
                while (run.upgrade(i)) {}
            check(run.choose(favorite(run)), "No reward after a room");
        }
        const float health = run.player.maxHp;
        float left = 1;
        int tries = 0;
        while (run.phase != Phase::Artifacts) {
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
                if (const Enemy *b = run.boss()) left = std::min(left, b->hp / b->maxHp);
            }
        }
        if (tries <= retries) result.tries[stage - 1] = tries;
        log << "  " << stage << (tries <= retries ? " try " + std::to_string(tries) : " none") << " (" << int(health)
            << " hp, level " << run.journal.level << ", " << int(run.elapsed) << "s)";
        run.choose(0);
    }
    check(run.phase == Phase::Victory, "The campaign did not end");
    log << "  rooms lost " << result.falls << ", chiefs " << result.chiefs << "/12";
    result.log = log.str();
    return result;
}
} // namespace

int main(int argc, char **argv) try {
    check(argc >= 2, "Usage: balance_tests <dataDir> [campaigns]");
    const int games = argc > 2 ? std::stoi(argv[2]) : Run::heroCount;
    bool easy = false;
    for (const int lag : {0, 15}) {
        std::array<int, stageCount> wins{}, first{};
        for (int done = 0; done < games; done += 4) { // Four at a time leave the computer usable.
            std::vector<std::future<Tally>> batch;
            for (int i = done; i < std::min(games, done + 4); ++i)
                batch.push_back(std::async(std::launch::async, play, std::filesystem::path(argv[1]), unsigned(i + 7), lag));
            for (auto &job : batch) {
                const Tally r = job.get();
                std::cout << r.log << '\n';
                for (int s = 0; s < stageCount; ++s) {
                    wins[s] += r.tries[s] > 0;
                    first[s] += r.tries[s] == 1;
                }
            }
        }
        for (int s = 0; s < stageCount; ++s) {
            std::cout << (lag ? "Slow" : "Sharp") << ", boss " << s + 1 << ": beaten by " << wins[s] << "/" << games
                      << ", at the first try by " << first[s] << '\n';
            if (!lag) check(wins[s] > 0, "Nobody can dodge this boss with ordinary health");
            if (lag) easy |= first[s] * 3 > games;
        }
    }
    check(!easy, "A boss falls too easily");
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
