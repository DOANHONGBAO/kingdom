#pragma once
#include "Web.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
namespace arena {
// Preferences of this computer, kept apart from the campaign save.
struct Settings {
    static constexpr std::array<std::array<int, 2>, 4> sizes{{{1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}}};
    static constexpr std::array<int, 4> rates{30, 60, 120, 144};
    bool fullscreen = false, shake = true, autoPause = true, showFps = false;
    bool taught = false; // The lessons were played or skipped.
    int size = 0, rate = 1; // Indices into the lists above.
    int speed = 1;          // The fight runs 1, 2 or 3 times as fast.
    int music = 7;          // Music volume, 0..10.
    int effects = 8;        // Sound effects volume, 0..10.
    std::filesystem::path file;
    // A damaged file only costs the preferences, so it falls back to the defaults.
    void read() {
        std::ifstream in(file);
        const auto j = nlohmann::json::parse(in, nullptr, false);
        if (!j.is_object()) return;
        auto flag = [&](const char *key, bool &value) {
            if (j.contains(key) && j[key].is_boolean()) value = j[key];
        };
        auto index = [&](const char *key, int &value) {
            if (j.contains(key) && j[key].is_number_integer() && j[key] >= 0 && j[key] < 4) value = j[key];
        };
        flag("fullscreen", fullscreen);
        flag("shake", shake);
        flag("autoPause", autoPause);
        flag("showFps", showFps);
        flag("taught", taught);
        index("size", size);
        index("rate", rate);
        index("speed", speed);
        speed = std::max(1, speed);
        if (j.contains("music") && j["music"].is_number_integer() && j["music"] >= 0 && j["music"] <= 10) music = j["music"];
        if (j.contains("effects") && j["effects"].is_number_integer() && j["effects"] >= 0 && j["effects"] <= 10) effects = j["effects"];
    }
    bool write() const {
        std::error_code failed;
        std::filesystem::create_directories(file.parent_path(), failed);
        std::ofstream out(file);
        out << nlohmann::json{{"fullscreen", fullscreen}, {"shake", shake}, {"autoPause", autoPause},
                              {"showFps", showFps}, {"taught", taught},     {"size", size},   {"rate", rate},
                              {"speed", speed},     {"music", music}, {"effects", effects}}
                   .dump(2);
        out.close();
        return bool(out) && web::keep(file);
    }
};
} // namespace arena
