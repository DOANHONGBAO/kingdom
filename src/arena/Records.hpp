#pragma once
#include "Run.hpp"

namespace arena {
// Personal bests plus the running totals, kept beside the main save in records.json.
struct Records {
    enum Best { Kills = 1, Damage = 2, Elites = 4, Boss = 8 };
    std::filesystem::path file;
    int kills{}, elites{};
    double damage{};
    std::array<float, 3> bossTime{};
    int beaten{}; // Best flags set by the latest submit().
    // deck and waiting identify the save this journal belongs to.
    bool read(Run &run, std::size_t deck, Phase waiting);
    bool write(const Run &run, std::size_t deck, Phase waiting) const;
    void submit(const Run &run);
};
} // namespace arena
