// Secondary weapons use the same simulation and damage ledger as the main attack.
#include "arena/Run.hpp"

#include <iostream>
#include <stdexcept>

namespace {
using namespace arena;
using Path = std::filesystem::path;

void check(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}

Run room(const Path &data, Weapon weapon) {
    Run r(data, 42);
    check(r.setHero(1) && r.start(), "Could not start knight fixture");
    r.tick(); // Consume the first spawn so that the next tick has only our targets.
    r.enemies.clear();
    r.weapon = weapon;
    r.weaponCooldown = 0;
    return r;
}

void dummy(Run &r, float dx, float dy = 0) {
    Enemy e;
    e.id = 9000 + int(r.enemies.size());
    e.x = r.player.x + dx;
    e.y = r.player.y + dy;
    e.hp = e.maxHp = 1000;
    e.radius = 8;
    r.enemies.push_back(e);
}

bool hit(const Run &r, int i) {
    const auto &e = r.enemies.at(i);
    return e.hp > 0 && e.hp < e.maxHp;
}

void automatic(const Path &data, Weapon weapon) {
    auto r = room(data, weapon);
    r.tick();
    check(r.weaponFx.empty() && r.weaponCooldown <= 0, "No target should not spend an attack");
    // All targets are outside the knight's melee range.
    dummy(r, 145);
    dummy(r, 310);
    dummy(r, 157, 68);
    dummy(r, -150);
    dummy(r, 550);
    r.tick();
    check(hit(r, 0) && !hit(r, 4), "Auto attack ignored its reach");
    check(r.weaponFx.size() == 1 && r.weaponFx.front().type == weapon && !r.weaponFx.front().dash,
          "Automatic strike must show one matching effect");
    check(r.journal.damage.at(Run::heroCard(r.hero) + 1) > 0, "Damage missing from the hero ledger");
    if (weapon == Weapon::Chakram)
        check(hit(r, 3) && !hit(r, 1), "Chakram must hit both sides of its circle");
    if (weapon == Weapon::Spear)
        check(hit(r, 1) && !hit(r, 2) && !hit(r, 3), "Spear must pierce only along the attack line");
    if (weapon == Weapon::Lantern)
        check(hit(r, 2) && !hit(r, 3) && r.enemies[2].burn > 0, "Lantern should ignite the target cluster");
    if (weapon == Weapon::Frost)
        check(hit(r, 2) && !hit(r, 3) && r.enemies[2].chill > 0 && r.enemies[2].slow > 0,
              "Frost should slow the target cluster");

    const float cooldown = r.weaponCooldown, remaining = r.weaponFx.front().remaining;
    r.phase = Phase::Cards;
    r.tick(1, 0, true);
    check(r.weaponCooldown == cooldown && r.weaponFx.front().remaining == remaining, "Weapon ticked during draft");
    r.phase = Phase::Playing;
    r.tick();
    check(r.weaponCooldown > 0 && r.weaponCooldown < cooldown && r.weaponFx.size() == 1,
          "Automatic weapon should wait for cooldown");
    for (int i = 0; i < 40; ++i) r.tick();
    check(r.weaponFx.empty(), "Spent effect never expired");
}

void dash(const Path &data, Weapon weapon) {
    auto r = room(data, weapon);
    r.weaponCooldown = 2;
    dummy(r, 142);
    dummy(r, 0, 180);
    // The spear travels farther on a dash. A high-health boss is immune to knockback.
    if (weapon == Weapon::Spear) dummy(r, 470);
    if (weapon == Weapon::Chakram) {
        dummy(r, -154);
        r.enemies.back().kind = Kind::Boss;
        r.enemies.back().daze = 1; // No boss movement during this check.
    }
    const auto x = r.enemies.front().x;
    const auto back = r.enemies.back().x;
    r.tick(1, 0, true);
    check(r.weaponFx.size() == 1 && r.weaponFx.front().type == weapon && r.weaponFx.front().dash,
          "A dash must trigger its own effect even during auto cooldown");
    check(hit(r, 0), "Dash attack missed its target");
    if (weapon == Weapon::Chakram)
        check(r.enemies.front().x > x && hit(r, 2) && r.enemies.back().x == back,
              "Chakram dash should knock back ordinary enemies only");
    if (weapon == Weapon::Spear) check(!hit(r, 1) && hit(r, 2), "Spear dash ignored direction or reach");
    if (weapon == Weapon::Lantern) check(r.enemies.front().burn > 0, "Lantern dash did not ignite");
    if (weapon == Weapon::Frost) check(r.enemies.front().daze > 0, "Frost dash did not stun");
    for (int i = 0; i < 5; ++i) r.tick(1, 0, true);
    check(r.weaponFx.size() == 1, "A held dash must not retrigger the weapon");
    r.player.hp = 0;
    r.tick();
    check(r.start() && r.weapon == weapon && r.weaponFx.empty(), "Retry lost gear or retained old effects");
}
} // namespace

int main(int argc, char **argv) try {
    check(argc == 2, "Usage: weapons_tests <dataDir>");
    const Path data = argv[1];
    auto bare = room(data, Weapon::None);
    dummy(bare, 145);
    bare.tick(1, 0, true);
    check(bare.weaponFx.empty() && !hit(bare, 0), "Unequipped hero used a secondary weapon");
    for (auto weapon : {Weapon::Chakram, Weapon::Spear, Weapon::Lantern, Weapon::Frost}) {
        automatic(data, weapon);
        dash(data, weapon);
    }
    std::cout << "Checked four weapons, their dash skills, cooldowns and retry.\n";
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
