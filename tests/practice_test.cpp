// Plays the lessons as a player would, and checks that they cannot get stuck and leave nothing behind.
#include "arena/Practice.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace arena;
void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}
// Contrary: never dashes at first, and takes the wrong soldier once.
void play(const std::filesystem::path &data, unsigned seed, int soldier, bool contrary) {
    Run r(data, seed);
    Coach coach;
    check(Coach::begin(r, coach) && r.phase == Phase::Playing && r.enemies.empty(), "The lessons should open in an empty room");
    int seen = -1, drafts = 0, still = 0;
    for (int i = 0; coach.lesson != Lesson::Done; ++i) {
        check(i < 60 * 240, "The lessons got stuck");
        check(int(coach.lesson) >= seen && int(coach.lesson) <= seen + 1, "Lessons should come in order");
        seen = int(coach.lesson);
        if (r.phase == Phase::Cards) {
            ++drafts;
            check(r.rolled && Run::quality(r.dice) == 2 && r.stars == std::array{2, 2, 2} && !r.reroll(), "The dice of a lesson are fixed");
            for (int c : r.choices) check(r.catalog[c].category == Category::Troop, "Rolls give soldiers only");
            if (coach.lesson == Lesson::Merge) check(r.choices[1] == coach.favourite, "The third copy should be on offer");
            check(r.choose(coach.lesson != Lesson::Merge ? soldier : contrary && drafts == 2 ? 0 : 1), "A card was refused");
            continue;
        }
        check(r.phase == Phase::Playing, "Nobody should fall in the lessons");
        Vec to{r.player.x, r.player.y};
        if (coach.beacon) to = coach.spot;
        else if (!r.gems.empty()) to = {r.gems[0].x, r.gems[0].y};
        else if (!r.enemies.empty()) to = {r.enemies[0].x, r.enemies[0].y};
        bool dash = false;
        if (coach.lesson == Lesson::Dash) {
            to = {r.player.x + 1, r.player.y};
            still += !r.warnings.empty();
            dash = !r.warnings.empty() && r.warnings[0].remaining < .4f && !(contrary && still < 300);
        }
        const float dx = to.x - r.player.x, dy = to.y - r.player.y;
        const bool there = std::hypot(dx, dy) < 4;
        r.tick(there || (coach.lesson == Lesson::Dash && !dash) ? 0 : dx, there ? 0 : dy, dash);
        coach.after(r);
    }
    check(drafts == (contrary ? 3 : 2), "One roll for a soldier, one for the merge");
    check(r.star(coach.favourite) == 3 && r.form() == 1, "A gold soldier and a new form at the end");
    std::cout << "seed " << seed << ": " << r.elapsed << " s\n";
}
} // namespace
int main(int argc, char **argv) try {
    check(argc > 1, "Usage: practice_tests <data>");
    for (int soldier = 0; soldier < 3; ++soldier)
        for (bool contrary : {false, true}) play(argv[1], unsigned(7 + soldier), soldier, contrary);
    // The campaign comes back untouched, as Views does it.
    Run r(argv[1], 5);
    r.progress.merits = 4;
    r.progress.points = 9;
    const Run kept = r;
    Coach coach;
    check(Coach::begin(r, coach) && r.progress.merits == 0, "The lessons do not use the campaign");
    check(!Coach::begin(r, coach), "Not in the middle of a room");
    r = kept;
    check(r.phase == Phase::Menu && r.progress.merits == 4 && r.progress.points == 9 && r.start() && !r.enemies.size(), "The campaign should come back");
    for (int i = 0; i < 1200 && r.phase == Phase::Playing; ++i) r.tick();
    check(!r.enemies.empty() || r.kills > 0, "Foes should come again in the campaign");
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
