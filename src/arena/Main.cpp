#include "Views.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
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
void smoke(Run &r, Views &view, Art &art, Save &save, bool capture) {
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
    view.showHeroes(true);
    screenshot("heroes.png");
    view.showHeroes(false);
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
    check(r.lock(1));
    const int kept = r.choices[1];
    check(r.reroll() && save.write(r));
    Run replay = r;
    replay.menu();
    Save loaded;
    loaded.file = save.file;
    check(loaded.read(replay));
    loaded.enter(replay);
    check(replay.phase == Phase::Cards && replay.choices == r.choices && replay.die == r.die);
    check(replay.locked == kept && replay.choices[2] == kept && replay.hero == r.hero);
    check(!replay.canReroll && replay.choose(0) && loaded.write(replay));
    replay.menu();
    check(loaded.read(replay));
    loaded.enter(replay);
    check(replay.room == 2 && replay.cards.size() == 1 && replay.cards.front() == r.choices[0]);
    // Version 1 saves had one pick per room and several heroes at once.
    std::ofstream(save.file) << R"({"version":1,"picks":[2,4,0],"phase":0,"offers":[0,0,0],"die":0,
        "reroll":false,"stage":2,"bestRoom":3,"points":1,"skills":[2,1,0],"artifacts":[9]})";
    replay.menu();
    check(loaded.read(replay));
    loaded.enter(replay);
    check(replay.bossRoom() && replay.hero == 2 && replay.count(2) == 2 && replay.count(4) == 1);
    check(replay.progress.stage == 2 && replay.progress.artifacts.size() == 1);
    // A late deck: evolved hero, soldiers and spells at the squad limit.
    for (int hero = 0; hero < 3; ++hero) {
        r.menu();
        r.setHero(hero);
        r.progress.bestRoom = 2;
        check(r.resume({hero, hero, 3, 3, 4, 4, 5, 5, 5, 6, 7, 7, 7}, 3));
        check(int(r.allies.size()) == r.maxSoldiers);
        for (int j = 0; j < 3300; ++j)
            r.tick(std::cos(j * .01f), std::sin(j * .01f));
        r.player.hp = r.player.maxHp;
        check(r.phase == Phase::Playing);
        screenshot(TextFormat("squad%d.png", hero));
        view.showPause(true);
        screenshot(TextFormat("pause%d.png", hero));
        view.showPause(false);
        r.phase = Phase::Chest;
        check(r.openChest());
        r.choices = {3, 6, 8};
        r.locked = 6;
        screenshot(TextFormat("evolve%d.png", hero));
    }
    r.menu();
    r.setHero(1);
    for (int i = 1; i <= 3; ++i) {
        r.menu();
        r.progress.stage = i;
        r.progress.bestRoom = 3;
        check(r.resume({3, 7}, 4));
        int seen = 0;
        for (int j = 0; j < 145; ++j) {
            r.tick(.74f, .47f);
            if (j > 60) draw(view, false);
            seen = std::max(seen, art.fx.count());
        }
        check(seen > 20 && seen <= Fx::maxMotes + Fx::maxBursts + Fx::maxMarks);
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
            check(save.picks.size() == 2 && save.room == 1 && save.waiting == Phase::Menu);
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
    // Every map once, away from the start so that its scenery fills the frame.
    for (int stage = 1; stage <= 3; ++stage)
        for (int room : {1, 3}) {
            r.menu();
            r.progress.stage = stage;
            r.progress.bestRoom = room - 1;
            check(r.resume(room == 1 ? std::vector<int>{} : std::vector<int>{0, 3}, room));
            check(r.room == room);
            for (int i = 0; i < 420; ++i)
                r.tick(1, .35f);
            screenshot(TextFormat("map%d-%d.png", stage, room));
            if (room > 1) continue;
            // Each body on both sides of the player, plain and elite, to check size and facing.
            r.enemies.clear();
            r.shots.clear();
            for (int i = 0; i < 12; ++i) {
                Enemy e;
                e.kind = Kind(i % 3);
                e.id = 1000 + i;
                e.affix = i < 6 ? Affix::None : Affix(1 + i % 3);
                e.radius = i < 6 ? 17.f : 32.f;
                e.hp = e.maxHp = 1e6f;
                e.x = r.player.x + (i / 3 % 2 ? 1 : -1) * (150.f + i % 3 * 130);
                e.y = r.player.y + (i < 6 ? -60.f : 130.f);
                r.enemies.push_back(e);
            }
            r.tick();
            screenshot(TextFormat("foes%d.png", stage));
        }
    fs::remove(save.file);
}
#ifdef KINGDOM_DEV
// Kingdom.exe --effects N plays one scene frame by frame. Scenes 0..2 are the heroes with a
// full squad and 3..5 are the bosses. Every fourth frame of the last three seconds is saved.
void effects(Run &r, Views &view, Art &art, int scene) {
    const int stage = scene < 3 ? 1 : scene - 2;
    r.setHero(scene < 3 ? scene : 1);
    r.progress.stage = stage;
    r.progress.bestRoom = 3;
    check(r.resume(scene < 3 ? std::vector<int>{6} : std::vector<int>{3, 5},
                   scene < 3 ? 3 : 4));
    int crowd = 0, peak = 0;
    double total = 0, worst = 0;
    const int warm = scene < 3 ? 7200 : 300, frames = 900;
    for (int i = 0; i < warm + frames; ++i) {
        r.player.hp = r.player.maxHp;
        for (auto &e : r.enemies)
            if (e.kind == Kind::Boss) e.hp = e.maxHp * (i < warm + frames / 2 ? .8f : .4f);
        r.tick(std::cos(i * .012f) * (i % 240 < 90), std::sin(i * .012f) * (i % 240 < 90));
        check(r.phase == Phase::Playing);
        if (i < warm) continue;
        const double start = GetTime();
        draw(view, false);
        const double spent = (GetTime() - start) * 1000;
        total += spent;
        if (i > warm + 90) worst = std::max(worst, spent);
        crowd = std::max(crowd, int(r.enemies.size() + r.allies.size() + r.shots.size()));
        if (i > warm + 90) peak = std::max(peak, art.fx.count()); // Skip the backlog of cues.
        if (i >= warm + frames - 180 && i % 4 == 0) {
            Image img = LoadImageFromScreen();
            check(ExportImage(img, TextFormat("fx%d-%02d.png", scene, (i - warm - frames + 180) / 4)));
            UnloadImage(img);
        }
    }
    std::cout << "scene " << scene << ": " << total / frames << " ms average, " << worst << " ms worst, "
              << crowd << " actors, " << peak << " effects\n";
}
// Kingdom.exe --march N sends the foes of stage N, then its boss, at a standing player from both
// sides and saves every fifth frame. It fails when a body that comes closer looks away.
void march(Run &r, Views &view, int stage) {
    r.progress.stage = stage;
    check(r.start());
    int saved = 0, seen = 0;
    for (int part = 0; part < 2; ++part) {
        std::vector<Enemy> pack;
        for (int i = 0; i < (part ? 2 : 6); ++i) {
            Enemy e;
            e.kind = part ? Kind::Boss : Kind(i / 2);
            e.id = 1000 + i;
            e.radius = part ? 47.f : 17.f;
            e.hp = e.maxHp = 1e6f;
            e.speed = part ? 70.f : 85.f;
            e.cooldown = 2;
            e.x = r.player.x + (i % 2 ? 1 : -1) * (part ? 480.f : 420.f);
            e.y = r.player.y + (part ? 0.f : (i / 2 - 1) * 110.f);
            pack.push_back(e);
        }
        r.enemies = pack;
        for (int n = 0; n < 200; ++n) {
            r.player.hp = r.player.maxHp;
            std::erase_if(r.enemies, [](const Enemy &e) { return e.id < 1000; });
            const auto before = r.enemies;
            r.tick();
            check(r.phase == Phase::Playing);
            for (const auto &e : r.enemies)
                for (const auto &b : before) {
                    const float gap = r.player.x - e.x, step = e.x - b.x;
                    if (b.id != e.id || std::abs(gap) < 30 || step * gap <= 0) continue;
                    check(e.faceLeft == (step < 0));
                    ++seen;
                }
            std::erase_if(r.enemies, [](const Enemy &e) { return e.id < 1000; });
            draw(view, false);
            if (n % 5) continue;
            Image img = LoadImageFromScreen();
            check(ExportImage(img, TextFormat("march%d-%02d.png", stage, saved++)));
            UnloadImage(img);
        }
    }
    std::cout << "stage " << stage << ": " << seen << " steps towards the player, all facing it\n";
}
#endif
} // namespace
int main(int argc, char **argv) try {
    std::string mode = argc > 1 ? argv[1] : "";
    bool capture = mode == "--capture", test = capture || mode == "--smoke";
#ifdef KINGDOM_DEV
    const bool showcase = mode == "--effects" && argc > 2;
    const bool parade = mode == "--march" && argc > 2;
    test |= showcase || parade;
#endif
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
    auto maps = base / "assets_custom/maps";
    if (!fs::is_directory(maps)) maps = source / "assets_custom/maps";
    Art art(assets, maps);
    check(!test || (art.has("swamptree") && art.has("heaventree") && art.has("hellbrazier")));
    auto sheet = base / "assets_custom/fx/fx.png";
    if (!fs::is_regular_file(sheet)) sheet = source / "assets_custom/fx/fx.png";
    art.fx.load(sheet);
    check(!test || art.fx.ready());
    Run r(data, test ? 42 : std::random_device{}());
    Save save;
    save.file = test ? fs::temp_directory_path() /
                           ("kingdom-arena-" + std::to_string(std::random_device{}()) + ".json")
                     : base / "saves/arena.json";
    Views view(r, art, save, !test && !save.read(r));
#ifdef KINGDOM_DEV
    if (showcase) {
        effects(r, view, art, std::clamp(std::atoi(argv[2]), 0, 5));
        return 0;
    }
    if (parade) {
        march(r, view, std::clamp(std::atoi(argv[2]), 1, 3));
        return 0;
    }
#endif
    if (test)
        smoke(r, view, art, save, capture);
    else
        while (!WindowShouldClose())
            draw(view, true);
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
