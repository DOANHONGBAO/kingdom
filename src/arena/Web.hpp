#pragma once
#include <filesystem>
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
inline bool touch() { return false; } // The player uses a finger. It can change at any time.
bool fullscreen();
void toggleFullscreen();
#else
constexpr bool on = false;
inline bool keep(const std::filesystem::path &) { return true; }
inline Fetch fetch(const std::filesystem::path &) { return Fetch::Ready; }
inline bool focused() { return true; }
inline void busy(bool, bool) {}
inline bool tapped() { return false; }
inline bool touch() { return false; }
inline bool fullscreen() { return false; }
inline void toggleFullscreen() {}
#endif
} // namespace arena::web
