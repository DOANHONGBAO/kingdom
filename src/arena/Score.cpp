#include "Score.hpp"
#include "Run.hpp"
#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
namespace arena {
Score::Score(const std::filesystem::path &file) {
    std::ifstream in(file);
    if (!in) throw std::runtime_error("Cannot open the music list");
    const auto j = nlohmann::json::parse(in);
    for (const auto &[key, t] : j.at("tracks").items())
        tracks_[key] = {t.at("file").get<std::string>(), t.value("gain", 1.f)};
    auto known = [&](const nlohmann::json &name) {
        auto key = name.get<std::string>();
        if (!tracks_.contains(key)) throw std::runtime_error("Unknown music track: " + key);
        return key;
    };
    title_ = known(j.at("title"));
    hall_ = known(j.at("hall"));
    secret_ = known(j.at("secret"));
    victory_ = known(j.at("victory"));
    lost_ = known(j.at("lost"));
    for (const auto &s : j.at("stages")) {
        Stage stage;
        for (const auto &room : s.at("rooms"))
            stage.rooms.push_back(known(room));
        stage.boss = known(s.at("boss"));
        if (stage.rooms.empty()) throw std::runtime_error("A stage without room music");
        stages_.push_back(std::move(stage));
    }
    if (stages_.empty()) throw std::runtime_error("No stage music");
}

const std::string &Score::pick(const Run &r, bool front) const {
    switch (r.phase) {
    case Phase::Menu: return front ? title_ : hall_;
    case Phase::Event: return secret_;
    case Phase::Lost: return lost_;
    case Phase::Artifacts:
    case Phase::Victory: return victory_;
    default: break; // A level-up or a chest keeps the music of its room.
    }
    const auto &stage = stages_[std::size_t(std::max(1, r.progress.stage) - 1) % stages_.size()];
    if (r.finalRoom()) return stage.boss;
    return stage.rooms[std::min(std::size_t(std::max(1, r.room) - 1), stage.rooms.size() - 1)];
}
} // namespace arena
