#include "Art.hpp"
#include "Terrain.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
namespace arena {
namespace fs = std::filesystem;
void Art::load(const fs::path &path, int frames) {
    if (images.contains(path.stem().string())) return;
    if (!fs::is_regular_file(path) || frames < 1 || frames > 64) return;
    std::ifstream f(path, std::ios::binary);
    std::vector<unsigned char> data{std::istreambuf_iterator<char>(f), {}};
    Image src = LoadImageFromMemory(".png", data.data(), int(data.size()));
    if (!src.data) return;
    const std::string key = path.stem().string();
    if (key.starts_with("hero") && src.width == 8 * int(cellW)) // Where the head begins, for what floats above it.
        for (int y = 0, found = 0; y < int(cellH) && !found; ++y)
            for (int x = int(midX) - 8; x < int(midX) + 9 && !found; ++x)
                if (GetImageColor(src, x, y).a > 0) crowns.emplace(key, y), found = 1;
    Texture2D tex = LoadTextureFromImage(src);
    UnloadImage(src);
    if (!tex.id) return;
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    images.emplace(key, Sprite{tex, frames});
}
float Art::headroom(int id, int look, bool evolved) const {
    std::string key = sheet(id, look);
    if (key.empty()) key = "hero" + std::to_string(id) + (evolved ? "e" : "");
    const auto it = crowns.find(key);
    return it == crowns.end() ? 17 : foot - 10 - float(it->second) + 4;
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
    // The first sprite of a name wins, so the game's own cast comes before a local set.
    loadSet(maps.parent_path() / "cast");
    lordDir = maps.parent_path() / "bosses";
    for (const auto &[key, sprite] : images)
        cast.insert(key);
    loadSet(maps.parent_path() / "items");
    loadSet(dir);
    loadSet(maps);
    loadSet(maps.parent_path() / "foes");
    if (const auto forms = maps.parent_path() / "heroes"; fs::is_directory(forms)) // Drawn by tools/draw_heroes.py.
        for (auto &file : fs::directory_iterator(forms))
            if (file.path().extension() == ".png") load(file.path(), 1);
    load(maps.parent_path() / "fx/orb.png", 1);
    loadSet(maps.parent_path() / "fx/boss/abyss");
    loadSet(maps.parent_path() / "fx/boss/scythe");
    loadSet(maps.parent_path() / "fx/boss/sand");
    loadSet(maps.parent_path() / "fx/boss/dragon");
    loadSet(maps.parent_path() / "fx/boss/blacksun");
    loadSet(maps.parent_path() / "fx/boss/slime");
    load(dir.parent_path() / "tiny/soldier.png", 1);
    paintOriginals();
    auto fonts = fs::path(std::getenv("WINDIR") ? std::getenv("WINDIR") : "C:/Windows") / "Fonts";
    std::vector<int> codes;
    for (auto [a, b] : {std::pair{32, 383}, {384, 447}, {7680, 7935}, {8211, 8230}, {8592, 8595}})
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
    const fs::path face = "assets_custom/fonts/VT323-Regular.ttf";
    for (const fs::path &root : {fs::path(GetApplicationDirectory()), fs::path(KINGDOM_ROOT)}) {
        if (!fs::is_regular_file(root / face)) continue;
        // Four texels per font pixel stay even at any window scale.
        pixel = LoadFontEx((root / face).string().c_str(), 64, codes.data(), int(codes.size()));
        if (pixel.texture.id == GetFontDefault().texture.id) pixel = {};
        if (pixel.texture.id) SetTextureFilter(pixel.texture, TEXTURE_FILTER_BILINEAR);
        break;
    }
    // Without the Windows fonts, as in a browser, the game's own font writes the small text too.
    if (pixel.texture.id && font.texture.id == GetFontDefault().texture.id) {
        GenTextureMipmaps(&pixel.texture);
        SetTextureFilter(pixel.texture, TEXTURE_FILTER_TRILINEAR);
        font = title = pixel;
    }
}
Art::~Art() {
    if (ground.id) UnloadTexture(ground);
    if (veil.id) UnloadTexture(veil);
    for (auto &[key, sheets] : lords)
        for (auto &tex : sheets)
            UnloadTexture(tex);
    for (auto &[key, img] : images)
        UnloadTexture(img.tex);
    if (font.texture.id == pixel.texture.id) font = title = GetFontDefault();
    for (Font f : {font, title, pixel})
        if (f.texture.id && f.texture.id != GetFontDefault().texture.id) UnloadFont(f);
}
Vector2 Art::size(const std::string &key) const {
    const auto it = images.find(key);
    if (it == images.end()) return {13, 13};
    return {float(it->second.tex.width) / it->second.frames, float(it->second.tex.height)};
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
    int stage = r.progress.stage - 1, id = Run::lastRoom * stage + r.room - 1;
    if (id == terrainId) return;
    terrainId = id;
    if (ground.id) UnloadTexture(ground);
    const Map map = mapFor(r.progress.stage, r.room);
    const int w = int((r.right - r.left) / 4), h = int((r.bottom - r.top) / 4);
    Image image = GenImageColor(w, h, BLACK);
    auto pixels = static_cast<Color *>(image.data);
    pools.assign(std::size_t(w) * h, false);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const auto tile = sampleTerrain(map, r.progress.stage, r.room, w, h, x, y);
            pixels[y * w + x] = rgb(tile.color);
            pools[std::size_t(y) * w + x] = tile.pool;
        }
    ground = LoadTextureFromImage(image);
    UnloadImage(image);
}
void Art::field(const Run &r, float t) {
    prepare(r);
    summon(r);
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
            if (r.fort.state != FortState::Absent && std::abs(px - r.fort.x) < 260 &&
                std::abs(py - r.fort.y) < 215) continue;
            // The base decides whether a prop stands on land or in a pool.
            auto cell = std::size_t((py - r.top) / 4) * columns + std::size_t((px - r.left) / 4);
            const Prop prop = decorate(map, h, cell < pools.size() && pools[cell]);
            auto it = prop.key ? images.find(prop.key) : images.end();
            if (it == images.end()) continue;
            const float sz = it->second.tex.height * prop.scale,
                        wide = sz * it->second.tex.width / it->second.frames / it->second.tex.height;
            if (sz > 38 && std::abs(px - 640) < 118 && std::abs(py - 400) < 90) continue;
            if (prop.shadow) DrawEllipse(int(px), int(py), wide * .46f, wide * .13f, Fade(BLACK, .21f));
            const bool near = sz > 38 && std::abs(px - r.player.x) < wide * .5f + 15 &&
                              std::abs(py - sz * .45f - r.player.y) < sz * .5f + 15;
            draw(prop.key, {px, py - sz * .47f}, sz, propFrame(prop.key, h, t), false,
                 Fade(WHITE, near ? .4f : 1));
        }
    DrawRectangleLinesEx({r.left, r.top, r.right - r.left, r.bottom - r.top}, 7, Fade(GOLD, .85f));
    if (map >= Map::Swamp) { // Fireflies, drifting feathers and embers, each in its own land.
        for (int i = 0; i < 40; ++i) {
            const float pace = 14.f + i % 7 * 5, swing = 18 * std::sin(t * (.6f + .1f * (i % 5)) + i);
            const float fall = map == Map::Heaven ? 1.f : -1.f, travel = std::fmod(i * i * 73.3f + t * pace, 700.f);
            const int x = int(c.x - 640 + std::fmod(i * 173.57f + t * 7 + swing + 1280, 1280.f)) / 2 * 2;
            const int y = int(c.y - fall * 350 + fall * travel) / 2 * 2;
            const float glow = .5f + .4f * std::sin(t * 2.4f + i * 1.7f);
            if (map == Map::Swamp) {
                DrawRectangle(x - 2, y - 2, 8, 8, Fade(rgb(0xb8f06a), .22f * glow));
                DrawRectangle(x, y, 4, 4, Fade(rgb(0xf0ffa0), glow));
            } else if (map == Map::Heaven) {
                const int tilt = swing > 0 ? 2 : -2;
                DrawRectangle(x, y, 6, 2, Fade(WHITE, .9f));
                DrawRectangle(x + 2 + tilt, y - 2, 6, 2, Fade(rgb(0xffe9a6), .8f));
            } else
                DrawRectangle(x, y, i % 3 ? 2 : 4, i % 3 ? 4 : 4, Fade(rgb(i % 2 ? 0xff9a3c : 0xffd95a), glow));
        }
        return;
    }
    for (int i = 0; i < 48; ++i) {
        float x = c.x - 640 + std::fmod(i * 173.57f + t * 9, 1280.f),
              y = c.y + 325 - std::fmod(i * i * 73.3f + t * (10 + i % 8), 643.f);
        DrawRectangle(int(x), int(y), 3, 3,
                      Fade(stage == 2 ? GOLD : rgb(0xfffca0), .32f + .22f * std::sin(i + t * 2)));
    }
}
// The free Soldier animation supplies the body and weapon. The two heraldic
// outfits use independent capes and crests anchored to the helmet each frame.
void Art::champion(Vector2 at, float size, int row, int frame, bool flip, int cloak,
                   Color tint) const {
    auto it = images.find("soldier");
    if (it == images.end()) {
        draw(cloak == 1 ? "ally1" : "hero", at, 18 * size, frame, flip, tint);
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
                                  : *p == 'd' ? std::array{0x8d263d, 0x254578, 0xa8642a}[cloak]
                                  : *p == 'r' ? std::array{0xe23936, 0x3d81f6, 0xffc546}[cloak]
                                              : std::array{0xff8442, 0x73faff, 0xfff3d8}[cloak]);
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
// Friendly shots tell their source apart: arrows, blades, fireballs, shells and stars.
void Art::shot(const Shot &s, float t) const {
    const float len = std::max(1.f, std::hypot(s.vx, s.vy)), dx = s.vx / len, dy = s.vy / len;
    auto at = [&](float along, float side) {
        return Vector2{s.x + dx * along - dy * side, s.y + dy * along + dx * side};
    };
    const Color fire = rgb(0xff8a3c), ink = rgb(0x17162b);
    if (Run::ownerOf(s.card) == 6 && s.blast > 60) {
        const auto it = images.find("rocket");
        for (int i = 0; i < 3; ++i)
            DrawCircleV(at(-13.f - 6 * i, 2 * std::sin(t * 40 + i)), 5.f - i, Fade(i ? fire : YELLOW, .8f - .2f * i));
        if (it != images.end()) {
            const Texture2D &tex = it->second.tex;
            const float w = tex.width * 2.f, h = tex.height * 2.f;
            DrawTexturePro(tex, {0, 0, float(tex.width), float(tex.height)}, {s.x, s.y, w, h}, {w / 2, h / 2},
                           std::atan2(dy, dx) * RAD2DEG, WHITE);
        }
    } else if (Run::ownerOf(s.card) == 6) {
        const float n = s.minor ? 9.f : 13.f;
        DrawLineEx(at(-n, 0), at(n, 0), 6, ink);
        DrawLineEx(at(-n, 0), at(n * .5f, 0), 3, s.blast > 0 ? fire : rgb(0xffc546));
        DrawLineEx(at(n * .5f, 0), at(n, 0), 3, WHITE);
    } else if (s.card == 0 || s.card == 3) {
        const Color shaft = s.burning ? fire : s.card == 0 ? rgb(0xfff3d8) : rgb(0xffe45c);
        const float n = s.card == 0 ? 23.f : 11.f;
        if (s.burning) DrawCircleGradient(int(s.x), int(s.y), 15, Fade(fire, .7f), Fade(fire, 0));
        DrawLineEx(at(-n - 1, 0), at(n * .4f, 0), 5, ink);
        DrawLineEx(at(-n, 0), at(n * .4f, 0), 2.5f, shaft);
        DrawTriangle(at(n, 0), at(n * .3f, -5), at(n * .3f, 5), s.burning ? YELLOW : WHITE);
        if (s.burning) draw("flame", at(-2, 0), 14, int(t * 14 + s.x), false);
    } else if (s.card == 1 || s.card == 5) {
        const float k = s.card == 1 ? s.radius * 3.1f : 8.f;
        const Color c = s.pierce ? rgb(0xffd257) : s.card == 1 ? rgb(0x9fe8ff) : rgb(0x8fb4ff);
        const float turn = std::atan2(dy, dx) * RAD2DEG;
        DrawCircleGradient(int(s.x), int(s.y), k * 1.5f, Fade(c, .4f), Fade(c, 0));
        DrawRing(at(-k * .7f, 0), k * .75f, k * 1.25f, turn - 62, turn + 62, 14, c);
        DrawRing(at(-k * .7f, 0), k * 1.05f, k * 1.25f, turn - 48, turn + 48, 14, WHITE);
    } else if (s.card == 2) {
        const Color c = s.burning ? rgb(0xc27bff) : fire;
        DrawLineEx(at(-20, 0), at(0, 0), 7, Fade(c, .45f));
        DrawCircleGradient(int(s.x), int(s.y), 17, c, Fade(c, 0));
        DrawCircleV({s.x, s.y}, 10, rgb(0xffc546));
        DrawCircleV(at(2.5f, 0), 6, WHITE);
    } else if (s.card == 4) {
        const bool big = s.blast > 60;
        DrawLineEx(at(-14, 0), at(0, 0), 5, Fade(big ? fire : LIGHTGRAY, .5f));
        DrawCircleV({s.x, s.y}, big ? 8.f : 6.f, ink);
        DrawCircleV(at(1, -1), big ? 5.5f : 3.5f, big ? fire : rgb(0x737a95));
    } else {
        const Color c = s.burning ? fire : rgb(0xffe07a);
        DrawLineEx(at(-17, 0), at(0, 0), 4, Fade(c, .5f));
        DrawPoly({s.x, s.y}, 4, 7.5f, t * 300, c);
        DrawPoly({s.x, s.y}, 4, 4, -t * 300, WHITE);
    }
}
// Drawn by sprite pixel, because a common height shrinks the tall sprites to half the detail of the rest.
// The six main bosses stand larger than the rest of the cast. Their hit circles stay the same.
static float bossZoom(const Art &art, const std::string &key) {
    return !art.staged(key) && key.starts_with("boss") && key.size() > 4 && key[4] < '6' ? 2.5f : 2.f;
}
float Art::foeHeight(const Run &r, const Enemy &e) const {
    static constexpr float zoom[]{2.5f, 3, 3, 3, 3, 4, 2, 2, 3};
    const std::string key = foeKey(r, e);
    if (e.ward) return 1.5f * size(key).y;
    // The cast is drawn in whole pixels, like the heroes. Elites stand half again as tall.
    if (drawn(key) && e.kind == Kind::Boss) return std::round(size(key).y * bossZoom(*this, key));
    if (drawn(key)) return size(key).y * (e.kind != Kind::Boss && e.affix != Affix::None && !key.ends_with('x') ? 3.f : e.small && !e.role ? 1.5f : 2.f);
    if (e.kind == Kind::Boss || e.role) {
        const float scale = e.role ? 3.f : r.bossOf(e).zoom;
        return scale > 0 ? size(key).y * scale : e.radius * 3.7f;
    }
    const float scale = key.starts_with("enemy") ? zoom[key.back() - '0'] : r.breeds[e.breed].zoom;
    return size(key).y * scale * (e.affix != Affix::None ? 1.7f : e.small ? .67f : 1.f);
}
std::string Art::foeKey(const Run &r, const Enemy &e) const {
    auto body = [&](const Boss &b) { return has(b.sprite) || b.spare.empty() ? b.sprite : b.spare; };
    if (e.kind == Kind::Boss) return body(r.bossOf(e));
    if (e.role == Enemy::Second || e.role == Enemy::Decoy)
        if (const Enemy *lord = r.boss()) {
            const Boss &b = r.bossOf(*lord);
            return e.role == Enemy::Second && has(b.twin) ? b.twin : body(b);
        }
    if (e.ward) return "voidobelisk";
    const std::string key = e.breed >= 0 ? r.breeds[e.breed].sprite : "enemy" + std::to_string(3 * ((r.progress.stage - 1) % 3) + int(e.kind));
    if (r.escort(e) == Trait::Herald && e.tell > 0 && drawn(key + "c")) return key + "c"; // Calling.
    if (r.escort(e) == Trait::Guard && e.bulwark <= 0 && drawn(key + "b")) return key + "b"; // Without its shield.
    return e.affix != Affix::None && drawn(key + "x") ? key + "x" : key; // Elites have a larger drawing of their own.
}
// A beaten foe tips over backwards, slides and fades.
void Art::fallen(const Run &r) const {
    for (auto &f : fx.fallen()) {
        std::string key = f.breed < 0 ? "enemy" + std::to_string(3 * ((r.progress.stage - 1) % 3) - 2 - f.breed)
                                : f.breed < int(r.breeds.size()) ? r.breeds[std::size_t(f.breed)].sprite : "";
        const bool elite = f.size > 25 && drawn(key + "x");
        if (elite) key += "x";
        const auto it = images.find(key);
        if (!drawn(key) || it == images.end()) continue;
        const float k = 1 - f.life / f.span, w = size(key).x, h = size(key).y, zoom = f.size > 25 && !elite ? 3.f : 2.f;
        const float hop = 14 * std::sin(PI * std::min(1.f, k * 2));
        DrawTexturePro(it->second.tex, {0, 0, f.flip ? -w : w, h}, {f.x, f.y + h * zoom * .3f - hop, w * zoom, h * zoom},
                       {w * zoom / 2, h * zoom * .72f}, f.push * 90 * std::min(1.f, k * 2.6f),
                       Fade(k < .15f ? WHITE : rgb(0x9a8ca8), std::min(1.f, 2.4f * (1 - k))));
    }
}
void Art::numbers() const {
    const Font &face = pixel.texture.id ? pixel : font;
    for (auto &n : fx.numbers()) {
        const float fade = std::min(1.f, 2.5f * n.life / n.span), pop = std::max(0.f, n.life / n.span - .8f) * 5;
        const bool heavy = n.amount >= 1000;
        char text[24];
        if (n.amount >= 1e6f) std::snprintf(text, sizeof text, "%.1fM", double(n.amount / 1e6f));
        else if (n.amount >= 1e4f) std::snprintf(text, sizeof text, "%.0fK", double(n.amount / 1e3f));
        else std::snprintf(text, sizeof text, "%.0f", double(n.amount));
        const float px = (heavy ? 26.f : 20.f) + 8 * pop, x = std::round(n.x - MeasureTextEx(face, text, px, 0).x / 2), y = std::round(n.y - px);
        for (auto [dx, dy] : {std::pair{-2, 0}, {2, 0}, {0, -2}, {0, 2}})
            DrawTextEx(face, text, {x + float(dx), y + float(dy)}, px, 0, Fade(rgb(0x1a1426), fade));
        DrawTextEx(face, text, {x, y}, px, 0, Fade(heavy ? rgb(0xffd23c) : WHITE, fade));
    }
}
void Art::actors(const Run &r, float t) const {
    fx.ground(r);
    eclipseSeal(r, t);
    bossGround(r, t);
    escortGround(r, t);
    for (auto &w : r.warnings) {
        const float amount = 1 - w.remaining / w.duration;
        DrawCircleV({w.x, w.y}, w.radius, Fade(rgb(0xff3b37), .18f + amount * .23f));
        DrawRing({w.x, w.y}, w.radius - 3, w.radius, 0, 360, 48, rgb(0xff6650));
        DrawRing({w.x, w.y}, w.radius * amount, w.radius * amount + 2, 0, 360, 48, rgb(0xffde7a));
    }
    for (auto &w : r.warnings)
        if (fx.styled(w.style)) fx.sign(w, t);
    for (auto &w : r.swings)
        fx.reach(w);
    if (!r.havens.empty()) {
        const float k = 1 - r.havens.front().remaining / r.havens.front().duration;
        const Vec c = r.cameraCenter();
        DrawRectangle(int(c.x) - 660, int(c.y) - 380, 1320, 760, Fade(rgb(0xc01830), .1f + .3f * k * (.8f + .2f * std::sin(t * 18))));
        for (auto &h : r.havens) {
            DrawCircleV({h.x, h.y}, h.radius, Fade(rgb(0x6ff2c8), .4f));
            DrawRing({h.x, h.y}, h.radius - 5, h.radius, 0, 360, 56, rgb(0xd9fff2));
            DrawRing({h.x, h.y}, h.radius * (1 - k), h.radius * (1 - k) + 3, 0, 360, 56, rgb(0x6ff2c8));
            // A far haven is pointed out from the player.
            const float dx = h.x - r.player.x, dy = h.y - r.player.y, far = std::hypot(dx, dy);
            if (far > h.radius)
                DrawPoly({r.player.x + dx / far * 52, r.player.y + dy / far * 52}, 3, 12, std::atan2(dy, dx) * RAD2DEG, rgb(0x6ff2c8));
        }
    }
    for (auto &e : r.enemies) // The lane of a rush, marked while the body winds up.
        if (e.cast > 0 && e.affix == Affix::None && e.hp > 0) {
            const bool big = e.kind == Kind::Boss;
            const float length = big ? Run::rushSpeed * Run::rushTime : r.chargeSpeed(e) * Run::chargeTime;
            const float k = 1 - e.cast / (big ? Run::rushCast : Run::chargeCast), wide = 2 * e.radius;
            const float turn = std::atan2(e.heading.y, e.heading.x) * RAD2DEG;
            DrawRectanglePro({e.x, e.y, length + e.radius, wide}, {0, e.radius}, turn, Fade(rgb(0xff3b37), .24f));
            DrawRectanglePro({e.x, e.y, (length + e.radius) * k, wide}, {0, e.radius}, turn, Fade(rgb(0xff6650), .3f));
        }
    auto &p = r.player;
    for (auto &b : r.turrets) {
        const float fade = std::min(1.f, b.life);
        DrawEllipse(int(b.x), int(b.y + 12), 17, 6, Fade(BLACK, .35f * fade));
        draw("turret", {b.x + (b.kick > 0 ? (b.faceLeft ? 2.f : -2.f) : 0.f), b.y}, 26, 0, b.faceLeft, Fade(WHITE, fade));
    }
    for (auto &b : r.beams) {
        const bool live = b.warn <= 0;
        const float turn = b.angle * RAD2DEG, flick = 1 + .12f * std::sin(t * 40);
        auto ray = [&](float wide, Color c) { DrawRectanglePro({b.x, b.y, Beam::length, wide}, {0, wide / 2}, turn, c); };
        if (!live) {
            ray(b.half * 2, Fade(rgb(0xff3b37), .22f));
            ray(3, rgb(0xff6650));
            continue;
        }
        ray(b.half * 3 * flick, Fade(rgb(0xff3b37), .35f));
        if (fx.styled(b.style)) {
            fx.burn(r, b, t);
            continue;
        }
        ray(b.half * 2 * flick, rgb(0xff6a3a));
        ray(b.half * .9f, rgb(0xfff3d8));
    }
    fallen(r);
    struct Lit { // Struck foes are lit once more in one additive batch.
        std::string key;
        Vector2 at;
        float tall;
        int frame;
        bool flip;
        const Enemy *lord; // Drawn from its own sheet.
        float squash;
    };
    std::vector<Lit> struck, frenzied;
    for (auto &e : r.enemies) {
        bool big = e.kind == Kind::Boss;
        if ((r.dragon.outside && e.kind==Kind::Boss) || e.veil > 0 || helper(r, e, t)) continue;
        if (e.ward) {
            if (const Enemy *lord = r.boss())
                DrawLineEx({e.x, e.y - 30}, {lord->x, lord->y}, 3 + std::sin(t * 9), Fade(rgb(0xe58aff), .55f));
            DrawCircleGradient(int(e.x), int(e.y), 62, Fade(rgb(0xc27bff), .55f), Fade(rgb(0xc27bff), 0));
        }
        auto key = foeKey(r, e);
        float h = foeHeight(r, e);
        const bool cast = drawn(key); // Cut to the drawing, feet at the edge.
        const bool acts = staged(key); // Has a sheet of poses.
        // A boss towers over its unchanged hit circle.
        float y = std::round(acts ? e.y + std::min(84.f, h * .36f) - h / 2 : e.y - (big ? h * .14f : 0)), squash = 1;
        if (cast && r.escort(e) != Trait::None) y = std::round(e.y + 35 - h / 2); // Its poses differ in height, its feet do not.
        if (e.hop > 0) y -= std::round((big ? 120.f : 46.f) * std::sin(PI * (1 - e.hop / e.hopSpan)));
        if (big && !acts && has(key + "c") && (e.tell > 0 || e.cast > 0 || e.guard > 0)) { // The pose while he calls an attack.
            const float feet = y + h / 2;
            key += "c";
            h = std::round(bossZoom(*this, key) * size(key).y);
            y = std::round(feet - h / 2);
        }
        if (cast && e.age < .4f) { // It rises out of a glowing seal.
            const float k = std::max(0.f, e.age / .4f), low = y + h * .5f - 3, wide = e.radius * (1.9f - .7f * k);
            DrawEllipse(int(e.x), int(low), wide, wide * .36f, Fade(rgb(0xff4a62), .5f * (1 - k)));
            DrawEllipse(int(e.x), int(low), wide * .6f, wide * .22f, Fade(rgb(0xffd9a0), .8f * (1 - k)));
            DrawRectangleGradientV(int(e.x - wide * .5f), int(low - h * 1.1f), int(wide), int(h * 1.1f), Fade(rgb(0xff4a62), 0), Fade(rgb(0xff8a6a), .5f * (1 - k)));
            squash = .35f + .65f * k;
            h = std::round(h * squash);
            y = low + 3 - h / 2;
        }
        const float girth = cast ? std::min(big ? 88.f : 60.f, size(key).x / size(key).y * h * .36f)
                                 : std::min(h * .43f, e.radius * 1.25f);
        if (e.role != Enemy::Decoy && e.hop <= 0) // A copy has no shadow.
            DrawEllipse(int(e.x), int(y + (cast ? h * .5f - 3 : h * .39f)), girth, cast ? girth * .3f : h * .14f, Fade(BLACK, .35f));
        const Color tint = e.role ? Fade(rgb(0xc9a6ff), e.role == Enemy::Decoy ? .8f : 1.f) : e.flash > 0 && !cast ? rgb(0xff957c) : r.raging(e) ? rgb(0xff7468) : e.chill > 0 ? rgb(0x8ccfff) : WHITE;
        if (acts) lord(key, r, e, {e.x, y + h / 2}, 2, squash, tint);
        else draw(key, {e.x, y}, h, int(e.age * 9) + e.id, e.faceLeft, tint);
        if (big) mood(e, acts ? y + h * .1f : y, acts ? std::min(h * .8f, 280.f) : h, t);
        if (e.flash > 0 && cast) struck.push_back({key, {e.x, y}, h, int(e.age * 9) + e.id, e.faceLeft, acts ? &e : nullptr, squash});
        if (r.raging(e) && cast) frenzied.push_back({key, {e.x, y}, h, int(e.age * 9) + e.id, e.faceLeft, nullptr, squash});
        escortMarks(r, e, t);
        if (e.chill > 0) // Ice clings to the feet.
            for (int k = -1; k <= 1; ++k) {
                const float x = std::round(e.x + k * h * .2f), foot = std::round(y + h * .42f);
                const float tall = std::round(h * (k ? .13f : .19f));
                DrawTriangle({x, foot - tall - 2}, {x - 6, foot + 1}, {x + 6, foot + 1}, rgb(0x2f66b8));
                DrawTriangle({x, foot - tall}, {x - 4, foot}, {x + 4, foot}, rgb(0xc9f4ff));
            }
        if (e.burn > 0)
            for (int k = 0; k < (big ? 5 : 2); ++k)
                draw("flame", {e.x + (k - (big ? 2.f : .5f)) * h * .24f, e.y + h * (k % 2 ? .02f : .2f)},
                     big ? 32.f : 20.f, int(t * 10) + k + e.id, k % 2, Fade(WHITE, .9f));
        if (big && r.shielded(e))
            for (int k = 0; k < 2; ++k)
                DrawRing({e.x, y}, h * .56f + 5 * k, h * .56f + 3 + 5 * k, t * 90 * (k ? -1 : 1), t * 90 * (k ? -1 : 1) + 290, 48,
                         Fade(e.shift > 0 ? rgb(0xffe07a) : rgb(0xe58aff), .85f));
        if (e.lure > 0) { // A small shield over those a shield bearer drew.
            const int x = int(e.x), top = int(y - h * .56f) - 12;
            DrawRectangle(x - 6, top - 1, 12, 9, rgb(0x17162b));
            DrawRectangle(x - 4, top + 8, 8, 3, rgb(0x17162b));
            DrawRectangle(x - 4, top + 1, 8, 6, rgb(0x76ecff));
            DrawRectangle(x - 2, top + 7, 4, 2, rgb(0x76ecff));
        }
        if (e.daze > 0 || (!big && e.tired > 0)) // Stars circle over a stunned head.
            for (int k = 0; k < 3; ++k) {
                const float turn = t * 6 + k * 2 * PI / 3;
                const int x = int(e.x + h * .3f * std::cos(turn)), top = int(y - h * .56f + h * .08f * std::sin(turn));
                const int s = big ? 3 : 2;
                DrawRectangle(x - 2 * s, top - s, 4 * s, 2 * s, rgb(0x17162b));
                DrawRectangle(x - s, top - 2 * s, 2 * s, 4 * s, rgb(0x17162b));
                DrawRectangle(x - s, top - s, 2 * s, 2 * s, k ? rgb(0xffe07a) : WHITE);
            }
        if (!big && !e.role && e.hp < e.maxHp) {
            DrawRectangle(int(e.x) - 12, int(e.y - h * .6f), 24, 4, rgb(0x35181c));
            DrawRectangle(int(e.x) - 11, int(e.y - h * .6f) + 1, int(22 * e.hp / e.maxHp), 2,
                          rgb(0xff9075));
        }
    }
    if (!struck.empty() || !frenzied.empty()) {
        BeginBlendMode(BLEND_ADDITIVE);
        for (auto &s : frenzied) // Blood-red all over, dark coats too.
            draw(s.key, s.at, s.tall, s.frame, s.flip, rgb(0xb01408));
        for (auto &s : struck)
            if (s.lord) lord(s.key, r, *s.lord, {s.at.x, s.at.y + s.tall / 2}, 2, s.squash, Fade(rgb(0xffe0d0), .55f));
            else draw(s.key, s.at, s.tall, s.frame, s.flip, rgb(0xffe0d0));
        EndBlendMode();
    }
    for (const auto &a : r.allies)
        if (a.card==Drummer) {
            // Only a breath of light: it is always there, so it must not draw the eye.
            const float reach = Ally::drumRange(a.star);
            DrawRing({a.x,a.y},reach-2,reach,0,360,72,Fade(rgb(0xffb266),.13f+.03f*std::sin(t*2)));
        }
    for (const auto &a : r.allies)
        if (a.taunt>0) { // The call runs inward once, then only the foes it holds are marked.
            const float k = std::min(1.f,(2.6f+.4f*a.star-a.taunt)/.45f);
            if (k<1) DrawRing({a.x,a.y},std::max(0.f,Ally::callRange*(1-k)),Ally::callRange*(1-k)+4,0,360,64,Fade(rgb(0x76ecff),.45f*(1-k*.5f)));
            DrawRing({a.x,a.y},30,32,0,360,36,Fade(rgb(0x76ecff),.4f));
        }
    for (const auto &s : r.shells) {
        float k=std::clamp(s.age/.76f,0.f,1.f);
        draw("sight",{s.to.x,s.to.y},2*s.radius,int(t*8));
        draw("shell",{s.from.x+(s.to.x-s.from.x)*k,s.from.y+(s.to.y-s.from.y)*k-620*k*(1-k)},44,int(t*14));
    }
    seaSpray(r,t);
    // Soldiers lower on the screen stand in front.
    std::vector<const Ally *> line;
    for (auto &a : r.allies)
        line.push_back(&a);
    std::stable_sort(line.begin(), line.end(), [](const Ally *a, const Ally *b) { return a->y < b->y; });
    for (const Ally *soldier : line) {
        const Ally &a = *soldier;
        static const std::array metal{rgb(0xd08a56), rgb(0xc9d5ea), rgb(0xffcc67), rgb(0x9df3ea)};
        const bool evo = a.evolved();
        const Color rank = metal[a.star - 1];
        DrawEllipse(int(a.x), int(a.y + 14), evo ? 17 : 14, 5, Fade(rank, .7f));
        for (int i = 0; i < a.star; ++i) {
            const int px = int(a.x) - a.star * 4 + i * 8 + 1, py = int(a.y) + 23;
            DrawRectangle(px - 1, py - 1, 7, 7, rgb(0x100f1f));
            DrawRectangle(px, py, 5, 5, rank);
        }
        const std::string key = (evo ? "evo" : "ally") + std::to_string(a.card);
        const float tall = sheeted(0) ? troopTall : evo ? 34.f : 30.f; // Feet stay on the ring.
        draw(key, {a.x, a.y + 17 - tall / 2 + (a.moving ? 0.f : float(int(t * 2.5f + a.x) % 2))}, tall,
             a.action>0 ? 8+std::clamp(int((.36f-a.action)*16),0,5) :
             a.card==Shieldman && a.guard>0 ? 14 : a.moving ? (int(t*11)+a.card)%8 : 0,a.faceLeft);
        if (a.action>0 && a.card>=Shieldman && a.card!=Mortar && a.card!=Drummer) {
            const float reach = a.card==Lancer ? 129+22.f*a.star : a.card==Smith ? 76+14.f*a.star : 76;
            const auto &swipe = images.find("move"+std::to_string(a.card));
            if (swipe!=images.end()) {
                const auto tex=swipe->second.tex;
                const float side=float(tex.height);
                DrawTexturePro(tex,{side*std::clamp(int((.36f-a.action)*16),0,5),0,side,side},
                               {a.x,a.y,2*reach,2*reach},{reach,reach},a.facing*RAD2DEG,WHITE);
            }
        }
        if (a.card == 5 && evo && a.guard > .75f)
            DrawRing({a.x, a.y}, 18, 21, 0, 360, 24, Fade(SKYBLUE, (a.guard - .75f) * 4));
    }
    sunSky(r,t,false);
    slimeSky(r,t,false);
    dragonSky(r,t);
    scorpionSky(r,t); // Keep the hero above sand, claws, needles and warning lines.
    DrawCircleGradient(int(p.x), int(p.y), 45, Fade(GOLD, .36f), BLANK);
    if (r.hero == 5) // The count glows as his power grows.
        DrawCircleGradient(int(p.x), int(p.y), 58, Fade(rgb(0xff2447), .6f * (1 - p.hp / p.maxHp)), BLANK);
    const auto *lord=r.boss();
    const bool scythe=lord && r.bossOf(*lord).style==Style::Scythe;
    DrawEllipse(int(p.x), int(p.y + 18), 21, 7, rgb(0xf6c859));
    if (scythe) bossSky(r,t);
    DrawEllipse(int(p.x), int(p.y + 18), 18, 5, rgb(0x624737));
    const bool blink = p.invulnerable > 0 && r.evolveTime <= 0 && int(t * 14) % 2;
    const int row = p.swing > 0 ? 2 : p.moving ? 1 : 0;
    const int frame = row == 2   ? std::clamp(int((.24f - p.swing) * 25), 0, 5)
                      : row == 1 ? int(t * 12) % 8
                                 : int(t * 6) % 6;
    const float zoom = sheeted(r.hero) ? heroZoom : 2, sink = 10 * (2 - zoom); // The feet keep their place on the ring.
    for (auto &g : fx.trail())
        figure(r.hero, look(r), r.evolved(Run::heroCard(r.hero)), {g.x, g.y + sink}, zoom, 1, 2, g.flip, Fade(Fx::glowOf(r.hero), .55f * g.life / g.span));
    aura(r, t);
    const bool gilded = r.evolved(Run::heroCard(r.hero));
    figure(r.hero, look(r), gilded, {p.x, p.y + sink}, zoom, row, frame, p.aimX < 0, Fade(WHITE, blink ? .62f : 1.f));
    adorn(r.progress.style, {p.x, p.y + sink}, zoom, t, headroom(r.hero, look(r), gilded));
    if (p.dash > 0) DrawRing({p.x, p.y}, 26, 29, 0, 360, 40, SKYBLUE);
    fx.blades(r);
    fx.beams(r);
    for (auto &s : r.shots) {
        if (s.needle || s.soul || shapeShot(r, s, t)) continue;
        if (!s.hostile && s.card >= 0) {
            Shot look = s;
            if (look.card >= 14) look.card = Run::ownerOf(s.card) == 6 ? s.card : Run::heroCard(r.hero); // The mirror and hero skills copy the hero's weapon.
            shot(look, t);
            continue;
        }
        if (s.hostile && fx.styled(s.style)) continue; // After the hero's own.
        if (s.hostile && r.bossRoom() && has("orb")) { // Red with a white rim, so that it stands out on every floor.
            const float wide = std::clamp(s.radius * 3.5f, 35.f, 64.f);
            DrawCircleGradient(int(s.x), int(s.y), wide * .82f, {225, 38, 59, 132}, BLANK);
            draw("orb", {s.x, s.y}, wide, 0, false);
            continue;
        }
        if (s.hostile && fx.ready()) {
            fx.missile(s, (r.progress.stage - 1) % 3, t);
            continue;
        }
        Color c = s.hostile ? rgb(0xff532e) : rgb(0x6cf9ff);
        DrawLineEx({s.x - s.vx * .025f, s.y - s.vy * .025f}, {s.x, s.y}, s.radius * .85f, Fade(c, .74f));
        DrawCircleGradient(int(s.x), int(s.y), s.radius * 2.4f, c, BLANK);
        if (s.hostile) draw("fireball", {s.x, s.y}, s.radius * 1.9f, int(t * 12), s.vx < 0);
        DrawCircleV({s.x, s.y}, s.radius * .65f, s.hostile ? YELLOW : WHITE);
    }
    fx.thrown(r, t);
    for (auto &e : r.effects) {
        float a = std::clamp(e.remaining / e.duration, 0.f, 1.f);
        if (e.radius > 32)
            DrawRing({e.x, e.y}, e.radius * (1 - a), e.radius * (1 - a) + 4, 0, 360, 56,
                     Fade(fx.styled(e.style) ? Fx::styleTone(e.style, 1) : e.hostile ? ORANGE : SKYBLUE, a));
        else if (!fx.ready())
            draw("impact", {e.x, e.y}, e.radius * 2, int((1 - a) * 6), false, Fade(WHITE, a));
    }
    fx.air(r);
    sunSky(r,t,true);
    slimeSky(r,t,true);
    if (!scythe) bossSky(r, t);
    numbers();
}
} // namespace arena
