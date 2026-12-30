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
    int terrainId = -1;
    void load(const std::filesystem::path &file, int frames);

  public:
    Font font{}, title{}, pixel{}; // pixel is empty when its file is missing.
    explicit Art(const std::filesystem::path &dir);
    Art(const Art &) = delete;
    Art &operator=(const Art &) = delete;
    ~Art();
    bool has(const std::string &key) const { return images.contains(key); }
    Vector2 size(const std::string &key) const; // One frame in source pixels.
    void draw(const std::string &key, Vector2 at, float height, int frame = 0, bool flip = false,
              Color tint = WHITE) const;
    void field(const Run &r, float t);
    void prepare(const Run &r);
    void champion(Vector2 at, float size, int row, int frame, bool flip, bool blue = false,
                  Color tint = WHITE) const;
    void actors(const Run &r, float t) const;
};
} // namespace arena
