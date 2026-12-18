#include "gameplay/Game.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>

namespace kingdom {
namespace {

nlohmann::json read(const std::filesystem::path &path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot read " + path.string());
    return nlohmann::json::parse(input);
}

Unit prototype(std::string kind, const nlohmann::json &data, bool enemy) {
    Unit u;
    u.kind = std::move(kind);
    u.enemy = enemy;
    u.hp = u.maxHp = data.at("hp").get<float>();
    u.xAttack = data.at("x_attack");
    u.leash = data.at("leash_range");
    u.range = data.at("range");
    u.power = data.at("damage");
    u.period = data.at("period");
    u.speed = data.at("speed");
    u.missileSpeed = data.at("missile_speed");
    if (!enemy) {
        u.xGather = data.at("x_gather");
        u.gatherPower = data.at("gather_power");
    }
    if (u.hp <= 0 || u.xAttack <= 0 || u.leash < u.xAttack || u.range <= 0 || u.power <= 0 ||
        u.period <= 0 || u.speed <= 0 || u.missileSpeed < 0 ||
        (!enemy && (u.xGather <= 0 || u.gatherPower <= 0)))
        throw std::runtime_error("Invalid stats for " + u.kind);
    return u;
}

} // namespace

Cell Unit::cell() const { return {static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y))}; }

Game::Game(const std::filesystem::path &dataDir) : world(dataDir) {
    const auto people = read(dataDir / "units.json");
    const auto monsters = read(dataDir / "monsters_bosses.json");
    for (const auto &[kind, stats] : people.at("types").items())
        types_.emplace(kind, prototype(kind, stats, false));
    for (const auto &[kind, stats] : monsters.at("types").items())
        types_.emplace(kind, prototype(kind, stats, true));

    cap = people.at("cap");
    keepHp = keepMax = people.at("keep").at("hp").get<float>();
    keepSight_ = people.at("keep").at("sight");
    random_.seed(monsters.at("seed").get<unsigned>());
    countdown = monsters.at("first_wave_delay");
    interval_ = monsters.at("wave_interval");
    spawnGap_ = monsters.at("spawn_gap");
    waveHp_ = monsters.at("hp_per_wave");
    waveDamage_ = monsters.at("damage_per_wave");
    maxWaves = world.waves;
    for (const auto &entry : monsters.at("waves")) {
        Wave group{entry.at("grunt"), entry.at("shaman")};
        if (group.grunts < 0 || group.shamans < 0 || (!group.grunts && !group.shamans))
            throw std::runtime_error("Invalid wave composition");
        waves_.push_back(group);
    }
    if (maxWaves < 1 || maxWaves > static_cast<int>(waves_.size()) || keepMax <= 0 || keepSight_ < 0 ||
        countdown < 0 || interval_ <= 0 || spawnGap_ <= 0 || waveHp_ < 0 || waveDamage_ < 0 ||
        !types_.at("grunt").enemy || !types_.at("shaman").enemy)
        throw std::runtime_error("Invalid keep or wave configuration");

    buckets_.resize(world.width * world.height);
    const auto &deployment = people.at("deployment");
    if (deployment.size() != world.starts.size())
        throw std::runtime_error("Deployment must match map starting positions");
    for (std::size_t i = 0; i < deployment.size(); ++i)
        if (spawn(deployment.at(i), world.starts[i], false) < 0)
            throw std::runtime_error("Invalid starting unit");
}

const Unit *Game::find(int id) const {
    if (id <= 0) return nullptr;
    const auto it = std::find_if(units.begin(), units.end(), [id](const Unit &u) { return u.id == id; });
    return it == units.end() ? nullptr : &*it;
}

Unit *Game::find(int id) { return const_cast<Unit *>(std::as_const(*this).find(id)); }

int Game::spawn(std::string kind, Cell where, bool enemy) {
    const auto it = types_.find(kind);
    if (it == types_.end() || it->second.enemy != enemy || !world.passable(where, enemy)) return -1;
    if (!enemy && std::count_if(units.begin(), units.end(),
                                [](const Unit &u) { return !u.enemy && u.hp > 0; }) >= cap)
        return -1;
    Unit &u = units.emplace_back(it->second);
    u.id = nextId_++;
    u.x = where.x + 0.5f;
    u.y = where.y + 0.5f;
    u.home = u.anchor = where;
    return u.id;
}

int Game::nextGrunts() const { return wave < maxWaves ? waves_[wave].grunts : 0; }
int Game::nextShamans() const { return wave < maxWaves ? waves_[wave].shamans : 0; }

void Game::callWave() {
    if (wave >= maxWaves || defeat || victory) return;
    const Wave group = waves_[wave++];
    for (int i = 0; i < group.grunts; ++i)
        pending_.push_back({wave, false});
    for (int i = 0; i < group.shamans; ++i)
        pending_.push_back({wave, true});
    countdown = wave < maxWaves ? interval_ : 0.0f;
    releaseEnemy();
}

void Game::releaseEnemy() {
    if (nextSpawn_ > 0 || pending_.empty()) return;
    const Arrival a = pending_.front();
    pending_.pop_front();
    if (spawn(a.shaman ? "shaman" : "grunt", world.spawn, true) < 0)
        throw std::runtime_error("Invalid monster spawn");
    Unit &u = units.back();
    u.maxHp *= 1 + (a.wave - 1) * waveHp_;
    u.hp = u.maxHp;
    u.power *= 1 + (a.wave - 1) * waveDamage_;
    nextSpawn_ = spawnGap_;
}

void Game::tick() {
    if (victory || defeat) return;
    nextSpawn_ -= tickSeconds;
    if (wave < maxWaves && (countdown -= tickSeconds) <= 0) callWave();
    releaseEnemy();
    for (auto &bucket : buckets_)
        bucket.clear();
    for (std::size_t i = 0; i < units.size(); ++i) {
        Unit &u = units[i];
        if (u.revealTicks > 0) u.reveal = --u.revealTicks * tickSeconds;
        u.cooldown = std::max(0.0f, u.cooldown - tickSeconds);
        const auto c = u.cell();
        buckets_[c.y * world.width + c.x].push_back(static_cast<int>(i));
    }
    projectiles();
    for (Unit &u : units)
        if (u.hp > 0) update(u);
    std::erase_if(units, [](const Unit &u) { return u.hp <= 0; });
    defeat = keepHp <= 0;
    victory = !defeat && wave == maxWaves && pending_.empty() &&
              std::none_of(units.begin(), units.end(), [](const Unit &u) { return u.enemy; });
}

void Game::damage(int victim, int attacker, float amount) {
    Unit *u = find(victim);
    const Unit *source = find(attacker);
    if (!u || u->hp <= 0 || !(amount > 0) || (source && source->enemy == u->enemy)) return;
    u->hp = std::max(0.0f, u->hp - amount);
    if (u->hp == 0 || u->enemy || !source || source->hp <= 0 || u->retaliating ||
        u->order == Order::Attack || world.forbidden(source->cell()))
        return;
    // Preserve the standing order and destination while responding to the first attacker.
    u->retaliating = true;
    u->anchor = u->cell();
    u->target = attacker;
    u->mining = false;
    u->path.clear();
}

bool Game::clearShot(float x, float y, float endX, float endY) const {
    // Aim from actual positions. A center-to-center sight ray can clear a cliff
    // even when a missile launched near the edge of that same tile would hit it.
    Cell c{static_cast<int>(x), static_cast<int>(y)};
    const Cell end{static_cast<int>(endX), static_cast<int>(endY)};
    const int sx = endX > x ? 1 : -1;
    const int sy = endY > y ? 1 : -1;
    const float dx = std::abs(endX - x), dy = std::abs(endY - y);
    auto blocked = [&](Cell p) { return world.terrain(p) == Terrain::Mountain || world.forbidden(p); };
    while (c != end) {
        const float tx = std::abs(c.x + (sx > 0) - x) * dy;
        const float ty = std::abs(c.y + (sy > 0) - y) * dx;
        const bool crossX = c.x != end.x && (c.y == end.y || tx <= ty);
        const bool crossY = c.y != end.y && (c.x == end.x || ty <= tx);
        if (crossX && crossY && (blocked({c.x + sx, c.y}) || blocked({c.x, c.y + sy}))) return false;
        if (crossX) c.x += sx;
        if (crossY) c.y += sy;
        if (blocked(c)) return false;
    }
    return true;
}

bool Game::attack(Unit &u, Unit *target) {
    // Null target always means the human keep. The portal has no damage endpoint.
    if (!target && !u.enemy) return false;
    const Cell end = target ? target->cell() : world.keep;
    const Ray ray = world.ray(u.cell(), end);
    if (ray.blocked || world.forbidden(end) ||
        !clearShot(u.x, u.y, target ? target->x : end.x + 0.5f, target ? target->y : end.y + 0.5f))
        return false;
    if (u.cooldown > 0) return true;
    u.cooldown = u.period;
    float hit = u.power;
    if (world.terrain(u.cell()) == Terrain::Forest) {
        if (u.reveal <= 0) hit *= 1.0f + world.ambushBonus;
        u.revealTicks = static_cast<int>(std::ceil(world.revealDuration * 60.0f));
        u.reveal = world.revealDuration;
    }
    if (u.missileSpeed > 0) {
        const float miss = std::min(1.0f, ray.forest * world.forestMiss + world.coverAt(end));
        if (std::uniform_real_distribution<float>{}(random_) < miss) hit = 0;
        shots.push_back({u.x, u.y, u.enemy, u.id, target ? target->id : 0, u.missileSpeed, hit});
    } else if (target) {
        damage(target->id, u.id, hit);
    } else {
        keepHp = std::max(0.0f, keepHp - hit);
    }
    return true;
}

void Game::projectiles() {
    std::erase_if(shots, [this](Projectile &shot) {
        const Unit *target = find(shot.target);
        if (shot.target != 0 && (!target || target->hp <= 0)) return true;
        const float dx = (target ? target->x : world.keep.x + 0.5f) - shot.x;
        const float dy = (target ? target->y : world.keep.y + 0.5f) - shot.y;
        const float distance = std::hypot(dx, dy);
        const float step = shot.speed * tickSeconds;
        const float fraction = distance <= step ? 1.0f : step / distance;
        if (!clearShot(shot.x, shot.y, shot.x + dx * fraction, shot.y + dy * fraction)) return true;
        shot.x += dx * fraction;
        shot.y += dy * fraction;
        if (distance > step) return false;
        if (target)
            damage(shot.target, shot.source, shot.power);
        else if (shot.enemy)
            keepHp = std::max(0.0f, keepHp - shot.power);
        return true;
    });
}

} // namespace kingdom
