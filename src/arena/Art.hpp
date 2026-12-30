#pragma once
#include "Run.hpp"
#include <raylib.h>
#include <unordered_map>

namespace arena {
inline Color rgb(unsigned v) { return GetColor((v << 8) | 255); }
class Art {
    struct Sprite {
        Texture2D tex{};
        int frames = 1;
    };
    std::unordered_map<std::string, Sprite> images;
    Texture2D ground{};
    std::vector<bool> pools; // One flag per ground pixel.
    int terrainId = -1;
    void load(const std::filesystem::path &file, int frames);
    void loadSet(const std::filesystem::path &dir); // Sprites listed in its frames.json.

  public:
    Font font{}, title{};
    Art(const std::filesystem::path &dir, const std::filesystem::path &maps);
    Art(const Art &) = delete;
    Art &operator=(const Art &) = delete;
    ~Art();
    bool has(const std::string &key) const { return images.contains(key); }
    void draw(const std::string &key, Vector2 at, float height, int frame = 0, bool flip = false,
              Color tint = WHITE) const;
    void field(const Run &r, float t);
    void prepare(const Run &r);
    void champion(Vector2 at, float size, int row, int frame, bool flip, bool blue = false,
                  Color tint = WHITE) const;
    void actors(const Run &r, float t) const;
};
} // namespace arena
