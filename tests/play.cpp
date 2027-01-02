// How often an ordinary player beats a main boss with the deck of a real campaign. A gauge, not a test.
// play <dataDir> <savesDir> [fights per hero] [stage, or 0; -5 and -6 are the sub-bosses] [0: ordinary player, 1: the machine that dodges] [late pause miss]
// savesDir holds ai-<stage>/mau (ai-<stage>-phu/mau for a sub-boss)/<1|2|3>/arena.json and arena-records.json, saved at the door of the boss.
#include "Pilot.hpp"
#include "arena/Records.hpp"
#include "arena/Save.hpp"

#include <atomic>
#include <cstdio>
#include <mutex>
#include <thread>

using namespace arena;

int main(int argc, char **argv) {
    if (argc < 3) return std::puts("play <dataDir> <savesDir> [fights] [stage] [machine]"), 1;
    const std::string data = argv[1], saves = argv[2];
    const int each = argc > 3 ? std::atoi(argv[3]) : 60, pick = argc > 4 ? std::atoi(argv[4]) : 0, only = std::abs(pick);
    const bool machine = argc > 5 && std::atoi(argv[5]);
    if (argc > 8) pilot::Human::late = std::atoi(argv[6]), pilot::Human::pause = std::atoi(argv[7]), pilot::Human::miss = std::atoi(argv[8]);
    struct Row { int fights{}, wins{}, late{}, bars{}; float seconds{}, left{}, hits{}, shots{}, rest{}; int peak{}; };
    std::array<std::array<Row, 3>, stageCount + 1> table{};
    std::vector<std::array<int, 3>> jobs;
    for (int i = 0; i < each; ++i)
        for (int stage = 2; stage <= stageCount; ++stage)
            for (int hero = 0; hero < 3; ++hero)
                if (!only || only == stage) jobs.push_back({stage, hero, i});
    std::atomic<std::size_t> at{};
    std::atomic<bool> broken{};
    std::mutex gate;
    std::vector<std::thread> crew;
    for (unsigned w = 0; w < std::max(1u, std::thread::hardware_concurrency() - 1); ++w)
        crew.emplace_back([&] {
            for (std::size_t j; (j = at++) < jobs.size();) {
                const auto [stage, hero, seed] = jobs[j];
                Run r(data, unsigned(1000 + 97 * seed + hero));
                const auto dir = std::filesystem::path(saves) / ("ai-" + std::to_string(stage) + (pick < 0 ? "-phu" : "")) / "mau" / (std::to_string(hero + 1) + "-" + std::to_string(seed % 3 + 1)); // Every hero plays all three decks, lucky and poor.
                Save save;
                save.file = dir / "arena.json";
                Records records;
                records.file = dir / "arena-records.json";
                if (!save.parse(r) || !records.parse(r, save.picks.size(), save.waiting)) { broken = true; continue; }
                save.enter(r);
                if (r.progress.stage != stage || !r.boss()) { broken = true; continue; } // A missing save would quietly start a new campaign.
                pilot::Human human(unsigned(seed * 31 + hero));
                pilot::Move move;
                float low = 1, hits = 0, shots = 0, rest = 0;
                int peak = 0;
                float hp = r.player.hp;
                int bar = 0;
                for (int n = 0; r.phase == Phase::Playing; ++n) {
                    if (machine ? n % 4 == 0 : true) move = machine ? pilot::dodge(r) : human.step(r);
                    if (n % 600 == 240) pilot::cast(r); // A spell every ten seconds while they last.
                    r.tick(move.dx, move.dy, move.dash);
                    while (r.phase == Phase::Cards && r.midRoom()) r.choose(pilot::favorite(r));
                    hits += r.player.hp < hp - .01f;
                    hp = r.player.hp;
                    if (const Enemy *b = r.boss()) low = b->hp / b->maxHp, bar = b->wrath, rest += b->tired > 0;
                    const int air = int(std::count_if(r.shots.begin(), r.shots.end(), [](const Shot &s) { return s.hostile; }));
                    shots += float(air);
                    peak = std::max(peak, air);
                }
                std::lock_guard lock(gate);
                Row &t = table[std::size_t(stage)][std::size_t(hero)];
                ++t.fights;
                const bool lost = r.phase == Phase::Lost;
                t.wins += !lost;
                t.late += lost && r.elapsed >= 299;
                t.seconds += r.elapsed;
                t.left += lost ? low : 0;
                t.hits += hits;
                t.shots += shots;
                t.rest += rest;
                t.peak = std::max(t.peak, peak);
                t.bars += bar + 1;
            }
        });
    for (auto &t : crew) t.join();
    if (broken) return std::puts("A save could not be read"), 1;
    for (int stage = 2; stage <= stageCount; ++stage) {
        float sum = 0;
        for (int hero = 0; hero < 3; ++hero) {
            const Row &t = table[std::size_t(stage)][std::size_t(hero)];
            if (!t.fights) continue;
            const float n = float(t.fights);
            sum += 100 * t.wins / n;
            std::printf("stage %d hero %d: %5.1f%% won, %3.0f s, %4.1f hits/min, bar %.1f at the end, %4.1f%% health left, %.0f%% out of time, shots %.0f (top %d), boss rests %.0f%%\n", stage, hero, 100 * t.wins / n,
                        t.seconds / n, 60 * t.hits / t.seconds, t.bars / n, 100 * t.left / n, 100 * t.late / n, t.shots / t.seconds / 60, t.peak, 100 * t.rest / t.seconds / 60);
        }
        if (!only || only == stage) std::printf("stage %d: %.0f%% won\n", stage, sum / 3);
    }
}
