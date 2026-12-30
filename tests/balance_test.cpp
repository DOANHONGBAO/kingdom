// Whole campaigns played by a machine with the public controls only. In the survival rooms it walks in
// circles. Against a boss it reads the warnings, so every boss must be beatable by dodging, and hard.
#include "arena/Run.hpp"

#include <array>
#include <cmath>
#include <future>
#include <iostream>
#include <numbers>
#include <sstream>
#include <stdexcept>

using namespace arena;
namespace {
constexpr float circle = 2 * std::numbers::pi_v<float>;
constexpr int retries = 12;
void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

struct Move {
    float dx{}, dy{};
    bool dash{};
};

// How bad it is to walk (vx, vy) for the next moments.
float danger(const Run &r, float vx, float vy, float reach) {
    const auto &p = r.player;
    float cost = 0;
    const Enemy *lord = r.boss();
    for (int i = 1; i <= 9; ++i) {
        const float t = .1f * float(i), k = 1.2f - t * .8f;
        const float x = std::clamp(p.x + vx * t, r.left + p.radius, r.right - p.radius);
        const float y = std::clamp(p.y + vy * t, r.top + p.radius, r.bottom - p.radius);
        for (const auto &w : r.warnings) {
            const float in = w.radius + p.radius + 8 - std::hypot(x - w.x, y - w.y);
            if (in > 0 && std::abs(w.remaining - t) < .06f) cost += 100 * k;
            else if (in > 0 && w.remaining > t) cost += (2 + in * .05f) / (1 + 2 * (w.remaining - t));
        }
        for (const auto &s : r.shots)
            if (s.hostile && std::hypot(s.x + s.vx * t - x, s.y + s.vy * t - y) < s.radius + p.radius + 9) cost += 60 * k;
        for (const auto &b : r.beams) {
            const float a = b.angle + b.spin * std::max(0.f, t - b.warn), c = std::cos(a), s = std::sin(a);
            const float bx = x - b.x, by = y - b.y;
            if (bx * c + by * s > 0 && std::abs(by * c - bx * s) < Beam::width + p.radius + 12) cost += b.warn > t ? 6 : 90 * k;
        }
        for (const auto &e : r.enemies) {
            if (e.ward) continue;
            const float gap = std::hypot(e.x - x, e.y - y) - e.radius - p.radius;
            if (gap < 14) cost += 40 * k;
            if (e.cast > 0 || e.charge > 0) {
                const float ex = x - e.x, ey = y - e.y;
                const float along = ex * e.heading.x + ey * e.heading.y, off = std::abs(ey * e.heading.x - ex * e.heading.y);
                if (along > -20 && along < 520 && off < e.radius + p.radius + 8) cost += 25 * k;
            }
        }
    }
    const float x = p.x + vx * .6f, y = p.y + vy * .6f;
    if (!r.havens.empty()) {
        float best = 1e9f;
        for (const auto &h : r.havens)
            best = std::min(best, std::max(0.f, std::hypot(x - h.x, y - h.y) - h.radius * .7f));
        cost += best * .5f;
    } else {
        // Stay within reach of a stone, or else of the boss.
        float tx = p.x, ty = p.y, near = 1e9f;
        for (const auto &e : r.enemies)
            if (e.ward && std::hypot(e.x - p.x, e.y - p.y) < near) {
                near = std::hypot(e.x - p.x, e.y - p.y);
                tx = e.x;
                ty = e.y;
            }
        if (near > 1e8f && lord) {
            tx = lord->x;
            ty = lord->y;
        }
        cost += .06f * std::abs(std::hypot(tx - x, ty - y) - reach);
    }
    const float edge = std::min({x - r.left, r.right - x, y - r.top, r.bottom - y});
    if (edge < 300) cost += (300 - edge) * .1f;
    return cost;
}

Move dodge(const Run &r) {
    const float reach = Run::melee(r.hero) ? 105.f : 230.f;
    Move best;
    float least = danger(r, 0, 0, reach);
    for (int i = 0; i < 16; ++i) {
        const float a = circle * float(i) / 16, c = std::cos(a), s = std::sin(a);
        const float cost = danger(r, c * r.player.speed, s * r.player.speed, reach);
        if (cost < least) {
            least = cost;
            best = {c, s};
        }
    }
    best.dash = least > 75 && r.player.dashCooldown == 0;
    return best;
}

constexpr int preference[] = {4, 0, 3, 3, 5, 1, 8, 7, 6, 5, 2, 6, 1, 4, 3, 4, 0, 4, 0, 4, 0,
                              4, 4, 4, 4, 5, 4, 5, 4, 5, 4, 5, 4};
int favorite(const Run &r) {
    int slot = 0;
    for (int i = 1; i < 3; ++i)
        if (preference[r.choices[i]] > preference[r.choices[slot]]) slot = i;
    return slot;
}
void settle(Run &r) {
    while (r.phase == Phase::Cards && r.midRoom())
        r.choose(favorite(r));
}

struct Result {
    std::array<int, stageCount> tries{}; // Of the win, or 0 without one.
    int falls{}, chiefs{};               // Survival rooms lost, chiefs beaten.
    std::string log;
};

// Lag is the reaction time in ticks: 0 for a perfect reader, 15 for somebody more like a person.
Result play(const std::filesystem::path &data, unsigned seed, int lag) {
    Run run(data, seed);
    run.progress.heroes = {3, 4, 5, 6};
    run.setHero(int(seed) % Run::heroCount);
    run.weapon = Weapon(seed % 5); // One campaign in five goes without.
    Result result;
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
            std::vector<std::future<Result>> batch;
            for (int i = done; i < std::min(games, done + 4); ++i)
                batch.push_back(std::async(std::launch::async, play, std::filesystem::path(argv[1]), unsigned(i + 7), lag));
            for (auto &job : batch) {
                const Result r = job.get();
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
