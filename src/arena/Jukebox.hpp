#pragma once
#include "Score.hpp"
#include "raylib.h"
#include <memory>
#include <optional>
#include <set>
namespace arena {
// Streams the music of a Score and fades between tracks. Without a sound device, a music list or
// a track file the game simply stays quiet.
class Jukebox {
    struct Voice {
        std::string key;
        std::vector<unsigned char> bytes; // The decoder reads from here while the voice lives.
        Music stream{};
        float level{}, gain{1};
        ~Voice();
    };
    std::filesystem::path folder;
    std::optional<Score> score;
    std::vector<std::unique_ptr<Voice>> voices; // The current track and those fading out.
    std::set<std::string> broken;               // Not tried again.
    float volume{-1};                           // Follows the wanted volume. Negative before the first frame.
    bool ready{};
    [[nodiscard]] std::unique_ptr<Voice> open(const std::string &key);

  public:
    Jukebox(const std::filesystem::path &list, std::filesystem::path tracks, bool device = true);
    ~Jukebox();
    Jukebox(const Jukebox &) = delete;
    Jukebox &operator=(const Jukebox &) = delete;
    // Call once per frame. wanted: 0..1.
    void update(const Run &r, bool front, float wanted, float dt);
    [[nodiscard]] bool sounding() const { return ready && score; }
    [[nodiscard]] const std::string &playing() const; // Empty when nothing plays.
    [[nodiscard]] std::size_t count() const { return voices.size(); }
    [[nodiscard]] float heard() const; // Seconds of the current track sent to the device.
    [[nodiscard]] bool opens(const std::string &key) { return open(key) != nullptr; } // For the smoke test.
};
} // namespace arena
