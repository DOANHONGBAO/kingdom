#pragma once
#include "Run.hpp"
namespace arena {
// Resume at a room boundary, or inside a room without a boss. The simulation itself never writes to disk.
struct Save {
    int hero = 1, room = 1; // Kept beside picks because a chest and a room both use them.
    std::vector<Pick> picks;
    std::size_t written{}; // Cards in the file before old ones were turned into spells. Records knows its campaign by it.
    Spells spells{};
    int locked = -1, lockedStar = 1;
    Phase waiting = Phase::Menu;
    std::array<int, 3> offers{}, stars{1, 1, 1};
    std::array<int, 3> dice{};
    bool reroll = false, rolled = false;
    std::string field; // The fight that was left in the middle, from Run::freeze(). Often empty.
    std::filesystem::path file;
    bool read(Run &run); // False for an unusable file, which is then copied to .bak.
    bool parse(Run &run);
    bool write(const Run &run);
    void enter(Run &run);
    [[nodiscard]] bool untouched(const Progress &p) const; // No campaign under way yet.
    [[nodiscard]] bool finished(const Progress &p) const;  // The last boss fell and was rewarded.
    // In the lobby. Drops the deck and the position. A campaign under way counts as given up, see newCampaign().
    // One that waits at a stage shut for now does not: its player could not go on.
    void restart(Run &run, int eclipse = 0, bool forfeit = false);
    // One hero per campaign: refused while one is under way, unless a new campaign is being set up.
    bool setHero(Run &run, int id, bool anew = false);
    [[nodiscard]] bool underway(const Progress &p) const { return !untouched(p) && !finished(p); }
};
} // namespace arena
