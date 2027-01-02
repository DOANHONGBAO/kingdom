// First tries against every boss by the machine that dodges, with a deck of three-star cards. Not a test: it prints
// how often each boss loses, so that a change to its attacks can be measured before and after.
// duel <dataDir> [fights per hero] [boss 1..12, or 0] [reaction in ticks, -1 for an ordinary player] [cards more or less]
#include "Pilot.hpp"

#include <atomic>
#include <cstdio>
#include <iostream>
#include <mutex>
#include <thread>

using namespace arena;

namespace {
// Cards of a deck, chosen so that main 721a9b0 gives about 60% against sub-bosses and 30% against main bosses.
constexpr std::array decks{1, 3, 7, 6, 16, 12, 28, 21, 48, 44, 56, 60};
struct Score {
    std::array<int, Run::heroCount> wins{};
    int clock{}, fights{};
    float left{}, seconds{};
};

// Lag is the reaction time in ticks. Returns the health the boss kept, 0 for a win.
float fight(const std::filesystem::path &data, int stage, int room, int hero, unsigned seed, int lag, int picks, float &seconds) {
    Run r(data, seed);
    r.progress.heroes = {3, 4, 5, 6};
    r.progress.stage = stage;
    r.progress.bestRoom = room - 1;
    for (int i = 1; i < stage; ++i) r.progress.artifacts.push_back(8 + i);
    r.progress.merits = (stage - 1) * (r.subSteps + r.bossSteps) + (room == Run::lastRoom ? r.subSteps : 0); // From every boss before.
    r.setHero(hero);
    r.weapon = Weapon(seed % 5);
    pilot::grow(r);
    std::mt19937 deal(seed * 977 + 13);
    std::vector<Pick> cards;
    const int count = std::max(0, decks[2 * stage + room - 4] + picks);
    while (int(cards.size()) < count) { // The better of two offers, as somebody would choose.
        auto offer = [&] { return 3 + int(deal() % 3); };
        const int a = offer(), b = offer();
        cards.push_back({pilot::preference[a] >= pilot::preference[b] ? a : b, 3});
    }
    if (!r.resume(cards, room)) throw std::runtime_error("The room did not open");
    pilot::Move move, next;
    pilot::Human human(seed);
    float low = 1;
    for (int n = 0; r.phase == Phase::Playing; ++n) {
        if (lag < 0) move = human.step(r);
        if (lag == 0 && n % 4 == 0) move = pilot::dodge(r);
        if (lag > 0 && n % lag == 0) move = next, next = pilot::dodge(r);
        r.tick(move.dx, move.dy, move.dash);
        while (r.phase == Phase::Cards && r.midRoom()) r.choose(pilot::favorite(r));
        if (const Enemy *b = r.boss()) low = b->hp / b->maxHp;
    }
    seconds = r.elapsed;
    return r.phase == Phase::Lost ? std::max(low, .001f) : 0;
}
} // namespace

int main(int argc, char **argv) try {
    if (argc < 2) throw std::runtime_error("Usage: duel <dataDir> [fights per hero] [boss] [lag] [cards]");
    const int each = argc > 2 ? std::stoi(argv[2]) : 28, only = argc > 3 ? std::stoi(argv[3]) : 0, lag = argc > 4 ? std::stoi(argv[4]) : 0, picks = argc > 5 ? std::stoi(argv[5]) : 0;
    std::array<Score, 2 * stageCount> table{};
    struct Job {
        int boss, hero;
        unsigned seed;
    };
    std::vector<Job> jobs;
    for (int i = 0; i < each; ++i)
        for (int hero = 0; hero < Run::heroCount; ++hero)
            for (int boss = 0; boss < 2 * stageCount; ++boss)
                if (!only || only == boss + 1) jobs.push_back({boss, hero, unsigned(1000 + 97 * i + hero)});
    std::atomic<std::size_t> at{};
    std::mutex gate;
    std::vector<std::thread> crew;
    for (unsigned w = 0; w < std::max(1u, std::thread::hardware_concurrency()); ++w)
        crew.emplace_back([&] {
            for (std::size_t i; (i = at++) < jobs.size();) {
                const Job j = jobs[i];
                float seconds = 0;
                const float left = fight(argv[1], j.boss / 2 + 1, 2 + j.boss % 2, j.hero, j.seed, lag, picks, seconds);
                std::lock_guard lock(gate);
                Score &s = table[j.boss];
                ++s.fights;
                s.wins[j.hero] += left == 0;
                s.clock += left > 0 && seconds >= 299;
                s.left += left;
                s.seconds += seconds;
            }
        });
    for (auto &t : crew) t.join();
    for (int b = 0; b < 2 * stageCount; ++b) {
        const Score &s = table[b];
        if (!s.fights) continue;
        int wins = 0;
        for (int w : s.wins) wins += w;
        std::printf("stage %d %s: %5.1f%% won, %4.1f%% out of time, %4.1f%% health left, %3.0f s  by hero", b / 2 + 1, b % 2 ? "main" : "sub ",
                    100.f * wins / s.fights, 100.f * s.clock / s.fights, 100 * s.left / s.fights, s.seconds / s.fights);
        for (int w : s.wins) std::printf(" %3.0f", 100.f * w / each);
        std::printf("\n");
    }
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
