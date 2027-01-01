#include "Run.hpp"

namespace arena {
// Called once when a room is banked. A lost room never contributes to permanent counters.
void Run::recordGoals() {
    auto add = [&](int i, int amount) {
        int &n = progress.milestones[i];
        n += std::clamp(amount, 0, goals[i].target - n);
    };
    if (!bossRoom()) add(0, 1);
    add(1, journal.elites - entry.elites);
    add(2, fort.state == FortState::Cleared);
    add(3, journal.secrets - entry.secrets);
    if (finalRoom()) {
        add(4, journal.bossTime[progress.stage - 1] > 0 && journal.bossTime[progress.stage - 1] <= 120);
        add(5, progress.curses != 0);
        add(6, progress.stage == 1);
        add(7, progress.stage == 3);
    }
}

bool Run::ready(int i) const {
    return i >= 0 && i < int(goals.size()) && progress.milestones[i] == goals[i].target &&
           !(progress.claimed & (1 << i));
}

int Run::pending() const {
    int total = 0;
    for (int i = 0; i < int(goals.size()); ++i) total += ready(i) && !(goals[i].prize == Prize::Hero && heroShut(goals[i].item) && !heroOwned(goals[i].item));
    return total;
}

int Run::heroPrice(int id) const {
    for (int i = 0; i < int(goals.size()); ++i)
        if (goals[i].prize == Prize::Hero && goals[i].item == id && ready(i)) return 0;
    return heroCost.at(id);
}

bool Run::claim(int i) {
    if (phase != Phase::Menu || !ready(i)) return false;
    const auto &g = goals[i];
    if (g.prize == Prize::Hero && !heroOwned(g.item)) return unlockHero(g.item);
    if (g.prize == Prize::Style)
        progress.style = g.item;
    else if (g.prize == Prize::Artifact && !count(g.item))
        progress.artifacts.push_back(g.item);
    else {
        if (progress.points > maxPoints - spareCoins) return false;
        earn(spareCoins);
    }
    progress.claimed |= 1 << i;
    return true;
}

bool Run::wear(int style) {
    if (phase != Phase::Menu) return false;
    if (style != 0) {
        bool owned = false;
        for (int i = 0; i < int(goals.size()); ++i)
            if (goals[i].prize == Prize::Style && goals[i].item == style && (progress.claimed & (1 << i)))
                owned = true;
        if (!owned) return false;
    }
    progress.style = style;
    return true;
}
} // namespace arena
