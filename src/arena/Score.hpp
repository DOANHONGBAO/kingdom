#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <vector>
namespace arena {
class Run;
// Which piece of music belongs to which moment, read from data/music.json. It knows nothing of
// sound devices, so it can be tested without one.
class Score {
  public:
    struct Track {
        std::string file; // Inside assets_cc0/music.
        float gain{1};
    };
    // Throws when the file is missing, malformed, or names a track that it does not define.
    explicit Score(const std::filesystem::path &file);
    // Names a track. front: the title screen rather than the hall.
    [[nodiscard]] const std::string &pick(const Run &r, bool front) const;
    [[nodiscard]] const std::map<std::string, Track> &tracks() const { return tracks_; }

  private:
    struct Stage {
        std::vector<std::string> rooms; // The last one serves any further rooms.
        std::string boss;
    };
    std::map<std::string, Track> tracks_;
    std::string title_, hall_, secret_, victory_, lost_;
    std::vector<Stage> stages_; // Later stages start again from the first entry.
};
} // namespace arena
