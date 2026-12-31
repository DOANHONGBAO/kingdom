#include "arena/Practice.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr float circle = 2 * std::numbers::pi_v<float>;
constexpr float rest = 1.3f;
constexpr int never = 1000000; // Seconds. Its ticks still fit into an int.
} // namespace

// A room without an end where nothing comes by itself.
bool Run::practise() {
    if (phase != Phase::Menu || trial()) return false;
    progress = {};
    journal = {};
    weapon = Weapon::None;
    menu();
    if (!setHero(1)) return false; // The knight has health to spare, and his blows are easy to see.
    beginRoom();
    fort = {};
    supplyTick_ = portalTick_ = -1;
    escortTick_ = limit_ = never * 60;
    surgePeriod = never;
    duration = float(never);
    spawnClock_ = float(never);
    return true;
}

void Run::sparring(Kind kind, float x, float y) {
    Enemy e;
    for (int i = 0; i < int(breeds.size()) && e.breed < 0; ++i)
        if (breeds[i].stage == 1 && breeds[i].room == 1 && breeds[i].kind == kind && breeds[i].trait == Trait::None) e.breed = i;
    const auto &s = stats_[int(kind)];
    e.kind = kind;
    e.id = nextId_++;
    e.radius = s.radius * (e.breed < 0 ? 1 : breeds[e.breed].radius);
    e.hp = e.maxHp = s.hp;
    e.speed = s.speed;
    e.cooldown = 1;
    e.x = std::clamp(x, left + e.radius, right - e.radius);
    e.y = std::clamp(y, top + e.radius, bottom - e.radius);
    enemies.push_back(e);
}

int Run::xpTo(int level) {
    const int now = journal.level;
    int sum = -journal.xp;
    for (; journal.level < level; ++journal.level)
        sum += xpNeeded();
    journal.level = now;
    return std::max(1, sum);
}

bool Coach::begin(Run &r, Coach &coach) {
    if (!r.practise()) return false;
    coach = {};
    coach.open(r, Lesson::Walk);
    return true;
}

void Coach::gem(Run &r, int level, float side) {
    r.gems.push_back({r.player.x + 400 * std::cos(side), r.player.y + 140 * std::sin(side), r.xpTo(level)});
}

void Coach::pack(Run &r, int count, float far) {
    for (int i = 0; i < count; ++i) {
        const float a = circle * (float(i) + .5f) / float(count);
        r.sparring(i % 3 == 2 ? Kind::Runner : Kind::Walker, r.player.x + far * std::cos(a), r.player.y + far * .8f * std::sin(a));
    }
}

void Coach::open(Run &r, Lesson next) {
    lesson = next;
    done = goal = 0;
    beacon = missed = forged = dashed_ = marked_ = false;
    praise = 0;
    held_ = r.cards.size();
    switch (next) {
    case Lesson::Walk:
        goal = 2;
        beacon = true;
        spot = {r.player.x + 270, r.player.y - 90};
        break;
    case Lesson::Fight:
        goal = 4;
        pack(r, goal, 330);
        break;
    case Lesson::Dash:
        goal = 2;
        wait_ = .8f;
        r.gems.clear();
        break;
    case Lesson::Roll: // One gem for each level that is missing.
        for (int level = r.journal.level; level < r.rollEvery; ++level)
            gem(r, level + 1, circle * float(level) / float(r.rollEvery - 1) + .4f);
        break;
    case Lesson::Merge:
        favourite = r.cards.empty() ? 3 : r.cards.back().card;
        r.addCard({favourite, 2});
        held_ = r.cards.size();
        gem(r, (r.journal.level / r.rollEvery + 1) * r.rollEvery, 0);
        break;
    case Lesson::Evolve:
        r.gems.clear();
        r.rollEvery = never; // No dice here.
        r.journal.level = r.evolveAt.front() - 1;
        r.journal.xp = 0;
        gem(r, r.evolveAt.front(), circle / 2);
        break;
    case Lesson::Done: r.gems.clear(); break;
    }
}

// The dice and the cards of a lesson are not left to luck. A run of numbers, so silver.
void Coach::rig(Run &r) {
    const bool merging = lesson == Lesson::Merge;
    r.dice = merging ? std::array{2, 1, 3} : std::array{4, 3, 5};
    r.stars.fill(Run::quality(r.dice));
    r.choices = {3, 4, 5};
    if (merging) std::swap(r.choices[1], *std::find(r.choices.begin(), r.choices.end(), favourite)); // In the middle.
    r.canReroll = false;
}

void Coach::after(Run &r) {
    auto &p = r.player;
    if (p.hp <= 3) p.hp = p.maxHp; // Nobody falls here.
    if (r.phase == Phase::Cards) {
        rig(r);
        return;
    }
    if (r.phase != Phase::Playing || lesson == Lesson::Done) return;
    if (praise > 0) {
        if ((praise -= dt) <= 0) open(r, Lesson(int(lesson) + 1));
        return;
    }
    bool learned = false;
    switch (lesson) {
    case Lesson::Walk:
        if (std::hypot(p.x - spot.x, p.y - spot.y) > 46) break;
        learned = ++done == goal;
        beacon = !learned;
        spot = {p.x - 300, p.y + 130};
        break;
    case Lesson::Fight:
        done = goal - int(r.enemies.size());
        learned = r.enemies.empty();
        break;
    case Lesson::Dash:
        dashed_ |= p.dash > 0;
        if (marked_ && r.warnings.empty()) { // It has just gone off. A blow sets calm back to nothing.
            missed = !dashed_ || p.calm == 0;
            done += !missed;
            learned = done == goal;
            marked_ = false;
            wait_ = 1.1f;
        } else if (!marked_ && (wait_ -= dt) <= 0) {
            r.warnings.push_back({p.x, p.y, 120, 1.7f, 1.7f, 1});
            marked_ = true;
            dashed_ = false;
        }
        break;
    case Lesson::Roll:
        if (r.cards.size() > held_)
            learned = true;
        else if (r.gems.empty()) // Two at once count for less than two levels.
            gem(r, r.journal.level + 1, 0);
        else
            for (auto &g : r.gems) g.value = r.xpTo(r.journal.level + 1);
        break;
    case Lesson::Merge:
        if (forged)
            learned = r.enemies.empty();
        else if (r.star(favourite) > 2) {
            forged = true;
            pack(r, 6, 400);
        } else if (r.gems.empty()) // Another soldier was chosen.
            gem(r, (r.journal.level / r.rollEvery + 1) * r.rollEvery, 0);
        break;
    case Lesson::Evolve:
        if (forged)
            learned = r.enemies.empty();
        else if (r.form() > 0) {
            forged = true;
            pack(r, 12, 430);
        }
        break;
    case Lesson::Done: break;
    }
    if (learned) praise = rest;
}
} // namespace arena
