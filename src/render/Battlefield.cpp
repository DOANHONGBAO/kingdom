#include "core/Session.hpp"
#include <algorithm>
#include <cmath>
#include "Sprites.hpp"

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
            float water = 0, track = 500;
            for (int j = c.y - 1; j <= c.y + 1; ++j)
                for (int i = c.x - 1; i <= c.x + 1; ++i) {
                    if (!w.inside({i, j})) continue;
                    float dx = std::abs(x - i * px - 7.5f), dy = std::abs(y - j * px - 7.5f);
                    // Blend the footprints of adjacent water tiles, preserving dry cell centers.
                    if (w.terrain({i, j}) == Terrain::Lake)
                        water += std::max(0.f, 16 - dx) * std::max(0.f, 16 - dy);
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
                std::array{0x74af5a, 0x8dbf55, 0x9bcb59, 0xa6d05c, 0xaed660, 0xb6db66, 0xc1df72}[v];
            if (h % 109 == 0) color = 0xc3e06a;
            if (h % 127 == 0) color = 0x89bd55;
            if (h % 277 == 0) color = 0xf2bc63;
            if (w.terrain(c) == Terrain::Forest) color = v < 3 ? 0x6aad54 : 0x7ab954;
            if (w.terrain(c) == Terrain::Mountain) color = v < 3 ? 0x719282 : 0x85a188;
            track += (noise(x, y, 6) - .5f) * 3;
            if (track < 6.8f && w.terrain(c) == Terrain::Plains)
                color = track > 5.6 ? 0xd29657 : h % 15 == 0 ? 0xffdf94 : v < 3 ? 0xebaf6a : 0xf7c579;
            if (water > 0) {
                const float depth = water / 256 + .13f * (noise(x, y, 7) - .5f) + .11f * (n - .5f);
                if (depth > .36f)
                    color = depth < .44f   ? 0xdfa456
                            : depth < .51f ? 0xffdc87
                            : depth < .56f ? 0xe2ffeb
                            : depth < .65f ? 0x77e8ce
                            : depth < .78f ? 0x43d4d6
                            : depth < .9f  ? 0x30bdcf
                            : v < 3        ? 0x3198d1
                            : v < 4        ? 0x31a4d4
                                           : 0x39aed4;
            }
            ImageDrawPixel(&layer, x, y, rgb(color));
        }
    for (int y = 2; y < layer.height - 3; ++y)
        for (int x = 2; x < layer.width - 3; ++x) {
            if (hash(x, y) % 79 || w.terrain({x / px, y / px}) != Terrain::Plains ||
                w.forbidden({x / px, y / px}))
                continue;
            auto col = GetImageColor(layer, x, y);
            if (col.g <= col.r || col.b > col.g) continue;
            ImageDrawLine(&layer, x - 1, y, x + 1, y, rgb(0x7eaf4d));
            ImageDrawPixel(&layer, x - 1, y - 1, rgb(0xd3ed76));
            ImageDrawPixel(&layer, x + 1, y - 2, rgb(0xe8f997));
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
    if (terrainLayer.id) UnloadRenderTexture(terrainLayer);
    UnloadTexture(fog);
    if (ground.id) UnloadTexture(ground);
}
void Battlefield::drawGround(const Game &g) {
    const auto &w = g.world;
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
    art::scenery(assets, g, 0, {0, 0, w.width * tile, w.height * tile}, true);
}
void Battlefield::draw(const Session &s, float scale, Vector2 offset) {
    auto &g = s.game;
    auto &w = g.world;
    float t = s.elapsed;
    // Render the static ground once. Canopies, water, visibility and units stay live.
    if (!terrainLayer.id && ground.id && w.width * tile <= 4096 && w.height * tile <= 4096) {
        terrainLayer = LoadRenderTexture(int(w.width * tile), int(w.height * tile));
        if (terrainLayer.id) {
            BeginTextureMode(terrainLayer);
            ClearBackground(BLANK);
            drawGround(g);
            EndTextureMode();
            UnloadTexture(ground);
            ground = {};
        }
    }
    BeginScissorMode(int(offset.x + field.x * scale), int(offset.y + field.y * scale),
                     int(field.width * scale), int(field.height * scale));
    Camera2D view = s.camera;
    view.zoom *= scale;
    view.offset = {offset.x + view.offset.x * scale, offset.y + view.offset.y * scale};
    BeginMode2D(view);
    if (terrainLayer.id) {
        DrawTextureRec(terrainLayer.texture,
                       {0, 0, float(terrainLayer.texture.width), -float(terrainLayer.texture.height)},
                       {}, WHITE);
    } else {
        drawGround(g);
    }
    art::scenery(assets, g, t, s.viewport(), false);
    std::fill(shade.begin(), shade.end(), Fade(rgb(0x334482), s.occlusion ? .86f : .21f));
    auto reveal = [&](Cell p, float range) {
        int radius = int(std::ceil(range));
        for (int y = std::max(0, p.y - radius); y <= std::min(w.height - 1, p.y + radius); ++y)
            for (int x = std::max(0, p.x - radius); x <= std::min(w.width - 1, p.x + radius); ++x)
                if (w.visible(p, {x, y}, range)) shade[x + y * w.width] = Fade(rgb(0x334482), 0);
    };
    reveal(w.keep, g.keepSight());
    for (const auto &u : g.units)
        if (!u.enemy && u.hp > 0) reveal(u.cell(), u.xAttack);
    for (const auto &cover : w.covers)
        sprite(assets.get("cover." + cover.kind), center(cover.cell), 32);
    UpdateTexture(fog, shade.data());
    DrawTextureEx(fog, {0, 0}, 0, tile, WHITE);
    // Low stone boundary with amethyst beacons instead of a solid exclusion overlay.
    for (int y = 0; y < w.height; ++y)
        for (int x = 0; x < w.width; ++x) {
            if (!w.forbidden({x, y})) continue;
            auto fence = [&](int left, int top, int dx, int dy) {
                for (int k = 0; k < 32; k += 8) {
                    int ax = left + k * dx, ay = top + k * dy;
                    DrawRectangle(ax - 2, ay - 2, dy ? 5 : 8, dy ? 8 : 5, rgb(0x534869));
                    DrawRectangle(ax - 1, ay - 2, dy ? 3 : 7, dy ? 7 : 3, rgb(0x978596));
                    DrawRectangle(ax - 1, ay - 2, dy ? 1 : 6, dy ? 6 : 1, rgb(0xf0ceac));
                }
                DrawRectangle(left - 4, top - 6, 9, 11, rgb(0x493759));
                DrawRectangle(left - 3, top - 4, 7, 6, rgb(0x99859f));
                DrawPoly({float(left), float(top - 6)}, 4, 5, 0, rgb(0x8145b9));
                DrawPoly({float(left), float(top - 7)}, 4, 2, 0, rgb(0xffccfe));
            };
            if (!w.forbidden({x - 1, y})) fence(x * 32 + 1, y * 32, 0, 1);
            if (!w.forbidden({x, y + 1})) fence(x * 32, (y + 1) * 32 - 3, 1, 0);
        }
    if (g.wave < g.maxWaves)
        for (size_t i = 1; i < road.size() && i <= 5; ++i) {
            auto a = center(road[i - 1]), b = center(road[i]);
            float dx = (b.x - a.x) / 4, dy = (b.y - a.y) / 4;
            Color tint = Fade(rgb(0xfff4ba), .7f + .3f * std::cos(t * 3 - i));
            DrawLineEx({b.x - dx - dy, b.y - dy + dx}, b, 3, tint);
            DrawLineEx({b.x - dx + dy, b.y - dy - dx}, b, 3, tint);
        }
    art::wildlife(assets, w, t);
    const bool overMap = CheckCollisionPointRec(s.mouse, field);
    const Cell pointed = s.pointedCell();
    for (const auto &[c, ore] : w.mines) {
        auto p = center(c);
        const bool hover = overMap && pointed == c;
        const Color glint = rgb(ore == Ore::Gold ? 0xffd14a : ore == Ore::Iron ? 0xffede0 : 0x63faff);
        const auto key = ore == Ore::Gold   ? "node.mine"
                         : ore == Ore::Iron ? "node.mine.iron"
                                            : "node.mine.diamond";
        auto mine = assets.optional(key);
        if (!mine.id) mine = assets.get("node.mine");
        DrawEllipse(int(p.x), int(p.y) + 4, 33, 11, hover ? glint : Fade(rgb(0x403443), .45f));
        sprite(mine, {p.x, p.y - 14}, 72);
        // The lantern stays warm while the ore catches the light in short bursts.
        DrawCircleGradient(int(p.x - 25), int(p.y - 13), 9,
                           Fade(rgb(0xffb331), .42f + .13f * std::sin(t * 6 + c.x)), BLANK);
        float phase = std::fmod(t * .82f + c.x * .31f, 1.f);
        float r = std::max(0.f, 1 - std::abs(phase - .5f) * 4) * 5;
        if (r > 0) {
            Vector2 v{p.x + 17, p.y - 8};
            DrawLineEx({v.x - r, v.y}, {v.x + r, v.y}, 1.5f, glint);
            DrawLineEx({v.x, v.y - r}, {v.x, v.y + r}, 1.5f, WHITE);
        }
    }
    Vector2 portal = center(w.portal), keep = center(w.keep);
    DrawCircleGradient(int(portal.x), int(portal.y), 80, Fade(rgb(0x9e63ed), .46f), BLANK);
    sprite(assets.get("building.portal"), portal, 144);
    for (int i = 0; i < 18; ++i) {
        float v = std::fmod(t * .45f + i * .31f, 1.f);
        DrawRectangle(int(portal.x) + hash(i, 11) % 104 - 52, int(portal.y + 34 - 95 * v), 3, 3,
                      Fade(rgb(0xffbdfd), 1 - v));
    }
    // The gate occupies the north-east corner of a level 5 x 4 stone courtyard.
    Vector2 yard{keep.x - 64, keep.y + 48};
    const int left = int(yard.x) - 80, top = int(yard.y) - 64;
    DrawRectangle(left - 4, top - 3, 168, 138, rgb(0x574051));
    DrawRectangle(left - 2, top - 2, 164, 132, rgb(0xecc789));
    DrawRectangle(left, top, 160, 128, rgb(0x756674));
    for (int j = 0; j < 16; j++)
        for (int i = 0; i < 10; i++) {
            int x = left + i * 16, y = top + j * 8;
            DrawRectangle(x, y, 15, 7, rgb(hash(i, j) % 3 ? 0xb5a399 : 0xcdb49b));
            DrawRectangle(x, y, 15, 1, rgb(0xead5ad));
        }
    DrawEllipse(int(yard.x), int(yard.y) + 32, 72, 23, Fade(BLACK, .34f));
    sprite(assets.get("building.keep"), {yard.x, yard.y - 8}, 152);
    bar({yard.x, yard.y - 87}, g.keepHp / g.keepMax, rgb(0x6fdb98), 76);
    art::draw(assets.optional("world.banner"), {float(int(t * 6) % 4 * 16), 0, 16, 16},
              {yard.x + 71, yard.y + 40}, 32, 32);
    if (overMap && !w.mineAt(pointed)) {
        Cell c = pointed;
        if (w.inside(c))
            DrawRectangleLinesEx({c.x * tile, c.y * tile, tile, tile}, 2,
                                 Fade(w.passable(c) ? WHITE : RED, .55f));
    }
    for (int id : s.selected)
        if (auto u = g.find(id)) {
            Vector2 p = pos(*u);
            float radius = tile * (u->order == Order::Gather ? u->xGather : u->xAttack);
            Color c = rgb(u->order == Order::Gather ? 0xffc767 : 0x1379a6);
            DrawCircleV(p, radius, Fade(c, .055f / std::sqrt(float(s.selected.size()))));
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
        DrawEllipse(int(p.x), int(p.y) + 8, 10, 4, Fade(BLACK, .48f));
        if (s.selectedId(u.id)) {
            DrawEllipse(int(p.x), int(p.y + 8), 12, 5, rgb(0x7d4c2b));
            DrawEllipse(int(p.x), int(p.y + 8), 11, 4, rgb(0xffe873));
            float y = p.y - 32 + std::round(2 * std::sin(t * 4));
            if (!u.retaliating && u.reveal <= 0 && w.terrain(u.cell()) != Terrain::Forest) {
                DrawTriangle({p.x - 7, y - 4}, {p.x, y + 4}, {p.x + 7, y - 4}, rgb(0x573e33));
                DrawTriangle({p.x - 5, y - 3}, {p.x, y + 2}, {p.x + 5, y - 3}, rgb(0xffec60));
            }
        }
        art::actor(assets, u, g, t);
        bar({p.x, p.y - 25}, u.hp / u.maxHp, rgb(u.enemy ? 0xff5854 : 0x69edfc), 17);
        if (u.retaliating || u.reveal > 0) {
            DrawCircle(int(p.x), int(p.y - 35), 8, rgb(0xb23345));
            DrawText("!", int(p.x) - 2, int(p.y) - 42, 16, WHITE);
        } else if (!u.enemy && w.terrain(u.cell()) == Terrain::Forest) {
            DrawEllipseLines(int(p.x), int(p.y - 34), 7, 4, rgb(0x244265));
            DrawLineEx({p.x - 6, p.y - 28}, {p.x + 6, p.y - 40}, 2, rgb(0x244265));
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
            if (assets.optional("anim." + u.kind).id && u.kind != "miner") continue;
            auto cut = assets.optional("fx.slash");
            if (cut.id)
                art::draw(cut, {float(32 * std::clamp(int(progress * 4), 0, 3)), 0, 32, 32}, impact, 36,
                          36, u.enemy ? rgb(0xff8c6c) : WHITE);
            else
                DrawLineEx({impact.x + dx - 5, impact.y - dx + 5},
                           {impact.x + dx + 5, impact.y - dx - 5}, 3, WHITE);
        }
    }
    for (const auto &shot : g.shots) {
        auto p = Vector2{shot.x * tile, shot.y * tile};
        Color c = shot.enemy ? ORANGE : SKYBLUE;
        DrawCircleGradient(int(p.x), int(p.y), 10, c, BLANK);
        auto arrow = assets.optional("fx.arrow");
        auto target = g.find(shot.target);
        if (!shot.enemy && target && arrow.id)
            art::draw(arrow, {0, 0, 13, 5}, p, 15, 6, WHITE,
                      RAD2DEG * std::atan2(target->y - shot.y, target->x - shot.x));
        else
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
