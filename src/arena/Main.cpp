#include "Dice.hpp"
#include "Jukebox.hpp"
#include "Sounds.hpp"
#include "Signature.hpp"
#include "Views.hpp"
#include "Web.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <source_location>
#include <rlgl.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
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
#ifndef __EMSCRIPTEN__ // The smoke and capture tests run on the desktop.
void check(bool ok, std::source_location at = std::source_location::current()) {
    if (!ok) throw std::runtime_error("Arena integration test failed at Main.cpp:" + std::to_string(at.line()));
}
// Takes every waiting level-up card.
void settle(Run &r) {
    while (r.phase == Phase::Cards && r.midRoom())
        check(r.choose(0));
}
// A sprite right after a triangle keeps its texture, also where the vertex buffer of raylib is full. See Batch.cpp.
void fullBatch() {
    Image clear = GenImageColor(4, 4, BLANK);
    const Texture2D none = LoadTextureFromImage(clear);
    UnloadImage(clear);
    const RenderTexture2D target = LoadRenderTexture(64, 64);
    for (int spare = 0; spare < 12; ++spare) {
        BeginTextureMode(target);
        ClearBackground(BLACK);
        for (int i = 0; i < RL_DEFAULT_BATCH_BUFFER_ELEMENTS - spare; ++i)
            DrawRectangle(0, 0, 2, 2, BLACK);
        rlBegin(RL_TRIANGLES);
        for (int i = 0; i < 3; ++i)
            rlVertex2f(0, 0);
        rlEnd();
        DrawTexturePro(none, {0, 0, 4, 4}, {8, 8, 48, 48}, {}, 0, WHITE);
        EndTextureMode();
        Image seen = LoadImageFromTexture(target.texture);
        const Color middle = GetImageColor(seen, 32, 32);
        UnloadImage(seen);
        check(middle.r == 0);
    }
    UnloadRenderTexture(target);
    UnloadTexture(none);
}
void smoke(Run &r, Views &view, Art &art, Save &save, bool capture) {
    // raylib's TextFormat buffers may be reused by the HUD during draw().
    auto screenshot = [&](std::string filename) {
        for (int i = 0; i < 3; i++)
            draw(view, false);
        Image img = LoadImageFromScreen();
        check(img.data && img.width == 1280 && img.height == 720);
        check(ColorToInt(GetImageColor(img, 600, 38)) != ColorToInt(BLACK));
        if (capture) check(ExportImage(img, filename.c_str()));
        UnloadImage(img);
    };
    screenshot("title.png");
    view.showConfirm(true);
    screenshot("title-confirm.png");
    view.showConfirm(false);
    {
        std::vector<Session> runs;
        for (int i = 0; i < 9; ++i)
            runs.push_back({1798626594 - i * 86000, Mode(i % 4), Outcome(i % 4), i % Run::heroCount, i % 3, 1 + i % 6, 1 + i % 4, 12 + 5 * i,
                            640 * (i + 1), 7 * i, i % 5, 18250, i % 4 == 3, 95. + 900 * i, 85000. * (i + 1) * (i + 1)});
        view.fillHistory(runs);
        view.showHistory(true);
        screenshot("history.png");
        view.fillHistory({});
        screenshot("history-empty.png");
        view.showHistory(false);
        std::string rows;
        for (int i = 0; i < 24; ++i)
            rows += (i ? "," : "") + std::string(TextFormat(R"({"name":"%s","cleared":%d,"time":%d,"hero":%d,"level":%d,"eclipse":%d,"mine":%s})",
                                                            i % 3 ? "Nguyễn Hương 27" : "WWWWWWWWWWWWWWWW", 18 - i * 17 / 23, 2400 + 397 * i, i % Run::heroCount, 120 - 4 * i, i % 4 ? 0 : i % 9, i == 3 ? "true" : "false"));
        const std::string mine = R"({"name":"Trăng","rank":3108,"cleared":1,"time":412.5,"hero":2,"level":9,"eclipse":0})";
        view.showRanks(true, R"({"name":"Trăng","state":"ready","total":3254,"rows":[)" + rows + R"(],"mine":)" + mine + "}");
        screenshot("ranks.png");
        for (const char *state : {"loading", "ready", "off", "error"}) {
            view.showRanks(true, std::string(R"({"name":"","state":")") + state + R"(","waiting":true,"total":0,"rows":[],"mine":null})");
            screenshot(TextFormat("ranks-%s.png", state));
        }
        view.showRanks(true, "[broken");
        screenshot("ranks-broken.png");
        view.showRanks(false);
    }
    view.showSettings(true);
    screenshot("settings.png");
    view.showSettings(false);
    view.showTree(true);
    screenshot("tree-new.png");
    const Progress blank = r.progress;
    r.progress.points = 7;
    r.progress.merits = 60;
    for (int far : {97, 24, 60, 130}) // Some of the arms, as after a few campaigns.
        for (int id : r.wayTo(far % int(r.tree.size()))) check(r.upgrade(id));
    r.progress.merits = 3;
    r.progress.artifacts = {9, 13};
    screenshot("tree.png");
    view.showTree(true, 45); // A large node, with the way to it.
    screenshot("tree-far.png");
    check(save.write(r));
    Run reloaded = r;
    Save copy;
    copy.file = save.file;
    reloaded.progress = blank;
    check(copy.read(reloaded) && reloaded.progress.trees == r.progress.trees && reloaded.progress.merits == 3 && reloaded.progress.points == 7);
    r.progress = blank;
    view.showTree(false);
    view.showTitle(false);
    screenshot("lobby.png");
    // In the hall the bag borrows the saved deck and must hand it back.
    save.picks = {3, {5, 2}};
    save.spells = {1, 0, 2, 0};
    view.showBag(true, 3);
    screenshot("bag-hall.png");
    view.showBag(false);
    check(r.cards.empty() && save.picks.size() == 2 && !r.spells[0] && save.spells[2] == 2);
    save.spells = {};
    // B opens the bag, the arrows walk over what is held, and the fight waits meanwhile.
    auto press = [&](int key) {
        for (unsigned type : {2u, 1u}) { // Key down, then up, as raylib records them.
            AutomationEvent event{0, type, {key}};
            PlayAutomationEvent(event);
            draw(view, true);
        }
    };
    r.progress.milestones = {3, 4, 1, 2, 0, 1, 1, 0};
    press(KEY_Q);
    screenshot("goals.png");
    press(KEY_ENTER);
    check(r.heroOpen(6) && r.progress.points == 0);
    press(KEY_RIGHT);
    press(KEY_DOWN);
    press(KEY_DOWN);
    press(KEY_ENTER);
    check(r.progress.style == 1);
    screenshot("goals-claimed.png");
    press(KEY_ESCAPE);
    r.progress = blank;
    press(KEY_B);
    check(view.bagEntry() == r.hero);
    press(KEY_DOWN);
    check(view.bagEntry() == 3);
    press(KEY_RIGHT);
    press(KEY_RIGHT);
    check(view.bagEntry() == Run::spellCard(Spell::Freeze));
    press(KEY_LEFT);
    press(KEY_LEFT);
    press(KEY_UP);
    check(view.bagEntry() == r.hero);
    press(KEY_ESCAPE);
    check(view.bagEntry() == -1 && r.phase == Phase::Menu);
    Run before = r;
    check(r.start());
    press(KEY_B);
    const float stopped = r.elapsed;
    for (int i = 0; i < 20; ++i)
        draw(view, true);
    check(view.bagEntry() == r.hero && r.elapsed == stopped);
    press(KEY_B);
    check(view.bagEntry() == -1);
    view.showPause(false);
    const int usual = view.speed();
    for (int i = 0; i < 3; ++i)
        press(KEY_TAB);
    check(view.speed() == usual);
    press(KEY_TAB);
    check(view.speed() == usual % 3 + 1);
    while (view.speed() != 3)
        press(KEY_TAB);
    float passed = 0;
    const float from = r.elapsed;
    for (int i = 0; i < 20; ++i) {
        view.showPause(false);
        passed += std::min(GetFrameTime(), .2f);
        draw(view, true);
    }
    check(std::abs(r.elapsed - from - 3 * passed) < .06f);
    view.showPause(false);
    r = before;
    save.picks.clear();
    view.showHeroes(true);
    screenshot("heroes-new.png");
    press(KEY_FIVE); // Locked, so it is only looked at.
    check(r.hero == 1);
    screenshot("heroes-locked.png");
    press(KEY_ENTER);
    check(r.hero == 1 && !r.heroOpen(4));
    r.progress.points = r.heroCost[4] + 1;
    screenshot("heroes-price.png");
    press(KEY_ENTER);
    check(r.hero == 4 && r.heroOpen(4) && r.progress.points == 1);
    r.progress.points = 0;
    r.progress.heroes = {3, 4, 5, 6};
    view.showHeroes(true);
    for (int hero = Run::heroCount - 1; hero >= 0; --hero) {
        save.setHero(r, hero);
        screenshot(TextFormat("heroes%d.png", hero));
    }
    save.setHero(r, 1);
    view.showHeroes(false);
    view.showArmory(true, true);
    screenshot("armory.png");
    view.showArmory(false);
    check(r.start());
    bool leveled = false;
    for (int i = 0; i < 18000; ++i) {
        if (!leveled && r.phase == Phase::Cards) {
            leveled = true;
            check(r.rolled && r.midRoom() && save.write(r) && save.waiting == Phase::Menu && save.picks.empty());
            screenshot("levelup.png");
        }
        settle(r);
        r.player.hp = r.player.maxHp; // It walks in circles, and the foes are meant to reach it.
        r.tick(640 + 400 * std::cos(i * .008f) - r.player.x,
               400 + 208 * std::sin(i * .008f) - r.player.y);
        if (i == 16716) screenshot("arena.png");
        if (i == 6500) screenshot("elite.png");
    }
    check(r.phase == Phase::Chest);
    screenshot("chest.png");
    check(leveled && r.openChest());
    while (r.rolled) // Levels won while sweeping the field.
        check(r.choose(0));
    screenshot("cards.png");
    check(!r.canReroll);
    r.phase = Phase::Chest; // The next checks need dice on the table.
    r.journal.rolls = 1;
    check(r.openChest() && r.rolled);
    r.weapon = Weapon::Lantern;
    check(save.write(r));
    check(r.lock(1));
    const int kept = r.choices[1];
    check(r.reroll() && save.write(r));
    r.weapon = Weapon::None;
    Run replay = r;
    replay.menu();
    Save loaded;
    loaded.file = save.file;
    check(loaded.read(replay));
    loaded.enter(replay);
    check(replay.weapon == Weapon::Lantern);
    check(replay.phase == Phase::Cards && replay.choices == r.choices && replay.dice == r.dice && replay.stars == r.stars);
    check(replay.locked == kept && std::count(replay.choices.begin(), replay.choices.end(), kept) && replay.hero == r.hero);
    check(!replay.canReroll && replay.choose(0) && !replay.rolled && replay.choose(0) && loaded.write(replay));
    replay.menu();
    check(loaded.read(replay));
    loaded.enter(replay);
    check(replay.room == 2 && replay.cards.size() == r.cards.size() + 2 && std::count(replay.cards.begin(), replay.cards.end(), Pick(r.choices[0], r.stars[0])));
    // The first builds with stars wrote neither "rolled" nor "perks".
    std::ofstream(save.file) << R"({"version":3,"hero":1,"room":1,"banned":[],"locked":-1,"picks":[],
        "phase":3,"offers":[3,6,15],"dice":[2,3],"stars":[],"offerStars":[1,1,1],"lockedStar":1,
        "reroll":true,"stage":1,"bestRoom":1,"points":1,"skills":[0,0,0],"artifacts":[]})";
    replay.menu();
    check(loaded.read(replay) && loaded.waiting == Phase::Chest && replay.progress.points == 1 && replay.weapon == Weapon::None);
    // Version 1 saves had one pick per room and several heroes at once.
    std::ofstream(save.file) << R"({"version":1,"picks":[2,4,0],"phase":0,"offers":[0,0,0],"die":0,
        "reroll":false,"stage":2,"bestRoom":3,"points":1,"skills":[2,1,0],"artifacts":[9]})";
    replay.menu();
    check(loaded.read(replay));
    loaded.enter(replay);
    check(replay.bossRoom() && replay.hero == 2 && replay.star(3) == 2 && replay.star(4) == 2);
    check(replay.progress.stage == 2 && replay.progress.artifacts.size() == 1);
    // Four rooms once: {room, bestRoom, phase} then, and the room and best room now.
    for (const auto &[from, best, waits, to, now] : {std::array{4, 3, 0, 3, 2}, {3, 2, 0, 2, 1}, {3, 3, 2, 2, 2}, {2, 2, 2, 2, 2}, {1, 2, 0, 1, 1}}) {
        std::ofstream(save.file) << TextFormat(R"({"version":4,"weapon":0,"hero":1,"room":%d,"banned":[],"locked":-1,"picks":[],
            "phase":%d,"offers":[0,0,0],"dice":[0,0,0],"rolled":false,"stars":[],"offerStars":[1,1,1],"lockedStar":1,
            "reroll":false,"stage":3,"bestRoom":%d,"points":1,"skills":[0,0,0],"artifacts":[]})", from, waits, best);
        replay.menu();
        check(loaded.read(replay) && loaded.room == to && replay.progress.bestRoom == now && !loaded.finished(replay.progress));
    }
    // A late deck with every star, and more soldiers than may follow.
    for (int hero = 0; hero < Run::heroCount; ++hero) {
        r.menu();
        r.setHero(hero);
        r.progress.bestRoom = 2;
        check(r.resume({{3, 4}, {3, 3}, {3, 2}, {4, 4}, 3, {4, 2}, {4, 3}, {5, 2}, {5, 3}, {5, 1}}, 1));
        r.spells = {1, 2, 0, 1};
        check(int(r.allies.size()) == r.maxSoldiers);
        for (int j = 0; j < 3300; ++j) {
            settle(r);
            r.player.hp = r.player.maxHp;
            r.tick(std::cos(j * .01f), std::sin(j * .01f));
        }
        if (hero == 1) r.placeSquad(r.player.x + 200, r.player.y); // The flag of the chosen post.
        for (int j = 0; hero == 1 && j < 90; ++j) {
            settle(r);
            r.tick();
        }
        settle(r);
        r.player.hp = r.player.maxHp;
        check(r.phase == Phase::Playing);
        screenshot(TextFormat("squad%d.png", hero));
        view.showPause(true);
        screenshot(TextFormat("pause%d.png", hero));
        view.showPause(false);
        if (hero == 0) r.progress.artifacts = {9, 11, 14};
        if (hero == 2) r.journal.boons = {2, 0, 1, 0, 3};
        view.showBag(true, hero < 3 ? std::array{4, 7, 2}[hero] : 5);
        screenshot(TextFormat("bag%d.png", hero));
        view.showBag(false);
        r.progress.artifacts.clear();
        r.journal.boons = {};
        r.phase = Phase::Chest;
        r.journal.level = 8;
        r.journal.rolls = 1;
        check(r.openChest() && r.rolled);
        r.choices = {3, 4, 5};
        const int face = std::array{6, 5, 4}[hero % 3];
        r.dice = {face, hero % 3 == 2 ? 6 : face, hero % 3 == 1 ? 2 : hero % 3 == 2 ? 5 : face}; // Gold, bronze, silver.
        r.stars.fill(Run::quality(r.dice));
        r.locked = 4;
        r.lockedStar = r.stars[1] = 2;
        // The throw must end on the numbers that were rolled, and leave the draft alone.
        for (int f = 1; f <= 6; ++f)
            for (int die = 0; die < dice::count; ++die)
                check(dice::top(dice::pose(die, f, dice::toss, unsigned(hero * 6 + f)).turn) == f);
        if (hero < 3) {
            const auto offered = r.choices;
            for (int step = 0; step < 14; ++step) {
                view.showToss(.02f + step * .1f);
                screenshot(TextFormat("toss%d-%02d.png", hero, step));
            }
            check(r.phase == Phase::Cards && r.choices == offered);
            view.showToss(dice::toss + 2);
        }
        screenshot(TextFormat("evolve%d.png", hero));
    }
    // Every form and shape of every hero in a fight, then the evolution itself.
    for (int hero = 0; hero < Run::heroCount; ++hero)
        for (int look = 1; look <= 5; ++look) {
            if (look == 5 && r.shapeOf(r.shapeCard(hero)) < 0) continue;
            r.menu();
            r.setHero(hero);
            r.progress.stage = 1 + look % 3;
            r.progress.bestRoom = 2;
            r.progress.stones.fill(look == 5);
            r.journal.level = look == 5 ? 60 : r.evolveAt[look - 1];
            check(r.resume({3, 5}, 2) && r.form() == (look == 5 ? 2 : look) && !r.shifted());
            check(!art.sheet(hero, art.look(r)).empty());
            for (int j = 0; j < 1500; ++j) {
                settle(r);
                r.player.hp = r.player.maxHp;
                r.tick(std::cos(j * .01f), std::sin(j * .01f));
            }
            settle(r);
            r.cues.clear(); // Nothing was drawn, so the backlog would flash all at once.
            r.shapeTime = look == 5 ? 8.f : 0.f;
            for (int j = 0; j < 40; ++j) {
                settle(r);
                r.player.hp = r.player.maxHp;
                r.tick(1, .2f);
                draw(view, false);
            }
            settle(r);
            check(r.shifted() == (look == 5));
            screenshot(TextFormat("form%d-%d.png", hero, look));
        }
    // The later heroes alone among sturdy foes, in the middle of a blow.
    for (int hero = 3; hero < Run::heroCount; ++hero) {
        r.menu();
        r.journal = {};
        r.progress.stones.fill(0);
        r.setHero(hero);
        r.progress.bestRoom = 0;
        check(r.resume({}, 1));
        r.tick(1, 0, true);
        for (int j = 0; j < 330; ++j) {
            r.enemies.clear();
            r.gems.clear();
            r.tick(.4f, 0);
        }
        r.enemies.clear();
        for (int j = 0; j < 8; ++j) {
            Enemy e;
            e.kind = Kind(j % 3);
            e.id = 1000 + j;
            e.radius = 17;
            e.hp = e.maxHp = 1e5f;
            const float a = j * PI / 4 + .3f, far = hero == 6 ? 190.f : 78.f + 9 * (j % 3);
            e.x = r.player.x + far * std::cos(a);
            e.y = r.player.y + far * std::sin(a);
            r.enemies.push_back(e);
        }
        if (hero == 5) r.player.hp = r.player.maxHp * .4f;
        draw(view, false); // Starts the effects clock of this room.
        for (int j = 0; j < 8; ++j) {
            r.tick();
            draw(view, false);
        }
        check(r.phase == Phase::Playing && (hero == 6 ? !r.turrets.empty() : r.player.swing > 0));
        check((r.enemies[0].daze > 0) == (hero == 4));
        screenshot(TextFormat("blow%d.png", hero));
    }
    r.menu();
    r.progress.stones = {1, 2};
    r.progress.bestRoom = 0;
    r.setHero(0);
    view.showHeroes(true);
    screenshot("heroes-items.png");
    view.showHeroes(false);
    r.setHero(2);
    r.progress.stage = 1;
    r.progress.stones.fill(0);
    r.journal.level = 119;
    check(r.start());
    for (int j = 0; j < 300; ++j) {
        settle(r);
        r.player.hp = r.player.maxHp;
        r.tick();
    }
    settle(r);
    r.gems.push_back({r.player.x, r.player.y, r.xpNeeded()});
    r.tick();
    check(r.journal.level == 120 && r.evolveTime > 0);
    settle(r);
    for (int j = 0; j < 40; ++j) {
        settle(r);
        r.tick();
        if (j == 12) screenshot("evolving.png");
    }
    screenshot("evolving-late.png");
    view.showMorph(4, .9f);
    screenshot("morph-before.png");
    for (int hero = 0; hero < Run::heroCount; ++hero) { // Every power of every hero.
        r.menu();
        r.journal = {};
        r.progress.stones.fill(0);
        r.setHero(hero);
        view.showMorph(hero % 4 + 1, 2.4f);
        screenshot(TextFormat("morph%d.png", hero));
        view.showMorph(0, 0);
        for (int scene = 0; scene < 3; ++scene) { // First form, last form with its eclipse, special shape.
            r.menu();
            r.journal = {};
            r.journal.level = scene == 1 ? 120 : scene ? 70 : 30;
            r.progress.stones.fill(scene == 2);
            r.progress.bestRoom = 0;
            check(r.start());
            settle(r);
            if (scene == 2) {
                draw(view, false);
                screenshot(TextFormat("stone%d.png", hero));
                check(r.useStone() && !r.useStone() && !r.progress.stones[hero]);
            }
            const int least = scene == 1 ? 210 : scene ? 100 : 90;
            for (int j = 0; j < 900; ++j) {
                r.gems.clear();
                if (j % 60 == 0) {
                    r.enemies.clear();
                    for (int k = 0; k < 14; ++k) {
                        Enemy e;
                        e.kind = Kind(k % 3);
                        e.id = 5000 + j * 20 + k;
                        e.radius = 17;
                        e.hp = e.maxHp = 1e6f;
                        const float far = 80.f + 50 * float(k % 5); // The first within reach of a dagger.
                        e.x = r.player.x + far * std::cos(k * .9f);
                        e.y = r.player.y + far * .8f * std::sin(k * .9f);
                        r.enemies.push_back(e);
                    }
                }
                r.player.hp = r.player.maxHp;
                r.tick();
                settle(r);
                draw(view, false);
                if (j > least && (scene == 1 ? r.eclipseTime > 0 && r.eclipseTime < .66f : !r.shots.empty() || r.player.swing > .1f)) break;
            }
            check(scene != 1 || r.eclipseTime > 0);
            check(scene != 2 || r.shifted());
            check(r.guards().size() == (scene == 1 ? 4u : scene ? 2u : 0u));
            screenshot(TextFormat("power%d%d.png", hero, scene));
        }
    }
    r.progress.stones.fill(0);
    r.menu();
    r.journal = {};
    r.setHero(1);
    r.menu();
    r.progress.bestRoom = 1;
    check(r.resume({3, 5}, 2));
    for (auto &enemy : r.enemies)
        if (enemy.kind == Kind::Boss) enemy.hp = 0;
    r.journal.boons = {1, 2, 1, 1, 1};
    const int steps = r.progress.merits;
    settle(r);
    r.tick();
    settle(r);
    r.tick();
    check(r.phase == Phase::Chest && r.progress.merits == steps + r.subSteps);
    screenshot("sub-recap.png");
    r.menu();
    r.journal = {};
    r.menu();
    for (int i = 1; i <= stageCount; ++i) {
        r.menu();
        r.progress.stage = i;
        r.progress.bestRoom = 2;
        check(r.resume({3, 5}, 3));
        int seen = 0;
        for (int j = 0; j < 145; ++j) {
            settle(r);
            r.tick(.74f, .47f);
            if (j > 60) draw(view, false);
            seen = std::max(seen, art.fx.count());
        }
        check(seen > 20 && seen <= Fx::maxMotes + Fx::maxBursts + Fx::maxMarks + Fx::maxArcs + Fx::maxRings + Fx::maxGhosts +
                               Fx::maxFallen + Fx::maxNumbers + Fx::maxCuts);
        screenshot(TextFormat("boss%d.png", i));
        if (i == 1) {
            for (auto &enemy : r.enemies)
                if (enemy.kind == Kind::Boss) enemy.hp = 0;
            settle(r);
            r.tick();
            check(r.phase == Phase::Artifacts && save.write(r));
            screenshot("boss-recap.png");
            view.skipRecap();
            screenshot("artifacts.png");
            check(r.choose(0) && r.phase == Phase::Menu && save.write(r));
            check(!save.untouched(r.progress) && save.picks.size() == 2 && save.room == 1 && save.waiting == Phase::Menu);
            check(loaded.read(r) && r.progress.stage == 2 && r.progress.artifacts.size() == 1);
            view.showTitle(true);
            screenshot("title-continue.png");
            view.showTitle(false);
            // Dropping a campaign under way keeps the coins but not the artifacts.
            const int coins = r.progress.points;
            loaded.restart(r);
            check(loaded.untouched(r.progress) && r.progress.points == coins && loaded.write(r));
            check(loaded.read(r) && loaded.untouched(r.progress) && r.progress.artifacts.empty() && !r.progress.merits);
        }
    }
    // The pit, then each spell against a crowd.
    r.menu();
    r.progress.stage = 1;
    r.progress.bestRoom = 0;
    r.spells = {};
    check(r.start());
    for (int j = 0; j < 330; ++j) {
        settle(r);
        r.enemies.clear();
        r.tick();
    }
    r.phase = Phase::Event;
    r.spellOffer = Spell::Storm;
    r.player.hp = r.player.maxHp;
    screenshot("pit-full.png");
    r.player.hp = std::ceil(r.player.maxHp * .6f);
    r.journal.shards = 40;
    screenshot("pit.png");
    const float blood = r.player.hp;
    press(KEY_ONE);
    check(r.phase == Phase::Playing && r.spells[int(Spell::Storm)] == 1 && r.player.hp == std::floor(blood / 2));
    r.gems.clear();
    for (int kind = 0; kind < spellCount; ++kind) {
        r.enemies.clear();
        for (int k = 0; k < 40; ++k) {
            Enemy e;
            e.kind = Kind(k % 3);
            e.id = 7000 + 100 * kind + k;
            e.radius = 17;
            e.age = 1; // Past its rise out of the ground.
            e.hp = e.maxHp = 1e5f;
            e.x = r.player.x - 560 + 160 * float(k % 8);
            e.y = r.player.y - 230 + 110 * float(k / 8);
            r.enemies.push_back(e);
        }
        r.spells = {1, 1, 1, 1};
        press(KEY_ONE + kind);
        view.showPause(false);
        check(!r.spells[kind] && r.ritual && int(r.ritual->kind) == kind);
        int seen = 0;
        for (int j = 0; j < 270; ++j) {
            r.player.hp = r.player.maxHp;
            r.gems.clear();
            settle(r);
            r.tick();
            settle(r);
            draw(view, false);
            seen = std::max(seen, art.fx.count());
            if (j == 12 || j == 50 || j == 110 || j == 244) screenshot(TextFormat("spell%d-%03d.png", kind, j));
        }
        check(!r.ritual && r.rocks.empty() && r.phase == Phase::Playing);
    }
    r.spells = {};
    r.phase = Phase::Lost;
    screenshot("lost.png");
    view.showGiveUp(true);
    screenshot("give-up.png");
    const int purse = r.progress.points;
    r.progress.stones = {0, 1};
    r.progress.merits = 2;
    view.quitRun(); // Back in the hall, at the first stage and without upgrades, stones and artifacts.
    check(r.phase == Phase::Menu && save.untouched(r.progress) && !r.progress.stones[1] && !r.progress.merits && r.progress.artifacts.empty() && r.progress.points == purse);
    screenshot("gave-up.png");
    check(r.start());
    r.player.hp = r.player.maxHp = 100000;
    for (int i = 0; i < 8000; ++i) {
        settle(r);
        r.player.hp = r.player.maxHp = 100000; // A card recomputes health.
        if (r.phase == Phase::Event) r.decide(2); // Shoved into a gate, and leaves it.
        r.tick();
    }
    if (r.phase == Phase::Event) r.decide(2);
    settle(r);
    r.drops.push_back({r.player.x + 130, r.player.y + 90, 0, true});
    r.portal = {r.player.x - 170, r.player.y - 60, 30, true};
    r.news = "Một cánh cổng lạ vừa hé mở ở đâu đó…";
    r.newsTime = 4;
    screenshot("portal.png");
    const int level = r.journal.level;
    r.gems.push_back({r.player.x, r.player.y, r.xpNeeded()});
    for (int i = 0; i < 14; ++i) {
        settle(r);
        r.tick();
    }
    settle(r);
    check(r.journal.level > level && r.levelTime > 0);
    screenshot("level.png");
    fs::remove(view.recordsFile());
    for (int stage : {1, 2, 3}) {
        r.menu();
        r.progress.stage = stage;
        r.progress.bestRoom = 2;
        check(r.resume({}, 2));
        r.await(Phase::Chest);
        press(KEY_ENTER);
        screenshot(TextFormat("pact%d.png", stage));
        press(stage == 2 ? KEY_ESCAPE : KEY_Y);
        check(r.phase == Phase::Cards && bool(r.progress.curses & (1 << (stage - 1))) == (stage != 2));
    }
    r.progress.curses = 0;
    // Every map once, away from the start so that its scenery fills the frame.
    for (int stage = 1; stage <= stageCount; ++stage)
        for (int room : {1, 3}) {
            r.menu();
            r.progress.stage = stage;
            r.progress.bestRoom = room - 1;
            check(r.resume(room == 1 ? std::vector<Pick>{} : std::vector<Pick>{4, 3}, room));
            check(r.room == room);
            for (int i = 0; i < 420; ++i) {
                settle(r);
                r.player.hp = r.player.maxHp;
                r.tick(1, .35f);
            }
            settle(r);
            screenshot(TextFormat("map%d-%d.png", stage, room));
            if (room > 1) {
                // Both bosses of the stage at every bar, a few seconds into each.
                for (int fight : {2, 3}) {
                    r.menu();
                    r.progress.bestRoom = fight - 1;
                    check(r.resume({}, fight) && r.boss());
                    const int bars = int(r.bossOf(*r.boss()).phases.size());
                    for (int bar = 0; bar < bars; ++bar) {
                        for (auto &e : r.enemies)
                            if (e.kind == Kind::Boss && bar > 0) e.hp = e.maxHp * (1 - float(bar) / float(bars));
                        const int wait = (bar ? 150 : 60) + 75;
                        for (int i = 0; i < wait || (i < wait + 200 && r.shots.size() + 9 * r.beams.size() + 3 * r.warnings.size() < 25); ++i) {
                            settle(r);
                            r.player.hp = r.player.maxHp = 100;
                            r.tick(std::sin(float(i) * .02f), std::cos(float(i) * .02f));
                        }
                        r.newsTime = std::min(r.newsTime, 1.f);
                        screenshot(TextFormat("boss%d-%d-%d.png", stage, fight, bar + 1));
                    }
                }
                r.menu();
                r.progress.bestRoom = 0;
                check(r.resume({}, 1) && r.fort.state == FortState::Sealed);
                r.player.x = r.fort.x + 215;
                r.player.y = r.fort.y - 10;
                r.supplies = {{r.fort.x + 400, r.player.y + 80, stage % 2 == 1}};
                r.tick();
                check(r.fort.guards == 3);
                r.enemies.erase(std::remove_if(r.enemies.begin(), r.enemies.end(), [](const Enemy &e) { return !e.sentinel; }), r.enemies.end());
                for (auto &e : r.enemies)
                    e.age = 1; // Past the moment they rise from the ground, at full size.
                r.newsTime = 0;
                screenshot(TextFormat("fort%d.png", stage));
                continue;
            }
            // Each body on both sides of the player, plain and elite, to check size and facing.
            r.enemies.clear();
            r.shots.clear();
            std::vector<int> herd;
            for (int i = 0; i < int(r.breeds.size()); ++i)
                if (r.breeds[i].stage == stage) herd.push_back(i);
            for (int i = 0; i < 12; ++i) {
                Enemy e;
                const int breed = herd[i % herd.size()];
                e.kind = r.breeds[breed].kind;
                e.breed = i < 9 ? breed : -1;
                check(!capture || e.breed < 0 || art.has(r.breeds[breed].sprite) || r.breeds[breed].sprite.starts_with("enemy"));
                e.id = 1000 + i;
                e.affix = i < 6 ? Affix::None : Affix(1 + i % 3);
                e.radius = i < 6 ? 17.f : 32.f;
                e.hp = e.maxHp = 1e6f;
                e.x = r.player.x + (i / 3 % 2 ? 1 : -1) * (150.f + i % 3 * 130);
                e.y = r.player.y + (i < 6 ? -60.f : 130.f);
                e.age = 1;
                r.enemies.push_back(e);
            }
            r.tick();
            screenshot(TextFormat("foes%d.png", stage));
            // Both chiefs, one of them about to rush.
            r.enemies.clear();
            r.shots.clear();
            r.warnings.clear();
            for (int i = 0; i < 2; ++i) {
                Enemy e;
                e.kind = Kind::Boss;
                e.chief = stageCount + 2 * (stage - 1) + i;
                check(art.has(r.bosses[e.chief].sprite));
                e.id = 1100 + i;
                e.radius = r.bosses[e.chief].radius;
                e.hp = e.maxHp = 1e6f;
                e.x = r.player.x + (i ? 260.f : -260.f);
                e.y = r.player.y - 40;
                e.heading = {i ? -1.f : 1.f, .1f};
                e.cast = i ? 0 : .4f;
                e.age = 1;
                r.enemies.push_back(e);
            }
            r.tick();
            screenshot(TextFormat("chiefs%d.png", stage));
            r.enemies.clear();
            if (stage != 2) continue;
            Enemy lord;
            lord.kind = Kind::Boss;
            lord.id = 1200;
            lord.radius = 50;
            lord.hp = lord.maxHp = 1e6f;
            lord.x = r.player.x - 200;
            lord.y = r.player.y - 90;
            r.enemies.push_back(lord);
            for (int i = 0; i < 3; ++i) {
                Enemy stone;
                stone.id = 1201 + i;
                stone.ward = stone.small = true;
                stone.radius = 26;
                stone.hp = stone.maxHp = 1e6f;
                stone.x = lord.x + 230 * std::cos(2.1f * i);
                stone.y = lord.y + 230 * std::sin(2.1f * i);
                r.enemies.push_back(stone);
            }
            r.beams.clear();
            for (int i = 0; i < 3; ++i)
                r.beams.push_back({lord.x, lord.y, 1.2f + 2.1f * i, .5f, i ? 0.f : 1.f, 3, 1});
            r.havens.push_back({r.player.x + 300, r.player.y + 60, 100, 1.2f, 2.8f, 1});
            r.tick();
            check(r.beams.size() == 3 && r.havens.size() == 1 && r.shielded(r.enemies[0]));
            screenshot("mechanics.png");
            r.beams.clear();
            r.havens.clear();
            r.enemies.clear();
        }
    for (int i = 1; i <= 4; ++i) {
        r.menu();
        r.weapon = Weapon(i);
        if (i <= 2) {
            r.progress.milestones[5 + i] = 1;
            check(r.claim(5 + i));
        } else
            check(r.wear(0));
        r.progress.stage = 1;
        r.setHero(0);
        check(r.start());
        for (int k = 0; k < 9; ++k) {
            Enemy e;
            e.id = 5000 + k;
            e.x = r.player.x + 108 + k * 28;
            e.y = r.player.y + (k % 3 - 1) * 24;
            e.radius = 16;
            e.hp = e.maxHp = 5000;
            r.enemies.push_back(e);
        }
        for (int n = 0; n < 8; ++n) r.tick(1, 0, n == 4);
        check(r.weaponFx.size() == 2);
        screenshot(TextFormat("weapon%d.png", i));
    }
    r.weapon = Weapon::None;
    // A tough pack within reach: the mage for fire. Then one that only archers
    // reach, half of it frozen, because the knight's own blows would cover the ice and the bolts.
    for (int hero : {2, 1}) {
        r.menu();
        r.setHero(hero);
        r.progress.stage = 1;
        r.progress.bestRoom = 1;
        check(r.resume(hero == 1 ? std::vector<Pick>{{3, 3}, {3, 3}, {3, 2}} : std::vector<Pick>{{4, 3}}, 2));
        for (int i = 0; i < 24; ++i) {
            Enemy e;
            e.kind = Kind(i % 3);
            e.id = 2000 + i;
            e.radius = 17;
            e.hp = e.maxHp = 1e5f;
            e.x = r.player.x + ((hero == 1 ? 215 : 110) + i % 4 * 45) * std::cos(i * 2.4f);
            e.y = r.player.y + ((hero == 1 ? 190 : 90) + i % 4 * 35) * std::sin(i * 2.4f);
            e.chill = hero == 1 && i % 2 ? 9.f : 0.f;
            r.enemies.push_back(e);
        }
        bool bolt = false;
        for (int i = 0; i < 120 && !(bolt && i > (hero == 1 ? 24 : 73)); ++i) { // Until a bolt flies.
            r.player.hp = r.player.maxHp;
            r.tick();
            bolt = hero == 2 || std::any_of(r.cues.begin(), r.cues.end(), [](const Cue &c) { return c.type == Cue::Arc; });
            draw(view, false);
        }
        check(std::any_of(r.enemies.begin(), r.enemies.end(),
                          [&](const Enemy &e) { return hero == 1 ? e.chill > 0 : e.burn > 0; }));
        screenshot(TextFormat("elements%d.png", hero));
    }
    // The trials: every tab, the fight, the summary, and the way back to an untouched campaign.
    r.menu();
    r.progress.eclipse = 3;
    r.progress.eclipseOpen = 5;
    const Progress campaign = r.progress;
    const int owner = r.hero;
    for (int tab = 0; tab < 4; ++tab) {
        view.showTrials(true, tab);
        screenshot(TextFormat("trials%d.png", tab));
    }
    view.showTrials(false);
    for (Mode mode : {Mode::Rush, Mode::Endless, Mode::Daily}) {
        check(r.enter(mode, 1, 20261230));
        r.tick();
        check(r.phase == Phase::Cards && r.rolled && r.rollLevel() == 0); // No level brought this roll.
        screenshot(TextFormat("trial-dice%d.png", int(mode)));
        for (int i = 0; i < 260; ++i) {
            settle(r);
            r.tick(std::cos(i * .02f), std::sin(i * .02f));
        }
        settle(r);
        screenshot(TextFormat("trial%d.png", int(mode)));
        view.showPause(true);
        screenshot(TextFormat("trial-pause%d.png", int(mode)));
        view.showPause(false);
        r.player.hp = 0;
        r.phase = mode == Mode::Rush ? Phase::Victory : Phase::Lost;
        if (mode == Mode::Rush) r.wave = r.stages();
        view.submitTrial();
        screenshot(TextFormat("trial-end%d.png", int(mode)));
        r.menu();
        check(!r.trial() && r.hero == owner && r.progress.eclipse == 3 && r.progress.stage == campaign.stage);
    }
    for (int tab = 1; tab < 4; ++tab) {
        view.showTrials(true, tab);
        screenshot(TextFormat("trials-record%d.png", tab));
    }
    view.showTrials(false);
    r.progress.eclipse = r.progress.eclipseOpen = lawCount;
    r.progress.bestRoom = 0;
    check(r.resume({}, 1));
    view.showPause(true);
    screenshot("eclipse-pause.png");
    view.showPause(false);
    r.menu();
    // What players see while stages, modes and heroes are shut. The locks are set here, not read, so lifting them breaks nothing.
    const Progress whole = r.progress;
    const Save deck = save;
    r.locks = {4, 0x78, 15};
    r.progress.eclipse = 0;
    r.progress.stage = 2;
    r.progress.bestRoom = 1;
    save.room = 2;
    save.waiting = Phase::Menu;
    for (const int stage : {2, 5}) {
        r.progress.stage = stage;
        view.showTitle(true);
        screenshot(TextFormat("locks-title%d.png", stage));
        if (stage == 5) {
            view.showConfirm(true);
            screenshot("locks-anew.png");
            view.showConfirm(false);
        }
        view.showTitle(false);
        screenshot(TextFormat("locks-hall%d.png", stage));
    }
    view.showHeroes(true, 4);
    screenshot("locks-heroes.png");
    view.showHeroes(false);
    r.locks = {};
    r.progress = whole;
    save = deck;
    view.showTitle(true);
    fs::remove(view.boardFile());
    fs::remove(save.file);
    fs::remove(save.file.parent_path() / (save.file.stem().string() + "-settings.json"));
}
// Plays silently: every track must open, and a boss must take over from the title.
void listen(Run &r, const fs::path &list, const fs::path &tracks) {
    r.menu();
    Jukebox mute(list, tracks, false); // As on a computer without a sound device.
    mute.update(r, true, 1, .1f);
    check(!mute.sounding() && mute.playing().empty());
    Jukebox lost(list, tracks / "missing");
    lost.update(r, true, 1, .1f);
    check(lost.playing().empty());
}
void hear(Run &r, const fs::path &list, const fs::path &tracks, const fs::path &effects) {
    Jukebox box(list, tracks);
    if (!box.sounding()) {
        std::cout << "No sound device, music not played\n";
        return;
    }
    SetMasterVolume(0);
    Sounds sounds(effects);
    check(sounds.loaded() == Sounds::sampleCount());
    const Score score(list);
    for (const auto &[key, track] : score.tracks())
        check(box.opens(key));
    auto play = [&](bool front, int steps) {
        for (int i = 0; i < steps; ++i) {
            box.update(r, front, 1, 1.f / 60);
            WaitTime(1. / 60);
        }
    };
    r.menu();
    play(true, 90);
    check(box.playing() == score.pick(r, true) && box.heard() > .5f && box.count() == 1);
    r.progress.stage = 1;
    r.progress.bestRoom = 2;
    check(r.resume({}, 3));
    check(std::any_of(r.cues.begin(), r.cues.end(), [](const Cue &c) { return c.type == Cue::Roar; }));
    sounds.update(r, .6f, 1.f / 60);
    check(sounds.voiced() == 8);
    sounds.update(r, 0, 1.f / 60);
    for (int style = 1; style < int(Style::Gale); ++style) // The blue twin borrows the voices of the red one.
        for (auto voice : {"tell", "blow", "wave", "shot", "ray", "blast", "roar", "fall"})
            check(fs::is_regular_file(effects / "boss" / (std::string(styleNames[style]) + "_" + voice + ".ogg")));
    play(false, 15);
    check(box.count() == 2); // Fading.
    play(false, 75);
    check(box.playing() == score.pick(r, false) && box.count() == 1 && box.heard() > .5f);
    r.menu();
}
#ifdef KINGDOM_DEV
// A short 30 fps reel of real attacks. The cue log lets a silent render be
// paired with the matching samples without needing an audio device.
void signatures(Run &r, Art &art) {
    std::ofstream log("events.txt");
    art.fx.steady = true;
    for (int h = 0; h < Run::heroCount; ++h) {
        r.menu();
        r.progress.heroes = {3,4,5,6};
        r.setHero(h);
        check(r.hero == h && r.resume({}, 1));
        r.cues.clear();
        art.fx.update(r);
        bool attacked = false, dashed = false;
        for (int tick = 0; tick < 144; ++tick) {
            if (tick == 20) {
                Enemy target{};
                target.kind = Kind::Walker;
                target.id = 9000;
                target.x = r.player.x + (Run::melee(h) ? 70 : 175);
                target.y = r.player.y;
                target.hp = target.maxHp = 100000;
                target.radius = 15;
                r.enemies.push_back(target);
            }
            std::erase_if(r.enemies, [tick](auto &e) { return tick >= 94 || e.id != 9000; });
            r.tick(tick >= 99 && tick < 120 ? 1 : 0, 0, tick == 102);
            for (const auto &cue : r.cues) {
                if (heroStrike(cue, h)) {
                    attacked = true;
                    log << h << ' ' << tick << (cue.minor ? " turret\n" : " attack\n");
                }
                if (cue.type == Cue::Dash) {
                    dashed = true;
                    log << h << ' ' << tick << " dash\n";
                }
            }
            art.fx.update(r);
            if (tick % 2) continue;
            BeginDrawing();
            ClearBackground(rgb(0x111729));
            BeginMode2D({{530,381}, {r.player.x, r.player.y}, 0, 2});
            for (int i = -4; i <= 4; ++i)
                DrawLineV({r.player.x-320, r.player.y+24+40.f*i}, {r.player.x+420,r.player.y+24+40.f*i}, rgb(0x1c263b));
            art.actors(r, r.elapsed);
            EndMode2D();
            EndDrawing();
            Image img = LoadImageFromScreen();
            check(ExportImage(img, TextFormat("take%03d.png",h*72+tick/2)));
            UnloadImage(img);
        }
        check(attacked && dashed);
    }
}

// Kingdom.exe --effects N plays one scene frame by frame. Scenes 0..2 are the first heroes with
// a full squad, 3..5 are the bosses and 6..9 the later heroes. Every fourth frame of the last three seconds is saved.
void effects(Run &r, Views &view, Art &art, int scene) {
    const bool duel = scene < 3 || scene > 5;
    const int stage = duel ? 1 : scene - 2;
    r.progress.heroes = {3, 4, 5, 6};
    r.setHero(scene < 3 ? scene : scene > 5 ? scene - 3 : 1);
    r.progress.stage = stage;
    r.progress.bestRoom = 2;
    check(r.resume(duel ? std::vector<Pick>{} : std::vector<Pick>{3, 5},
                   duel ? 1 : 3));
    int crowd = 0, peak = 0;
    double total = 0, worst = 0;
    const int warm = duel ? 7200 : 300, frames = 900;
    for (int i = 0; i < warm + frames; ++i) {
        r.player.hp = r.player.maxHp;
        for (auto &e : r.enemies)
            if (e.kind == Kind::Boss) e.hp = e.maxHp * (i < warm + frames / 2 ? .8f : .4f);
        settle(r);
        r.tick(std::cos(i * .012f) * (i % 240 < 90), std::sin(i * .012f) * (i % 240 < 90), scene > 5 && i % 120 == 30);
        settle(r);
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
// Kingdom.exe --blows LOOK [HERO] saves every second frame of a hero striking a tough pack: 0..4 are his forms, 5 the special shape, 6 the last form with dashes.
void blows(Run &r, Views &view, int look, int hero) {
    r.progress.heroes = {3, 4, 5, 6};
    r.setHero(hero);
    r.journal.level = look == 5 ? 70 : look ? std::min(120, 30 * look) : 1;
    r.progress.stones.fill(look == 5);
    r.progress.bestRoom = 0;
    check(r.resume({}, 1));
    for (int i = 0; i < 330; ++i) { // Past the banner of the room.
        r.enemies.clear();
        r.gems.clear();
        r.tick(.5f, .2f);
        settle(r);
    }
    if (look == 5) check(r.useStone());
    for (int i = 0; i < (look == 6 ? 1000 : 420); ++i) {
        r.gems.clear();
        if (i % 60 == 0) {
            r.enemies.clear();
            for (int k = 0; k < 7; ++k) { // Loosely in front, first on one side and then on the other.
                Enemy e;
                e.kind = Kind(k % 3);
                e.breed = k % 3;
                e.id = 5000 + i * 20 + k;
                e.radius = 17;
                e.hp = e.maxHp = 1e6f;
                const float a = float(k - 3) * .3f + (i / 60 % 2 ? 2.7f : -.25f), far = 88.f + 34 * float(k * 2 % 3);
                e.x = r.player.x + far * std::cos(a);
                e.y = r.player.y + far * std::sin(a);
                r.enemies.push_back(e);
            }
        }
        r.player.hp = r.player.maxHp;
        for (auto &e : r.enemies) e.daze = 1;
        r.player.invulnerable = 0;
        r.warnings.clear(); // The pack stands still and never strikes back, so nothing hides the blow.
        std::erase_if(r.shots, [](const Shot &s) { return s.hostile; });
        r.tick(0, 0, look == 6 && i % 90 == 30);
        settle(r);
        draw(view, false);
        if (i < 180 || i % 2) continue;
        Image img = LoadImageFromScreen();
        ImageCrop(&img, {320, 180, 640, 360});
        check(ExportImage(img, TextFormat("blow%d%d-%03d.png", hero, look, (i - 180) / 2)));
        UnloadImage(img);
    }
}
// Records the normal simulation with one existing cast selected per boss for the reel.
void captureBossVideo(const fs::path &data, const fs::path &sheet,
                      const fs::path &pack, const fs::path &output, bool allPhases) {
    struct Clip { int phase; Skill skill; };
    constexpr Clip clips[] = {{0, Skill::Slam}, {3, Skill::Cage}, {0, Skill::Reap},
                              {0, Skill::Pincer}, {0, Skill::Spiral}, {1, Skill::Lattice}};
    const int fps = allPhases ? 12 : 24;
    const int frames = allPhases ? 54 : fps * 8;
    const auto target = LoadRenderTexture(960, 540);
    const auto tile = LoadTexture((pack / "floor.png").string().c_str());
    const auto orb = LoadTexture((pack / "bullet.png").string().c_str());
    check(target.id && tile.id && orb.id);
    SetTextureFilter(tile, TEXTURE_FILTER_POINT);
    SetTextureFilter(orb, TEXTURE_FILTER_POINT);
    fs::create_directories(output);
    struct Scene { int stage, room, phase; };
    std::vector<Scene> scenes;
    for (int stage = 1; stage <= int(std::size(clips)); ++stage) {
        if (allPhases) {
            for (int phase = 0; phase < 2; ++phase) scenes.push_back({stage, Run::lastRoom - 1, phase});
            for (int phase = 0; phase < 5; ++phase) scenes.push_back({stage, Run::lastRoom, phase});
        } else scenes.push_back({stage, Run::lastRoom, clips[stage - 1].phase});
    }
    for (const auto [stage, room, phase] : scenes) {
        Art art(fs::path{}, pack / "maps");
        art.fx.load(sheet);
        art.fx.steady = true;
        Run run(data, 42 + stage);
        run.setHero(1);
        run.progress.stage = stage;
        run.progress.bestRoom = room - 1;
        check(run.resume({}, room) && run.enemies.size() == 1);
        auto &boss = run.enemies.front();
        auto &info = run.bosses.at(std::size_t(boss.chief < 0 ? stage - 1 : boss.chief));
        check(art.drawn(info.sprite));
        auto &casts = info.phases.at(phase);
        if (allPhases) {
            const Cast featured = casts.front();
            casts = {featured};
            run.player.damage = 1;
        } else {
            const Cast featured{clips[stage - 1].skill};
            check(std::find(casts.begin(), casts.end(), featured) != casts.end());
            casts = {featured};
        }
        boss.wrath = allPhases ? std::max(0, phase - 1) : phase;
        boss.hp = boss.maxHp * (1 - (phase + .12f) / float(info.phases.size()));
        const float x = run.arena.x, y = run.arena.y;
        boss.x = x + 65; boss.y = y - 145;
        run.player.x = x - 155; run.player.y = y + 95;
        const Camera2D camera{{480, 278}, {x, y - 50}, 0, .91f};
        const auto chapter = allPhases ? std::to_string(stage) + "-" + std::to_string(room) +
                                         "-" + std::to_string(phase + 1) : std::to_string(stage);
        const auto folder = output / chapter;
        fs::create_directories(folder);
        std::size_t peakShots = 0, peakMarks = 0;
        int tick = 0;
        for (int frame = 0; frame < frames; ++frame) {
            for (; tick < (frame + 1) * 60 / fps; ++tick) {
                const float angle = 2.45f - .88f * float(tick) / 60;
                const Vector2 goal{x + 220 * std::cos(angle), y + 150 * std::sin(angle)};
                run.player.hp = run.player.maxHp; // Keep the actor available while filming.
                run.tick(goal.x - run.player.x, goal.y - run.player.y, tick == 197);
            }
            check(run.phase == Phase::Playing);
            art.fx.update(run);
            const float time = run.elapsed;
            BeginTextureMode(target);
            ClearBackground(rgb(0x171d24));
            BeginMode2D(camera);
            const float stepX = float(tile.width * 2), stepY = float(tile.height * 2);
            for (float ty = y - 450; ty < y + 380; ty += stepY)
                for (float tx = x - 620; tx < x + 620; tx += stepX)
                    DrawTextureEx(tile, {tx, ty}, 0, 2, WHITE);
            DrawCircleGradient(int(x), int(y), 385, {42, 58, 67, 75}, BLANK);
            constexpr Color glows[] = {{153, 56, 38, 58}, {54, 122, 109, 61}, {128, 68, 146, 65},
                                       {160, 104, 40, 54}, {50, 115, 165, 72}, {146, 77, 127, 62}};
            DrawCircleGradient(int(x + 55), int(y - 120), 260, glows[stage - 1], BLANK);
            art.actors(run, time);
            peakShots = std::max(peakShots, std::size_t(std::count_if(run.shots.begin(), run.shots.end(), [](auto &shot) { return shot.hostile; })));
            peakMarks = std::max(peakMarks, run.warnings.size() + run.beams.size() + run.waves.size());
            EndMode2D();
            EndTextureMode();
            Image image = LoadImageFromTexture(target.texture);
            ImageFlipVertical(&image);
            const auto file = folder / TextFormat("frame-%03d.png", frame);
            const bool saved = ExportImage(image, file.string().c_str());
            UnloadImage(image);
            check(saved);
        }
        check(peakShots || peakMarks);
        check(!allPhases || (run.boss() && run.boss()->wrath == phase));
        std::cout << "Boss " << chapter << ": " << peakShots << " shots, "
                  << peakMarks << " warning zones\n" << std::flush;
    }
    UnloadTexture(orb);
    UnloadTexture(tile);
    UnloadRenderTexture(target);
}

// Captures identical battle fixtures with the installed art and with an opt-in style sample.
void styleSample(Run &r, Art &current, const fs::path &sample) {
    Art candidate(fs::path{}, sample / "maps");
    for (const auto key : {"hero1", "hero1e", "ally5", "enemy0", "boss0", "boss0c"})
        check(candidate.drawn(key) && candidate.size(key).x == current.size(key).x &&
              candidate.size(key).y == current.size(key).y);
    const Texture2D tile = LoadTexture((sample / "floor.png").string().c_str());
    const Texture2D orb = LoadTexture((sample / "bullet.png").string().c_str());
    check(tile.id && orb.id);
    SetTextureFilter(tile, TEXTURE_FILTER_POINT);
    SetTextureFilter(orb, TEXTURE_FILTER_POINT);
    r.progress.bestRoom = Run::lastRoom - 1;
    check(r.resume({5}, Run::lastRoom) && r.enemies.size() == 1 && r.allies.size() == 1);
    r.enemies.reserve(2);
    auto &boss = r.enemies.front();
    boss.x = 778; boss.y = 303; boss.age = 1.6f; boss.faceLeft = true;
    Enemy goblin;
    goblin.kind = Kind::Walker;
    goblin.breed = -1;
    goblin.id = 9;
    goblin.x = 525; goblin.y = 326;
    goblin.hp = goblin.maxHp = 50;
    goblin.radius = 17; goblin.age = 1.2f;
    r.enemies.push_back(goblin);
    r.allies.front().x = 542;
    r.allies.front().y = 468;
    r.player.aimX = 1;
    constexpr float time = 1.1f;
    for (int phase : {100, 25})
        for (bool sampleArt : {false, true}) {
            std::vector<Shot> pattern;
            // Two staggered ranks flank an open lane. At low health the boss adds outer rounds.
            for (int row = 0; row < 5; ++row) {
                const float depth = 66.f + 37 * row, spread = 47.f + 8 * row;
                for (float side : {-1.f, 1.f}) {
                    const float y = r.enemies.front().y + depth + (side > 0 ? 13 : 0);
                    const float x = r.enemies.front().x - depth * .25f + side * spread;
                    pattern.push_back({x, y, -36, 160, 6, 1, 1, true});
                    if (phase == 25 && row % 2)
                        pattern.push_back({x + 48 * side, y + 18, -36, 160, 6, 1, 1, true});
                }
            }
            auto &look = sampleArt ? candidate : current;
            auto &lord = r.enemies.front();
            lord.hp = lord.maxHp * phase / 100.f;
            // The wounded fixture uses the actual boss casting sheet.
            lord.tellSpan = 1.f;
            lord.tell = phase == 25 ? 1.f : 0.f;
            r.shots = sampleArt ? std::vector<Shot>{} : pattern;
            // Flush both back buffers so the screenshot always belongs to this fixture.
            for (int frame = 0; frame < 3; ++frame) {
                BeginDrawing();
                ClearBackground(rgb(0x171d24));
                BeginMode2D({{640, 395}, {r.player.x, r.player.y}, 0, 1});
                if (!sampleArt) look.field(r, time);
                else {
                    for (int y = 0; y < 14; ++y)
                        for (int x = 0; x < 11; ++x)
                            DrawTextureEx(tile, {float(x * 128), float(y * 96 - 16)}, 0, 2, WHITE);
                    DrawCircleGradient(640, 410, 178, {54, 101, 106, 51}, BLANK);
                    DrawCircleGradient(778, 292, 196, {134, 56, 36, 52}, BLANK);
                    DrawRectangleGradientH(0, 0, 350, 750, {10, 12, 18, 165}, BLANK);
                    DrawRectangleGradientH(980, 0, 300, 750, BLANK, {10, 12, 18, 165});
                }
                look.actors(r, time);
                if (sampleArt)
                    for (const Shot &s : pattern) {
                        constexpr float orbScale = 1.75f;
                        const float half = 12 * orbScale;
                        DrawCircleGradient(int(s.x), int(s.y), 30, {225, 38, 59, 132}, BLANK);
                        DrawTextureEx(orb, {s.x - half, s.y - half}, 0, orbScale, WHITE);
                    }
                EndMode2D();
                DrawRectangle(410, 646, 460, 41, Fade(rgb(0x0e141b), .93f));
                DrawRectangle(424, 674, 432, 4, rgb(0x47343d));
                DrawRectangle(424, 674, 432 * phase / 100, 4, rgb(0xda4a51));
                const char *name = TextFormat("ASH LORD    %d%%", phase);
                DrawText(name, 640 - MeasureText(name, 16) / 2, 655, 16, rgb(0xeae4d7));
                EndDrawing();
            }
            Image image = LoadImageFromScreen();
            check(ExportImage(image, TextFormat("%s-%d.png", sampleArt ? "sample" : "current", phase)));
            UnloadImage(image);
        }
    UnloadTexture(orb);
    UnloadTexture(tile);
}

// Kingdom.exe --escorts N [hero] plays ten seconds against a herald, a shield bearer and their pack in stage N,
// and saves every third frame.
void escorts(Run &r, Views &view, int stage, int hero) {
    r.progress.heroes = {3, 4, 5, 6};
    r.progress.stage = stage;
    check(r.setHero(hero) && r.start());
    auto breed = [&](Trait trait, Kind kind) {
        for (int i = 0; i < int(r.breeds.size()); ++i)
            if (r.breeds[i].stage == stage && r.breeds[i].kind == kind && (trait == Trait::None ? r.breeds[i].trait < Trait::Herald : r.breeds[i].trait == trait)) return i;
        return -1;
    };
    auto add = [&](int which, float x, float y, float hp) {
        Enemy e;
        e.kind = r.breeds[which].kind;
        e.breed = which;
        e.id = 1000 + int(r.enemies.size());
        e.radius = 17 * r.breeds[which].radius;
        e.hp = e.maxHp = hp;
        e.speed = e.kind == Kind::Shooter ? 64 * r.breeds[which].speed : 70.f;
        e.cooldown = 1;
        e.x = r.player.x + x;
        e.y = r.player.y + y;
        if (r.breeds[which].trait == Trait::Guard) e.bulwark = e.maxBulwark = 420, e.facing = PI;
        r.enemies.push_back(e);
    };
    r.fort = {};
    r.enemies.clear();
    add(breed(Trait::Guard, Kind::Walker), 250, 0, 150);
    add(breed(Trait::Herald, Kind::Shooter), 400, -20, 200);
    add(breed(Trait::None, Kind::Shooter), 440, 130, 160);
    for (int i = 0; i < 6; ++i)
        add(breed(Trait::None, i % 3 ? Kind::Walker : Kind::Runner), 330 + 40 * float(i % 3), -190 + 75 * float(i), 160);
    for (int n = 0; n < 600; ++n) {
        r.player.hp = r.player.maxHp;
        if (n == 360) // Then those that blink, where the stage has them.
            for (Kind kind : {Kind::Runner, Kind::Walker})
                if (const int which = breed(Trait::Blink, kind); which >= 0) add(which, kind == Kind::Runner ? -260.f : 260.f, 60, 900);
        r.tick();
        std::erase_if(r.enemies, [](const Enemy &e) { return e.id < 1000; });
        r.newsTime = 0;
        draw(view, false);
        if (n % 3) continue;
        Image img = LoadImageFromScreen();
        check(ExportImage(img, TextFormat("escorts%d-%03d.png", stage, n / 3)));
        UnloadImage(img);
    }
}

// Kingdom.exe --march N sends the foes of stage N, then its boss, at a standing player from both
// sides and saves every fifth frame. It fails when a body that comes closer looks away.
// A real fight with a boss at one of its health bars, as one picture every four ticks.
// With ONLY the boss keeps to that cast of the bar, counted from 0. With -2 the hero stays near, to be struck at close range.
// With -3 the boss loses the bar after a second, and with -4 it dies. FALL is the tick at which it dies whatever it is doing.
void duel(Run &r, Views &view, int stage, int room, int bar, int shots, int only, int fall) {
    r.progress.stage = stage;
    r.progress.bestRoom = room - 1;
    check(r.resume({}, room) && r.boss());
    const bool preview = only <= -Shieldman && only >= -Smith;
    if (preview) {
        check(r.addCard({-only,3}));
        r.post={150,64};
        auto &ally=r.allies.front();
        const auto at=r.station(0);
        ally.x=at.x;
        ally.y=at.y;
    }
    const int bars = int(r.bossOf(*r.boss()).phases.size());
    for (auto &e : r.enemies)
        if (e.kind == Kind::Boss) e.hp = e.maxHp * (1 - (float(bar) + .01f) / float(bars)), e.wrath = std::max(0, bar - 1);
    const bool queen = r.bossOf(*r.boss()).style==Style::Abyss;
    const bool reaper = r.bossOf(*r.boss()).style==Style::Scythe;
    const bool sand=r.bossOf(*r.boss()).style==Style::Sand;
    const bool frost=r.bossOf(*r.boss()).style==Style::Frost;
    const bool sun=r.bossOf(*r.boss()).style==Style::Sun;
    const bool jelly=r.bossOf(*r.boss()).style==Style::Crystal;
    if ((queen || reaper || sand || frost || sun || jelly) && only>=0)
        for (auto &e:r.enemies)
            if (e.kind==Kind::Boss) e.wrath=bar;
    if (sun && only>=10 && only<=14) r.sun.preview=Run::BlackSun::Move(only-10);
    else if (jelly && only>=10 && only<=14) r.slime.preview=Run::Slime::Move(only-10);
    else if (frost && only>=10 && only<=14) r.dragon.preview=Run::Dragon::Move(only-10);
    else if (sand && only>=10 && only<=14) r.sand.preview=Run::Scorpion::Move(only-10);
    else if (reaper && only>=10 && only<=14) r.reaper.preview=Run::Reaper::Move(only-10);
    else if (queen && only>=10 && only<=15) r.queen.preview=Run::Queen::Move(only-10);
    else if (only >= 0)
        for (auto &b : r.bosses)
            if (&b == &r.bossOf(*r.boss())) b.phases.at(bar) = {b.phases.at(bar).at(only)};
    if (sun && only>=0 && only<10) { r.sun.special=true; r.sun.singles=3; }
    if (jelly && only>=0 && only<10) r.slime.special=true;
    if (frost && only>=0 && only<10) r.dragon.special=true;
    if (sand && only>=0 && only<10) r.sand.special=true;
    InitAudioDevice();
    Sounds sounds(fs::path(KINGDOM_ROOT) / "assets_custom/sfx");
    std::ofstream log("sounds.txt"); // Second, file, volume, pitch, pan. tools/boss_show.py puts them together.
    int frame = 0;
    sounds.heard = [&](const std::string &file, float volume, float pitch, float pan) {
        log << float(frame) / 60 << ' ' << file << ' ' << volume << ' ' << pitch << ' ' << pan << '\n';
    };
    double queenDraw=0;
    int queenPeak=0;
    const float near = queen && only== -5 ? 520.f : only == -2 || ((queen || sun || jelly) && only==12) ? 120.f : 250.f;
    r.player.damage = preview ? 6 : 0;
    for (int i = 0; i < shots * 4; ++i, ++frame) {
        r.player.hp = r.player.maxHp = 1000;
        const Enemy *lord = r.boss();
        const Enemy last = lord ? *lord : Enemy{};
        if (i == fall)
            for (auto &e : r.enemies) if (e.kind == Kind::Boss) e.hp = 0;
        if (i == 60 && only <= -3 && !preview)
            for (auto &e : r.enemies)
                if (e.kind == Kind::Boss) e.hp = only == -4 ? 0.f : e.maxHp * (1 - float(e.wrath + 1) / float(bars));
        const float x = lord ? lord->x - r.player.x : 0, y = lord ? lord->y - r.player.y : 0, far = std::max(1.f, std::hypot(x, y));
        const float in = far > near + 40 ? .8f : far < near - 40 ? -.8f : 0; // Circles at a distance that keeps both in sight.
        if (preview) {
            if (i%85==0) {
                for (int j=0;j<4;++j) {
                    Enemy foe{};
                    foe.x=r.player.x+(-only==Mortar ? 378 : 196)+j*28;
                    foe.y=r.player.y+60+30*(j%2);
                    foe.id=5000+i+j;
                    foe.hp=foe.maxHp=60;
                    foe.speed=55;
                    foe.radius=18;
                    r.enemies.push_back(foe);
                }
            }
            if (-only==Shieldman && i%16==0 && !r.allies.empty()) {
                const auto &a = r.allies.front();
                r.shots.push_back({a.x+100,a.y,-260,0,9,1,1,true});
            }
            r.tick();
        } else if (queen && only==-5) r.tick(-x/far,-y/far);
        else r.tick(-y / far * .7f + x / far * in, x / far * .7f + y / far * in);
        if (lord && !r.boss()) view.bidFarewell(last);
        sounds.update(r, .64f, 1.f / 60);
        const double start=GetTime();
        draw(view, false);
        if (queen) {
            queenDraw+=GetTime()-start;
            queenPeak=std::max(queenPeak,int(std::count_if(r.shots.begin(),r.shots.end(),
                [](const Shot &s){ return s.hostile; })));
        }
        if (i % 4) continue;
        Image img = LoadImageFromScreen();
        check(ExportImage(img, TextFormat("duel%03d.png", i / 4)));
        UnloadImage(img);
    }
    if (queen && frame)
        std::printf("Queen draw %.2f ms, peak %d hostile shots\n",queenDraw*1000/frame,queenPeak);
}
void march(Run &r, Views &view, int stage) {
    r.progress.stage = stage;
    check(r.start());
    int saved = 0, seen = 0;
    std::vector<int> herd;
    for (int i = 0; i < int(r.breeds.size()); ++i)
        if (r.breeds[i].stage == stage) herd.push_back(i);
    for (int part = 0; part < 2; ++part) {
        std::vector<Enemy> pack;
        for (int i = 0; i < 2 * (part ? 1 : int(herd.size())); ++i) {
            Enemy e;
            e.kind = part ? Kind::Boss : r.breeds[herd[i / 2]].kind;
            e.breed = part ? -1 : herd[i / 2];
            e.id = 1000 + i;
            e.radius = part ? 47.f : 17.f;
            e.hp = e.maxHp = 1e6f;
            e.speed = part ? 70.f : 85.f;
            e.cooldown = 2;
            e.x = r.player.x + (i % 2 ? 1 : -1) * (part ? 480.f : 420.f);
            e.y = r.player.y + (part ? 0.f : (float(i / 2) - float(herd.size() - 1) / 2) * 75.f);
            pack.push_back(e);
        }
        r.enemies = pack;
        for (int n = 0; n < 200; ++n) {
            r.player.hp = r.player.maxHp = 1e6f;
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
#endif
} // namespace
#ifdef __EMSCRIPTEN__
namespace {
// Lives until the page closes, because the browser calls frame() after main() has returned.
struct Page {
    Art art{"/assets_local/arena", "/assets_custom/maps"};
    Run run{"/data", std::random_device{}()};
    Save save;
    Views view;
    Jukebox music{"/data/music.json", "/assets_cc0/music"};
    Sounds sounds{"/assets_custom/sfx"};
    Page() : save(at("/saves/arena.json")), view(run, art, save, (run.applyLocks(), !save.read(run))) {
        art.fx.load("/assets_custom/fx/fx.png");
        view.attachSounds(sounds);
        web::askName(true);
    }
    static Save at(const fs::path &file) {
        web::restore(file.parent_path());
        Save s;
        s.file = file;
        return s;
    }
    void frame() {
        if (const auto [w, h] = web::view(); w != GetScreenWidth() || h != GetScreenHeight()) SetWindowSize(w, h);
        draw(view, true);
        music.update(run, view.onTitle(), view.loudness(), GetFrameTime());
    }
};
Page *page{};
} // namespace
extern "C" EMSCRIPTEN_KEEPALIVE void kingdomLeave() { // Called by the page as it is hidden or closed, see Web.cpp.
    if (page) page->view.leave();
}
int main() try {
    SetTraceLogLevel(LOG_WARNING);
    const auto [w, h] = web::view();
    InitWindow(w, h, "Kingdom  |  Cổng Nhật Thực");
    if (!IsWindowReady()) return 1;
    SetExitKey(KEY_NULL);
    page = new Page;
    emscripten_set_main_loop([] { page->frame(); }, 0, false);
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    emscripten_run_script("Module.onAbort()");
    return 1;
}
#else
int main(int argc, char **argv) try {
    std::string mode = argc > 1 ? argv[1] : "";
    bool capture = mode == "--capture", test = capture || mode == "--smoke";
#ifdef KINGDOM_DEV
    const bool showcase = mode == "--effects" && argc > 2;
    const bool strike = mode == "--blows" && argc > 2;
    const bool parade = mode == "--march" && argc > 2;
    const bool dueling = mode == "--duel" && argc > 4;
    const bool escorted = mode == "--escorts" && argc > 2;
    const bool style = mode == "--style-sample";
    const bool bossVideo = (mode == "--boss-video" || mode == "--boss-phases") && argc > 3;
    test |= mode == "--signatures" || showcase || strike || parade || dueling || escorted || style || bossVideo;
#endif
    SetConfigFlags(test ? FLAG_WINDOW_HIDDEN : FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Kingdom  |  Eclipse");
    if (!IsWindowReady()) return 1;
    struct Window {
        ~Window() { CloseWindow(); }
    } window;
    SetExitKey(KEY_NULL);
    if (!test) {
        SetWindowMinSize(960, 540);
    }
    fs::path base = GetApplicationDirectory(), source = KINGDOM_ROOT;
    auto data = fs::is_regular_file(base / "data/arena.json") ? base / "data" : source / "data";
    auto assets = base / "assets_local/arena";
    if (!fs::is_directory(assets)) assets = source / "assets_local/arena";
    auto maps = base / "assets_custom/maps";
    if (!fs::is_directory(maps)) maps = source / "assets_custom/maps";
    Art art(assets, maps);
    check(!test || (art.has("swamptree") && art.has("heaventree") && art.has("hellbrazier") && art.has("voidgate") && art.has("blacksun")));
    auto sheet = base / "assets_custom/fx/fx.png";
    if (!fs::is_regular_file(sheet)) sheet = source / "assets_custom/fx/fx.png";
    art.fx.load(sheet);
    check(!test || art.fx.spells.ready());
    if (test) {
        for (int id : {6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 25, 26, 27, 28, 29, 30, 31, 32})
            check(art.has("card" + std::to_string(id)));
        for (auto key : {"eclipseseal", "chestroom", "chestwood", "chestgold", "dropheart", "dropmagnet",
                         "dropxp0", "dropxp1", "dropxp2", "coin", "shard", "bagicon", "treeheal",
                         "weapon1", "weapon2", "weapon3", "weapon4"})
            check(art.has(key));
    }
    check(!test || art.fx.ready());
    Run r(data, test ? 42 : std::random_device{}());
    Save save;
    save.file = test ? fs::temp_directory_path() /
                           ("kingdom-arena-" + std::to_string(std::random_device{}()) + ".json")
                     : base / "saves/arena.json";
    if (!test) r.applyLocks();
    Views view(r, art, save, !test && !save.read(r));
    auto list = base / "data/music.json";
    if (!fs::is_regular_file(list)) list = source / "data/music.json";
    auto tracks = base / "assets_cc0/music";
    if (!fs::is_directory(tracks)) tracks = source / "assets_cc0/music";
    auto sfx = base / "assets_custom/sfx";
    if (!fs::is_directory(sfx)) sfx = source / "assets_custom/sfx";
#ifdef KINGDOM_DEV
    if (bossVideo) {
        captureBossVideo(data, sheet, argv[2], argv[3], mode == "--boss-phases");
        return 0;
    }
    if (style) {
        styleSample(r, art, source / "assets_custom/style_sample");
        return 0;
    }
    if (mode == "--signatures") {
        signatures(r, art);
        return 0;
    }
    if (showcase) {
        effects(r, view, art, std::clamp(std::atoi(argv[2]), 0, 9));
        return 0;
    }
    if (strike) {
        blows(r, view, std::clamp(std::atoi(argv[2]), 0, 6), argc > 3 ? std::clamp(std::atoi(argv[3]), 0, Run::heroCount - 1) : 1);
        return 0;
    }
    if (dueling) {
        art.fx.steady = true;
        duel(r, view, std::clamp(std::atoi(argv[2]), 1, stageCount), std::clamp(std::atoi(argv[3]), 2, int(Run::lastRoom)), std::max(0, std::atoi(argv[4])),
             argc > 5 ? std::atoi(argv[5]) : 90, argc > 6 ? std::atoi(argv[6]) : -1, argc > 7 ? std::atoi(argv[7]) : -1);
        return 0;
    }
    if (escorted) {
        escorts(r, view, std::clamp(std::atoi(argv[2]), 1, stageCount), argc > 3 ? std::clamp(std::atoi(argv[3]), 0, Run::heroCount - 1) : 0);
        return 0;
    }
    if (parade) {
        march(r, view, std::clamp(std::atoi(argv[2]), 1, stageCount));
        return 0;
    }
#endif
    art.fx.steady = test;
    if (test) {
        fullBatch();
        smoke(r, view, art, save, capture);
        listen(r, list, tracks);
        hear(r, list, tracks, sfx);
    } else {
        Jukebox music(list, tracks);
        Sounds sounds(sfx);
        view.attachSounds(sounds);
        for (view.applySettings(); !WindowShouldClose() && !view.closing();) {
            draw(view, true);
            music.update(r, view.onTitle(), view.loudness(), GetFrameTime());
        }
        view.leave();
    }
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
#endif
