#include "gameplay/Game.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <iostream>
#include <stdexcept>

namespace {
using namespace kingdom;
using Path = std::filesystem::path;

void check(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

void step(Game &g, int ticks) {
    while (ticks-- > 0)
        g.tick();
}

Unit &unit(Game &g, int id) {
    auto *u = g.find(id);
    if (!u) throw std::runtime_error("Expected a live test unit");
    return *u;
}

// Retain map geometry and production stats, but isolate the actors under test.
Game sandbox(const Path &data) {
    Game g(data);
    g.units.clear();
    g.countdown = 3600;
    return g;
}

void retaliation(const Path &data, Order order) {
    Game g = sandbox(data);
    const Cell post = g.world.mines.front().cell;
    const int guard = g.spawn("miner", {11, 91}, false);
    check(g.command(guard, order, post), "Post rejected");
    step(g, 120);
    const bool working = order == Order::Gather;
    check(unit(g, guard).cell() == post && unit(g, guard).mining == working, "Wrong activity at post");

    const int caster = g.spawn("shaman", {11, 92}, true);
    g.tick();
    check(!g.shots.empty() && !unit(g, guard).retaliating && unit(g, guard).target < 0,
          "WAIT/GATHER initiated combat before taking a hit");
    for (int i = 0; i < 60 && unit(g, guard).hp == unit(g, guard).maxHp; ++i)
        g.tick();
    check(unit(g, guard).hp < unit(g, guard).maxHp && unit(g, guard).retaliating &&
              unit(g, guard).target == caster && !unit(g, guard).mining,
          "No immediate response to missile");
    bool pursued = false;
    for (int i = 0; i < 420; ++i) {
        g.tick();
        const Cell c = unit(g, guard).cell();
        pursued |= c != post;
        check(std::hypot(c.x - post.x, c.y - post.y) <= unit(g, guard).leash,
              "Retaliation exceeded leash");
    }
    const Unit &u = unit(g, guard);
    check(pursued && !g.find(caster), "Guard failed to pursue and kill attacker");
    check(!u.retaliating && u.order == order && u.target < 0 && u.cell() == post && u.mining == working,
          "Guard failed to resume previous task");
}

void orders(const Path &data) {
    Game g = sandbox(data);
    const int id = g.spawn("sword", {9, 91}, false);
    check(g.command(id, Order::Gather), "Automatic gather rejected");
    step(g, 180);
    check(unit(g, id).mining && unit(g, id).cell() == g.world.mines.front().cell,
          "No automatic mine selection");
    const int near = g.spawn("grunt", {11, 90}, true);
    const int far = g.spawn("grunt", {11, 92}, true);
    g.damage(id, far, 1);
    g.damage(id, near, 1);
    check(unit(g, id).retaliating && unit(g, id).target == far, "Lost first attacker lock");
    check(g.command(id, Order::Wait) && !unit(g, id).retaliating && unit(g, id).target < 0,
          "New order failed to cancel retaliation");
    check(g.command(id, Order::Attack, std::nullopt, far), "Priority order rejected");
    g.tick();
    check(unit(g, id).target == far, "Priority lost to nearer enemy");
    check(!g.command(near, Order::Wait) && !g.command(id, Order::Attack, std::nullopt, id),
          "Invalid faction order accepted");

    Game chase = sandbox(data);
    const Cell origin{10, 91};
    const int guard = chase.spawn("miner", origin, false);
    const int foe = chase.spawn("shaman", {13, 91}, true);
    check(chase.command(guard, Order::Wait), "WAIT rejected");
    chase.damage(guard, foe, 1);
    step(chase, 25);
    check(unit(chase, guard).cell() != origin, "No pursuit");
    // Keep the foe inside detection radius but just outside the anchor leash.
    unit(chase, guard).xAttack = 10;
    unit(chase, foe).x = 17.5f;
    chase.tick();
    check(!unit(chase, guard).retaliating && unit(chase, guard).target < 0,
          "Leash failed to release target");
    step(chase, 90);
    check(unit(chase, guard).cell() == origin, "Lost target without returning to post");
}

void forbiddenZone(const Path &data) {
    Game g = sandbox(data);
    const int guard = g.spawn("archer", g.world.spawn, false);
    const Cell barrier{95, 4};
    const int foe = g.spawn("grunt", barrier, true);
    check(guard > 0 && foe > 0 && g.world.forbidden(barrier), "Invalid exclusion fixture");
    for (auto order : {Order::Wait, Order::Gather, Order::Attack}) {
        check(!g.command(guard, order, g.world.portal) && !g.command(guard, order, barrier),
              "Issued order into exclusion zone");
    }
    check(!g.command(guard, Order::Attack, std::nullopt, foe), "Prioritized forbidden enemy");
    g.tick();
    check(g.shots.empty() && unit(g, guard).target < 0, "Auto-attack targeted forbidden cell");
    check(g.command(guard, Order::Wait), "WAIT rejected at barrier");
    g.damage(guard, foe, 1);
    check(!unit(g, guard).retaliating && unit(g, guard).target < 0, "Retaliated into exclusion zone");
    check(g.spawn("miner", barrier, false) < 0 && g.spawn("grunt", g.world.portal, true) < 0,
          "Spawned on protected tile");
}

void missiles(const Path &data) {
    Game g = sandbox(data);
    const int archer = g.spawn("archer", {13, 86}, false);
    const int foe = g.spawn("grunt", {16, 86}, true);
    g.tick();
    check(unit(g, archer).target < 0 && g.shots.empty(), "Acquired enemy through mountain");
    // Even a missile already in flight must stop if its route crosses a mountain.
    g.shots.push_back({13.5f, 86.5f, false, archer, foe, 13, 1000});
    step(g, 8);
    check(g.shots.empty() && unit(g, foe).hp == unit(g, foe).maxHp, "Missile pierced mountain");

    Game forest = sandbox(data);
    const int bow = forest.spawn("archer", {13, 89}, false);
    const int victim = forest.spawn("grunt", {14, 89}, true);
    unit(forest, victim).cooldown = 10;
    unit(forest, victim).hp = unit(forest, victim).maxHp = 1000;
    forest.tick();
    const float ambush = unit(forest, bow).power * (1 + forest.world.ambushBonus);
    check(forest.shots.size() == 1 && forest.shots.front().power == ambush,
          "Wrong opening ambush damage");
    check(unit(forest, bow).reveal == forest.world.revealDuration, "Archer did not reveal on launch");
    step(forest, 10);
    check(unit(forest, victim).hp == unit(forest, victim).maxHp - ambush, "Incorrect missile impact");
    unit(forest, bow).cooldown = 0;
    forest.tick();
    check(forest.shots.size() == 1 && forest.shots.front().power == unit(forest, bow).power,
          "Repeated ambush while revealed");
    check(forest.command(bow, Order::Wait), "Could not stop archer for reveal test");
    const int duration = static_cast<int>(std::ceil(forest.world.revealDuration * 60));
    step(forest, duration - 1);
    check(unit(forest, bow).reveal > 0, "Reveal expired early");
    forest.tick();
    check(unit(forest, bow).reveal == 0, "Reveal did not expire");

    Game hidden = sandbox(data);
    const int miner = hidden.spawn("miner", {15, 89}, false);
    const int shaman = hidden.spawn("shaman", {12, 89}, true);
    check(hidden.command(miner, Order::Wait) && !hidden.seen(unit(hidden, shaman)),
          "Two layers of forest should hide the caster");
    hidden.world.forestMiss = 0; // Isolate visibility and retaliation from dodge rolls.
    hidden.tick();
    check(!hidden.shots.empty() && hidden.seen(unit(hidden, shaman)),
          "Caster stayed hidden after firing");
    step(hidden, 30);
    check(unit(hidden, miner).retaliating && unit(hidden, miner).target == shaman,
          "Concealment blocked retaliation against revealed attacker");
}

void capAndSiege(const Path &data) {
    Game g(data);
    check(g.cap == 30, "Unexpected population cap");
    const Cell start = g.world.starts.front();
    const int extra = g.cap - static_cast<int>(g.units.size());
    for (int i = 0; i < extra; ++i)
        check(g.spawn("sword", start, false) > 0, "Cap reached too early");
    check(g.spawn("miner", start, false) < 0, "Exceeded population cap");
    const int grunt = g.spawn("grunt", g.world.spawn, true);
    check(grunt > 0, "Player cap blocked enemy spawn");
    g.damage(g.units.front().id, grunt, 10000);
    g.tick();
    check(g.spawn("archer", start, false) > 0, "Dead soldier occupied population slot");

    Game early = sandbox(data);
    const int count = early.nextGrunts() + early.nextShamans();
    early.callWave();
    check(early.wave == 1 && early.queued() + static_cast<int>(early.units.size()) == count,
          "Early wave differs from preview");
    for (int i = 0; i < 600 && early.queued() > 0; ++i)
        early.tick();
    check(!early.queued() && static_cast<int>(early.units.size()) == count, "Wave did not fully deploy");

    Game siege = sandbox(data);
    const int raider = siege.spawn("grunt", siege.world.spawn, true);
    for (int i = 0; i < 60 * 120 && siege.keepHp == siege.keepMax; ++i) {
        siege.tick();
        Cell c = unit(siege, raider).cell();
        check(c.x >= siege.world.keep.x && c.y <= siege.world.keep.y, "Enemy flanked keep");
    }
    check(siege.keepHp < siege.keepMax, "Unopposed raider failed to hit keep");
    siege.keepHp = 1;
    step(siege, 120);
    check(siege.defeat && !siege.victory && siege.keepHp == 0, "Expected defeat after keep destruction");
}

bool campaign(const Path &data, const char *label, std::initializer_list<Cell> posts = {}) {
    Game g(data);
    check(g.maxWaves == 12, "Unexpected campaign length");
    std::size_t index = 0;
    for (Cell post : posts)
        check(g.command(g.units.at(index++).id, Order::Attack, post), "Invalid campaign formation");
    int ticks = 0;
    while (!g.victory && !g.defeat && ticks < 60 * 600) {
        g.tick();
        ++ticks;
        for (const auto &u : g.units)
            check(g.world.passable(u.cell(), u.enemy), "Illegal unit position in campaign");
    }
    std::cout << label << ": " << ticks / 60.0 << "s, wave " << g.wave << ", keep " << g.keepHp << '/'
              << g.keepMax << ", survivors "
              << std::count_if(g.units.begin(), g.units.end(), [](const Unit &u) { return !u.enemy; })
              << ", victory " << g.victory << ", defeat " << g.defeat << '\n';
    check(g.victory != g.defeat, "Campaign stalled");
    if (g.victory) {
        check(g.wave == g.maxWaves && !g.queued() && g.keepHp > 0 && !g.nextGrunts() &&
                  !g.nextShamans() &&
                  std::none_of(g.units.begin(), g.units.end(), [](const Unit &u) { return u.enemy; }),
              "Premature victory");
        g.callWave();
        check(g.wave == g.maxWaves && !g.queued(), "Triggered extra wave after victory");
    }
    return g.victory;
}
} // namespace

int main(int argc, char **argv) try {
    check(argc == 2, "Usage: gameplay_tests <dataDir>");
    const Path data(argv[1]);
    retaliation(data, Order::Wait);
    retaliation(data, Order::Gather);
    orders(data);
    forbiddenZone(data);
    missiles(data);
    capAndSiege(data);
    campaign(data, "Default deployment");
    // Starting-unit posts after selecting the full group and issuing one rally command.
    const bool pass =
        campaign(data, "Rally at 17,89",
                 {{16, 89}, {16, 90}, {17, 90}, {16, 88}, {17, 89}, {17, 88}, {18, 89}, {18, 88}});
    const bool wood = campaign(data, "Rally at 12,88",
                               {{13, 88}, {12, 89}, {12, 88}, {11, 89}, {11, 88}, {11, 87}, {12, 87}, {13, 87}});
    check(pass || wood, "Neither tested formation can finish map 1");
    // A ranged duel at a mountain corner used to hold the final wave indefinitely.
    campaign(data, "Rally at 13,88",
             {{14, 89}, {14, 88}, {13, 89}, {12, 89}, {12, 88}, {13, 88}, {12, 87}, {13, 87}});
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
