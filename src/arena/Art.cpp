#include "Art.hpp"
#include "Terrain.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
namespace arena {
namespace fs = std::filesystem;
void Art::load(const fs::path &path, int frames) {
    if (!fs::is_regular_file(path) || frames < 1 || frames > 64) return;
    std::ifstream f(path, std::ios::binary);
    std::vector<unsigned char> data{std::istreambuf_iterator<char>(f), {}};
    Image src = LoadImageFromMemory(".png", data.data(), int(data.size()));
    if (!src.data) return;
    Texture2D tex = LoadTextureFromImage(src);
    UnloadImage(src);
    if (!tex.id) return;
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    images.emplace(path.stem().string(), Sprite{tex, frames});
}
void Art::loadSet(const fs::path &dir) {
    using Json = nlohmann::json;
    std::ifstream f(dir / "frames.json");
    auto frames = Json::parse(f, nullptr, false);
    if (frames.is_object())
        for (auto &[key, n] : frames.items())
            if (n.is_number_integer() &&
                key.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789") == std::string::npos)
                load(dir / (key + ".png"), n.get<int>());
}
Art::Art(const fs::path &dir, const fs::path &maps) {
    loadSet(dir);
    loadSet(maps);
    if (fs::is_directory(dir / "ui"))
        for (auto &file : fs::directory_iterator(dir / "ui"))
            if (file.path().extension() == ".png") load(file.path(), 1);
    load(dir.parent_path() / "tiny/soldier.png", 1);
    auto fonts = fs::path(std::getenv("WINDIR") ? std::getenv("WINDIR") : "C:/Windows") / "Fonts";
    std::vector<int> codes;
    for (auto [a, b] : {std::pair{32, 383}, {384, 447}, {7680, 7935}, {8211, 8226}, {8592, 8595}})
        for (int c = a; c <= b; c++)
            codes.push_back(c);
    auto make = [&](const char *name, int px) {
        auto face = LoadFontEx((fonts / name).string().c_str(), px, codes.data(), int(codes.size()));
        if (!face.texture.id) return GetFontDefault();
        SetTextureFilter(face.texture, TEXTURE_FILTER_BILINEAR);
        return face;
    };
    font = make("seguisb.ttf", 40);
    title = make("georgiab.ttf", 76);
}
Art::~Art() {
    if (ground.id) UnloadTexture(ground);
    for (auto &[key, img] : images)
        UnloadTexture(img.tex);
    for (Font f : {font, title})
        if (f.texture.id && f.texture.id != GetFontDefault().texture.id) UnloadFont(f);
}
void Art::draw(const std::string &key, Vector2 at, float height, int frame, bool flip,
               Color tint) const {
    const auto it = images.find(key);
    if (it == images.end()) {
        if (key == "hero" || key.starts_with("ally") || key.starts_with("enemy") ||
            key.starts_with("boss"))
            DrawPoly(at, 6, height * .39f, 0,
                     key == "hero"             ? SKYBLUE
                     : key.starts_with("ally") ? LIME
                                               : RED);
        return;
    }
    auto [tex, n] = it->second;
    float w = float(tex.width) / n, h = float(tex.height), width = std::round(w / h * height);
    DrawTexturePro(tex, {w * (std::max(0, frame) % n), 0, flip ? -w : w, h},
                   {std::round(at.x - width / 2), std::round(at.y - height / 2), width, height}, {}, 0,
                   tint);
}
void Art::prepare(const Run &r) {
    int stage = r.progress.stage - 1, id = 4 * stage + r.room - 1;
    if (id == terrainId) return;
    terrainId = id;
    if (ground.id) UnloadTexture(ground);
    const Map map = mapFor(r.progress.stage, r.room);
    static constexpr unsigned tones[][6] = {
        {0x4c8e59, 0x5b9a57, 0x68a759, 0x72af5a, 0x7db65f, 0x88bf65},
        {0x477378, 0x50807b, 0x548783, 0x5e9488, 0x659d90, 0x73a89b},
        {0x524357, 0x59485c, 0x644e60, 0x6b5260, 0x765962, 0x805f62}};
    int w = int((r.right - r.left) / 4), h = int((r.bottom - r.top) / 4);
    Image image = GenImageColor(w, h, BLACK);
    auto pixels = static_cast<Color *>(image.data);
    pools.assign(std::size_t(w) * h, false);
    for (int x = 0; x < w; ++x) {
        float main = (h / 2) + 34 * std::sin(x * .016f + id) + 63 * std::sin(x * .006f + id * .67f);
        for (int y = 0; y < h; ++y) {
            int i = x + id * 216, j = y + id * 45;
            auto q = hash(i, j);
            float n = .48f * noise(i, j, 57) + .26f * noise(i, j, 23) + .17f * noise(i, j, 6) +
                      .09f * noise(i, j, 2);
            int shade = std::clamp(int(n * 8) - 1, 0, 5);
            float branch = w * .5f + 108 * std::sin(.011f * y + id) + 36 * std::sin(.023f * y);
            float edge = std::min(std::abs(y - main), std::abs(x - branch) * 1.35f) +
                         14 * (noise(i, j, 17) - .5f) + (q % 5);
            unsigned color = tones[stage][shade];
            if (map >= Map::Swamp) {
                auto tile = paint(map, i, j, shade, edge);
                color = tile.color;
                pools[std::size_t(y) * w + x] = tile.pool;
            } else if (edge < 16)
                color = stage == 0   ? (edge > 13   ? 0xa89159
                                        : shade > 2 ? 0xd6b472
                                                    : 0xcda66b)
                        : stage == 1 ? (edge > 13   ? 0x627577
                                        : shade > 2 ? 0x9a9680
                                                    : 0x958c78)
                                     : (edge > 13   ? 0x433d50
                                        : shade > 2 ? 0x8a685f
                                                    : 0x956d60);
            else if (q % 87 == 0)
                color = tones[stage][0];
            else if (q % 79 == 0)
                color = tones[stage][5];
            pixels[y * w + x] = rgb(color);
        }
    }
    ground = LoadTextureFromImage(image);
    UnloadImage(image);
}
void Art::field(const Run &r, float t) {
    prepare(r);
    auto c = r.cameraCenter();
    DrawTextureEx(ground, {r.left, r.top}, 0, 4, WHITE);
    const int stage = r.progress.stage - 1;
    const Map map = mapFor(r.progress.stage, r.room);
    const int columns = int((r.right - r.left) / 4);
    for (int y = int((c.y - r.top - 425) / 82); y <= int((c.y - r.top + 450) / 82); ++y)
        for (int x = int((c.x - r.left - 760) / 93); x <= int((c.x - r.left + 760) / 93); ++x) {
            unsigned h = hash(x + 21 * terrainId, y);
            float px = r.left + x * 93 + int(h % 75), py = r.top + y * 82 + int((h >> 8) % 63);
            if (px < r.left || py < r.top || px > r.right || py > r.bottom) continue;
            if (map >= Map::Swamp) {
                // The base decides whether a prop stands on land or in a pool.
                auto cell = std::size_t((py - r.top) / 4) * columns + std::size_t((px - r.left) / 4);
                const Prop prop = decorate(map, h, cell < pools.size() && pools[cell]);
                auto it = prop.key ? images.find(prop.key) : images.end();
                if (it == images.end()) continue;
                const float sz = it->second.tex.height * prop.scale,
                            wide = sz * it->second.tex.width / it->second.frames / it->second.tex.height;
                if (sz > 38 && std::abs(px - 640) < 118 && std::abs(py - 400) < 90) continue;
                if (prop.shadow)
                    DrawEllipse(int(px), int(py), wide * .46f, wide * .13f, Fade(BLACK, .21f));
                const bool near = sz > 38 && std::abs(px - r.player.x) < wide * .5f + 15 &&
                                  std::abs(py - sz * .45f - r.player.y) < sz * .5f + 15;
                draw(prop.key, {px, py - sz * .47f}, sz, int(t * 7 + h % 7), false,
                     Fade(WHITE, near ? .4f : 1));
                continue;
            }
            const char *key = stage == 0 ? (h % 3 ? "tuft" : "grass") : stage == 1 ? "broken" : "rubble";
            float sz = 6 + h % 9;
            if (h % 6 == 0) {
                key = stage == 0 ? "shrub" : stage == 1 ? "grave" : "basalt";
                sz = 22 + h % 23;
            }
            if (h % 11 == 1) {
                key = stage == 0   ? (h % 7 < 3 ? "oak" : "pine")
                      : stage == 1 ? (h % 5 ? "thorns" : "ruin")
                                   : (h % 4 ? "eye" : "deadwood");
                sz = 60 + h % 58;
            }
            if (h % 127 == 4) {
                key = stage == 0 ? (h % 2 ? "mill" : "house") : stage == 1 ? "snowpine" : "idol";
                sz = 96 + h % 44;
            }
            if (sz > 38 && std::abs(px - 640) < 118 && std::abs(py - 400) < 90) continue;
            if (sz > 20) DrawEllipse(int(px), int(py), sz * .34f, sz * .095f, Fade(BLACK, .21f));
            bool near = std::abs(px - r.player.x) < sz * .69f &&
                        std::abs(py - sz * .4f - r.player.y) < sz * .71f;
            draw(key, {px, py - sz * .43f}, sz, int(t * 4 + h % 7), false, Fade(WHITE, near ? .4f : 1));
        }
    DrawRectangleLinesEx({r.left, r.top, r.right - r.left, r.bottom - r.top}, 7, Fade(GOLD, .85f));
    for (int i = 0; i < 48; ++i) {
        float x = c.x - 640 + std::fmod(i * 173.57f + t * 9, 1280.f),
              y = c.y + 325 - std::fmod(i * i * 73.3f + t * (10 + i % 8), 643.f);
        DrawRectangle(int(x), int(y), 3, 3,
                      Fade(stage == 2 ? GOLD : rgb(0xfffca0), .32f + .22f * std::sin(i + t * 2)));
    }
}
// The free Soldier animation supplies the body and weapon. The two heraldic
// outfits use independent capes and crests anchored to the helmet each frame.
void Art::champion(Vector2 at, float size, int row, int frame, bool flip, bool blue, Color tint) const {
    auto it = images.find("soldier");
    if (it == images.end()) {
        draw(blue ? "ally1" : "hero", at, 18 * size, frame, flip, tint);
        return;
    }
    const int bob = row == 0   ? -(frame == 2 || frame == 3)
                    : row == 1 ? std::array{0, -1, 0, 1, 0, -1, 0, 1}[frame % 8]
                               : int(frame >= 3);
    int s = int(size);
    float x = std::round(at.x), y = std::round(at.y);
    auto stamp = [&](int l, int top, std::initializer_list<const char *> rows) {
        for (auto line : rows) {
            int i = l;
            for (auto p = line; *p; ++p, ++i)
                if (*p != '.') {
                    Color c = rgb(*p == '#'   ? 0x17162b
                                  : *p == 'g' ? 0xffbd3b
                                  : *p == 'w' ? 0xfff5af
                                  : *p == 'd' ? (blue ? 0x254578 : 0x8d263d)
                                  : *p == 'r' ? (blue ? 0x3d81f6 : 0xe23936)
                                              : (blue ? 0x73faff : 0xff8442));
                    DrawRectangle(int(x) + (flip ? -i - 1 : i) * s, int(y) + (top + bob) * s, s, s,
                                  Fade(c, tint.a / 255.f));
                }
            top++;
        }
    };
    int wave = row == 1 ? 1 + (frame / 2) % 2 : 0;
    stamp(-9 - wave, -1,
          {"......#####", ".....#grrr#", "....#rrdd#", "...#rhrrd#", "..#rrdrdd#", ".#rrdrdd#",
           "#grdddd#", "##gggg#", "..####"});
    DrawTexturePro(it->second.tex,
                   {float(frame * 100 + 29), float(row * 100 + 28), flip ? -42.f : 42.f, 40},
                   {x - 21 * s, y - 20 * s, 42 * size, 40 * size}, {}, 0, tint);
    stamp(-9 - wave, -14,
          {"...######", "..#rhhrrr#", ".#hrrddrrr#", "#rd##..#dg#", "#d#.....#g#", "##......###"});
    if (row != 2 || frame < 3) stamp(-4, -1, {"#rrrrrg", "..#ddgw"});
}
void Art::actors(const Run &r, float t) const {
    for (auto &w : r.warnings) {
        const float amount = 1 - w.remaining / w.duration;
        DrawCircleV({w.x, w.y}, w.radius, Fade(rgb(0xff3b37), .18f + amount * .23f));
        DrawRing({w.x, w.y}, w.radius - 3, w.radius, 0, 360, 48, rgb(0xff6650));
        DrawRing({w.x, w.y}, w.radius * amount, w.radius * amount + 2, 0, 360, 48, rgb(0xffde7a));
    }
    auto &p = r.player;
    for (auto &e : r.enemies) {
        bool big = e.kind == Kind::Boss;
        int i = r.progress.stage - 1;
        auto key = big ? "boss" + std::to_string(i) : "enemy" + std::to_string(3 * i + int(e.kind));
        float h = e.radius * (big ? 2.4f : 2.2f);
        DrawEllipse(int(e.x), int(e.y + h * .39f), h * .43f, h * .14f, Fade(BLACK, .35f));
        draw(key, {e.x, e.y}, h, int(e.age * 9) + e.id, e.x < p.x, e.flash > 0 ? rgb(0xff957c) : WHITE);
        if (!big && e.hp < e.maxHp) {
            DrawRectangle(int(e.x) - 12, int(e.y - h * .6f), 24, 4, rgb(0x35181c));
            DrawRectangle(int(e.x) - 11, int(e.y - h * .6f) + 1, int(22 * e.hp / e.maxHp), 2,
                          rgb(0xff9075));
        }
    }
    for (auto &a : r.allies) {
        DrawEllipse(int(a.x), int(a.y + 14), 14, 5, Fade(SKYBLUE, .66f));
        if (a.card == 1)
            champion({a.x, a.y}, 2, 1, int(t * 9) % 8, p.aimX < 0, true);
        else
            draw("ally" + std::to_string(a.card), {a.x, a.y}, a.card < 3 ? 38 : 30, int(t * 7),
                 p.aimX < 0);
    }
    DrawCircleGradient(int(p.x), int(p.y), 45, Fade(GOLD, .36f), BLANK);
    DrawEllipse(int(p.x), int(p.y + 18), 21, 7, rgb(0xf6c859));
    DrawEllipse(int(p.x), int(p.y + 18), 18, 5, rgb(0x624737));
    const bool blink = p.invulnerable > 0 && int(t * 14) % 2;
    const int row = p.swing > 0 ? 2 : p.moving ? 1 : 0;
    const int frame = row == 2   ? std::clamp(int((.24f - p.swing) * 25), 0, 5)
                      : row == 1 ? int(t * 12) % 8
                                 : int(t * 6) % 6;
    champion({p.x, p.y}, 2, row, frame, p.aimX < 0, false, Fade(WHITE, blink ? .62f : 1.f));
    if (p.dash > 0) DrawRing({p.x, p.y}, 26, 29, 0, 360, 40, SKYBLUE);
    for (auto &s : r.shots) {
        Color c = s.hostile ? rgb(0xff532e) : rgb(0x6cf9ff);
        DrawLineEx({s.x - s.vx * .025f, s.y - s.vy * .025f}, {s.x, s.y}, s.radius * .85f, Fade(c, .74f));
        DrawCircleGradient(int(s.x), int(s.y), s.radius * 2.4f, c, BLANK);
        if (s.hostile) draw("fireball", {s.x, s.y}, s.radius * 1.9f, int(t * 12), s.vx > 0);
        DrawCircleV({s.x, s.y}, s.radius * .65f, s.hostile ? YELLOW : WHITE);
    }
    for (auto &e : r.effects) {
        float a = std::clamp(e.remaining / e.duration, 0.f, 1.f);
        if (e.radius > 32)
            DrawRing({e.x, e.y}, e.radius * (1 - a), e.radius * (1 - a) + 4, 0, 360, 56,
                     Fade(e.hostile ? ORANGE : SKYBLUE, a));
        else
            draw("impact", {e.x, e.y}, e.radius * 2, int((1 - a) * 6), false, Fade(WHITE, a));
    }
}
} // namespace arena
