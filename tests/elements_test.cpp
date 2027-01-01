// Elements of heroes and soldiers: burning, slowing, and lightning that jumps once.
#include "arena/Run.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace arena;
using Path = std::filesystem::path;

void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

// A quiet room with bodies placed at offsets from the player.
Run stage(const Path &data, int hero, std::vector<Vec> bodies, std::vector<Pick> cards = {}) {
    Run run(data, 5);
    run.progress.heroes = {3, 4, 5, 6};
    check(run.setHero(hero), "Could not pick a hero");
    run.progress.bestRoom = 1;
    check(run.resume(cards, 2), "Could not start a room");
    run.allies.clear();
    int id = 9000;
    for (Vec at : bodies) {
        Enemy e;
        e.id = ++id;
        e.x = run.player.x + at.x;
        e.y = run.player.y + at.y;
        e.radius = 10;
        e.hp = e.maxHp = 1e4f; // Small enough for a float to hold every tick of a fire.
        run.enemies.push_back(e);
    }
    return run;
}
Enemy &body(Run &run, int n) {
    for (auto &e : run.enemies)
        if (e.id == 9001 + n) return e;
    throw std::runtime_error("Body vanished");
}
float lost(Run &run, int n) { return body(run, n).maxHp - body(run, n).hp; }
// One shot of a card placed right on the first body, with the hero's own weapon idle.
void hit(Run &run, int card, float damage) {
    const auto &e = body(run, 0);
    Shot shot{e.x, e.y, 0, 0, 2, damage, 1};
    shot.card = card;
    run.shots.push_back(shot);
    run.tick();
}

void owners(const Path &data) {
    Run run(data, 1);
    run.progress.heroes = {3, 4, 5, 6};
    const std::array all{Element::Storm, Element::Ice, Element::Fire, Element::Storm, Element::Fire, Element::Ice};
    const std::array<Element, Run::heroCount> heroes{Element::Storm, Element::Ice, Element::Fire, Element::Ice,
                                                     Element::Storm, Element::Fire, Element::Storm};
    for (int c = 0; c < int(run.catalog.size()); ++c) {
        const std::array recruits{Element::Ice,Element::Fire,Element::Fire,Element::Storm,Element::Ice,Element::Storm};
        const Element expected = c>=Shieldman && c<=Smith ? recruits[c-Shieldman] : c < 6 ? all[c] : c < 15 || c > 32 ? Element::None : heroes[Run::ownerOf(c)];
        if (c != 14) check(run.element(c) == expected, "Card has the wrong element");
    }
    check(run.element(-1) == Element::None, "Unknown source has an element");
    for (int hero = 0; hero < Run::heroCount; ++hero) {
        run.setHero(hero);
        check(run.element(14) == heroes[hero] && run.kindred(Run::heroCard(hero)) && run.kindred(Run::heroCard(hero, 2)) && !run.kindred(6), "Mirror ignores the hero");
        int same = 0;
        for (int c = 3; c < 6; ++c)
            same += run.kindred(c);
        check(same == 1, "Each hero should have one kindred soldier");
    }
}

// Far bodies keep the hero idle: the knight has short reach, so he hosts the direct checks.
void storm(const Path &data) {
    Run run = stage(data, 1, {{400, 0}, {480, 0}, {510, 0}, {760, 0}});
    hit(run, 3, 100);
    check(std::abs(lost(run, 0) - 100) < .5f && std::abs(lost(run, 1) - 30) < .5f, "Lightning did not jump");
    check(lost(run, 2) == 0 && lost(run, 3) == 0, "Lightning jumped twice or too far");
    int arcs = 0;
    for (auto &c : run.cues)
        arcs += c.type == Cue::Arc;
    check(arcs == 1, "Expected one visible bolt");
    Run alone = stage(data, 1, {{400, 0}});
    hit(alone, 3, 100);
    check(std::abs(lost(alone, 0) - 100) < .5f, "Lightning struck its own source");
}

void ice(const Path &data) {
    Run run = stage(data, 1, {{400, 0}, {400, 200}});
    for (int i = 0; i < 2; ++i)
        body(run, i).speed = 100;
    hit(run, 5, 1);
    check(body(run, 0).chill > 0 && body(run, 1).chill == 0, "Ice reached the wrong body");
    const float x0 = body(run, 0).x, x1 = body(run, 1).x, y1 = body(run, 1).y;
    for (int i = 0; i < 30; ++i)
        run.tick();
    const float slow = x0 - body(run, 0).x, plain = std::hypot(x1 - body(run, 1).x, y1 - body(run, 1).y);
    check(slow < plain * .7f && slow > plain * .5f, "Kindred ice should slow by 37.5%");
    for (int i = 0; i < 70; ++i)
        run.tick();
    check(body(run, 0).chill <= 0 && body(run, 0).slow == 0, "Ice never thawed");

    Run bossRun(data, 5);
    bossRun.setHero(1);
    bossRun.progress.bestRoom = 2;
    check(bossRun.resume({}, 3), "Could not reach a boss");
    auto &boss = bossRun.enemies.front();
    Shot shot{boss.x, boss.y, 0, 0, 2, 1, 1};
    shot.card = 5;
    bossRun.shots.push_back(shot);
    bossRun.tick();
    check(bossRun.boss()->slow > 0 && bossRun.boss()->slow < .2f, "Bosses should resist the cold");
}

void fire(const Path &data) {
    std::array<float, 2> burned{};
    for (int i = 0; i < 2; ++i) {
        // The same cannon hit, with a hero of another element and then of its own.
        Run run = stage(data, i ? 2 : 1, {{400, 0}});
        run.player.damage = 0;
        hit(run, 4, 100);
        const float first = lost(run, 0);
        for (int n = 0; n < 240; ++n)
            run.tick();
        burned[i] = lost(run, 0) - first;
        check(body(run, 0).burn <= 0, "Fire never went out");
    }
    check(std::abs(burned[0] - 36) < 1.5f, "Fire should add 12% a second for three seconds");
    check(std::abs(burned[1] / burned[0] - 1.5f) < .05f, "Kindred fire should burn half again as hot");
    // A weak spark must not cool a strong blaze, and burning must not feed itself.
    Run run = stage(data, 1, {{400, 0}});
    hit(run, 4, 100);
    const float power = body(run, 0).burnPower;
    hit(run, 4, 1);
    check(body(run, 0).burnPower == power, "A spark changed a stronger fire");
}

// Every element at once in a late room: enough bolts to matter, within the limits of the view.
void crowd(const Path &data) {
    for (int hero = 0; hero < Run::heroCount; ++hero) {
        Run run(data, 11);
        run.setHero(hero);
        run.progress.stage = 3;
        run.progress.bestRoom = 1;
        check(run.resume({{3, 4}, {3, 4}, {4, 4}, {4, 4}, {5, 4}, {5, 4}}, 2), "No late room");
        std::size_t shots = 0, arcs = 0;
        while (run.phase == Phase::Playing || (run.phase == Phase::Cards && run.rolled)) {
            if (run.phase == Phase::Cards) {
                check(run.choose(2), "Could not take a level-up card");
                continue;
            }
            run.player.hp = run.player.maxHp = 1e6f;
            run.portal = {};
            run.tick(std::cos(run.elapsed), std::sin(run.elapsed));
            shots = std::max(shots, run.shots.size());
            check(run.cues.size() <= Run::maxCues, "Too many cues");
            for (auto &c : run.cues)
                arcs += c.type == Cue::Arc;
            run.cues.clear();
            for (auto &e : run.enemies)
                check(std::isfinite(e.x) && std::isfinite(e.hp) && e.slow >= 0 && e.slow < .8f, "Broken enemy state");
        }
        check(arcs > 0, "Archers never called lightning");
        std::cout << "Hero " << hero << ": " << shots << " shots at most, " << arcs / 300 << " bolts a second\n";
    }
}
} // namespace

int main(int argc, char **argv) try {
    check(argc == 2, "Usage: elements_tests <dataDir>");
    const Path data(argv[1]);
    owners(data);
    storm(data);
    ice(data);
    fire(data);
    crowd(data);
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
