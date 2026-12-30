// Breeds of foes, the bosses with their skills, and the chiefs that visit rooms 2 and 3.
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
    static constexpr std::array traits{"none", "split", "burst", "charge", "fan"};
    static constexpr std::array skills{"fissure", "ring", "cross",  "nova",   "fan",   "spiral",
                                       "rain",    "rush", "pincer", "summon", "vortex", "homing", "beam",   "ward",   "doom"};
    std::ifstream file(dataDir / "arena.json");
    const auto cfg = Json::parse(file);
    for (const auto &row : cfg.at("breeds")) {
        Breed b{row.at("sprite"), row.at("stage"), row.value("room", 1), named<Kind>(row.at("kind"), kinds),
                amount(row, "hp", 5), amount(row, "speed", 2), amount(row, "radius", 2), amount(row, "damage", 3),
                row.value("zoom", 3.f), named<Trait>(row.value("trait", "none"), traits)};
        if (b.sprite.empty() || b.stage < 1 || b.stage > stageCount || b.room < 1 || b.room > 3 || !(b.zoom > 0) ||
            stats_[int(b.kind)].radius * b.radius > spawnMargin_)
            throw std::runtime_error("Invalid breed");
        breeds.push_back(std::move(b));
    }
    for (int stage = 1; stage <= stageCount; ++stage)
        for (int kind = 0; kind < 3; ++kind)
            if (std::none_of(breeds.begin(), breeds.end(), [&](auto &b) {
                    return b.stage == stage && b.room == 1 && int(b.kind) == kind;
                }))
                throw std::runtime_error("Every stage needs each kind of foe from its first room");
    for (const char *group : {"bosses", "chiefs"})
        for (const auto &row : cfg.at(group)) {
            Boss b{row.at("name"), row.at("sprite"), amount(row, "hp", 1e7f), amount(row, "speed", 300),
                   amount(row, "radius", 60), amount(row, "damage", 1000), amount(row, "period", 20),
                   row.value("zoom", 0.f), {}};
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
    if (cfg.at("bosses").size() != stageCount || cfg.at("chiefs").size() != 2 * stageCount)
        throw std::runtime_error("Arena requires one boss and two chiefs per stage");
}

int Run::pickBreed(Kind kind) {
    std::vector<int> pool;
    for (int i = 0; i < int(breeds.size()); ++i)
        if (breeds[i].stage == progress.stage && breeds[i].room <= room && breeds[i].kind == kind) pool.push_back(i);
    return pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(herd_)];
}

float Run::menace(const Enemy &e) const {
    if (e.kind == Kind::Boss) return bossOf(e).damage;
    return e.affix == Affix::None ? 1.f : 2.f; // Ordinary foes cost one point, elites two.
}

void Run::spawnChief() {
    Enemy e;
    e.kind = Kind::Boss;
    e.id = nextId_++;
    e.chief = stageCount + 2 * (progress.stage - 1) + room - 2;
    const Boss &b = bosses[e.chief];
    e.radius = b.radius;
    e.hp = e.maxHp = b.hp;
    e.speed = b.speed;
    empower(e);
    placeOutsideView(e);
    enemies.push_back(e);
    bossPattern_ = spiral_ = rushes_ = 0;
    bossClock_ = 3;
    announce(b.name + " xuất hiện!");
}

void Run::lastBreath(const Enemy &e, std::vector<Enemy> &young) {
    if (e.breed < 0 || e.affix != Affix::None || e.small) return;
    const Trait trait = breeds[e.breed].trait;
    if (trait == Trait::Burst && warnings.size() < maxWarnings)
        warnings.push_back({e.x, e.y, 58, .8f, .8f, menace(e) * 1.2f});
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

// True while it winds up or rushes. The heading is fixed first, so the marked lane stays honest.
bool Run::driveCharge(Enemy &e, Vec &toward, float &forward, float &look) {
    if (e.cast > 0) {
        if ((e.cast -= dt) <= 0) e.charge = chargeTime;
        forward = 0;
    } else if (e.charge > 0) {
        e.charge -= dt;
        forward = e.speed * chargeRate;
    } else {
        const float dx = player.x - e.x, dy = player.y - e.y;
        if (e.cooldown > 0 || dx * dx + dy * dy > 280 * 280) return false;
        e.cooldown = 4;
        e.cast = chargeCast;
        e.heading = toward;
        forward = 0;
    }
    toward = e.heading;
    look = e.heading.x * 100;
    return true;
}

float Run::driveBoss(Enemy &e, Vec &toward, float &look) {
    const int phases = int(bossOf(e).phases.size());
    if (e.shift > 0) { // Gathers itself, untouchable, then goes on harder.
        e.shift -= dt;
        return 0;
    }
    if (e.wrath + 1 < phases && e.hp <= e.maxHp * (1 - float(e.wrath + 1) / float(phases)) + 1) {
        ++e.wrath;
        e.shift = 1.5f;
        e.cast = e.charge = 0;
        spiral_ = rushes_ = bossPattern_ = 0;
        bossClock_ = .4f;
        beams.clear();
        announce(bossOf(e).name + (e.wrath + 1 < phases ? " nổi giận!" : " cuồng nộ tột cùng!"));
        cue({Cue::Cast, e.x, e.y, 1, 0, e.radius, -1, true});
        warnings.push_back({e.x, e.y, 170, 1.5f, 1.5f, bossOf(e).damage});
        return 0;
    }
    if (spiral_ > 0 && ticks_ % 5 == 0) {
        --spiral_;
        spiralTurn_ += .31f;
        for (int arm = 0; arm < 3; ++arm) {
            const float a = spiralTurn_ + circle * arm / 3;
            shots.push_back({e.x, e.y, std::cos(a) * hostileSpeed_, std::sin(a) * hostileSpeed_, 7,
                             std::ceil(bossOf(e).damage * .5f), 6, true});
        }
    }
    if (e.cast > 0 || e.charge > 0) {
        const bool rushing = e.cast <= 0;
        if (rushing) {
            if ((e.charge -= dt) <= 0 && rushes_ > 0) { // Turns and comes again.
                --rushes_;
                e.cast = .6f;
                const float dx = player.x - e.x, dy = player.y - e.y, len = std::max(1.f, std::hypot(dx, dy));
                e.heading = {dx / len, dy / len};
            }
        }
        else if ((e.cast -= dt) <= 0)
            e.charge = rushTime;
        toward = e.heading;
        look = e.heading.x * 100;
        return rushing ? rushSpeed : 0;
    }
    if (!beams.empty()) return 0; // Holds still while its rays turn.
    if ((bossClock_ -= dt) <= 0) bossSkill(e);
    // Close a long gap continuously so dashing still buys a short respite.
    const float gap = std::max(0.f, std::hypot(player.x - e.x, player.y - e.y) - pursuitRange_);
    return e.speed + std::min(player.speed * 1.5f, gap * 2.5f);
}

void Run::bossSkill(Enemy &e) {
    const Boss &b = bossOf(e);
    const int turn = bossPattern_++;
    cue({Cue::Cast, e.x, e.y, 1, 0, e.radius, -1, true});
    const auto &casts = b.phases.at(e.wrath);
    bossClock_ = b.period * (1 - .12f * float(e.wrath));
    auto warn = [&](float x, float y, float r, float delay = 0) {
        const float time = warningTime_ + delay;
        if (warnings.size() < maxWarnings) warnings.push_back({x, y, r, time, time, b.damage});
    };
    auto shoot = [&](float angle, float share) {
        shots.push_back({e.x, e.y, std::cos(angle) * hostileSpeed_, std::sin(angle) * hostileSpeed_, 7,
                         std::ceil(b.damage * share), 6, true});
    };
    const float dx = player.x - e.x, dy = player.y - e.y, gap = std::max(1.f, std::hypot(dx, dy));
    const Vec d{dx / gap, dy / gap};
    warn(player.x, player.y, 85);
    for (const Skill skill : casts[turn % casts.size()]) switch (skill) {
        case Skill::Fissure:
            for (int i = 1; i <= 5; ++i)
                warn(e.x + d.x * i * 96, e.y + d.y * i * 96, 55, .09f * i);
            break;
        case Skill::Ring:
            for (int i = 0; i < 6; ++i) {
                const float t = circle * i / 6 + turn;
                warn(player.x + 175 * std::cos(t), player.y + 175 * std::sin(t), 57, .18f);
            }
            break;
        case Skill::Cross:
            for (int i = 0; i < 4; ++i) {
                const float t = circle * i / 4 + turn * .65f;
                for (int j = 1; j <= 4; ++j)
                    warn(player.x + 112 * j * std::cos(t), player.y + 112 * j * std::sin(t), 60, .1f * j);
            }
            break;
        case Skill::Nova: {
            const int n = 6 + progress.stage * 3;
            for (int i = 0; i < n; ++i)
                shoot(circle * i / n + turn, .6f);
            break;
        }
        case Skill::Fan:
            for (int i = -3; i <= 3; ++i)
                shoot(std::atan2(d.y, d.x) + .2f * i, .6f);
            break;
        case Skill::Spiral: spiral_ = 16; break;
        case Skill::Rain:
            for (int i = 0; i < 9; ++i) {
                const float t = chance(0, circle), r = chance(110, 380);
                warn(player.x + r * std::cos(t), player.y + r * std::sin(t), 62, .08f * i);
            }
            break;
        case Skill::Rush:
            e.cast = rushCast;
            e.heading = d;
            rushes_ = e.wrath;
            break;
        case Skill::Pincer: // Two walls beside the player. The way out runs between them.
            for (int side : {-1, 1})
                for (int i = -2; i <= 2; ++i)
                    warn(player.x - d.y * side * 150 + d.x * i * 100, player.y + d.x * side * 150 + d.y * i * 100, 58,
                         .1f * (i + 2));
            break;
        case Skill::Summon:
            for (int i = 0; i < 4; ++i)
                summons_.push_back({e.x + 90 * std::cos(circle * i / 4), e.y + 90 * std::sin(circle * i / 4)});
            break;
        case Skill::Vortex: // One arm of blasts sweeps around the boss.
            for (int i = 0; i < 10; ++i) {
                const float t = std::atan2(d.y, d.x) + circle * i / 10;
                for (int j = 1; j <= 3; ++j)
                    warn(e.x + 118 * j * std::cos(t), e.y + 118 * j * std::sin(t), 52, .13f * i);
            }
            break;
        case Skill::Homing: // Slower than the player, and they give up after a while.
            for (int i = 0; i < 4 + e.wrath; ++i) {
                const float a = std::atan2(d.y, d.x) + .55f * (float(i) - .5f * float(3 + e.wrath));
                shots.push_back({e.x, e.y, std::cos(a) * 165, std::sin(a) * 165, 10, std::ceil(b.damage * .7f), 5.5f, true});
                shots.back().chase = 4;
            }
            break;
        case Skill::Beam: { // Walk around with the rays, or dash through one.
            const int n = 2 + e.wrath;
            const float spin = turn % 2 ? .5f : -.5f;
            for (int i = 0; i < n; ++i) // Starts with the player in the middle of a gap.
                beams.push_back({e.x, e.y, std::atan2(d.y, d.x) + circle * (float(i) + .5f) / float(n), spin, 1.1f, 3.2f, b.damage});
            break;
        }
        case Skill::Ward:
            if (warded()) break;
            for (int i = 0; i < 3; ++i) {
                const float t = circle * float(i) / 3 + float(turn);
                Enemy stone;
                stone.kind = Kind::Walker;
                stone.id = nextId_++;
                stone.ward = stone.small = true;
                stone.radius = 26;
                stone.hp = stone.maxHp = e.maxHp * .015f;
                stone.x = std::clamp(e.x + 230 * std::cos(t), left + 40, right - 40);
                stone.y = std::clamp(e.y + 230 * std::sin(t), top + 40, bottom - 40);
                stones_.push_back(stone);
            }
            announce("Đập vỡ cột hộ mệnh để phá khiên!");
            break;
        case Skill::Doom: {
            if (!havens.empty()) break;
            const float t = chance(0, circle);
            for (int i = 0; i < (e.wrath ? 1 : 2); ++i) {
                const float a = t + circle * .5f * float(i);
                havens.push_back({std::clamp(player.x + 270 * std::cos(a), left + 110, right - 110),
                                  std::clamp(player.y + 270 * std::sin(a), top + 110, bottom - 110), 100, 2.8f, 2.8f,
                                  std::ceil(b.damage * 1.8f)});
            }
            announce("Chạy vào vòng sáng!");
            break;
        }
        }
}

bool Run::warded() const {
    return std::any_of(enemies.begin(), enemies.end(), [](auto &e) { return e.ward && e.hp > 0; });
}

void Run::tickHazards() {
    enemies.insert(enemies.end(), stones_.begin(), stones_.end());
    stones_.clear();
    const Enemy *source = boss();
    if (!source) { // Nothing outlives the one who cast it.
        beams.clear();
        havens.clear();
        std::erase_if(enemies, [](auto &e) { return e.ward; });
    }
    std::erase_if(beams, [&](Beam &b) {
        b.x = source->x;
        b.y = source->y;
        if (b.warn > 0) {
            b.warn -= dt;
            return false;
        }
        b.angle += b.spin * dt;
        const float dx = player.x - b.x, dy = player.y - b.y, c = std::cos(b.angle), s = std::sin(b.angle);
        const float along = dx * c + dy * s, off = std::abs(dy * c - dx * s);
        if (along > 0 && along < Beam::length && off < Beam::width + player.radius * .7f) hurt(b.damage);
        return (b.life -= dt) <= 0;
    });
    if (havens.empty()) return;
    for (auto &h : havens)
        h.remaining -= dt;
    if (havens.front().remaining > 0) return;
    if (std::none_of(havens.begin(), havens.end(), [&](auto &h) {
            return std::hypot(player.x - h.x, player.y - h.y) < h.radius;
        }))
        hurt(havens.front().damage);
    cue({Cue::Blast, player.x, player.y, 1, 0, 200, -1, true});
    havens.clear();
}
} // namespace arena
