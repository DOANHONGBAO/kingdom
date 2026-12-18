#include "core/Session.hpp"
#include <algorithm>
#include <cmath>
#include <random>

namespace kingdom {
namespace {
void sprite(Texture2D tex, Vector2 p, float size, Color color = WHITE) {
    DrawTexturePro(tex, {0, 0, float(tex.width), float(tex.height)},
                   {std::round(p.x - size / 2), std::round(p.y - size / 2), size, size}, {}, 0, color);
}
void bar(Vector2 p, float ratio, Color c, int w) {
    int x = int(p.x) - w / 2, y = int(p.y);
    DrawRectangle(x - 1, y - 1, w + 2, 5, rgb(0x13162a));
    DrawRectangle(x, y, int(w * ratio), 3, c);
}
int hash(int x, int y) {
    unsigned h = unsigned(x) * 374761393u + unsigned(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return int((h ^ (h >> 16)) & 0xffff);
}
float noise(int x, int y, int scale) {
    int i = x / scale, j = y / scale;
    float a = float(x % scale) / scale, b = float(y % scale) / scale;
    auto sample = [](int i, int j) { return hash(i, j) / 65535.f; };
    return std::lerp(std::lerp(sample(i, j), sample(i + 1, j), a),
                     std::lerp(sample(i, j + 1), sample(i + 1, j + 1), a), b);
}
// Generate a static, two-screen-pixel ground layer. The route and shore use the actual grid.
Texture2D groundLayer(const World &w, const std::vector<Cell> &road) {
    constexpr int px = 16;
    Image layer = GenImageColor(w.width * px, w.height * px, BLACK);
    std::vector<bool> trail(w.width * w.height);
    for (auto c : road)
        trail[c.x + w.width * c.y] = true;
    for (int y = 0; y < layer.height; ++y)
        for (int x = 0; x < layer.width; ++x) {
            Cell c{x / px, y / px};
            float n = .46f * noise(x, y, 36) + .32f * noise(x, y, 11) + .16f * noise(x, y, 4) +
                      .06f * noise(x, y, 1);
            int h = hash(x, y);
            float water = 500, track = 500;
            for (int j = c.y - 1; j <= c.y + 1; ++j)
                for (int i = c.x - 1; i <= c.x + 1; ++i) {
                    if (!w.inside({i, j})) continue;
                    float dx = std::abs(x - i * px - 7.5f), dy = std::abs(y - j * px - 7.5f);
                    if (w.terrain({i, j}) != Terrain::Lake) {
                        // Distance to the nearest dry tile keeps the inside of each lake continuous.
                        water =
                            std::min(water, std::hypot(std::max(0.f, dx - 8), std::max(0.f, dy - 8)));
                    }
                    if (trail[i + w.width * j]) {
                        track = std::min(track, std::hypot(dx, dy));
                        if (i + 1 < w.width && trail[i + 1 + w.width * j] && x >= i * px + 8 &&
                            x < (i + 1) * px + 8)
                            track = std::min(track, dy);
                        if (j + 1 < w.height && trail[i + w.width * (j + 1)] && y >= j * px + 8 &&
                            y < (j + 1) * px + 8)
                            track = std::min(track, dx);
                    }
                }
            int v = std::clamp(int(n * 7), 0, 6);
            unsigned color =
                std::array{0x345348, 0x3b614b, 0x446e4c, 0x52794e, 0x5b8250, 0x6c8e51, 0x77964d}[v];
            if (h % 41 == 0) color = 0x819c51;
            if (h % 59 == 0) color = 0x324f43;
            if (h % 277 == 0) color = 0xf2bc63;
            if (w.terrain(c) == Terrain::Forest) color = v < 3 ? 0x204339 : 0x31573e;
            if (w.terrain(c) == Terrain::Mountain) color = v < 3 ? 0x383748 : 0x484958;
            if (w.forbidden(c)) color = v < 3 ? 0x482a45 : 0x593149;
            track += (noise(x, y, 6) - .5f) * 3;
            if (track < 6.8f && w.terrain(c) == Terrain::Plains)
                color = track > 5.6 ? 0x796043 : h % 15 == 0 ? 0xc89963 : v < 3 ? 0x9c734e : 0xb38a59;
            float depth = water + (noise(x, y, 6) - .5f) * 3;
            if (w.terrain(c) == Terrain::Lake)
                color = depth < .8f    ? 0x796344
                        : depth < 1.9f ? 0x77cccc
                        : depth < 4    ? 0x388ea2
                        : depth < 7    ? 0x216986
                        : v < 3        ? 0x164566
                                       : 0x20587d;
            ImageDrawPixel(&layer, x, y, rgb(color));
        }
    for (int y = 2; y < layer.height - 3; ++y)
        for (int x = 2; x < layer.width - 3; ++x) {
            if (hash(x, y) % 79 || w.terrain({x / px, y / px}) != Terrain::Plains ||
                w.forbidden({x / px, y / px}))
                continue;
            auto col = GetImageColor(layer, x, y);
            if (col.g <= col.r || col.b > col.g) continue;
            ImageDrawLine(&layer, x - 1, y, x + 1, y, rgb(0x365740));
            ImageDrawPixel(&layer, x - 1, y - 1, rgb(0x9aaa50));
            ImageDrawPixel(&layer, x + 1, y - 2, rgb(0x86a250));
        }
    Texture2D texture = LoadTextureFromImage(layer);
    UnloadImage(layer);
    return texture;
}
} // namespace
Battlefield::Battlefield(const World &w, AssetManager &assets) : assets(assets) {
    road = w.path(w.spawn, {w.keep.x + 1, w.keep.y}, true);
    road.insert(road.begin(), w.spawn);
    ground = groundLayer(w, road);
    Image img = GenImageColor(w.width, w.height, BLANK);
    fog = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(fog, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(fog, TEXTURE_WRAP_CLAMP);
    shade.resize(w.width * w.height);
}
Battlefield::~Battlefield() {
    UnloadTexture(fog);
    UnloadTexture(ground);
}
void Battlefield::draw(const Session &s, float scale, Vector2 offset) {
    auto &g = s.game;
    auto &w = g.world;
    float t = s.elapsed;
    BeginScissorMode(int(offset.x + field.x * scale), int(offset.y + field.y * scale),
                     int(field.width * scale), int(field.height * scale));
    Camera2D view = s.camera;
    view.zoom *= scale;
    view.offset = {offset.x + view.offset.x * scale, offset.y + view.offset.y * scale};
    BeginMode2D(view);
    DrawTextureEx(ground, {0, 0}, 0, 2, WHITE);
    constexpr std::array tileKeys{"tile.plains", "tile.forest", "tile.lake", "tile.mountain"};
    std::array<Texture2D, 4> overrides{};
    for (size_t k = 0; k < tileKeys.size(); ++k) {
        auto tex = assets.get(tileKeys[k]);
        if (!assets.isFallback(tileKeys[k])) overrides[k] = tex;
    }
    for (int y = 0; y < w.height; ++y)
        for (int x = 0; x < w.width; ++x) {
            auto tex = overrides[int(w.terrain({x, y}))];
            if (tex.id) sprite(tex, center({x, y}), tile);
        }
    auto cliff = assets.get("tile.mountain.cliff"), pine = assets.get("tile.forest.canopy");
    for (int y = 0; y < w.height; ++y)
        for (int x = 0; x < w.width; ++x) {
            Cell c{x, y};
            Vector2 p = center(c);
            int h = hash(x, y);
            bool visible = g.seen(c);
            shade[x + w.width * y] = Fade(rgb(0x10162e), visible ? 0.f : (s.occlusion ? .86f : .46f));
            if (w.terrain(c) == Terrain::Mountain) {
                sprite(cliff, {p.x + float(h % 7) - 3, p.y - 4}, 44 + h % 11,
                       ColorTint(WHITE, h % 2 ? rgb(0xefebff) : rgb(0xb3b4cf)));
            } else if (w.terrain(c) == Terrain::Forest) {
                bool near = std::ranges::any_of(g.units, [&](const Unit &u) {
                    return !u.enemy && std::abs(u.x - x - .5f) < 1.1f && std::abs(u.y - y - .5f) < 1.4f;
                });
                auto tint = Fade(h % 3 ? WHITE : rgb(0xb0d4df), near ? .35f : 1);
                sprite(pine, {p.x + float(h % 5) - 2, p.y - 4}, 40 + h % 9, tint);
            } else if (w.terrain(c) == Terrain::Lake) {
                for (int i = 0; i < 3; ++i) {
                    float pulse = .5f + .5f * std::sin(t * 2 + x + h * i);
                    DrawRectangle(int(p.x) - 9 + int(5 * pulse) + (h * i) % 11, int(p.y) - 8 + 8 * i,
                                  4 + int(7 * pulse), 2, Fade(rgb(0x9de7da), pulse * .75f));
                }
            }
        }
    for (const auto &cover : w.covers)
        sprite(assets.get("cover." + cover.kind), center(cover.cell), 32);
    UpdateTexture(fog, shade.data());
    DrawTextureEx(fog, {0, 0}, 0, tile, WHITE);
    for (int y = 0; y < w.height; ++y)
        for (int x = 0; x < w.width; ++x)
            if (w.forbidden({x, y})) {
                int l = x * 32, b = y * 32;
                Color barrier = rgb(0xf06a71);
                for (int k = 0; k < 32; k += 8) {
                    if (!w.forbidden({x - 1, y})) DrawRectangle(l, b + k, 3, 5, barrier);
                    if (!w.forbidden({x + 1, y})) DrawRectangle(l + 29, b + k, 3, 5, barrier);
                    if (!w.forbidden({x, y - 1})) DrawRectangle(l + k, b, 5, 3, barrier);
                    if (!w.forbidden({x, y + 1})) DrawRectangle(l + k, b + 29, 5, 3, barrier);
                }
            }
    if (g.wave < g.maxWaves)
        for (size_t i = 1; i < road.size() && i <= 5; ++i) {
            auto a = center(road[i - 1]), b = center(road[i]);
            float dx = (b.x - a.x) / 4, dy = (b.y - a.y) / 4;
            Color tint = Fade(rgb(0xffaf80), .7f + .3f * std::cos(t * 3 - i));
            DrawLineEx({b.x - dx - dy, b.y - dy + dx}, b, 3, tint);
            DrawLineEx({b.x - dx + dy, b.y - dy - dx}, b, 3, tint);
        }
    for (Cell c : w.mines) {
        auto p = center(c);
        DrawCircleGradient(int(p.x), int(p.y), 35, Fade(rgb(0xffbd50), .48f), BLANK);
        sprite(assets.get("node.mine"), p, 38);
        float pulse = std::sin(t * 3 + c.x);
        DrawPoly({p.x, p.y - 21 + 2 * pulse}, 4, 5, 0, rgb(0xffcf5c));
        DrawPoly({p.x, p.y - 21 + 2 * pulse}, 4, 2, 0, WHITE);
    }
    Vector2 portal = center(w.portal), keep = center(w.keep);
    DrawCircleGradient(int(portal.x), int(portal.y), 86, Fade(rgb(0xe63656), .7f), BLANK);
    sprite(assets.get("building.portal"), portal, 116);
    for (int i = 0; i < 18; ++i) {
        float v = std::fmod(t * .45f + i * .31f, 1.f);
        DrawRectangle(int(portal.x) + hash(i, 11) % 104 - 52, int(portal.y + 34 - 95 * v), 3, 3,
                      Fade(rgb(0xff955f), 1 - v));
    }
    DrawEllipse(int(keep.x), int(keep.y + 20), 54, 18, Fade(BLACK, .5f));
    sprite(assets.get("building.keep"), {keep.x, keep.y - 18}, 108);
    bar({keep.x, keep.y - 74}, g.keepHp / g.keepMax, rgb(0x6fdb98), 76);
    if (CheckCollisionPointRec(s.mouse, field)) {
        Cell c{int(s.cursor.x / tile), int(s.cursor.y / tile)};
        if (w.inside(c))
            DrawRectangleLinesEx({c.x * tile, c.y * tile, tile, tile}, 2,
                                 Fade(w.passable(c) ? WHITE : RED, .55f));
    }
    for (int id : s.selected)
        if (auto u = g.find(id)) {
            Vector2 p = pos(*u);
            float radius = tile * (u->order == Order::Gather ? u->xGather : u->xAttack);
            Color c = rgb(u->order == Order::Gather ? 0xffc767 : 0x89e7ff);
            DrawCircleV(p, radius, Fade(c, .08f / std::sqrt(float(s.selected.size()))));
            DrawRing(p, radius - 1.4f, radius, 0, 360, 96, Fade(c, s.selected.size() > 1 ? .25f : .7f));
            if (s.rays) {
                Cell target{int(s.cursor.x / tile), int(s.cursor.y / tile)};
                DrawLineEx(p, center(target), 2, w.visible(u->cell(), target, u->xAttack) ? GREEN : RED);
            }
        }
    std::vector<int> occupants(w.width * w.height);
    for (const auto &u : g.units)
        if (!u.enemy) ++occupants[u.cell().y * w.width + u.cell().x];
    for (auto &u : g.units) {
        if (u.enemy && !g.seen(u) && !s.occlusion) continue;
        auto p = pos(u);
        if (s.paths || s.selectedId(u.id)) {
            Vector2 last = p;
            for (Cell c : u.path) {
                auto next = center(c);
                DrawLineEx(last, next, 2, Fade(u.enemy ? RED : SKYBLUE, .66f));
                last = next;
            }
        }
        DrawEllipse(int(p.x), int(p.y) + 10, 13, 6, Fade(BLACK, .48f));
        if (s.selectedId(u.id)) DrawRing({p.x, p.y + 3}, 16, 18, 0, 360, 40, rgb(0xffd278));
        float bob = u.path.empty() ? 0 : std::round(std::sin(t * 16 + u.id) * 2);
        sprite(assets.get((u.enemy ? "monster." : "unit.") + u.kind), {p.x, p.y - 4 + bob}, 34,
               u.cooldown > u.period - .10f ? rgb(0xffc878) : WHITE);
        bar({p.x, p.y - 23}, u.hp / u.maxHp, rgb(u.enemy ? 0xff6361 : 0x63ddc5), 23);
        if (u.retaliating || u.reveal > 0) {
            DrawCircle(int(p.x), int(p.y - 34), 8, rgb(0xb23345));
            DrawText("!", int(p.x) - 2, int(p.y) - 41, 16, WHITE);
        } else if (!u.enemy && w.terrain(u.cell()) == Terrain::Forest) {
            DrawEllipseLines(int(p.x), int(p.y - 33), 7, 4, WHITE);
            DrawLineEx({p.x - 6, p.y - 27}, {p.x + 6, p.y - 39}, 2, WHITE);
        }
        if (!u.enemy && u.order != Order::Attack && !u.retaliating) {
            Color accent = u.order == Order::Wait ? SKYBLUE : u.mining ? GOLD : GRAY;
            DrawCircle(int(p.x + 13), int(p.y + 10), 7, rgb(0x141929));
            DrawText(u.order == Order::Wait ? "Z" : "C", int(p.x + 10), int(p.y + 6), 10, accent);
            if (u.mining)
                DrawRectangle(int(p.x) + 10, int(p.y) - int(std::fmod(t * 28, 25.f)), 3, 3, GOLD);
        }
        int count = occupants[u.cell().y * w.width + u.cell().x];
        if (!u.enemy && count > 1) {
            DrawCircle(int(p.x) - 13, int(p.y) + 9, 8, rgb(0x111622));
            DrawText(TextFormat("%d", count), int(p.x) - (count < 10 ? 16 : 19), int(p.y) + 4, 10,
                     WHITE);
        }
        if (u.missileSpeed == 0 && u.cooldown > u.period - .15f) {
            auto *v = g.find(u.target);
            auto impact = v                                                              ? pos(*v)
                          : u.enemy && std::hypot(p.x - keep.x, p.y - keep.y) < tile * 2 ? keep
                                                                                         : p;
            float progress = (u.period - u.cooldown) / .15f;
            float dx = progress * 20 - 10;
            DrawLineEx({impact.x + dx - 5, impact.y - dx + 5}, {impact.x + dx + 5, impact.y - dx - 5}, 3,
                       Fade(u.enemy ? ORANGE : WHITE, 1 - progress));
        }
    }
    for (const auto &shot : g.shots) {
        auto p = Vector2{shot.x * tile, shot.y * tile};
        Color c = shot.enemy ? ORANGE : SKYBLUE;
        DrawCircleGradient(int(p.x), int(p.y), 10, c, BLANK);
        DrawCircleV(p, 3, WHITE);
    }
    if (s.markTime > 0) DrawCircleLinesV(s.marker, 10 + 25 * s.markTime, Fade(GOLD, s.markTime + .2f));
    if (s.dragging) {
        Rectangle r{std::min(s.drag.x, s.cursor.x), std::min(s.drag.y, s.cursor.y),
                    std::abs(s.drag.x - s.cursor.x), std::abs(s.drag.y - s.cursor.y)};
        DrawRectangleRec(r, Fade(SKYBLUE, .19f));
        DrawRectangleLinesEx(r, 1, SKYBLUE);
    }
    EndMode2D();
    EndScissorMode();
}
} // namespace kingdom
