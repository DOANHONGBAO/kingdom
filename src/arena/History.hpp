#pragma once
// The past runs of this computer or browser, newest first, in their own file beside the save.
#include "Modes.hpp"
#include <cstdint>

namespace arena {
enum class Outcome { Open, Won, Lost, Left };
struct Session {
    std::int64_t begun{}; // Seconds since 1970.
    Mode mode{};
    Outcome outcome{};
    int hero{}, eclipse{}, stage{1}, room{1}, level{1}, kills{}, elites{}, falls{}, score{};
    bool boss{}; // The furthest room was a boss room.
    double time{}, damage{}; // Seconds of fighting at any game speed, and damage dealt.
    // For the leaderboard. clock counts seconds of the simulation, so x3 wins nothing, and failed tries count too.
    double clock{}, mark{}; // Now, and when the last new room was cleared. -1 in files from before it existed.
    int cleared{};          // Rooms cleared, 1..18.
};
struct History {
    static constexpr std::size_t kept = 60;
    static constexpr double pause = 10; // Seconds of fighting between two writes, lost at most when a page closes.
    std::filesystem::path file;
    std::vector<Session> runs;
    bool read(); // Like Save::read, keeps a copy on failure.
    bool write() const;
    // Follows the run by itself. played: real seconds of fighting since the last call. pace: simulated per real second. True when it is time to write.
    bool follow(const Run &run, double played, std::int64_t now, double pace = 1);
    void abandon(Outcome how = Outcome::Left); // The campaign under way is dropped for a new one, or given up after a defeat.
    [[nodiscard]] const Session *campaign() const; // The campaign under way, or null.
    bool advanced{}; // The latest follow() saw it clear a room for the first time.
    [[nodiscard]] bool going() const; // A campaign was begun and not finished.

  private:
    Session *open(bool trial);
    bool parse();
    int last_{}; // Phase at the last call.
    double unsaved_{};
};
} // namespace arena
