#include "Views.hpp"
#include <cmath>
#include <iostream>
namespace fs = std::filesystem;
using namespace arena;
namespace {
void draw(Views &view, bool live) {
    float scale = std::min(GetScreenWidth() / 1280.f, GetScreenHeight() / 720.f);
    if (scale <= 0) return;
    Vector2 offset{(GetScreenWidth() - 1280 * scale) * .5f, (GetScreenHeight() - 720 * scale) * .5f};
    BeginDrawing();
    ClearBackground(rgb(0x12111b));
    view.frame(live ? GetFrameTime() : 1.f / 60, scale, offset, live);
    EndDrawing();
}
void check(bool ok) {
    if (!ok) throw std::runtime_error("Arena integration test failed");
}
void smoke(Run &r, Views &view, Save &save, bool capture) {
    auto screenshot = [&](const char *filename) {
        for (int i = 0; i < 3; i++)
            draw(view, false);
        Image img = LoadImageFromScreen();
        check(img.data && img.width == 1280 && img.height == 720);
        check(ColorToInt(GetImageColor(img, 600, 38)) != ColorToInt(BLACK));
        if (capture) check(ExportImage(img, filename));
        UnloadImage(img);
    };
    screenshot("lobby.png");
    check(r.start());
    for (int i = 0; i < 18000; ++i) {
        r.tick(640 + 400 * std::cos(i * .008f) - r.player.x,
               400 + 208 * std::sin(i * .008f) - r.player.y);
        if (i == 16716) screenshot("arena.png");
        if (i == 6500) screenshot("elite.png");
    }
    check(r.phase == Phase::Chest);
    screenshot("chest.png");
    check(r.openChest());
    screenshot("cards.png");
    check(save.write(r));
    check(r.reroll() && save.write(r));
    Run replay = r;
    replay.menu();
    Save loaded;
    loaded.file = save.file;
    check(loaded.read(replay));
    loaded.enter(replay);
    check(replay.phase == Phase::Cards && replay.choices == r.choices && replay.die == r.die);
    check(!replay.canReroll && replay.choose(0) && loaded.write(replay));
    replay.menu();
    check(loaded.read(replay));
    loaded.enter(replay);
    check(replay.room == 2 && replay.cards.size() == 1 && replay.cards.front() == r.choices[0]);
    for (int i = 1; i <= 3; ++i) {
        r.menu();
        r.progress.stage = i;
        r.progress.bestRoom = 3;
        check(r.resume({0, 3, 7}));
        for (int j = 0; j < 145; ++j)
            r.tick(.74f, .47f);
        screenshot(TextFormat("boss%d.png", i));
        if (i == 1) {
            for (auto &enemy : r.enemies)
                if (enemy.kind == Kind::Boss) enemy.hp = 0;
            r.tick();
            check(r.phase == Phase::Artifacts && save.write(r));
            screenshot("boss-recap.png");
            view.skipRecap();
            screenshot("artifacts.png");
            check(r.choose(0) && r.phase == Phase::Menu && save.write(r));
            check(save.picks.empty() && save.waiting == Phase::Menu);
            check(loaded.read(r) && r.progress.stage == 2 && r.progress.artifacts.size() == 1);
        }
    }
    for (int i = 0; i < secretCount; ++i) {
        r.phase = Phase::Event;
        r.secret = Secret(i);
        screenshot(TextFormat("secret%d.png", i));
    }
    r.phase = Phase::Lost;
    screenshot("lost.png");
    r.menu();
    check(r.start());
    r.player.hp = r.player.maxHp = 100000;
    for (int i = 0; i < 8000; ++i)
        r.tick();
    r.drops.push_back({r.player.x + 130, r.player.y + 90, 0, true});
    r.portal = {r.player.x - 170, r.player.y - 60, 30, true};
    r.news = "Một cánh cổng lạ vừa hé mở ở đâu đó…";
    r.newsTime = 4;
    screenshot("portal.png");
    fs::remove(view.recordsFile());
    fs::remove(save.file);
}
} // namespace
int main(int argc, char **argv) try {
    std::string mode = argc > 1 ? argv[1] : "";
    bool capture = mode == "--capture", test = capture || mode == "--smoke";
    SetConfigFlags(test ? FLAG_WINDOW_HIDDEN : FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Kingdom  |  Eclipse");
    if (!IsWindowReady()) return 1;
    struct Window {
        ~Window() { CloseWindow(); }
    } window;
    SetExitKey(KEY_NULL);
    if (!test) {
        SetTargetFPS(60);
        SetWindowMinSize(960, 540);
    }
    fs::path base = GetApplicationDirectory(), source = KINGDOM_ROOT;
    auto data = fs::is_regular_file(base / "data/arena.json") ? base / "data" : source / "data";
    auto assets = base / "assets_local/arena";
    if (!fs::is_directory(assets)) assets = source / "assets_local/arena";
    Art art(assets);
    Run r(data, test ? 42 : std::random_device{}());
    Save save;
    save.file = test ? fs::temp_directory_path() /
                           ("kingdom-arena-" + std::to_string(std::random_device{}()) + ".json")
                     : base / "saves/arena.json";
    Views view(r, art, save, !test && !save.read(r));
    if (test)
        smoke(r, view, save, capture);
    else
        while (!WindowShouldClose())
            draw(view, true);
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
