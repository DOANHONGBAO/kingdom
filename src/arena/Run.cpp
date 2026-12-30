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
constexpr float halfWidth = 640, halfHeight = 325;
using Json = nlohmann::json;

Vec unit(float x, float y) {
    const float len = std::hypot(x, y);
    return len > 0 ? Vec{x / len, y / len} : Vec{};
}

float squared(float x, float y) { return x * x + y * y; }

bool touches(float x, float y, float radius) { return squared(x, y) <= radius * radius; }

float positive(const Json &obj, const char *field) {
    const auto value = obj.at(field).get<float>();
    if (!(value > 0 && std::isfinite(value)))
        throw std::runtime_error(std::string("Invalid arena value: ") + field);
    return value;
}

int integer(const Json &obj, const char *field, int max) {
    const auto &value = obj.at(field);
    if (!value.is_number_integer() || value < 1 || value > max)
        throw std::runtime_error(std::string("Invalid arena integer: ") + field);
    return value.get<int>();
}

bool owns(const std::vector<int> &list, int id) {
    return std::find(list.begin(), list.end(), id) != list.end();
}
} // namespace

Run::Run(const std::filesystem::path &dataDir, std::uint32_t seed) : fate_(seed ^ 0x9e3779b9u), rng_(seed) {
    std::ifstream file(dataDir / "arena.json");
    if (!file) throw std::runtime_error("Cannot read arena.json");
    const auto cfg = Json::parse(file);
    const auto &world = cfg.at("world");
    const float width = positive(world, "width"), height = positive(world, "height");
    spawnMargin_ = positive(world, "spawn_margin");
    recycleRange_ = positive(world, "recycle_range");
    pursuitRange_ = positive(world, "boss_pursuit_range");
    if (width < 2 * (halfWidth + spawnMargin_ + 60) || height < 2 * (halfHeight + spawnMargin_ + 60) ||
        recycleRange_ <= std::hypot(halfWidth, halfHeight) + spawnMargin_)
        throw std::runtime_error("Arena must have space beyond the camera");
    left = player.x - width * .5f;
    top = player.y - height * .5f;
    right = player.x + width * .5f;
    bottom = player.y + height * .5f;
    const auto &p = cfg.at("player"), &s = cfg.at("spawn"), &k = cfg.at("skills");
    limit_ = integer(cfg, "room_seconds", 3600) * 60;
    duration = limit_ / 60.f;
    maxSkill = integer(k, "max_level", 100);
    skills_ = {positive(k, "damage_bonus"), positive(k, "hp_bonus"), positive(k, "speed_bonus")};
    spawnPeriod_ = positive(s, "period");
    minSpawnPeriod_ = positive(s, "min_period");
    maxEnemies_ = integer(s, "max_alive", 1000);
    threat_ = positive(s, "room_scaling");
    surgePeriod = integer(s, "surge_seconds", 3600);
    surgeSize = integer(s, "surge_count", 100);
    waveGrowth_ = positive(s, "time_scaling");
    warningTime_ = positive(s, "warning_seconds");
    hostileSpeed_ = positive(s, "hostile_shot_speed");
    shotSpeed_ = positive(p, "shot_speed");
    shotRadius_ = positive(p, "shot_radius");
    shotLife_ = positive(p, "shot_life");
    spellPeriod_ = positive(p, "spell_period");
    immunity_ = positive(p, "invulnerability");
    dashPeriod = dashBase_ = positive(p, "dash_period");
    dashTime_ = positive(p, "dash_duration");
    dashSpeed_ = positive(p, "dash_speed");
    const auto &o = cfg.at("omens");
    omen_ = {{positive(o, "elite_first"), positive(o, "elite_second")},
             positive(o, "elite_hp"),
             positive(o, "dusk"),
             positive(o, "enemy_hp"),
             positive(o, "enemy_hp_per_room"),
             positive(o, "enemy_speed"),
             positive(o, "enemy_damage"),
             positive(o, "shard_chance"),
             positive(o, "shard_chance_dark"),
             positive(o, "portal_chance"),
             positive(o, "portal_seconds")};
    if (omen_.dusk >= .8f || omen_.elites[0] >= 1 || omen_.elites[1] >= 1)
        throw std::runtime_error("Invalid omen timing");
    if (minSpawnPeriod_ > spawnPeriod_ || dashTime_ >= dashPeriod * 0.55f)
        throw std::runtime_error("Invalid arena timing");
    auto stats = [](const Json &row) {
        Stats result{positive(row, "hp"), positive(row, "speed"), positive(row, "radius"),
                     positive(row, "damage"), positive(row, "period")};
        if (result.radius >= halfHeight) throw std::runtime_error("Arena radius too large");
        return result;
    };
    base_ = stats(p);
    if (cfg.at("enemies").size() != 3 || cfg.at("bosses").size() != 3 || cfg.at("cards").size() != 15)
        throw std::runtime_error("Arena requires 3 enemies, 3 bosses and 15 cards");
    for (int i = 0; i < 3; ++i) {
        stats_[i] = stats(cfg.at("enemies").at(i));
        if (stats_[i].radius > spawnMargin_ || stats_[i].radius > 60)
            throw std::runtime_error("Enemy exceeds off-screen spawn allowance");
        const auto &b = cfg.at("bosses").at(i);
        stats_[3 + i] = stats(b);
        bossNames[i] = b.at("name").get<std::string>();
        if (bossNames[i].empty()) throw std::runtime_error("Missing boss name");
    }
    for (int i = 0; i < 15; ++i) {
        const auto &row = cfg.at("cards").at(i);
        Card c{static_cast<Category>(std::min(3, i / 3)), row.at(0), row.at(1)};
        if (c.name.empty() || c.description.empty()) throw std::runtime_error("Missing card text");
        catalog.push_back(std::move(c));
    }
}

bool Run::restore(const Progress &saved) {
    if (phase != Phase::Menu || saved.stage < 1 || saved.stage > 3 || saved.bestRoom < 0 ||
        saved.bestRoom > 3 || saved.points < 0 || saved.points > 3 * maxSkill)
        return false;
    for (int n : saved.skills)
        if (n < 0 || n > maxSkill) return false;
    for (int id : saved.artifacts)
        if (id < 9 || id > 14 || std::count(saved.artifacts.begin(), saved.artifacts.end(), id) != 1)
            return false;
    progress = saved;
    return true;
}

void Run::menu() {
    if (phase == Phase::Victory)
        journal = entry = {};
    else if (phase == Phase::Artifacts)
        entry = journal;
    else
        journal = entry;
    drops.clear();
    portal = {};
    phase = Phase::Menu;
    room = 1;
    kills = 0;
    cards.clear();
    enemies.clear();
    shots.clear();
    warnings.clear();
    effects.clear();
    allies.clear();
}

bool Run::start() {
    if (phase != Phase::Menu && phase != Phase::Lost) return false;
    if (phase == Phase::Menu) {
        room = 1;
        kills = 0;
        cards.clear();
    }
    beginRoom();
    return true;
}

bool Run::resume(const std::vector<int> &picks) {
    if (phase != Phase::Menu || picks.size() > 3 || static_cast<int>(picks.size()) > progress.bestRoom)
        return false;
    for (int c : picks)
        if (c < 0 || c >= 9) return false;
    cards = picks;
    room = static_cast<int>(picks.size()) + 1;
    kills = 0;
    beginRoom();
    return true;
}

int Run::count(int card) const {
    return card >= 9 ? int(owns(progress.artifacts, card))
                     : static_cast<int>(std::count(cards.begin(), cards.end(), card));
}

void Run::beginRoom() {
    journal.damage.resize(catalog.size() + 1);
    if (phase == Phase::Lost)
        journal = entry;
    else
        entry = journal;
    phase = Phase::Playing;
    die = 0;
    canReroll = false;
    elapsed = 0;
    ticks_ = 0;
    nextId_ = 1;
    bossPattern_ = 0;
    shotClock_ = spawnClock_ = 0;
    spellClock_ = spellPeriod_;
    bossClock_ = 2;
    direction_ = {1, 0};
    enemies.clear();
    shots.clear();
    warnings.clear();
    effects.clear();
    allies.clear();
    player = {};
    player.radius = base_.radius;
    player.hp = player.maxHp =
        base_.hp + progress.skills[1] * skills_[1] + 35 * count(1) + 90 * count(10);
    player.speed =
        base_.speed * (1 + skills_[2] * progress.skills[2] + .1f * count(5) + .2f * count(12));
    player.damage =
        base_.damage * (1 + skills_[0] * progress.skills[0] + .25f * count(2) + .55f * count(9));
    player.firePeriod = base_.period / (1 + .18f * count(0) + .55f * count(11));
    dashPeriod = dashBase_ * (1 - .45f * count(12));
    regen_ = 1.5f * count(8) + 2 * count(13);
    for (int c : cards) {
        if (c < 6) allies.push_back({player.x, player.y, c});
        if (c >= 3 && c < 6) allies.push_back({player.x, player.y, c});
    }
    beginOmens();
    if (bossRoom()) spawn(Kind::Boss);
}

bool Run::upgrade(int branch) {
    if (branch < 0 || branch > 2 || phase == Phase::Playing || phase == Phase::Victory ||
        progress.points <= 0 || progress.skills[branch] >= maxSkill)
        return false;
    ++progress.skills[branch];
    --progress.points;
    return true;
}

float Run::random(float min, float max) { return std::uniform_real_distribution<float>(min, max)(rng_); }

void Run::deal(bool artifacts) {
    std::vector<int> pool;
    if (artifacts) {
        for (int c = 9; c < 15; ++c)
            if (!count(c)) pool.push_back(c);
        std::shuffle(pool.begin(), pool.end(), rng_);
        if (pool.size() < 3) {
            auto old = progress.artifacts;
            std::shuffle(old.begin(), old.end(), rng_);
            pool.insert(pool.end(), old.begin(), old.end());
        }
    } else {
        die = std::uniform_int_distribution<int>(1, 6)(rng_);
        const int first = die < 3 ? 3 : die < 5 ? 6 : 0;
        pool.push_back(first + std::uniform_int_distribution<int>(0, 2)(rng_));
        for (int c = 0; c < 9; ++c)
            if (c != pool.front()) pool.push_back(c);
        std::shuffle(pool.begin() + 1, pool.end(), rng_);
    }
    std::copy_n(pool.begin(), 3, choices.begin());
}

bool Run::openChest() {
    if (phase != Phase::Chest) return false;
    phase = Phase::Cards;
    canReroll = true;
    deal(false);
    return true;
}

bool Run::reroll() {
    if (phase != Phase::Cards || !canReroll) return false;
    canReroll = false;
    const auto previous = choices;
    do {
        deal(false);
    } while (std::is_permutation(choices.begin(), choices.end(), previous.begin()));
    return true;
}

bool Run::choose(int slot) {
    if (slot < 0 || slot >= 3) return false;
    const int c = choices[slot];
    if (phase == Phase::Cards) {
        cards.push_back(c);
        ++room;
        beginRoom();
    } else if (phase == Phase::Artifacts) {
        if (progress.artifacts.size() < 3 && progress.points < 3 * maxSkill) ++progress.points;
        if (!count(c)) progress.artifacts.push_back(c);
        if (progress.stage < 3) {
            ++progress.stage;
            progress.bestRoom = 0;
            menu();
        } else
            phase = Phase::Victory;
    } else
        return false;
    return true;
}

const Enemy *Run::boss() const {
    for (const auto &e : enemies)
        if (e.kind == Kind::Boss) return &e;
    return nullptr;
}

Vec Run::cameraCenter() const {
    return {std::clamp(player.x, left + halfWidth, right - halfWidth),
            std::clamp(player.y, top + halfHeight, bottom - halfHeight)};
}

void Run::placeOutsideView(Enemy &e) {
    const Vec c = cameraCenter();
    const float x = halfWidth + spawnMargin_, y = halfHeight + spawnMargin_;
    // When the view reaches a boundary, reflect that spawn to the opposite edge.
    const int side = std::uniform_int_distribution<int>(0, 3)(rng_);
    const float sign = side % 2 == 0 ? -1.f : 1.f;
    if (side < 2) {
        e.x = c.x + x * sign;
        if (e.x < left + e.radius || e.x > right - e.radius) e.x = c.x - x * sign;
        e.y = random(c.y - halfHeight + e.radius, c.y + halfHeight - e.radius);
    } else {
        e.y = c.y + y * sign;
        if (e.y < top + e.radius || e.y > bottom - e.radius) e.y = c.y - y * sign;
        e.x = random(c.x - halfWidth + e.radius, c.x + halfWidth - e.radius);
    }
}

void Run::spawn(Kind kind) {
    if (static_cast<int>(enemies.size()) >= maxEnemies_) return;
    const bool big = kind == Kind::Boss;
    const auto &s = stats_[big ? progress.stage + 2 : static_cast<int>(kind)];
    Enemy e;
    e.kind = kind;
    e.id = nextId_++;
    e.radius = s.radius;
    e.cooldown = s.period * random(.45f, 1.f);
    const float extra = big ? 0 : threat_ * ((progress.stage - 1) * 3 + room - 1);
    e.hp = e.maxHp = s.hp * (1 + extra);
    e.speed = s.speed * (1 + extra * .32f);
    if (big) {
        e.x = player.x;
        e.y = player.y - 230;
    } else {
        placeOutsideView(e);
    }
    empower(e);
    enemies.push_back(e);
}

void Run::move(float dx, float dy, bool dash) {
    auto &p = player;
    p.dashCooldown = std::max(0.f, p.dashCooldown - dt);
    p.invulnerable = std::max(0.f, p.invulnerable - dt);
    p.dash = std::max(0.f, p.dash - dt);
    const Vec movement = unit(dx, dy);
    p.moving = dx != 0 || dy != 0;
    p.swing = std::max(0.f, p.swing - dt);
    if (p.dash == 0 && (dx != 0 || dy != 0)) direction_ = movement;
    if (dash && p.dashCooldown == 0) {
        p.dash = dashTime_;
        p.dashCooldown = dashPeriod;
        p.invulnerable = std::max(p.invulnerable, dashTime_);
    }
    const auto dir = p.dash > 0 ? direction_ : movement;
    const float step = dt * (p.dash > 0 ? dashSpeed_ : p.speed);
    p.x = std::clamp(p.x + dir.x * step, left + p.radius, right - p.radius);
    p.y = std::clamp(p.y + dir.y * step, top + p.radius, bottom - p.radius);
    p.hp = std::min(p.maxHp, p.hp + regen_ * dt);
}

void Run::hurt(float damage) {
    if (player.invulnerable > 0 || player.dash > 0) return;
    player.hp = std::max(0.f, player.hp - damage);
    player.invulnerable = immunity_;
}

void Run::explode(float x, float y, float radius, float power, bool hostile, int card) {
    effects.push_back({x, y, radius, .32f, .32f, hostile});
    if (hostile) {
        if (touches(x - player.x, y - player.y, radius + player.radius)) hurt(power);
    } else {
        for (auto &e : enemies)
            if (touches(x - e.x, y - e.y, radius + e.radius)) strike(e, power, card);
    }
}

void Run::bossSkill(Enemy &e) {
    const auto &s = stats_[progress.stage + 2];
    const int phaseIndex = bossPattern_++;
    bossClock_ = s.period * (e.hp < e.maxHp * .45f ? .78f : 1.f);
    auto warn = [&](float x, float y, float r, float delay = 0) {
        const float time = warningTime_ + delay;
        warnings.push_back({x, y, r, time, time, s.damage});
    };
    warn(player.x, player.y, 85);
    // Ash marks a fissure, the queen traps a ring, the eclipse sweeps a cross.
    if (progress.stage == 1) {
        auto d = unit(player.x - e.x, player.y - e.y);
        for (int i = 1; i <= 5; ++i)
            warn(e.x + d.x * i * 96, e.y + d.y * i * 96, 55, .09f * i);
    } else if (progress.stage == 2) {
        for (int i = 0; i < 6; ++i) {
            const float t = circle * i / 6 + phaseIndex;
            warn(player.x + 175 * std::cos(t), player.y + 175 * std::sin(t), 57, .18f);
        }
    } else {
        for (int i = 0; i < 4; ++i) {
            const float t = circle * i / 4 + phaseIndex * .65f;
            for (int j = 1; j <= 4; ++j)
                warn(player.x + 112 * j * std::cos(t), player.y + 112 * j * std::sin(t), 60, .1f * j);
        }
    }
    if (phaseIndex % 2 == 1) {
        const int n = 6 + progress.stage * 3;
        for (int i = 0; i < n; ++i) {
            const float t = circle * i / n + phaseIndex;
            shots.push_back({e.x, e.y, std::cos(t) * hostileSpeed_, std::sin(t) * hostileSpeed_, 7,
                             s.damage * .6f, 6, true});
        }
    }
}

void Run::updateEnemies() {
    const Vec camera = cameraCenter();
    for (Enemy &e : enemies) {
        if (e.hp <= 0) continue;
        const auto &s = stats_[e.kind == Kind::Boss ? progress.stage + 2 : static_cast<int>(e.kind)];
        e.age += dt;
        e.cooldown -= dt;
        e.flash = std::max(0.f, e.flash - dt);
        if (e.kind != Kind::Boss && !touches(camera.x - e.x, camera.y - e.y, recycleRange_))
            placeOutsideView(e);
        const float dx = player.x - e.x, dy = player.y - e.y;
        Vec d = unit(dx, dy);
        float forward = e.speed;
        float strafe = 0;
        if (e.kind == Kind::Boss) {
            if ((bossClock_ -= dt) <= 0) bossSkill(e);
            strafe = std::sin(e.age * 1.7f) * 42;
            // Close a long gap continuously so dashing still buys a short respite.
            const float gap = std::max(0.f, std::hypot(dx, dy) - pursuitRange_);
            forward += std::min(player.speed * 1.5f, gap * 2.5f);
        } else if (e.affix != Affix::None) {
            forward = driveElite(e, d);
            if (e.charge > 0) d = e.heading;
        } else if (e.kind == Kind::Runner) {
            if (e.cooldown <= 0) e.cooldown += s.period;
            if (e.cooldown > s.period - .38f)
                forward *= 2;
            else
                strafe = 93 * std::sin(e.age * 6 + e.id);
        } else if (e.kind == Kind::Shooter) {
            if (touches(dx, dy, 290)) forward = -e.speed * .35f;
            if (e.cooldown <= 0) {
                shots.push_back(
                    {e.x, e.y, d.x * hostileSpeed_, d.y * hostileSpeed_, 6, s.damage * e.power, 7, true});
                e.cooldown = s.period;
            }
        }
        e.x = std::clamp(e.x + (forward * d.x - strafe * d.y) * dt, left + e.radius, right - e.radius);
        e.y = std::clamp(e.y + (forward * d.y + strafe * d.x) * dt, top + e.radius, bottom - e.radius);
        if (touches(player.x - e.x, player.y - e.y, player.radius + e.radius)) hurt(s.damage * e.power);
    }
}

void Run::shoot() {
    const Vec camera = cameraCenter();
    auto fire = [&](float x, float y, float damage, bool main, int card) {
        const Enemy *target = nullptr;
        float best = 1e9f;
        for (const auto &e : enemies)
            if (e.hp > 0) {
                if (e.kind != Kind::Boss &&
                    (std::abs(e.x - camera.x) > halfWidth || std::abs(e.y - camera.y) > halfHeight))
                    continue;
                const float d = squared(x - e.x, y - e.y);
                if (d < best) {
                    best = d;
                    target = &e;
                }
            }
        if (!target) return false;
        const Vec dir = unit(target->x - x, target->y - y);
        if (main) {
            if (player.swing == 0) player.swing = .24f;
            player.aimX = dir.x;
            player.aimY = dir.y;
        }
        shots.push_back({x, y, dir.x * shotSpeed_, dir.y * shotSpeed_, shotRadius_, damage, shotLife_,
                         false, card});
        if (main && count(14))
            shots.push_back({x - dir.y * 10, y + dir.x * 10, dir.x * shotSpeed_, dir.y * shotSpeed_,
                             shotRadius_, damage, shotLife_, false, 14});
        return true;
    };
    if ((shotClock_ -= dt) <= 0 && fire(player.x, player.y, player.damage, true, -1))
        shotClock_ = player.firePeriod;
    for (std::size_t i = 0; i < allies.size(); ++i) {
        auto &ally = allies[i];
        const float a = elapsed * 1.7f + circle * i / allies.size();
        ally.x = std::clamp(player.x + 53 * std::cos(a), left + 10, right - 10);
        ally.y = std::clamp(player.y + 53 * std::sin(a), top + 10, bottom - 10);
        const float power = ally.card == 4 ? 1.45f : ally.card < 3 ? .94f : .65f;
        if ((ally.cooldown -= dt) <= 0 && fire(ally.x, ally.y, player.damage * power, false, ally.card))
            ally.cooldown = ally.card == 4 ? 1.13f : ally.card == 3 ? .44f : .65f;
    }
    if ((spellClock_ -= dt) <= 0) {
        spellClock_ = spellPeriod_;
        if (count(6)) explode(player.x, player.y, 230, player.damage * 2 * count(6), false, 6);
        if (count(7))
            for (int i = 0; i < 16; ++i) {
                const float a = circle * i / 16;
                shots.push_back({player.x, player.y, std::cos(a) * shotSpeed_, std::sin(a) * shotSpeed_,
                                 shotRadius_, player.damage * 2 * count(7), shotLife_, false, 7});
            }
    }
}

void Run::updateShots() {
    std::erase_if(shots, [this](Shot &shot) {
        shot.x += shot.vx * dt;
        shot.y += shot.vy * dt;
        shot.life -= dt;
        if (shot.life <= 0 || shot.x < left || shot.x > right || shot.y < top || shot.y > bottom)
            return true;
        if (shot.hostile) {
            if (!touches(player.x - shot.x, player.y - shot.y, player.radius + shot.radius))
                return false;
            hurt(shot.damage);
            return true;
        }
        for (auto &e : enemies) {
            if (e.hp <= 0 || !touches(e.x - shot.x, e.y - shot.y, e.radius + shot.radius)) continue;
            strike(e, shot.damage, shot.card);
            return true;
        }
        return false;
    });
}

void Run::tick(float dx, float dy, bool dash) {
    if (phase != Phase::Playing) return;
    if (player.hp <= 0) {
        phase = Phase::Lost;
        return;
    }
    elapsed = ++ticks_ / 60.f;
    move(dx, dy, dash);
    std::erase_if(effects, [](Effect &fx) { return (fx.remaining -= dt) <= 0; });
    std::erase_if(warnings, [this](Warning &w) {
        if ((w.remaining -= dt) > 0) return false;
        explode(w.x, w.y, w.radius, w.damage, true);
        return true;
    });
    // A fresh pack converges from the margins. Allow a short lull before new singles.
    if (!bossRoom() && ticks_ % (surgePeriod * 60) == 0 && ticks_ < limit_) {
        for (int i = 0; i < surgeSize; ++i)
            spawn(i % 4 == 0 ? Kind::Runner : Kind::Walker);
        spawnClock_ = spawnPeriod_ * 3;
    }
    if ((spawnClock_ -= dt) <= 0) {
        const float roll = random(0, 1);
        spawn(roll < .6f ? Kind::Walker : roll < .85f ? Kind::Runner : Kind::Shooter);
        const float scale = 1 + threat_ * ((progress.stage - 1) * 3 + room - 1);
        const float pace = 1 + waveGrowth_ * elapsed / duration;
        spawnClock_ =
            bossRoom() ? 3.f / scale : std::max(minSpawnPeriod_, spawnPeriod_ / (pace * scale));
    }
    tickOmens();
    if (phase != Phase::Playing) return;
    updateEnemies();
    shoot();
    updateShots();
    std::erase_if(enemies, [this](const Enemy &e) {
        if (e.hp > 0) return false;
        ++kills;
        defeated(e);
        effects.push_back({e.x, e.y, e.radius * 1.35f, .18f, .18f, false});
        return true;
    });
    if (player.hp <= 0) {
        phase = Phase::Lost;
    } else if (bossRoom() && !boss()) {
        sweep();
        phase = Phase::Artifacts;
        deal(true);
    } else if (ticks_ >= limit_) {
        if (bossRoom()) {
            phase = Phase::Lost;
            return;
        }
        if (room > progress.bestRoom) {
            if (progress.points < 3 * maxSkill) ++progress.points;
            progress.bestRoom = room;
        }
        sweep();
        phase = Phase::Chest;
    }
}

} // namespace arena
