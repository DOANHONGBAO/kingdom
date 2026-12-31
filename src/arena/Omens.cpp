#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr float circle = 2 * std::numbers::pi_v<float>;
constexpr std::size_t maxDrops = 80;

bool within(float x, float y, float radius) { return x * x + y * y <= radius * radius; }
} // namespace

float Run::darkness() const {
    if (bossRoom() || duration <= 0) return 0;
    const float t = std::clamp((elapsed / duration - dusk()) / (.95f - dusk()), 0.f, 1.f);
    return t * t * (3 - 2 * t);
}

void Run::announce(std::string message) {
    news = std::move(message);
    newsTime = 4;
}

float Run::chance(float min, float max) { return std::uniform_real_distribution<float>(min, max)(fate_); }

int Run::pick(int n) { return std::uniform_int_distribution<int>(0, n - 1)(fate_); }

void Run::applyBoon(int boon) {
    if (boon == 0) player.damage *= 1.12f;
    if (boon == 1) player.firePeriod /= 1.10f;
    if (boon == 2) {
        armor_ *= .94f;
    }
    if (boon == 3) player.speed *= 1.06f;
    if (boon == 4) regen_ += 1.f / 60;
}

void Run::grant(int boon) {
    ++journal.boons.at(boon);
    applyBoon(boon);
}

// Called at the end of beginRoom, once base stats and cards are in place.
void Run::beginOmens() {
    drops.clear();
    gems.clear();
    levelTime = 0;
    summons_.clear();
    portal = {};
    news.clear();
    newsTime = 0;
    for (int b = 0; b < boonCount; ++b)
        for (int n = 0; n < journal.boons[b]; ++n)
            applyBoon(b);
    portalTick_ = -1;
    // The first room of a stage is where a campaign gathers its strength, so its gate always opens.
    if (!bossRoom() && (chance(0, 1) < omen_.portalChance || !trial()))
        portalTick_ = int(duration * chance(.2f, .62f) * 60);
}

void Run::empower(Enemy &e) {
    e.hp = e.maxHp *= toughness_;
    if (e.kind == Kind::Boss) return;
    const float d = darkness();
    e.hp = e.maxHp *= 1 + (omen_.hp + omen_.hpRoom * float(depth())) * d;
    e.speed *= 1 + omen_.speed * d;
    e.power = 1 + omen_.damage * d;
}

void Run::spawnElite(Affix affix) {
    const Kind body = affix == Affix::Fury    ? Kind::Runner
                      : affix == Affix::Ember ? Kind::Shooter
                                              : Kind::Walker;
    const auto &s = stats_[int(body)];
    const float extra = threat_ * float(depth());
    Enemy e;
    e.kind = body;
    e.affix = affix;
    e.id = nextId_++;
    e.breed = pickBreed(body); // Its looks only. The affix decides how it fights.
    e.radius = 32;
    e.cooldown = 3;
    // Elites share one health pool so the affix, not the body, sets the challenge.
    e.hp = e.maxHp = stats_[0].hp * omen_.eliteHp * (1 + 4 * extra) * (1 + .5f * float(progress.stage - 1)) * climb().elite;
    e.speed = std::max({82.f, s.speed * (1 + extra * .2f), player.speed * .8f});
    empower(e);
    e.power *= 1.5f;
    placeOutsideView(e);
    enemies.push_back(e);
}

// Returns the forward speed. Summons wait in a queue because the caller iterates enemies.
float Run::driveElite(Enemy &e, Vec toward) {
    const bool casting = e.cast > 0;
    e.cast = std::max(0.f, e.cast - dt);
    const float gap = std::hypot(player.x - e.x, player.y - e.y), shot = 1;
    const Vec me{e.x, e.y};
    if (e.affix == Affix::Fury) {
        if (casting && e.cast == 0) {
            e.charge = .42f;
            const Vec to = ahead(e.wrath % 2 ? .3f : 0);
            const float dx = to.x - e.x, dy = to.y - e.y, len = std::max(1.f, std::hypot(dx, dy));
            e.heading = {dx / len, dy / len};
        }
        if (e.charge > 0) {
            if ((e.charge -= dt) <= 0 && ++e.wrath % 3) // Three rushes, each aimed anew.
                e.cast = .4f;
            e.cooldown = 2.6f;
            return std::max(e.speed * 3.4f, player.speed * 2.5f);
        }
    } else if (casting && e.cast == 0) {
        const float aim = std::atan2(toward.y, toward.x);
        ++e.wrath;
        if (e.affix == Affix::Ember && e.wrath % 2 == 0) { // Steps through the fire, to where the hero is going.
            e.cooldown = 1.6f;
            const Vec to = ahead(1.1f);
            e.goal = inside({to.x + 40 * toward.y, to.y - 40 * toward.x}, e.radius);
            e.veil = .7f;
            mark(e.goal.x, e.goal.y, 70, .7f, menace(e));
        } else if (e.affix == Affix::Ember) {
            e.cooldown = 2.4f;
            const float turn = chance(0, circle);
            const Vec to = ahead(warningTime_ * .7f);
            for (int i = 0; i < 4; ++i) {
                const float r = i ? 118.f : 0.f, a = turn + circle * float(i) / 3;
                mark(to.x + r * std::cos(a), to.y + r * std::sin(a), 58, warningTime_ + .12f * float(i), menace(e));
            }
            ring(me, 8, turn, hostileSpeed_, shot);
        } else {
            e.cooldown = 4;
            for (int i = 0; i < 5; ++i)
                summons_.push_back({e.x + 62 * std::cos(circle * float(i) / 5), e.y + 62 * std::sin(circle * float(i) / 5)});
            for (int i = -2; i <= 2; ++i)
                cast(me, aim + .2f * float(i), hostileSpeed_ * 1.2f, shot);
        }
    }
    if (e.cast > 0) return 0;
    if (e.cooldown <= 0 && gap < 620) e.cast = .75f;
    return gap > 380 ? std::max(e.speed, player.speed * 1.25f) : e.speed;
}

float Run::strike(Enemy &e, float power, int card) {
    if (e.veil > 0) power = 0;
    if (e.role == Enemy::Second) { // One life in two bodies.
        e.flash = .1f;
        for (auto &lord : enemies)
            if (lord.kind == Kind::Boss && lord.hp > 0) return strike(lord, power, card);
    }
    if (e.armor > 0) { // The plates take nearly all of it.
        const float left = e.armor;
        e.armor -= std::min(left, power);
        if (e.armor <= 0) {
            e.tired = 2;
            announce("Vỡ giáp!");
        }
        power *= .15f;
    }
    if (e.kind == Kind::Boss && e.hp > 0) {
        if (e.guard > 0) power *= .1f;
        if (e.tired > 0) power *= 1.5f;
        if (bossOf(e).pool == Pool::Poison && std::any_of(pools.begin(), pools.end(), [&](auto &p) { return within(p.x - e.x, p.y - e.y, p.radius); }))
            power *= .4f; // At home in its own venom.
        if (e.shift > 0) power = 0;
        if (warded()) power *= .1f;
        // One blow cannot skip a phase.
        const int phases = int(bossOf(e).phases.size());
        if (e.wrath + 1 < phases) power = std::min(power, std::max(0.f, e.hp - e.maxHp * (1 - float(e.wrath + 1) / float(phases))));
    }
    const float dealt = std::clamp(power, 0.f, std::max(0.f, e.hp));
    const auto slot = std::size_t(card + 1);
    if (slot < journal.damage.size()) journal.damage[slot] += dealt;
    e.hp -= power;
    e.flash = .1f;
    return dealt;
}

void Run::defeated(const Enemy &e) {
    ++journal.kills;
    leaveCorpse(e);
    if (e.sentinel) {
        if (--fort.guards == 0) {
            fort.state = FortState::Unlocked;
            announce("Đã hạ hộ vệ! Chạm rương vàng giữa pháo đài");
        }
        return;
    }
    if (e.role == Enemy::Barrel) { // The fuse burns for a moment. Everybody near it had better run, the boss too.
        const Style was = voice_;
        voice_ = Style::Ember;
        mark(e.x, e.y, 130, .6f, 2);
        voice_ = was;
        later(.6f, [x = e.x, y = e.y](Run &r, Enemy &self) {
            for (auto &other : r.enemies)
                if (other.role == Enemy::Barrel && within(other.x - x, other.y - y, 190)) other.hp = 0;
            if (self.hp <= 0 || self.hop > 0 || self.veil > 0 || !within(self.x - x, self.y - y, 150 + self.radius)) return;
            r.strike(self, self.maxHp * .012f, -1);
            if (self.armor <= 0) return;
            self.armor = 0;
            self.tired = 2.2f;
            r.announce("Thùng nổ phá tung giáp! Boss choáng váng!");
        });
    }
    if (e.small) return;
    dropGem(e);
    if (e.kind == Kind::Boss && !bossRoom()) {
        drops.push_back({e.x, e.y, 0, true});
        announce("Đã hạ " + bossOf(e).name + ". Nhặt rương!");
        return;
    }
    if (e.kind == Kind::Boss) {
        if (finalRoom()) journal.bossTime[progress.stage - 1] = elapsed;
        return;
    }
    if (e.affix != Affix::None) {
        ++journal.elites;
        drops.push_back({e.x, e.y, 0, true});
        announce(std::string("Đã hạ ") + affixNames[int(e.affix)] + ". Nhặt rương!");
        return;
    }
    if (chance(0, 1) >= (omen_.shard + omen_.shardDark * darkness()) * (1 + bonus(Greed))) return;
    if (drops.size() >= maxDrops) {
        auto oldest = std::find_if(drops.begin(), drops.end(), [](const Drop &d) { return !d.chest; });
        if (oldest != drops.end()) drops.erase(oldest);
    }
    drops.push_back({e.x, e.y});
}

void Run::collect(const Drop &drop) {
    cue({drop.chest ? Cue::OpenChest : Cue::Coin, drop.x, drop.y});
    if (!drop.chest) {
        ++journal.shards;
        return;
    }
    const int boon = pick(boonCount), shards = int(std::round((12 + 14 * darkness()) * (1 + bonus(Greed))));
    journal.shards += shards;
    grant(boon);
    heal(std::ceil(player.maxHp * .2f));
    announce(std::string(boonInfo[boon].name) + "  " + boonInfo[boon].effect + "  ·  +" +
             std::to_string(shards) + " vàng");
}

void Run::sweep() {
    for (const auto &d : drops)
        collect(d);
    drops.clear();
    int left = 0;
    for (const auto &g : gems)
        left += g.value;
    gems.clear();
    gainXp(left);
}

void Run::enterSecret() {
    portal = {};
    secret = Secret(pick(secretCount));
    boonOffer = pick(boonCount);
    ++journal.secrets;
    phase = Phase::Event;
}

void Run::tickOmens() {
    newsTime = std::max(0.f, newsTime - dt);
    for (const Vec at : summons_) {
        if (int(enemies.size()) >= maxEnemies_) break;
        spawn(Kind::Walker);
        auto &e = enemies.back();
        e.x = std::clamp(at.x, left + e.radius, right - e.radius);
        e.y = std::clamp(at.y, top + e.radius, bottom - e.radius);
    }
    summons_.clear();
    auto &p = player;
    std::erase_if(drops, [&](Drop &d) {
        d.age += dt;
        const float dx = p.x - d.x, dy = p.y - d.y, gap = std::hypot(dx, dy);
        if (gap < p.radius + (d.chest ? 30 : 12)) {
            collect(d);
            return true;
        }
        if (!d.chest && gap < 150) {
            const float step = std::min(gap, 430 * dt);
            d.x += dx / gap * step;
            d.y += dy / gap * step;
        }
        return !d.chest && d.age > 45;
    });
    if (bossRoom()) return;

    for (float at : omen_.elites)
        if (ticks_ == int(at * duration * 60)) {
            const auto affix = Affix(1 + pick(3));
            spawnElite(affix);
            if (law(Law::Twins)) spawnElite(Affix(1 + int(affix) % 3));
            announce(std::string("Quái tinh anh xuất hiện: ") + affixNames[int(affix)]);
        }
    if (ticks_ == int((dusk() + .08f) * duration * 60))
        announce("Nhật thực bắt đầu. Quái mạnh hơn, rơi nhiều vàng hơn");
    if (ticks_ == int(.9f * duration * 60)) announce("Nhật thực toàn phần!");

    if (ticks_ == portalTick_) {
        // Anywhere beyond the view, and not inside the fort.
        do {
            portal = {chance(left + 80, right - 80), chance(top + 80, bottom - 80), omen_.portalSeconds, true};
        } while (within(portal.x - p.x, portal.y - p.y, 950) ||
                 (fort.state != FortState::Absent && within(portal.x - fort.x, portal.y - fort.y, 700)));
        announce("Một cánh cổng lạ vừa hé mở ở đâu đó…");
    }
    if (!portal.open) return;
    if ((portal.remaining -= dt) <= 0)
        portal = {};
    else if (within(p.x - portal.x, p.y - portal.y, p.radius + 34))
        enterSecret();
}

int Run::price(int slot) const {
    if (secret == Secret::Merchant) return slot == 0 ? 10 : slot == 1 ? 20 : 0;
    return secret == Secret::Altar && slot == 1 ? 15 : 0;
}

bool Run::decide(int slot) {
    if (phase != Phase::Event || slot < 0 || slot > 2 || journal.shards < price(slot)) return false;
    journal.shards -= price(slot);
    phase = Phase::Playing;
    auto &p = player;
    const std::string gift = std::string(boonInfo[boonOffer].name) + "  " + boonInfo[boonOffer].effect;
    auto heal = [&](float part) { p.hp = std::min(p.maxHp, p.hp + std::ceil(p.maxHp * part)); };
    news.clear();
    newsTime = 0;
    if (slot == 2 && secret != Secret::Spring) {
        // Leave without a trade.
    } else if (secret == Secret::Merchant) {
        if (slot == 0) {
            heal(1);
            announce("Máu đã hồi đầy");
        } else {
            grant(boonOffer);
            announce(gift);
        }
    } else if (secret == Secret::Altar) {
        if (slot == 0) {
            p.hp = std::max(1.f, std::ceil(p.hp * .6f));
            grant(boonOffer);
            grant(boonOffer);
            announce(gift + "  ×2");
        } else {
            heal(.5f);
            announce("Bàn thờ nhận lễ vật và hồi 50% máu");
        }
    } else if (secret == Secret::Vault) {
        if (slot == 0) {
            const int first = pick(3);
            spawnElite(Affix(1 + first));
            spawnElite(Affix(1 + (first + 1) % 3));
            announce("Hai quái tinh anh đã bị đánh thức!");
        } else if (chance(0, 1) < .5f) {
            journal.shards += 25;
            announce("Trộm thành công  ·  +25 vàng");
        } else {
            for (int i = 0; i < 14; ++i)
                spawn(Kind::Runner);
            announce("Báo động! Bầy quái lao tới");
        }
    } else if (slot == 0) {
        heal(1);
        announce("Máu đã hồi đầy");
    } else if (slot == 1) {
        grant(2);
        announce(std::string(boonInfo[2].name) + "  " + boonInfo[2].effect);
    } else {
        journal.shards += 15;
        announce("+15 vàng");
    }
    p.invulnerable = std::max(p.invulnerable, 2.f);
    return true;
}

int Run::tradeCost() const {
    return 20 + 10 * std::accumulate(journal.boons.begin(), journal.boons.end(), 0);
}

bool Run::trade() {
    if (phase != Phase::Chest || journal.shards < tradeCost()) return false;
    journal.shards -= tradeCost();
    boonOffer = pick(boonCount);
    grant(boonOffer);
    announce(std::string(boonInfo[boonOffer].name) + "  " + boonInfo[boonOffer].effect);
    return true;
}
} // namespace arena
