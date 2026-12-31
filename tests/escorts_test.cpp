// Heralds and shield bearers: who is roused, which side a shield covers, and where they appear.
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace arena;
namespace {
std::filesystem::path data;
int failures = 0;
void rule(bool ok, const char *what) {
    if (!ok) std::cout << "BROKEN: " << what << '\n', ++failures;
}
int breedOf(const Run &r, Trait trait) {
    for (int i = 0; i < int(r.breeds.size()); ++i)
        if (r.breeds[i].stage == r.progress.stage && r.breeds[i].trait == trait) return i;
    throw std::runtime_error("No such breed");
}
Run room(int hero = 0) {
    Run r(data, 5);
    r.progress.heroes = {3, 4, 5, 6};
    r.setHero(hero);
    r.start();
    r.fort = {};
    r.enemies.clear();
    return r;
}
Enemy &add(Run &r, Trait trait, float x, float y, float hp = 1e5f) {
    Enemy e;
    e.breed = breedOf(r, trait);
    e.kind = r.breeds[e.breed].kind;
    e.id = 5000 + int(r.enemies.size());
    e.radius = 18;
    e.hp = e.maxHp = hp;
    e.speed = 60;
    e.cooldown = 99;
    e.x = r.player.x + x;
    e.y = r.player.y + y;
    if (trait == Trait::Guard) {
        e.bulwark = e.maxBulwark = 1e6f;
        e.facing = std::atan2(-y, -x);
    }
    r.enemies.push_back(e);
    return r.enemies.back();
}
Enemy *find(Run &r, int id) {
    for (auto &e : r.enemies)
        if (e.id == id) return &e;
    return nullptr;
}
void only(Run &r) { // Drops whatever the room itself sent.
    std::erase_if(r.enemies, [](const Enemy &e) { return e.id < 5000; });
}
void shot(Run &r, const Enemy &at, float side, int pierce = 0) { // Flies at the body from its front (1) or its back (-1).
    Shot s;
    const float c = std::cos(at.facing) * side, d = std::sin(at.facing) * side;
    s.x = at.x + c * 70;
    s.y = at.y + d * 70;
    s.vx = -c * 700;
    s.vy = -d * 700;
    s.radius = 6;
    s.damage = 50;
    s.life = 1;
    s.card = 3;
    s.pierce = pierce;
    r.shots = {s};
}

void shields() {
    for (float side : {1.f, -1.f}) {
        Run r = room();
        const int id = add(r, Trait::Guard, 700, 0).id;
        shot(r, r.enemies[0], side, 5);
        for (int i = 0; i < 12 && !r.shots.empty(); ++i) r.tick(), only(r);
        const Enemy &e = *find(r, id);
        if (side > 0) rule(e.hp == e.maxHp && e.bulwark < e.maxBulwark && r.shots.empty(), "The front stops a shot, even one that pierces");
        else rule(e.hp < e.maxHp && e.bulwark == e.maxBulwark, "The back is open");
    }
    {
        Run r = room();
        const int id = add(r, Trait::Guard, 700, 0).id;
        r.enemies[0].daze = 1;
        shot(r, r.enemies[0], 1);
        for (int i = 0; i < 12; ++i) r.tick(), only(r);
        rule(find(r, id)->hp < 1e5f, "A stunned bearer drops its guard");
    }
    {
        Run r = room();
        const int id = add(r, Trait::Guard, 700, 0).id;
        r.enemies[0].bulwark = 10;
        shot(r, r.enemies[0], 1);
        for (int i = 0; i < 12; ++i) r.tick(), only(r);
        const Enemy &e = *find(r, id);
        rule(e.bulwark == 0 && e.tired > 1 && e.hp == e.maxHp, "The last blow breaks the shield and makes the bearer reel");
    }
    { // A blade is far better against a shield than a shot of the same strength.
        Run r = room(1);
        const int id = add(r, Trait::Guard, 70, 0).id;
        for (int i = 0; i < 20; ++i) r.tick(), only(r);
        const Enemy &e = *find(r, id);
        rule(e.maxBulwark - e.bulwark > 2 * r.player.damage * .9f, "The sword cracks the shield");
    }
    { // It steps between the hero and the herald.
        Run r = room();
        const int bearer = add(r, Trait::Guard, 380, 260).id, herald = add(r, Trait::Herald, 420, 0).id;
        r.enemies[1].speed = 0;
        for (int i = 0; i < 240; ++i) r.shots.clear(), r.player.hp = r.player.maxHp, r.tick(), only(r);
        const Enemy &g = *find(r, bearer), &h = *find(r, herald);
        const float dx = h.x - r.player.x, dy = h.y - r.player.y, len = std::hypot(dx, dy);
        const float along = ((g.x - r.player.x) * dx + (g.y - r.player.y) * dy) / len, off = std::abs((g.y - r.player.y) * dx - (g.x - r.player.x) * dy) / len;
        rule(along > 0 && along < len && off < 30, "The bearer covers its herald");
    }
}

void frenzy() {
    Run r = room();
    const int herald = add(r, Trait::Herald, 0, -400).id, near = add(r, Trait::None, 60, -420).id, second = add(r, Trait::None, -60, -420).id,
              far = add(r, Trait::None, 0, 450).id, elite = add(r, Trait::None, 30, -480).id;
    find(r, elite)->affix = Affix::Fury;
    find(r, herald)->cooldown = 0;
    r.player.invulnerable = 100;
    int waited = 0;
    while (!r.raging(*find(r, near)) && ++waited < 120) r.shots.clear(), r.tick(), only(r);
    rule(waited > 45 && waited < 120, "A call is announced for most of a second");
    rule(r.raging(*find(r, second)) && !r.raging(*find(r, far)) && !r.raging(*find(r, elite)) && !r.raging(*find(r, herald)),
         "It rouses the ordinary foes around, not the far ones, elites or itself");
    find(r, herald)->hp = 0;
    r.tick();
    rule(!r.raging(*find(r, near)), "The frenzy ends with the herald");
}

void rooms() {
    for (int stage = 1; stage <= stageCount; ++stage) {
        Run r(data, unsigned(40 + stage));
        r.progress.stage = stage;
        r.start();
        std::size_t heralds = 0, guards = 0;
        int most = 0, first = 0;
        for (int i = 0; i < 60 * 200; ++i) {
            r.player.hp = r.player.maxHp;
            r.player.invulnerable = 1;
            if (r.phase == Phase::Cards) r.choose(0);
            if (r.phase == Phase::Event) r.decide(2);
            r.tick();
            r.cues.clear();
            const int now = int(std::count_if(r.enemies.begin(), r.enemies.end(), [&](auto &e) { return r.escort(e) == Trait::Herald; }));
            const int shields = int(std::count_if(r.enemies.begin(), r.enemies.end(), [&](auto &e) { return r.escort(e) == Trait::Guard; }));
            if (now + shields && !first) first = i;
            heralds += std::size_t(now);
            guards += std::size_t(shields);
            most = std::max({most, now, shields});
        }
        rule(heralds > 0 && guards > 0, "Both kinds come in every stage");
        rule(most <= (stage == 1 ? 1 : 2), "But only a few at a time");
        rule(first > (stage == 1 ? 60 * 60 : 60 * 10), "And not at once");
    }
    Run boss(data, 9);
    boss.progress.bestRoom = 1;
    boss.resume({}, 2);
    bool seen = false;
    for (int i = 0; i < 60 * 90; ++i) {
        boss.player.hp = boss.player.maxHp = 1e6f;
        boss.tick();
        for (auto &e : boss.enemies) seen |= boss.escort(e) != Trait::None;
    }
    rule(!seen, "Boss rooms stay as they were");
}

void slashes() {
    for (bool still : {true, false}) { // It comes back beside the hero and warns before the cut. A step aside is enough.
        Run r = room();
        r.progress.stage = 2; // The stage of the ghosts.
        const int id = add(r, Trait::Blink, 260, 0).id;
        r.enemies[0].cooldown = 0;
        r.player.maxHp = r.player.hp = 100;
        r.player.shield = r.player.maxShield = 0;
        int warned = 0;
        float near = 1e9f;
        while (find(r, id)->trail <= 0 && r.elapsed < 4) {
            const Enemy e = *find(r, id);
            if (e.slash > 0) {
                ++warned;
                near = std::min(near, std::hypot(e.x - r.player.x, e.y - r.player.y));
            }
            r.shots.clear();
            if (still || warned < 15) r.tick(); // A quarter of a second to react.
            else r.tick(-e.heading.y, e.heading.x);
            only(r);
        }
        rule(warned > 20 && near < 100, "It stands beside the hero while the line shows");
        rule(still ? r.player.hp < 100 : r.player.hp == 100, still ? "Who stays is cut" : "Who steps aside is not");
    }
}

void kept() {
    Run r = room();
    add(r, Trait::Guard, 300, 0);
    add(r, Trait::Guard, 300, 80);
    r.enemies[0].maxBulwark = r.enemies[0].bulwark = 120;
    r.enemies[1].bulwark = 0;
    const std::string text = r.freeze();
    Run next(data, 77);
    next.setHero(0);
    next.start();
    rule(next.thaw(text) && next.enemies.size() == 2 && next.enemies[0].bulwark == 120 && next.enemies[1].bulwark == 0 && next.enemies[1].maxBulwark > 0,
         "A closed game remembers the shields");
}
} // namespace

int main(int argc, char **argv) try {
    if (argc < 2) throw std::runtime_error("Usage: escorts_tests <dataDir>");
    data = argv[1];
    shields();
    frenzy();
    rooms();
    slashes();
    kept();
    std::cout << failures << " rules broken\n";
    return failures ? 1 : 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
