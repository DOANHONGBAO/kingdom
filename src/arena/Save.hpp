#pragma once
#include "Run.hpp"
namespace arena {
// Resume at a room boundary. The simulation inside a room never writes to disk.
struct Save {
    std::vector<int> picks;
    Phase waiting = Phase::Menu;
    std::array<int, 3> offers{};
    int die{};
    bool reroll = false;
    std::filesystem::path file;
    bool read(Run &run);
    bool write(const Run &run);
    void enter(Run &run) const;
};
} // namespace arena
