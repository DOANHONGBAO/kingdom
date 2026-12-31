// Breeds of foes and how they fight, reading the bosses, and the chiefs that visit the survival rooms.
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <numbers>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr float circle = 2 * std::numbers::pi_v<float>;
constexpr std::size_t maxWarnings = 60;
using Json = nlohmann::json;

template <class T, std::size_t N>
T named(const std::string &name, const std::array<const char *, N> &names) {
    const auto at = std::find(names.begin(), names.end(), name);
    if (at == names.end()) throw std::runtime_error("Unknown foe setting: " + name);
    return T(at - names.begin());
}
float amount(const Json &row, const char *field, float most) {
    const float value = row.at(field);
    if (!(value > 0 && value <= most)) throw std::runtime_error(std::string("Invalid foe value: ") + field);
    return value;
}
} // namespace

void Run::readFoes(const std::filesystem::path &dataDir) {
    static constexpr std::array kinds{"walker", "runner", "shooter"};
    static constexpr std::array traits{"none", "split", "burst", "charge", "fan", "ring", "sniper", "bomb", "leap", "blink", "herald", "guard"};
    static constexpr std::array skills{"fissure", "ring", "cross",  "nova",   "fan",   "spiral",
                                       "rain",    "rush", "pincer", "summon", "vortex", "homing", "beam",   "ward",   "doom",
                                       "slam", "blink", "volley", "blades", "lances", "swirl", "bubbles", "hover", "shatter", "bounce",
                                       "cage", "curtain", "meteors", "quake", "pull", "sweep", "guard", "moons", "storm",
                                       "checker", "inout", "leech", "ritual", "twin", "armor", "frost", "gale", "dive", "lattice", "spears", "eclipse", "dark", "barrels"};
    static constexpr std::array styles{"none", "ember", "abyss", "scythe", "sand", "frost", "sun", "rot",
                                       "silk", "blade", "rune", "crystal", "feather", "gale"};
    static constexpr std::array pools{"none", "fire", "poison", "ice"};
    std::ifstream file(dataDir / "arena.json");
    const auto cfg = Json::parse(file);
    for (const auto &row : cfg.at("breeds")) {
        Breed b{row.at("sprite"), row.at("stage"), row.value("room", 1), named<Kind>(row.at("kind"), kinds),
                amount(row, "hp", 5), amount(row, "speed", 2), amount(row, "radius", 2), amount(row, "damage", 3),
                row.value("zoom", 3.f), named<Trait>(row.value("trait", "none"), traits)};
        if (b.sprite.empty() || b.stage < 1 || b.stage > stageCount || b.room < 1 || b.room >= lastRoom || !(b.zoom > 0) ||
            stats_[int(b.kind)].radius * b.radius > spawnMargin_)
            throw std::runtime_error("Invalid breed");
        breeds.push_back(std::move(b));
    }
    for (int stage = 1; stage <= stageCount; ++stage)
        for (int kind = 0; kind < 3; ++kind)
            if (std::none_of(breeds.begin(), breeds.end(), [&](auto &b) {
                    return b.stage == stage && b.room == 1 && int(b.kind) == kind && b.trait < Trait::Herald;
                }))
                throw std::runtime_error("Every stage needs each kind of foe from its first room");
    for (const char *group : {"bosses", "chiefs", "subs"})
        for (const auto &row : cfg.at(group)) {
            Boss b{row.at("name"), row.at("sprite"), amount(row, "hp", 1e7f), amount(row, "speed", 300),
                   amount(row, "radius", 60), amount(row, "damage", 1000), amount(row, "period", 20),
                   row.value("zoom", 0.f), {}, row.value("spare", ""), row.value("twin", ""),
                   int(named<Pool::Kind>(row.value("pool", "none"), pools)), row.value("rooted", false),
                   named<Style>(row.value("style", "none"), styles)};
            bool idle = row.at("phases").empty();
            for (const auto &phase : row.at("phases")) {
                auto &casts = b.phases.emplace_back();
                for (const auto &cast : phase) {
                    casts.emplace_back();
                    for (const auto &skill : cast)
                        casts.back().push_back(named<Skill>(skill, skills));
                }
                idle |= casts.empty();
            }
            if (b.name.empty() || b.sprite.empty() || idle) throw std::runtime_error("Invalid boss");
            bosses.push_back(std::move(b));
        }
    readEscorts(cfg.at("escorts"));
    if (cfg.at("bosses").size() != stageCount || cfg.at("chiefs").size() != 2 * stageCount || cfg.at("subs").size() != stageCount)
        throw std::runtime_error("Arena requires one boss, one sub-boss and two chiefs per stage");
}

int Run::pickBreed(Kind kind) {
    std::vector<int> pool;
    for (int i = 0; i < int(breeds.size()); ++i)
        if (breeds[i].stage == progress.stage && breeds[i].trait < Trait::Herald && breeds[i].room <= (elapsed > duration * .3f ? lastRoom : 1) && breeds[i].kind == kind) pool.push_back(i);
    return pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(herd_)];
}

float Run::menace(const Enemy &e) const {
    if (e.kind == Kind::Boss) return bossOf(e).damage;
    if (e.sentinel && progress.stage == 1 && !trial()) return 1; // A first fort is met with a bare deck.
    return e.affix == Affix::None ? raging(e) ? escorts_.damage : 1.f : 2.f; // Ordinary foes cost one point, elites two.
}

void Run::spawnChief() {
    Enemy e;
    e.kind = Kind::Boss;
    e.id = nextId_++;
    // One of two, but not the one who waits as the sub-boss.
    const Boss &sub = bosses[3 * stageCount + progress.stage - 1];
    e.chief = stageCount + 2 * (progress.stage - 1) + std::uniform_int_distribution<int>(0, 1)(brawl_);
    if (bosses[e.chief].sprite == sub.sprite || bosses[e.chief].sprite == sub.spare)
        e.chief = stageCount + 2 * (progress.stage - 1) + (e.chief - stageCount + 1) % 2;
    const Boss &b = bosses[e.chief];
    e.radius = b.radius;
    e.hp = e.maxHp = b.hp;
    e.speed = b.speed;
    empower(e);
    placeOutsideView(e);
    enemies.push_back(e);
    rushes_ = combo_ = 0;
    cast_ = -1;
    script_.clear();
    bossClock_ = 2;
    announce(b.name + " xuất hiện!");
}

void Run::lastBreath(const Enemy &e, std::vector<Enemy> &young) {
    if (e.breed < 0 || e.affix != Affix::None || e.small) return;
    const Trait trait = breeds[e.breed].trait;
    if (trait == Trait::Burst && warnings.size() < maxWarnings)
        warnings.push_back({e.x, e.y, 58, .8f, .8f, menace(e)});
    if (trait != Trait::Split) return;
    for (int side : {-1, 1}) {
        if (int(enemies.size() + young.size()) >= maxEnemies_) return;
        Enemy half;
        half.kind = e.kind;
        half.breed = e.breed;
        half.id = nextId_++;
        half.small = true;
        half.radius = e.radius * .7f;
        half.hp = half.maxHp = e.maxHp * .35f;
        half.speed = e.speed * 1.2f;
        half.power = e.power * .7f;
        half.cooldown = e.cooldown;
        half.faceLeft = e.faceLeft;
        half.x = std::clamp(e.x + side * e.radius, left + half.radius, right - half.radius);
        half.y = e.y;
        young.push_back(half);
    }
}

float Run::chargeSpeed(const Enemy &e) const { return std::max(e.speed * 3.6f, player.speed * 2.1f); }

// True while it winds up or rushes. The heading is fixed first, so the marked lane stays honest.
bool Run::driveCharge(Enemy &e, Vec &toward, float &forward, float &look) {
    if (e.cast > 0) {
        if ((e.cast -= dt) <= 0) e.charge = chargeTime;
        forward = 0;
    } else if (e.charge > 0) {
        e.charge -= dt;
        forward = chargeSpeed(e);
    } else {
        const float dx = player.x - e.x, dy = player.y - e.y;
        if (e.cooldown > 0 || busy_ >= crowd() || dx * dx + dy * dy > 330 * 330) return false;
        ++busy_;
        e.cooldown = 4;
        e.cast = chargeCast;
        const Vec to = e.id % 2 ? ahead(.45f) : Vec{player.x, player.y};
        const float x = to.x - e.x, y = to.y - e.y, len = std::max(1.f, std::hypot(x, y));
        e.heading = {x / len, y / len};
        forward = 0;
    }
    toward = e.heading;
    look = e.heading.x * 100;
    return true;
}

// It comes back at the side of the hero. Where it will stand is marked, but it harms nobody yet.
void Run::blink(Enemy &e) {
    const Vec to = ahead(player.moving ? .4f : 0);
    const float t = std::atan2(direction_.y, direction_.x) + (e.id % 2 ? 1.2f : -1.2f), far = player.radius + e.radius + 45;
    e.goal = inside({to.x + far * std::cos(t), to.y + far * std::sin(t)}, e.radius);
    e.veil = Enemy::blinkTime;
}

// The blade falls along the line that was marked when it came back.
void Run::lash(Enemy &e, float power) {
    e.trail = Enemy::trailTime;
    e.tired = .5f; // Off balance for a moment, whether it struck or not.
    cue({Cue::Slash, e.x, e.y, e.heading.x, e.heading.y, e.slashReach(), -1, true});
    const float x = player.x - e.x, y = player.y - e.y;
    const float along = x * e.heading.x + y * e.heading.y, off = std::abs(y * e.heading.x - x * e.heading.y);
    if (along > -e.radius && along < e.slashReach() + player.radius * .5f && off < e.slashHalf() + player.radius * .5f) hurt(power, e.heading);
}

// Ordinary foes keep their distance or close it in one marked move that is faster than the hero.
// Only a few attack at a time, so a crowd stays readable.
void Run::driveFoe(Enemy &e, float gap, float power, float &forward, float &strafe, float &look) {
    const Trait trait = breeds[e.breed].trait;
    const float period = stats_[int(e.kind)].period / haste(), dx = player.x - e.x;
    const bool ready = e.cooldown <= 0 && busy_ < crowd();
    if (gap > 420) forward = std::max(forward, player.speed * 1.12f); // Out of sight it hurries.
    if (e.kind != Kind::Shooter) {
        if (trait == Trait::Blink) {
            if (ready && gap < 430) {
                ++busy_;
                e.cooldown = 4.5f;
                blink(e);
            }
        } else if (e.kind == Kind::Runner || trait == Trait::Leap) {
            if (ready && gap < 300 && gap > 60) { // Jumps to where the hero will be.
                ++busy_;
                e.cooldown = period + chance(0, 1);
                const Vec to = e.id % 3 ? ahead(.7f) : Vec{player.x, player.y};
                leap(e, to, .7f);
                mark(e.goal.x, e.goal.y, 38, .7f, power);
            }
            strafe = 93 * std::sin(e.age * 6 + float(e.id));
        } else if (ready && gap < 185 && !e.small) { // A short lunge.
            ++busy_;
            e.cooldown = (3 + chance(0, 1)) / haste();
            e.cast = chargeCast;
            const Vec to = ahead(e.id % 2 ? .4f : 0);
            const float x = to.x - e.x, y = to.y - e.y, len = std::max(1.f, std::hypot(x, y));
            e.heading = {x / len, y / len};
        }
        return;
    }
    // Hold between two ranges, so it does not step back and forth on one line. In between it circles.
    const float hold = trait == Trait::Sniper ? 430.f : 330.f;
    if (gap < hold) {
        forward = gap < hold - 60 ? -e.speed * .5f : 0;
        strafe = e.speed * .7f * (e.id % 2 ? 1.f : -1.f);
    }
    // It looks where it walks, and turns to the hero around its shot.
    if (e.cooldown > .5f && e.cooldown < period * .8f - .35f) look = (forward * dx - strafe * (player.y - e.y)) / std::max(1.f, gap);
    if (!ready || gap > 560) return;
    ++busy_;
    e.cooldown = period * chance(.8f, 1.2f);
    // A third of the shots go ahead of the hero.
    const float speed = hostileSpeed_ * (1 + .04f * float(progress.stage));
    const Vec to = e.id % 3 == 0 ? ahead(gap / speed * .7f) : Vec{player.x, player.y};
    const float aim = std::atan2(to.y - e.y, to.x - e.x);
    const Vec me{e.x, e.y};
    switch (trait) {
    case Trait::Fan:
        for (int i = -1; i <= 1; ++i) cast(me, aim + .24f * float(i), speed, power, 6);
        break;
    case Trait::Ring:
        for (int i = 0; i < 8; ++i) cast(me, aim + circle * float(i) / 8, speed * .9f, power, 6);
        break;
    case Trait::Sniper:
        beams.push_back({e.x, e.y, aim, 0, .75f, .12f, power, 7, true});
        break;
    case Trait::Bomb: {
        const Vec at = ahead(.8f);
        mark(at.x, at.y, 62, 1, power);
        break;
    }
    default: // Two in a row.
        cast(me, aim, speed, power, 6);
        if (Shot *s = cast(me, aim, speed * .8f, power, 6)) s->life = 6;
    }
}
} // namespace arena
