#include "Sprites.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace kingdom::art {
void draw(Texture2D texture, Rectangle source, Vector2 center, float width, float height, Color tint,
          float angle) {
    if (!texture.id) return;
    DrawTexturePro(texture, source, {std::round(center.x), std::round(center.y), width, height},
                   {width * .5f, height * .5f}, angle, tint);
}
void icon(Texture2D texture, Vector2 center, float size, float angle) {
    draw(texture, {0, 0, float(texture.width), float(texture.height)}, center, size, size, WHITE, angle);
}
namespace {
struct Clip {
    Texture2D sheet{};
    int cell = 0, attackFrames = 6;
    explicit Clip(AssetManager &assets, std::string_view kind) {
        sheet = assets.optional("anim." + std::string(kind));
        if (sheet.width == 384 && sheet.height == 144) cell = 48;
        if ((sheet.width == 900 && sheet.height == 700) || (sheet.width == 800 && sheet.height == 600))
            cell = 100;
        if (kind == "shaman") attackFrames = 7;
    }
    void paint(int row, int frame, Vector2 p, float scale, bool left) const {
        float side = cell * scale;
        // Retain the transparent margins for the weapon arcs and align feet across packs.
        float dy = cell == 100 ? 7 : 14;
        draw(sheet,
             {float(cell * frame), float(cell * row), left ? -float(cell) : float(cell), float(cell)},
             {p.x, p.y - dy * scale}, side, side);
    }
};
} // namespace
void portrait(AssetManager &assets, std::string_view kind, Vector2 p, float size, bool enemy) {
    Clip clip(assets, kind);
    if (clip.cell) {
        float scale = clip.cell == 48 ? size / 32.f : 2.f;
        clip.paint(0, 0,
                   {p.x + (kind == "grunt" ? 8.f : 0.f), p.y + (clip.cell == 48 ? 15.f : 9.f) * scale},
                   scale, enemy);
        return;
    }
    auto face = assets.optional("portrait." + std::string(kind));
    if (!face.id) face = assets.get((enemy ? "monster." : "unit.") + std::string(kind));
    icon(face, p, size);
}
void actor(AssetManager &assets, const Unit &u, const Game &game, float t) {

    auto baseKey = (u.enemy ? "monster." : "unit.") + u.kind;
    auto custom = assets.optional(baseKey);
    Vector2 p = pos(u);
    bool moving = !u.path.empty();
    Clip clip(assets, u.kind);
    if (!custom.id && clip.cell) {
        bool left = u.enemy;
        if (auto target = game.find(u.target))
            left = target->x < u.x;
        else if (moving)
            left = u.path.front().x + .5f < u.x;
        float elapsed = u.period - u.cooldown;
        if (u.mining) elapsed = std::fmod(t, .84f);
        bool attack = elapsed < .40f;
        int frame = attack
                        ? std::clamp(int(elapsed / .40f * clip.attackFrames), 0, clip.attackFrames - 1)
                    : moving ? int(t * 12 + u.id) % 8
                             : int(t * 7 + u.id) % 6;
        DrawEllipse(int(p.x), int(p.y + 8), 9, 3, u.enemy ? rgb(0xf75954) : rgb(0x229dd7));
        clip.paint(attack   ? 2
                   : moving ? 1
                            : 0,
                   frame, {p.x, p.y + 8}, clip.cell == 48 ? .875f : 1.375f, left);
        return;
    }
    auto sheet = assets.optional("actor." + u.kind);
    bool hitting = u.cooldown > u.period - .24f;
    bool working = u.mining && std::fmod(t, 1.f) < .32f;
    float progress = hitting ? (u.period - u.cooldown) / .24f : std::fmod(t, 1.f) / .32f;
    float swing = (hitting || working) ? std::sin(PI * progress) : 0;
    float hop =
        moving ? std::round(std::sin(t * 16 + u.id) * 1.2f) : std::round(.8f * std::sin(t * 3 + u.id));
    if (custom.id || sheet.width != 64 || sheet.height != 112) {
        icon(assets.get(baseKey), {p.x, p.y - 3 + hop}, 23);
        return;
    }
    Vector2 facing{0, 1};
    if (auto target = game.find(u.target))
        facing = {target->x - u.x, target->y - u.y};
    else if (moving)
        facing = {u.path.front().x + .5f - u.x, u.path.front().y + .5f - u.y};
    else if (u.enemy)
        facing = {-1, 0};
    int dir = std::abs(facing.x) > std::abs(facing.y) ? (facing.x < 0 ? 2 : 3) : (facing.y < 0 ? 1 : 0);
    int row = hitting || working ? 4 : moving ? int(t * 9 + u.id) % 4 : 0;
    float sign = dir == 2 ? -1.f : 1.f;
    p.y += hop - 4;
    DrawEllipse(int(p.x), int(p.y + 10), 10, 3, Fade(rgb(u.enemy ? 0xf75356 : 0x3ea2ed), .93f));
    draw(sheet, {16.f * dir, 16.f * row, 16, 16}, p, 22, 22);
    if (u.kind == "grunt") return;
    auto weapon = assets.optional("gear." + u.kind);
    if (!weapon.id) return;
    float angle = u.kind == "archer" ? -90.f : u.kind == "miner" ? 22.f : 12.f;
    angle += swing * 64;
    float scale = u.kind == "archer" ? 1.1f : 1.f;
    draw(weapon, {0, 0, sign * weapon.width, float(weapon.height)},
         {p.x + sign * (8 + 3 * swing), p.y + 4 + swing * 2}, std::round(weapon.width * scale),
         std::round(weapon.height * scale), WHITE, angle * sign);
}
namespace {
int seed(int x, int y) {
    unsigned h = unsigned(x) * 73856093u ^ unsigned(y) * 19349663u;
    h = (h ^ (h >> 16)) * 0x7feb352du;
    return int((h ^ (h >> 15)) % 997);
}
void shadow(Vector2 p, int width, int height) {
    DrawEllipse(int(p.x + 2), int(p.y + 11), width, height, Fade(rgb(0x385846), .35f));
}
} // namespace
void scenery(AssetManager &assets, const Game &game, float t, Rectangle visible, bool stationary) {
    auto &w = game.world;
    auto nature = assets.optional("world.trees"), peaks = assets.optional("world.peaks");
    auto flower = assets.optional("world.flowers");
    auto pine = assets.get("tile.forest.canopy"), cliff = assets.get("tile.mountain.cliff");
    bool forestSheet =
        nature.width == 384 && nature.height == 336 && assets.isFallback("tile.forest.canopy");
    bool rockSheet =
        peaks.width == 480 && peaks.height == 384 && assets.isFallback("tile.mountain.cliff");
    for (int y = std::max(0, int(visible.y / tile) - 1);
         y < std::min(w.height, int((visible.y + visible.height) / tile) + 4); ++y)
        for (int x = std::max(0, int(visible.x / tile) - 1);
             x < std::min(w.width, int((visible.x + visible.width) / tile) + 2); ++x) {
            Cell cell{x, y};
            auto p = center(cell);
            int h = seed(x, y);
            switch (w.terrain(cell)) {
            case Terrain::Forest: {
                bool near = !stationary && std::ranges::any_of(game.units, [&](auto &u) {
                    return !u.enemy && std::abs(u.x - x - .5f) < 1.1f && std::abs(u.y - y - .5f) < 1.4f;
                });
                p.x += h % 13 - 6;
                p.y += (h / 13) % 11 - 5;
                auto tint = Fade(WHITE, near ? .38f : 1);
                if (stationary) {
                    shadow(p, 18, 7);
                    break;
                }
                if (forestSheet) {
                    // Distribute blossom trees in small groves among deciduous trees.
                    int grove = seed(x / 4, y / 3) % 8;
                    int variant = (grove == 1 || grove == 5) ? 0 : grove == 6 ? 3 : 1;
                    if (h % 5 == 0) variant = 1;
                    float size = 43 + 2 * (h % 6);
                    if (h % 7 == 0)
                        draw(nature, {0, 0, 32, 32}, {p.x, p.y - 4}, 38, 38, tint);
                    else
                        draw(nature, {variant * 48.f, 288, 48, 48}, {p.x, p.y - 6}, size, size, tint);
                } else
                    draw(pine, {0, 0, float(pine.width), float(pine.height)}, {p.x, p.y - 4}, 44, 44,
                         tint);
                break;
            }
            case Terrain::Mountain: {
                if (!stationary) break;
                p.x += h % 13 - 6;
                p.y += (h / 13) % 9 - 4;
                float size = 50 + 2 * (h % 5);
                shadow(p, 20, 7);
                if (rockSheet) {
                    float elevation = 62 + 6 * (h % 7);
                    if (w.terrain({x, y - 1}) != Terrain::Mountain &&
                        w.terrain({x, y + 1}) == Terrain::Mountain)
                        elevation -= 12;
                    Vector2 base{p.x, p.y + 17 - elevation * .5f};
                    draw(peaks, {224, 224, 32, 32}, {base.x + 3, base.y + 4}, size + 2, elevation,
                         rgb(0x465065));
                    draw(peaks, {224, 224, 32, 32}, base, size, elevation,
                         h % 4 ? WHITE : rgb(0xcadfff));
                } else
                    icon(cliff, {p.x, p.y - 4}, size);
                break;
            }
            case Terrain::Lake: {
                if (stationary) break;
                if (h % 15 == 0) {
                    const float phase = std::fmod(t * .55f + h * .13f, 1.f);
                    DrawEllipseLines(int(p.x), int(p.y), 3 + phase * 8, 1 + phase * 3,
                                     Fade(rgb(0xb4ffff), .42f * (1 - phase)));
                }
                if (h % 4 == 0 && nature.id &&
                    (w.terrain({x - 1, y}) != Terrain::Lake || w.terrain({x, y + 1}) != Terrain::Lake))
                    draw(nature, {96, 160, 16, 16}, {p.x + 3, p.y}, 18, 18);
                if (h % 3) break;
                float pulse = .5f + .5f * std::sin(t * 2 + x + h);
                DrawRectangle(int(p.x) - 8 + int(5 * pulse), int(p.y) + h % 11 - 5, 4 + int(6 * pulse),
                              2, Fade(WHITE, pulse * .82f));
                break;
            }
            case Terrain::Plains:
                if (stationary) break;
                if (w.forbidden(cell) || w.inKeep(cell) || w.coverAt(cell) > 0 || w.mineAt(cell)) break;
                // Peaks extend above their cells in the cached layer.
                if (w.terrain({x, y + 1}) == Terrain::Mountain ||
                    w.terrain({x, y + 2}) == Terrain::Mountain)
                    break;
                if (h % 17 == 0 && flower.id)
                    draw(flower, {float((int(t * 3) + h) % 4 * 16), 0, 16, 16}, {p.x - 3, p.y + 5}, 14,
                         14);
                else if (h % 6 == 0 && nature.id)
                    draw(nature, {float((h % 4) * 16), 160, 16, 16}, {p.x + 4, p.y + 1}, 16, 16);
                break;
            }
        }
}
void wildlife(AssetManager &assets, const World &w, float t) {

    auto butterfly = assets.optional("world.butterfly");
    if (!butterfly.id) return;
    for (int i = 0; i < 5; ++i) {
        float phase = i * 3.1f + t * .81f;
        float x = w.width * tile * (.18f + i * .158f) + std::sin(phase) * 50;
        float y = w.height * tile * (.23f + (i * 3 % 5) * .125f) + std::cos(phase * 1.5f) * 23 +
                  std::sin(t * 3 + i) * 3;
        draw(butterfly, {std::cos(phase) > 0 ? 48.f : 32.f, 16.f * ((int(t * 9) + i) % 4), 16, 16},
             {x, y}, 16, 16);
    }
}
} // namespace kingdom::art
