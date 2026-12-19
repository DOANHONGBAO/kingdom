#include "Session.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#ifdef KINGDOM_DEV
#include <imgui.h>
#include <rlImGui.h>
#endif

namespace kingdom {
namespace {
Rectangle box(Vector2 a, Vector2 b) {
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::abs(a.x - b.x), std::abs(a.y - b.y)};
}
float distance(Vector2 a, Vector2 b) { return std::hypot(a.x - b.x, a.y - b.y); }
} // namespace
Session::Session(const std::filesystem::path &data) : game(data) {
    fit();
    camera.zoom = std::max(camera.zoom, 1.f);
    camera.target = {field.width / (2 * camera.zoom),
                     game.world.height * tile - field.height / (2 * camera.zoom)};
    if (!game.units.empty()) selected.push_back(game.units.front().id);
}
void Session::fit() {
    Vector2 half{game.world.width * tile / 2, game.world.height * tile / 2};
    camera = {{field.x + field.width / 2, field.y + field.height / 2},
              half,
              0,
              std::min(field.width / (2 * half.x), field.height / (2 * half.y))};
}
Rectangle Session::viewport() const {
    const float width = field.width / camera.zoom, height = field.height / camera.zoom;
    return {camera.target.x - width / 2, camera.target.y - height / 2, width, height};
}
bool Session::selectedId(int id) const { return std::ranges::find(selected, id) != selected.end(); }
void Session::notify(const char *text) {
    message = text;
    messageTime = 1.7f;
}
void Session::select(Vector2 from, Vector2 to, bool append) {
    int prior = selected.size() == 1 ? selected.front() : -1;
    if (!append) selected.clear();
    bool click = distance(from, to) < 6 / camera.zoom;
    int best = -1;
    float nearest = 17;
    std::vector<int> stack;
    for (const auto &u : game.units)
        if (!u.enemy && u.hp > 0) {
            auto p = pos(u);
            if (click) {
                float d = distance({p.x, p.y - 6}, to);
                if (d < nearest) {
                    nearest = d;
                    best = u.id;
                    stack.clear();
                }
                if (d == nearest && best != -1) stack.push_back(u.id);
            } else if (CheckCollisionPointRec(p, box(from, to)) && !selectedId(u.id))
                selected.push_back(u.id);
        }
    if (best != -1) {
        auto prev = std::ranges::find(stack, prior);
        if (!append && prev != stack.end() && ++prev != stack.end()) best = *prev;
        if (selectedId(best))
            std::erase(selected, best);
        else
            selected.push_back(best);
    }
}
void Session::order(Order next) {
    if (selected.empty()) notify("Chọn lính trước khi ra lệnh");
    for (int id : selected)
        game.command(id, next);
}
Cell Session::pointedCell() const {
    const Cell raw{int(std::floor(cursor.x / tile)), int(std::floor(cursor.y / tile))};
    if (!game.world.inside(raw)) return raw;
    for (const auto &mine : game.world.mines) {
        const auto p = center(mine.cell);
        // The mine artwork extends above its walkable anchor. Ignore its clear corners.
        const float dx = std::abs(cursor.x - p.x), dy = cursor.y - p.y;
        if (dx > 30 || dy < -46 || dy > 16 || (dy < -34 && dx > 19)) continue;
        for (const auto &u : game.units)
            if (u.enemy && u.hp > 0 && u.cell() == raw && game.seen(u)) return raw;
        return mine.cell;
    }
    return raw;
}
bool Session::issue(Cell c) {
    if (selected.empty()) {
        notify("Chọn lính trước khi ra lệnh");
        return false;
    }
    auto &w = game.world;
    if (!w.passable(c)) {
        notify(w.forbidden(c) ? "Vùng cấm của Thành Quái" : "Địa hình không thể đi qua");
        return false;
    }
    int target = -1;
    for (auto &u : game.units)
        if (u.enemy && u.hp > 0 && u.cell() == c && game.seen(u)) {
            target = u.id;
            break;
        }
    bool mine = w.mineAt(c) != nullptr;
    // Spread a group around the rally point without routing into the barrier.
    std::vector<Cell> free;
    if (!mine && target < 0) {
        for (int r = 0; r < std::max(w.width, w.height) && free.size() < selected.size(); ++r)
            for (int y = -r; y <= r; ++y)
                for (int x = -r; x <= r; ++x) {
                    if (std::max(std::abs(x), std::abs(y)) != r) continue;
                    Cell p{c.x + x, c.y + y};
                    if (w.passable(p) && (r == 0 || !w.path(c, p).empty())) free.push_back(p);
                }
    }
    int accepted = 0;
    for (int id : selected)
        if (auto *u = game.find(id)) {
            if (target != -1)
                accepted += game.command(id, Order::Attack, std::nullopt, target);
            else if (mine)
                accepted += game.command(id, Order::Gather, c);
            else if (!free.empty()) {
                auto closest = std::min_element(
                    free.begin(), free.begin() + std::min(free.size(), selected.size() - accepted),
                    [&](Cell a, Cell b) {
                        return distance(pos(*u), center(a)) < distance(pos(*u), center(b));
                    });
                if (game.command(id, u->order, *closest)) {
                    ++accepted;
                    free.erase(closest);
                }
            }
        }
    if (!accepted) {
        notify("Không có đường đến mục tiêu");
        return false;
    }
    marker = center(c);
    markTime = .75f;
    return true;
}
void Session::input(float dt) {
    if (IsKeyPressed(KEY_SPACE)) paused = !paused;
    if (IsKeyPressed(KEY_HOME)) fit();
    if (IsKeyPressed(KEY_TAB))
        select({0, 0}, {tile * game.world.width, tile * game.world.height}, false);
    if (IsKeyPressed(KEY_Z)) order(Order::Wait);
    if (IsKeyPressed(KEY_X)) order(Order::Attack);
    if (IsKeyPressed(KEY_C)) order(Order::Gather);
    for (int i = 1; i <= 3; ++i)
        if (IsKeyPressed(KEY_ZERO + i)) speed = i;
    bool hover = CheckCollisionPointRec(mouse, field);
    auto before = GetScreenToWorld2D(mouse, camera);
    float minimum =
        std::min(field.width / (tile * game.world.width), field.height / (tile * game.world.height));
    if (hover)
        camera.zoom = std::clamp(camera.zoom * std::pow(1.16f, GetMouseWheelMove()), minimum,
                                 std::max(3.f, minimum * 3));
    auto after = GetScreenToWorld2D(mouse, camera);
    if (!dragging && CheckCollisionPointRec(mouse, minimap) && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        camera.zoom = std::max(1.f, camera.zoom);
        camera.target = {(mouse.x - minimap.x) / minimap.width * game.world.width * tile,
                         (mouse.y - minimap.y) / minimap.height * game.world.height * tile};
    }
    Vector2 delta{};
    if (hover && IsMouseButtonDown(MOUSE_MIDDLE_BUTTON)) delta = GetMouseDelta();
    int dx = (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) - (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
    int dy = (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) - (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
    const float fullWidth = field.width / (game.world.width * tile);
    if ((dx || dy) && camera.zoom <= fullWidth) camera.zoom = std::max(fullWidth, .5f);
    float screenScale = std::min(GetScreenWidth() / 1280.f, GetScreenHeight() / 720.f);
    auto pan = [&](float &axis, float shift, float extent, float viewport) {
        float margin = std::min(extent, viewport / camera.zoom) * .5f;
        axis = std::clamp(axis + shift, margin, extent - margin);
    };
    pan(camera.target.x,
        before.x - after.x + dx * 850 * dt / camera.zoom - delta.x / (screenScale * camera.zoom),
        game.world.width * tile, field.width);
    pan(camera.target.y,
        before.y - after.y + dy * 850 * dt / camera.zoom - delta.y / (screenScale * camera.zoom),
        game.world.height * tile, field.height);
    cursor = GetScreenToWorld2D(mouse, camera);
    hover = hover && game.world.inside(pointedCell());
    if (hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        drag = cursor;
        dragging = true;
    }
    if (dragging && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        select(drag, cursor, IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT));
        dragging = false;
    }
    if (hover && IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) issue(pointedCell());
}
void Session::advance(float dt) {
    markTime -= dt;
    messageTime -= dt;
    if (!paused && !help && !finished()) accumulator += std::min(dt, .25f) * speed;
    while (accumulator >= step && !finished()) {
        game.tick();
        accumulator -= step;
        elapsed += step;
    }
    std::erase_if(selected, [&](int id) {
        auto u = game.find(id);
        return !u || u->hp <= 0;
    });
}
} // namespace kingdom
namespace kingdom {
namespace {
#ifdef KINGDOM_DEV
struct Dev {
    Dev() {
        rlImGuiSetup(true);
        ImGui::GetIO().IniFilename = nullptr;
    }
    ~Dev() { rlImGuiShutdown(); }
    void draw(Session &s) {
        if (!s.debug) return;
        rlImGuiBegin();
        ImGui::SetNextWindowSize({360, 410}, ImGuiCond_FirstUseEver);
        ImGui::Begin("Kingdom / M1  [F1]", &s.debug);
        ImGui::Text("%d FPS  |  %d units  |  %d missiles", GetFPS(), int(s.game.units.size()),
                    int(s.game.shots.size()));
        ImGui::Checkbox("LoS rays to cursor", &s.rays);
        ImGui::Checkbox("A* paths", &s.paths);
        ImGui::Checkbox("Occlusion / show hidden enemies", &s.occlusion);
        if (ImGui::Button("Spawn grunt")) s.game.spawn("grunt", s.game.world.spawn, true);
        ImGui::SameLine();
        if (ImGui::Button("Add archer")) s.game.spawn("archer", s.game.world.starts.front(), false);
        ImGui::Separator();
        for (auto &u : s.game.units) {
            auto name = u.retaliating              ? "AUTO_RETALIATE"
                        : u.order == Order::Wait   ? "WAIT"
                        : u.order == Order::Gather ? "GATHER"
                                                   : "ATTACK";
            ImGui::Text("#%d %s %s  HP %.0f  target %d", u.id, u.kind.c_str(), name, u.hp, u.target);
        }
        ImGui::End();
        rlImGuiEnd();
        if (!s.debug) s.rays = s.paths = s.occlusion = false;
    }
};
#endif
void checkCommands(Session &s) {
    auto &g = s.game;
    s.select({0, 0}, {tile * g.world.width, tile * g.world.height}, false);
    if (s.selected.size() != g.world.starts.size()) throw std::runtime_error("Box selection failed");
    if (!s.issue({17, 89})) throw std::runtime_error("Formation rejected");
    for (const auto &u : g.units) {
        if (!u.destination || std::ranges::count(g.units, u.destination, &Unit::destination) != 1)
            throw std::runtime_error("Duplicate formation post");
    }
    Game campaign = g;
    for (int i = 0; i < 60 * 600 && !campaign.victory && !campaign.defeat; ++i)
        campaign.tick();
    if (!campaign.victory) throw std::runtime_error("Group order failed to hold the pass");
    auto start = center(g.world.starts.front());
    s.select(start, start, false);
    if (s.selected.size() != 1) throw std::runtime_error("Click selection failed");
    float time = g.countdown;
    s.paused = true;
    s.order(Order::Wait);
    for (const auto &mine : g.world.mines) {
        s.cursor = center(mine.cell);
        s.cursor.y -= 33;
        if (s.pointedCell() != mine.cell || !s.issue(s.pointedCell()) ||
            g.units.front().mine != mine.cell)
            throw std::runtime_error("Mine artwork hit test failed");
    }
    if (s.issue(g.world.portal) || !s.issue(g.world.mines.front().cell))
        throw std::runtime_error("Order validation failed");
    s.advance(.2f);
    if (g.countdown != time || g.units.front().order != Order::Gather)
        throw std::runtime_error("Tactical pause failed");
    s.paused = false;
    s.speed = 3;
    s.advance(step);
    if (std::abs(s.elapsed - step * 3) > .001f) throw std::runtime_error("Speed failed");
    g.callWave();
}
void populate(Game &g) {
    int enemies = 0, allies = int(g.units.size());
    for (int y = 0; y < g.world.height; ++y)
        for (int x = 0; x < g.world.width; ++x) {
            if (!g.world.passable({x, y})) continue;
            if (allies < g.cap && y >= 80 && x < 18) {
                if (g.spawn("archer", {x, y}, false) > 0) ++allies;
            } else if (enemies < 150 && x >= 8 && y >= 73 && g.world.passable({x, y}, true)) {
                if (g.spawn(enemies % 2 ? "shaman" : "grunt", {x, y}, true) > 0) ++enemies;
            }
        }
    if (enemies != 150 || allies != g.cap) throw std::runtime_error("Invalid load test");
    // Keep the combat load constant over the entire timed run.
    for (auto &u : g.units)
        u.hp = u.maxHp = 1000000;
    g.keepHp = g.keepMax = 1000000;
    g.countdown = 3600;
}
} // namespace
int play(AssetManager &assets, const std::filesystem::path &data, std::string_view mode) {
    bool bench = mode == "--bench720" || mode == "--bench1080", combat = mode == "--combat-capture";
    bool squad = mode == "--squad-capture";
    bool capture = mode == "--overview-capture" || mode == "--battle-capture" || combat || squad;
    bool test = mode == "--battle-test";
    Session s(data);
    Battlefield fieldView(s.game.world, assets);
    Hud hud(assets, s.game.world);
#ifdef KINGDOM_DEV
    Dev dev;
    s.debug = test;
#endif
    if (test) checkCommands(s);
    if (bench) populate(s.game);
    if (squad) {
        s.camera.zoom = 3;
        s.camera.target = center({13, 90});
    }
    if (mode == "--overview-capture" || bench) s.fit();
    if (combat) {
        s.game.callWave();
        for (int i = 0; i < 60 * 84; ++i)
            s.advance(step);
    }
    double start = 0;
    std::vector<double> timings;
    constexpr int warmup = 60, samples = 600;
    int frames = bench ? warmup + samples : capture || test ? 6 : 0;
    for (int i = 0; frames ? i < frames : !WindowShouldClose(); ++i) {
        double begin = GetTime();
        if (i == warmup) start = begin;
        if (!frames && IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
        float scale = std::min(GetScreenWidth() / 1280.f, GetScreenHeight() / 720.f);
        if (scale <= 0) continue;
        Vector2 offset{(GetScreenWidth() - 1280 * scale) / 2, (GetScreenHeight() - 720 * scale) / 2};
        s.mouse = {(GetMouseX() - offset.x) / scale, (GetMouseY() - offset.y) / scale};
        float dt = frames ? step : std::min(GetFrameTime(), .25f);
        bool input = !frames;
#ifdef KINGDOM_DEV
        if (IsKeyPressed(KEY_F1)) {
            s.debug = !s.debug;
            if (!s.debug) s.rays = s.paths = s.occlusion = false;
        }
        if (s.debug && (ImGui::GetIO().WantCaptureMouse || ImGui::GetIO().WantCaptureKeyboard))
            input = false;
#endif
        if (input) {
            if (s.finished()) {
                if (IsKeyPressed(KEY_ENTER)) s = Session(data);
            } else if (s.help) {
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsKeyPressed(KEY_H)) {
                    s.help = false;
                    input = false;
                }
            } else if (IsKeyPressed(KEY_H))
                s.help = true;
            else
                s.input(dt);
        }
        s.advance(dt);
        BeginDrawing();
        ClearBackground(rgb(0x694337));
        fieldView.draw(s, scale, offset);
        BeginMode2D({offset, {0, 0}, 0, scale});
        hud.draw(s, input);
        EndMode2D();
#ifdef KINGDOM_DEV
        dev.draw(s);
#endif
        EndDrawing();
        if (bench && i >= warmup) timings.push_back(1000 * (GetTime() - begin));
    }
    if (bench) {
        double seconds = GetTime() - start;
        if (timings.size() != samples || s.game.units.size() != 180) return 5;
        std::ranges::sort(timings);
        std::cout << "Benchmark " << GetScreenWidth() << "x" << GetScreenHeight() << " " << samples
                  << " frames " << samples / seconds << " FPS, p99 " << timings[samples * 99 / 100 - 1]
                  << " ms, max " << timings.back() << " ms, " << s.game.units.size() << " units, "
                  << s.game.shots.size() << " projectiles\n";
    }
    if (test || capture) {
        Image img = LoadImageFromScreen();
        if (!IsImageValid(img)) return 3;
        bool valid = img.width == 1280 && img.height == 720 &&
                     ColorToInt(GetImageColor(img, 254, 35)) == ColorToInt(rgb(0x72dfc1));
        if (capture)
            valid &= ExportImage(img, mode == "--overview-capture" ? "overview.png"
                                      : squad                      ? "squad.png"
                                      : combat                     ? "combat.png"
                                                                   : "battle.png");
        UnloadImage(img);
        if (!valid) return 4;
    }
    return 0;
}
} // namespace kingdom
