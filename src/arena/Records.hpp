#pragma once
#include "Run.hpp"

namespace arena {
// Copies a file that could not be read to .bak, so the next write does not destroy it.
void keepCopy(const std::filesystem::path &file);
// Puts a finished temporary file in place. Waits out a virus scanner or a sync tool that holds the old one.
bool replaceFile(const std::filesystem::path &temp, const std::filesystem::path &file);
// Personal bests plus the running totals, kept beside the main save in records.json.
struct Records {
    enum Best { Kills = 1, Damage = 2, Elites = 4, Boss = 8 };
    std::filesystem::path file;
    int kills{}, elites{};
    double damage{};
    std::array<float, stageCount> bossTime{};
    int beaten{}; // Best flags set by the latest submit().
    // deck and waiting identify the save this journal belongs to.
    static constexpr int maxShards = 99999;
    bool read(Run &run, std::size_t deck, Phase waiting); // Like Save::read, keeps a copy on failure.
    bool parse(Run &run, std::size_t deck, Phase waiting);
    bool write(const Run &run, std::size_t deck, Phase waiting) const;
    void submit(const Run &run);
};
} // namespace arena
