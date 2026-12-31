#pragma once
#include <filesystem>
#include <string>
#include <utility>
namespace arena::web {
// What the browser build does differently. On a desktop these do nothing.
enum class Fetch { Loading, Ready };
#ifdef __EMSCRIPTEN__
constexpr bool on = true;
void restore(const std::filesystem::path &folder); // Puts the saves of this browser into the folder.
bool keep(const std::filesystem::path &file);      // Copies a written save to the browser at once.
Fetch fetch(const std::filesystem::path &file);    // Downloads a file of the site on first use, until it is there.
std::pair<int, int> view();                        // Pixels of the page, at most 2560 by 1440.
bool focused();
// Asks the browser to keep the saves, and asks the player before the page closes on something that is lost with it.
void busy(bool fighting, bool loses);
bool tapped(); // The page was clicked since the last call. raylib misses a press shorter than a frame.
bool fullscreen();
void toggleFullscreen();
// The player's name and the leaderboard shared by all visitors, see web/board.js.
int ranksVersion();  // Goes up whenever ranks() has something new.
std::string ranks(); // JSON, read by Views::readRanks.
void loadRanks();
void askName(bool first); // Opens the name field of the page. first: only for a visitor who was never asked.
void report(int cleared, double time, int hero, int level, int eclipse); // Kept by the page until the server has it.
#else
constexpr bool on = false;
inline bool keep(const std::filesystem::path &) { return true; }
inline Fetch fetch(const std::filesystem::path &) { return Fetch::Ready; }
inline bool focused() { return true; }
inline void busy(bool, bool) {}
inline bool tapped() { return false; }
inline bool fullscreen() { return false; }
inline void toggleFullscreen() {}
inline int ranksVersion() { return 0; }
inline std::string ranks() { return "{}"; }
inline void loadRanks() {}
inline void askName(bool) {}
inline void report(int, double, int, int, int) {}
#endif
} // namespace arena::web
