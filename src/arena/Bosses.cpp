// How bosses and chiefs fight. A phase is a bag of casts. The boss draws them at random in chains with uneven
// pauses, gathers itself before each one, sometimes holds back, and stands worn out after a chain.
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr float circle = 2 * std::numbers::pi_v<float>;
constexpr std::size_t maxWarnings = 70, maxPools = 26;
float length(float x, float y) { return std::max(.001f, std::hypot(x, y)); }
} // namespace

Vec Run::ahead(float seconds) const {
    const float go = player.moving ? player.speed * seconds : 0;
    return inside({player.x + direction_.x * go, player.y + direction_.y * go}, player.radius);
}

Vec Run::inside(Vec p, float margin) const {
    if (arena.radius > 0) {
        const float dx = p.x - arena.x, dy = p.y - arena.y, far = std::hypot(dx, dy), most = std::max(1.f, arena.radius - margin);
        if (far > most) p = {arena.x + dx / far * most, arena.y + dy / far * most};
    }
    return {std::clamp(p.x, left + margin, right - margin), std::clamp(p.y, top + margin, bottom - margin)};
}

void Run::mark(float x, float y, float radius, float time, float damage) {
    if (warnings.size() < maxWarnings) warnings.push_back({x, y, radius, time, time, damage});
}

Shot *Run::cast(Vec from, float angle, float speed, float damage, float radius) {
    if (std::size_t(std::count_if(shots.begin(), shots.end(), [](auto &s) { return s.hostile; })) >= maxHostile) return nullptr;
    shots.push_back({from.x, from.y, std::cos(angle) * speed, std::sin(angle) * speed, radius, damage, 6, true});
    return &shots.back();
}

void Run::ring(Vec from, int count, float turn, float speed, float damage) {
    for (int i = 0; i < count; ++i)
        cast(from, turn + circle * float(i) / float(count), speed, damage);
}

void Run::leap(Enemy &e, Vec goal, float span) {
    e.from = {e.x, e.y};
    e.goal = inside(goal, e.radius);
    e.hop = e.hopSpan = span;
}

void Run::spill(int kind, float x, float y, float radius, float power) {
    if (!kind) return;
    if (pools.size() >= maxPools) pools.erase(pools.begin());
    const float time = kind == Pool::Ice ? 7.f : 5.f;
    pools.push_back({Pool::Kind(kind), x, y, radius, time, time, power});
}

// The hero and the boss are locked in, so walls count, and running away for good does not.
void Run::beginArena() {
    arena = {};
    if (bossRoom()) arena = {player.x, player.y - 130, 620};
}

void Run::runScript(Enemy &e) {
    if (script_.empty()) return;
    std::vector<Step> due;
    std::erase_if(script_, [&](Step &s) {
        if ((s.time -= dt) > 0) return false;
        due.push_back(std::move(s));
        return true;
    });
    for (auto &s : due) {
        if (!s.echo) {
            s.act(*this, e);
            continue;
        }
        Enemy ghost = e; // The shadow acts from its own place, and nothing of it stays with the boss.
        ghost.x = shade.x;
        ghost.y = shade.y;
        echoing_ = true;
        s.act(*this, ghost);
        echoing_ = false;
    }
}

void Run::mend(float share) {
    for (auto &big : enemies)
        if (big.kind == Kind::Boss && big.hp > 0) {
            const float phases = float(bossOf(big).phases.size()), top = big.maxHp * (1 - float(big.wrath) / phases);
            const float gain = std::clamp(big.maxHp * share, 0.f, std::max(0.f, std::min(top - big.hp, big.maxHp * .05f - healed_)));
            big.hp += gain;
            healed_ += gain;
            return;
        }
}

void Run::reel(Enemy &lord, float seconds, const char *text) {
    if (reeled_ > 0) return;
    reeled_ = seconds + 5;
    lord.tired = seconds;
    lord.cast = lord.charge = lord.tell = 0;
    rushes_ = 0;
    announce(text);
}

// Under the ground it follows the hero, then stops for a moment before it breaks out.
void Run::dig(Enemy &e, float seconds, bool two) {
    const float hit = bossOf(e).damage, warn = .5f;
    e.veil = seconds;
    e.goal = {e.x, e.y};
    trailTime = seconds;
    twoTrails = two;
    falseTrail = inside({2 * player.x - e.x, 2 * player.y - e.y}, 40);
    auto creep = [](Run &r, Vec &at) {
        const float dx = r.player.x - at.x, dy = r.player.y - at.y, far = length(dx, dy), go = std::min(far, 330 * .05f);
        at = r.inside({at.x + dx / far * go, at.y + dy / far * go}, 40);
    };
    for (float t = .05f; t < seconds - warn; t += .05f)
        later(t, [creep](Run &r, Enemy &self) {
            creep(r, self.goal);
            creep(r, r.falseTrail);
        });
    later(seconds - warn, [hit, warn](Run &r, Enemy &self) {
        r.twoTrails = false; // Only the real one stops to strike.
        r.mark(self.goal.x, self.goal.y, 108, warn, hit);
    });
    later(seconds + .05f, [hit](Run &r, Enemy &self) {
        if (std::hypot(r.player.x - self.x, r.player.y - self.y) > 185) r.reel(self, 1.5f, "Trồi hụt! Boss bị kẹt!");
        else r.ring({self.x, self.y}, 14, r.roll(0, 1), r.hostileSpeed_, std::max(1.f, std::floor(hit / 2)));
    });
}

// What a helper leaves when it is gone.
void Run::lastWish(const Enemy &e) {
    const Enemy *lord = boss();
    if (!lord) return;
    const float hit = bossOf(*lord).damage;
    const Vec at{e.x, e.y};
    if (e.role == Enemy::Ashling) {
        mark(at.x, at.y, 88, .6f, std::max(1.f, std::floor(hit / 2)));
        later(.6f, [at](Run &r, Enemy &self) {
            r.spill(r.bossOf(self).pool, at.x, at.y, 50, 1);
            if (self.veil <= 0 && std::hypot(self.x - at.x, self.y - at.y) < 88 + self.radius) r.reel(self, 2, "Lửa nổ sát boss! Boss choáng!");
        });
    } else if (e.role == Enemy::Tendril)
        spill(bossOf(*lord).pool, at.x, at.y, 55, 1);
    else if (e.role == Enemy::Decoy && rite_ > 0) // The wrong one.
        if (Shot *s = cast(at, std::atan2(player.y - at.y, player.x - at.x), 185, std::max(1.f, std::floor(hit / 2)), 17)) {
            s->chase = 4;
            s->life = 5;
        }
}

float Run::driveBoss(Enemy &e, Vec &toward, float &look) {
    const Boss &b = bossOf(e);
    const int phases = int(b.phases.size());
    e.guard = std::max(0.f, e.guard - dt);
    if (e.shift > 0) { // Gathers itself, untouchable, then goes on harder.
        e.shift -= dt;
        return 0;
    }
    if (e.wrath + 1 < phases && e.hp <= e.maxHp * (1 - float(e.wrath + 1) / float(phases)) + 1) {
        ++e.wrath;
        e.shift = 1.5f;
        e.cast = e.charge = e.tell = e.tired = e.guard = 0;
        rushes_ = combo_ = 0;
        cast_ = -1;
        bossClock_ = .4f;
        script_.clear();
        beams.clear();
        warnings.clear();
        e.hidden = e.veil = shadeTime = trailTime = pitTime = pull_ = 0;
        std::erase_if(shots, [](auto &shot) { return shot.hostile; });
        havens.clear();
        waves.clear();
        fresh_ = true;
        healed_ = rite_ = 0;
        if (e.wrath + 1 == phases && phases > 3) arena.radius -= 90; // The last bar is fought close.
        announce(b.name + (e.wrath + 1 < phases ? " nổi giận!" : " cuồng nộ tột cùng!"));
        cue({Cue::Cast, e.x, e.y, 1, 0, e.radius, -1, true});
        mark(e.x, e.y, 170, 1.5f, b.damage);
        if (chief(e)) return 0;
        later(1.5f, [](Run &r, Enemy &self) { r.ring({self.x, self.y}, 22, r.roll(0, 1), 250, std::max(1.f, std::floor(r.bossOf(self).damage / 2))); });
        return 0;
    }
    e.hidden = std::max(0.f, e.hidden - dt);
    if (e.wrath + 1 == phases && phases > 3 && progress.stage == stageCount && !shrunk_ && e.hp < e.maxHp * .5f / float(phases)) {
        shrunk_ = true;
        arena.radius -= 80;
        announce("Sân đấu thu hẹp!");
    }
    if (e.tired > 0) {
        e.tired -= dt;
        return 0;
    }
    if (e.tell > 0) { // It may creep on, so a held blow still finds its mark.
        if ((e.tell -= dt) <= 0) {
            const auto &casts = b.phases.at(e.wrath);
            float time = 0;
            for (const Skill skill : casts.at(cast_))
                time = std::max(time, perform(skill, e));
            if (shadeTime > .6f) later(.5f, [act = casts.at(cast_)](Run &r, Enemy &self) {
                Enemy ghost = self;
                ghost.x = r.shade.x;
                ghost.y = r.shade.y;
                r.echoing_ = true;
                for (const Skill s : act)
                    if (s == Skill::Fissure || s == Skill::Nova || s == Skill::Blades || s == Skill::Volley || s == Skill::Shatter || s == Skill::Fan)
                        r.perform(s, ghost);
                    else if (s != Skill::Echo) { // What it cannot copy it answers with a blast.
                        r.mark(ghost.x, ghost.y, 120, .7f, r.bossOf(self).damage);
                        r.perform(Skill::Fan, ghost);
                    }
                r.echoing_ = false;
            });
            // At the end of its strength a blow comes back once more.
            const Skill first = casts.at(cast_).front();
            if (rage(e) > 1 && first != Skill::Rush && first != Skill::Slam && first != Skill::Blink && first != Skill::Beam &&
                first != Skill::Ward && first != Skill::Doom && first != Skill::Moons && first < Skill::Storm && roll(0, 1) < .4f) {
                later(.6f, [first](Run &r, Enemy &self) { r.perform(first, self); });
                time += .6f;
            }
            const float haste = b.period / 2.7f * (1 - .12f * float(rage(e)));
            bossClock_ = time + roll(.25f, .75f) * haste;
        }
        return e.speed * .35f;
    }
    if (e.cast > 0 || e.charge > 0) {
        const bool rushing = e.cast <= 0;
        if (rushing) {
            if (b.pool && ticks_ % 12 == 0) spill(b.pool, e.x, e.y, 52, 1);
            if ((e.charge -= dt) <= 0 && rushes_ > 0) { // Turns and comes again.
                --rushes_;
                e.cast = roll(.4f, .75f);
                const Vec at = ahead(roll(0, .5f));
                const float dx = at.x - e.x, dy = at.y - e.y, len = length(dx, dy);
                e.heading = {dx / len, dy / len};
            }
        } else if ((e.cast -= dt) <= 0)
            e.charge = rushTime;
        toward = e.heading;
        look = e.heading.x * 100;
        return rushing ? rushSpeed : 0;
    }
    if (std::any_of(beams.begin(), beams.end(), [](auto &ray) { return !ray.pinned; })) return 0; // Its rays turn around it.
    if (rite_ <= 0 && (bossClock_ -= dt) <= 0) pickCast(e);
    if (b.rooted && e.wrath == 0) return 0;
    if (rite_ > 0) return 0;
    // Close a long gap continuously so dashing still buys a short respite.
    const float gap = std::hypot(player.x - e.x, player.y - e.y), over = std::max(0.f, gap - pursuitRange_);
    if ((strafeClock_ -= dt) <= 0) { // Walks in, circles or steps back, for as long as it likes.
        strafeClock_ = roll(.7f, 1.9f);
        e.heading = {roll(0, 1), 0};
    }
    if (over <= 0 && e.heading.x < .5f) {
        const float side = e.heading.x < .25f ? 1.f : -1.f;
        const Vec d = toward;
        toward = {d.x * .35f - d.y * side, d.y * .35f + d.x * side};
        return e.speed * 1.35f;
    }
    if (over <= 0 && e.heading.x > .88f) return -e.speed * .8f;
    return e.speed + std::min(player.speed * 1.5f, over * 2.5f);
}

void Run::pickCast(Enemy &e) {
    const Boss &b = bossOf(e);
    if (combo_ == 0) {
        combo_ = std::uniform_int_distribution<int>(2, 3 + rage(e))(brawl_);
        if (cast_ >= 0) { // The chain is over. This is the moment to strike.
            e.tired = 1.5f - .2f * float(rage(e));
            bossClock_ = .2f;
            return;
        }
    }
    --combo_;
    const auto &casts = b.phases.at(e.wrath);
    const bool far = std::hypot(player.x - e.x, player.y - e.y) > 330;
    // Suited to the distance, and never the same twice in a row.
    std::vector<float> odds;
    for (int i = 0; i < int(casts.size()); ++i) {
        const Skill s = casts[i].front();
        const bool closes = s == Skill::Rush || s == Skill::Slam || s == Skill::Blink || s == Skill::Volley || s == Skill::Lances ||
                            s == Skill::Homing || s == Skill::Meteors || s == Skill::Burrow || s == Skill::Hunt || s == Skill::Flyby ||
                            s == Skill::Cuts || s == Skill::Roots || s == Skill::Pursuit;
        const bool near = s == Skill::Nova || s == Skill::Quake || s == Skill::Blades || s == Skill::Vortex || s == Skill::Guard;
        odds.push_back(i == cast_ && casts.size() > 1 ? 0 : far == closes || !near ? (far && closes ? 2.2f : 1.f) : far ? .4f : 1.6f);
    }
    cast_ = fresh_ ? 0 : std::discrete_distribution<int>(odds.begin(), odds.end())(brawl_);
    fresh_ = false;
    // Mostly a short breath. Now and then it holds the pose, and whoever dashes early is caught.
    e.tell = e.tellSpan = roll(0, 1) < .25f ? roll(.85f, 1.3f) : roll(.45f, .6f);
    cue({Cue::Cast, e.x, e.y, 1, 0, e.radius, -1, true});
}

float Run::perform(Skill skill, Enemy &e) {
    const Boss &b = bossOf(e);
    const int wrath = rage(e);
    const float fast = hostileSpeed_ * (1 + .08f * float(wrath)), hit = b.damage, half = std::max(1.f, std::floor(b.damage / 2)); // Shots cost less than blows.
    // Half of all blows go where the hero is heading.
    const Vec at = roll(0, 1) < .5f ? Vec{player.x, player.y} : ahead(warningTime_ * roll(.5f, .9f));
    const float dx = at.x - e.x, dy = at.y - e.y, gap = length(dx, dy), aim = std::atan2(dy, dx), turn = roll(0, circle);
    const Vec d{dx / gap, dy / gap}, me{e.x, e.y};
    auto warn = [&](float x, float y, float r, float delay = 0) { mark(x, y, r, warningTime_ + delay, hit); };
    switch (skill) {
    case Skill::Fissure:
        for (int arm = -(wrath > 0); arm <= int(wrath > 0); ++arm)
            for (int i = 1; i <= 5; ++i) {
                const float a = aim + .5f * float(arm), x = e.x + std::cos(a) * float(i) * 100, y = e.y + std::sin(a) * float(i) * 100;
                warn(x, y, 55, .08f * float(i) - .35f);
                if (b.pool && i % 2) later(warningTime_, [x, y](Run &r, Enemy &self) { r.spill(r.bossOf(self).pool, x, y, 55, 1); });
            }
        return .9f;
    case Skill::Ring:
        warn(at.x, at.y, 80);
        for (int i = 0; i < 6; ++i)
            warn(at.x + 175 * std::cos(circle * float(i) / 6 + turn), at.y + 175 * std::sin(circle * float(i) / 6 + turn), 57, .18f);
        return .8f;
    case Skill::Cross:
        warn(at.x, at.y, 60);
        for (int i = 0; i < 4; ++i)
            for (int j = 1; j <= 4; ++j)
                warn(at.x + 112 * float(j) * std::cos(circle * float(i) / 4 + turn), at.y + 112 * float(j) * std::sin(circle * float(i) / 4 + turn), 60,
                     .1f * float(j));
        return .9f;
    case Skill::Nova:
        for (int k = 0; k <= wrath; ++k)
            later(.35f * float(k), [k, turn, fast, half](Run &r, Enemy &self) {
                const int n = 14 + 2 * r.progress.stage;
                r.ring({self.x, self.y}, n, turn + circle * .5f * float(k) / float(n), fast, half);
            });
        return .4f + .35f * float(wrath);
    case Skill::Fan:
        for (int i = -4; i <= 4; ++i)
            cast(me, aim + .17f * float(i), fast * 1.15f, half);
        return .5f;
    case Skill::Spiral:
        for (int k = 0; k < 18; ++k)
            later(.08f * float(k), [k, turn, fast, half](Run &r, Enemy &self) {
                r.ring({self.x, self.y}, 3, turn + .31f * float(k), fast, half);
            });
        return 1.5f;
    case Skill::Rain:
        for (int i = 0; i < 11; ++i) {
            const float t = roll(0, circle), far = roll(60, 380);
            warn(at.x + far * std::cos(t), at.y + far * std::sin(t), 62, .08f * float(i) - .2f);
        }
        return 1.1f;
    case Skill::Rush:
        e.cast = rushCast * roll(.6f, 1);
        e.heading = d;
        rushes_ = std::uniform_int_distribution<int>(wrath, 1 + wrath)(brawl_);
        return .2f;
    case Skill::Pincer: // Two walls beside the player. The way out runs between them.
        for (int side : {-1, 1})
            for (int i = -2; i <= 2; ++i)
                warn(at.x - d.y * float(side) * 150 + d.x * float(i) * 100, at.y + d.x * float(side) * 150 + d.y * float(i) * 100, 58,
                     .1f * float(i + 2) - .2f);
        return .8f;
    case Skill::Summon:
        for (int i = 0; i < 4 + wrath; ++i)
            summons_.push_back({e.x + 90 * std::cos(circle * float(i) / 4), e.y + 90 * std::sin(circle * float(i) / 4)});
        return .5f;
    case Skill::Vortex: // One arm of blasts sweeps around the boss.
        for (int i = 0; i < 10; ++i)
            for (int j = 1; j <= 3; ++j)
                warn(e.x + 118 * float(j) * std::cos(aim + circle * float(i) / 10), e.y + 118 * float(j) * std::sin(aim + circle * float(i) / 10), 52,
                     .13f * float(i) - .2f);
        return 1.6f;
    case Skill::Homing: // Slower than the player, and they give up after a while.
        for (int i = 0; i < 5 + wrath; ++i)
            if (Shot *s = cast(me, aim + .5f * (float(i) - .5f * float(4 + wrath)), 205, half, 10)) {
                s->chase = 4.5f;
                s->life = 5.5f;
            }
        return .7f;
    case Skill::Beam: { // Walk around with the rays, or dash through one.
        const int n = 2 + wrath;
        const float spin = roll(0, 1) < .5f ? .5f : -.5f;
        for (int i = 0; i < n; ++i) // Starts with the player in the middle of a gap.
            beams.push_back({e.x, e.y, std::atan2(player.y - e.y, player.x - e.x) + circle * (float(i) + .5f) / float(n), spin, 1.f, 3.f, hit});
        return .3f;
    }
    case Skill::Ward:
        if (warded()) return 0;
        for (int i = 0; i < 3; ++i) {
            const float t = circle * float(i) / 3 + turn;
            Enemy stone;
            stone.kind = Kind::Walker;
            stone.id = nextId_++;
            stone.ward = stone.small = true;
            stone.radius = 26;
            stone.hp = stone.maxHp = e.maxHp * .015f;
            const Vec p = inside({e.x + 230 * std::cos(t), e.y + 230 * std::sin(t)}, 40);
            stone.x = p.x;
            stone.y = p.y;
            stones_.push_back(stone);
        }
        announce("Đập vỡ cột hộ mệnh để phá khiên!");
        return .4f;
    case Skill::Doom:
        if (!havens.empty()) return 0;
        for (int i = 0; i < (wrath ? 1 : 2); ++i) {
            const float a = turn + circle * .5f * float(i);
            const Vec p = inside({player.x + 270 * std::cos(a), player.y + 270 * std::sin(a)}, 110);
            havens.push_back({p.x, p.y, 100, 2.6f, 2.6f, b.damage + 1});
        }
        announce("Chạy vào vòng sáng!");
        return 2.2f;
    case Skill::Slam: {
        const int jumps = std::uniform_int_distribution<int>(1, 2 + wrath)(brawl_);
        for (int k = 0; k < jumps; ++k)
            later(1.05f * float(k), [fast, half](Run &r, Enemy &self) {
                const Boss &lord = r.bossOf(self);
                const Vec goal = r.inside(r.roll(0, 1) < .5f ? r.ahead(.6f) : Vec{r.player.x, r.player.y}, self.radius);
                r.leap(self, goal, .7f);
                r.mark(goal.x, goal.y, 118, .7f, lord.damage);
                const int n = 14 + 2 * r.progress.stage;
                const float t = r.roll(0, 1);
                r.later(.72f, [=](Run &w, Enemy &me2) {
                    w.ring({me2.x, me2.y}, n, t, fast, half);
                    w.spill(w.bossOf(me2).pool, me2.x, me2.y, 100, 1);
                });
            });
        if (jumps > 2 && b.pool == Pool::Fire) { // The sword sticks in the ground.
            later(1.05f * float(jumps) - .1f, [](Run &r, Enemy &self) { r.reel(self, 1.5f, "Kiếm kẹt trong đất!"); });
        }
        return 1.05f * float(jumps);
    }
    case Skill::Blink: {
        const float wait = .75f - .08f * float(wrath);
        const float face = std::atan2(direction_.y, direction_.x) + (roll(0, 1) < .5f ? 0 : circle / 2);
        std::array<Vec, 3> spots;
        for (int i = 0; i < 3; ++i)
            spots[i] = inside({player.x + 185 * std::cos(face + circle * float(i) / 3), player.y + 185 * std::sin(face + circle * float(i) / 3)}, e.radius);
        const Vec goal = spots[std::uniform_int_distribution<int>(0, 2)(brawl_)];
        for (const Vec &s : spots)
            mark(s.x, s.y, 64, wait, half);
        e.veil = wait;
        e.goal = goal;
        const float hold = roll(0, 1) < .5f ? .28f : .75f; // Quick, or a moment late.
        later(wait + hold, [fast, half](Run &r, Enemy &self) {
            const float a = std::atan2(r.player.y - self.y, r.player.x - self.x);
            for (int i = -5; i <= 5; ++i)
                r.cast({self.x, self.y}, a + .15f * float(i), fast * 1.35f, half);
        });
        return wait + hold + .1f;
    }
    case Skill::Volley:
        for (int k = 0; k < 3 + wrath; ++k)
            later(.24f * float(k), [k, fast, half](Run &r, Enemy &self) {
                const float far = length(r.player.x - self.x, r.player.y - self.y);
                const Vec to = k % 2 ? r.ahead(far / (fast * 1.5f) * .8f) : Vec{r.player.x, r.player.y};
                const float a = std::atan2(to.y - self.y, to.x - self.x);
                for (int i = -1; i <= 1; ++i)
                    r.cast({self.x, self.y}, a + .11f * float(i), fast * 1.5f, half);
            });
        return .24f * float(3 + wrath);
    case Skill::Blades:
        for (int k = 0; k < 2 + wrath; ++k)
            later(.42f * float(k), [k, fast, half](Run &r, Enemy &self) {
                const float a = std::atan2(r.player.y - self.y, r.player.x - self.x) + (k % 2 ? .1f : 0);
                for (int i = -5; i <= 5; ++i)
                    if (Shot *s = r.cast({self.x, self.y}, a + .2f * float(i), fast * 1.1f, half, 8)) s->turn = k % 2 ? -.35f : .35f;
            });
        return .42f * float(2 + wrath);
    case Skill::Lances: {
        const int n = 3 + wrath;
        for (int k = 0; k < n; ++k)
            later(.3f * float(k), [k, hit](Run &r, Enemy &self) {
                const Vec to = k % 2 ? r.ahead(.55f) : Vec{r.player.x, r.player.y};
                r.beams.push_back({self.x, self.y, std::atan2(to.y - self.y, to.x - self.x), 0, .6f, .16f, hit, 13, true});
            });
        return .3f * float(n) + .5f;
    }
    case Skill::Swirl: {
        const int arms = 4 + wrath / 2, flip = std::uniform_int_distribution<int>(9, 20)(brawl_);
        for (int k = 0; k < 30; ++k)
            later(.1f * float(k), [=](Run &r, Enemy &self) {
                const int n = k < flip ? k : 2 * flip - k;
                r.ring({self.x, self.y}, arms, turn + .17f * float(n), fast * .85f, half);
            });
        return 3;
    }
    case Skill::Bubbles:
        for (int k = 0; k <= wrath; ++k)
            for (int i = 0; i < 16; ++i)
                if (Shot *s = cast(me, turn + circle * (float(i) + .5f * float(k)) / 16, 330 - 120 * float(k), half, 11)) {
                    s->wait = 4.5f;
                    s->life = 4.4f;
                }
        return .5f;
    case Skill::Hover: {
        const int n = 9 + 2 * wrath;
        for (int i = 0; i < n; ++i)
            if (Shot *s = cast(me, turn + circle * float(i) / float(n), 420, half, 9)) {
                s->wait = .8f + .13f * float(i);
                s->dart = fast * 1.7f;
                s->life = 5;
            }
        return .9f;
    }
    case Skill::Shatter:
        for (int i = 0; i < 4 + wrath; ++i)
            if (Shot *s = cast(me, aim + .38f * (float(i) - .5f * float(3 + wrath)), fast * .8f, hit, 15)) {
                s->life = roll(.8f, 1.6f);
                s->split = 10;
            }
        return .8f;
    case Skill::Bounce:
        for (int i = 0; i < 8 + 2 * wrath; ++i)
            if (Shot *s = cast(me, turn + circle * float(i) / float(8 + 2 * wrath), fast * 1.1f, half, 9)) {
                s->bounce = arena.radius > 0 ? 2 : 0;
                s->life = 6;
            }
        return .6f;
    case Skill::Cage:
        for (int i = 4; i < 30; ++i) {
            const float a = turn + circle * float(i) / 30;
            const Vec from{player.x + 330 * std::cos(a), player.y + 330 * std::sin(a)};
            if (Shot *s = cast(from, a + circle / 2, 6, half, 9)) { // Hangs for a moment before it closes.
                s->life = 3.1f;
                later(.6f, [=](Run &r, Enemy &) {
                    for (auto &shot : r.shots)
                        if (shot.hostile && shot.life < 2.6f && shot.life > 2.4f && std::hypot(shot.vx, shot.vy) < 7) {
                            const float len = length(shot.vx, shot.vy);
                            shot.vx *= 135 / len;
                            shot.vy *= 135 / len;
                        }
                });
            }
        }
        return 1.1f;
    case Skill::Curtain: {
        const int walls = 1 + wrath / 2, door = std::uniform_int_distribution<int>(-5, 5)(brawl_);
        for (int k = 0; k < walls; ++k)
            later(1.2f * float(k), [=](Run &r, Enemy &self) {
                const float a = std::atan2(r.player.y - self.y, r.player.x - self.x), c = std::cos(a), s = std::sin(a);
                const int gate = k ? -door : door;
                for (int i = -13; i <= 13; ++i)
                    if (std::abs(i - gate) > 1) r.cast({self.x - s * 44 * float(i), self.y + c * 44 * float(i)}, a, fast * .95f, half, 9);
            });
        return .5f + 1.2f * float(walls - 1);
    }
    case Skill::Meteors:
        for (int k = 0; k < 2 + wrath / 2; ++k)
            later(.55f * float(k), [hit](Run &r, Enemy &) {
                for (int i = 0; i < 3 + r.progress.stage / 3; ++i) {
                    const Vec to = r.ahead(.35f * float(i));
                    const float x = to.x + r.roll(-40, 40), y = to.y + r.roll(-40, 40), time = .75f + .1f * float(i);
                    r.mark(x, y, 66, time, hit);
                    r.later(time, [x, y](Run &w, Enemy &me2) { w.spill(w.bossOf(me2).pool, x, y, 60, 1); });
                }
            });
        return 1.1f + .55f * float(wrath / 2);
    case Skill::Quake:
        for (int k = 0; k < 2 + wrath; ++k)
            later(.55f * float(k), [hit](Run &r, Enemy &self) {
                r.waves.push_back({self.x, self.y, self.radius, 300, hit,
                                   std::atan2(r.player.y - self.y, r.player.x - self.x) + r.roll(-1.1f, 1.1f), .42f});
            });
        return .55f * float(2 + wrath) + .4f;
    case Skill::Pull:
        pull_ = 1.7f;
        announce("Bị hút về phía boss!");
        for (int k = 0; k < 3; ++k)
            later(.45f + .5f * float(k), [k, turn, fast, half](Run &r, Enemy &self) { r.ring({self.x, self.y}, 12, turn + .26f * float(k), fast, half); });
        mark(e.x, e.y, 150, 1.8f, hit);
        if (b.rooted) later(1.9f, [](Run &r, Enemy &self) { r.reel(self, 2, "Lõi cây mở ra!"); });
        return 2;
    case Skill::Sweep: {
        const float to = std::atan2(player.y - e.y, player.x - e.x);
        for (int side : {-1, 1})
            beams.push_back({e.x, e.y, to + float(side) * 1.15f, -float(side) * (.55f + .06f * float(wrath)), .8f, 1.7f, hit});
        return .4f;
    }
    case Skill::Guard:
        e.guard = 1.7f;
        for (int k = 0; k < 2 + wrath; ++k)
            later(1.2f + .3f * float(k), [k, turn, fast, half](Run &r, Enemy &self) {
                r.ring({self.x, self.y}, 18, turn + circle * .5f * float(k) / 18, fast * 1.25f, half);
            });
        return 1.9f + .3f * float(wrath);
    case Skill::Moons: {
        if (std::any_of(enemies.begin(), enemies.end(), [](auto &m) { return m.orbit >= 0 && m.hp > 0; })) return 0;
        const int n = 3 + wrath;
        for (int i = 0; i < n; ++i) {
            Enemy moon;
            moon.kind = Kind::Shooter;
            moon.id = nextId_++;
            moon.small = true;
            moon.radius = 20;
            moon.hp = moon.maxHp = e.maxHp * .012f;
            moon.orbit = circle * float(i) / float(n);
            moon.cooldown = 1.2f + .35f * float(i);
            moon.x = e.x;
            moon.y = e.y;
            stones_.push_back(moon);
        }
        mooned_ = true;
        return .5f;
    }
    case Skill::Storm:
        announce(b.name + " tụ lực! Đi theo khe hở!");
        for (int k = 0; k < 26; ++k)
            later(.9f + .17f * float(k), [=](Run &r, Enemy &self) {
                const float door = turn + .95f * std::sin(float(k) * .22f);
                for (int i = 0; i < 30; ++i) {
                    const float a = circle * float(i) / 30;
                    if (std::abs(std::remainder(a - door, circle)) > .42f) r.cast({self.x, self.y}, a, fast * .9f, half);
                }
            });
        return 5.6f;
    case Skill::Checker: {
        const float tile = 150, ox = arena.radius > 0 ? arena.x : e.x, oy = arena.radius > 0 ? arena.y : e.y;
        const int first = std::uniform_int_distribution<int>(0, 1)(brawl_);
        for (int half = 0; half < 2; ++half)
            later(1.05f * float(half), [=](Run &r, Enemy &) {
                for (int i = -4; i <= 4; ++i)
                    for (int j = -4; j <= 4; ++j)
                        if ((i + j + 8) % 2 == (first + half) % 2 && std::hypot(float(i), float(j)) < 4.3f)
                            r.mark(ox + tile * float(i), oy + tile * float(j), 73, 1.05f, hit);
            });
        return 2.2f;
    }
    case Skill::InOut: {
        const bool inner = roll(0, 1) < .5f;
        for (int k = 0; k < 2 + wrath / 2; ++k)
            later(.95f * float(k), [=](Run &r, Enemy &self) {
                if ((k % 2 == 0) == inner) r.mark(self.x, self.y, 260, .9f, hit);
                else r.havens.push_back({self.x, self.y, 225, .9f, .9f, hit});
            });
        return .95f * float(2 + wrath / 2) + .2f;
    }
    case Skill::Leech:
        for (int i = 0; i < 4 + wrath; ++i) {
            const float a = turn + circle * float(i) / float(4 + wrath);
            helper(Enemy::Leech, {player.x + 230 * std::cos(a), player.y + 230 * std::sin(a)}, .004f, 15);
        }
        announce("Bắn chết đỉa trước khi chúng hồi máu cho boss!");
        return .7f;
    case Skill::Ritual: {
        const int n = 3 + wrath, real = std::uniform_int_distribution<int>(0, n - 1)(brawl_);
        const float ox = arena.radius > 0 ? arena.x : e.x, oy = arena.radius > 0 ? arena.y : e.y;
        for (int i = 0; i < n; ++i) {
            const Vec to{ox + 300 * std::cos(turn + circle * float(i) / float(n)), oy + 300 * std::sin(turn + circle * float(i) / float(n))};
            if (i == real) {
                e.goal = inside(to, e.radius);
                e.veil = .7f;
            } else
                helper(Enemy::Decoy, to, .006f, e.radius);
        }
        rite_ = 5;
        riteHp_ = e.hp;
        announce("Đánh trúng bản thật để phá nghi lễ!");
        return .3f;
    }
    case Skill::Twin:
        if (std::any_of(enemies.begin(), enemies.end(), [](auto &m) { return m.role == Enemy::Second && m.hp > 0; })) return 0;
        helper(Enemy::Second, {2 * at.x - e.x, 2 * at.y - e.y}, 1, e.radius * .8f);
        return .5f;
    case Skill::Armor:
        if (e.armor > 0) return 0;
        e.armor = e.maxArmor = e.maxHp * .035f;
        announce("Phá lớp giáp để làm boss choáng!");
        return .4f;
    case Skill::Frost:
        if (frosted_) return 0;
        for (int i = 0; i < 4; ++i) {
            const float a = turn + circle * float(i) / 4;
            helper(Enemy::Block, {at.x + 210 * std::cos(a), at.y + 210 * std::sin(a)}, .005f, 24);
        }
        frosted_ = true;
        announce("Đập hết khối băng trước khi chúng nổ!");
        return .6f;
    case Skill::Gale:
        gale_ = 5;
        wind_ = {std::cos(turn), std::sin(turn)};
        return .3f;
    case Skill::Dive: {
        const int lanes = 1 + std::uniform_int_distribution<int>(0, wrath)(brawl_);
        for (int k = 0; k < lanes; ++k)
            later(1.55f * float(k), [hit](Run &r, Enemy &self) {
                const Vec to = r.roll(0, 1) < .5f ? r.ahead(.8f) : Vec{r.player.x, r.player.y};
                const float a = std::atan2(to.y - self.y, to.x - self.x);
                r.beams.push_back({self.x, self.y, a, 0, 1.1f, .3f, hit, 62, true});
                r.later(1.1f, [a](Run &w, Enemy &me2) {
                    const Vec from{me2.x, me2.y};
                    w.leap(me2, {from.x + 1200 * std::cos(a), from.y + 1200 * std::sin(a)}, .3f);
                    for (int i = 1; i <= 5; ++i) {
                        const Vec p = w.inside({from.x + 170 * float(i) * std::cos(a), from.y + 170 * float(i) * std::sin(a)}, 40);
                        w.spill(w.bossOf(me2).pool, p.x, p.y, 62, 1);
                    }
                });
            });
        return 1.55f * float(lanes);
    }
    case Skill::Lattice:
        for (int k = 0; k < 2 + wrath; ++k)
            later(.95f * float(k), [=](Run &r, Enemy &) {
                const float a = turn + circle * .25f * float(k), c = std::cos(a), s = std::sin(a), shift = r.roll(-90, 90);
                for (int i = -3; i <= 3; ++i) {
                    const float off = 185 * float(i) + shift;
                    r.beams.push_back({at.x - 650 * c - off * s, at.y - 650 * s + off * c, a, 0, .85f, .2f, hit, 14, true});
                }
            });
        return .95f * float(2 + wrath) + .3f;
    case Skill::Spears:
        for (int k = 0; k < 10 + 2 * wrath; ++k)
            later(.11f * float(k), [hit](Run &r, Enemy &) {
                const Vec to = r.ahead(r.roll(.1f, .9f));
                const float a = r.roll(0, circle);
                r.beams.push_back({to.x - 480 * std::cos(a), to.y - 480 * std::sin(a), a, 0, .7f, .12f, hit, 9, true});
            });
        return .11f * float(10 + 2 * wrath) + .5f;
    case Skill::Eclipse: {
        if (!havens.empty()) return 0;
        const Vec p = inside({player.x + 200 * std::cos(turn), player.y + 200 * std::sin(turn)}, 130);
        const float to = roll(0, circle);
        havens.push_back({p.x, p.y, 105, 3.4f, 3.4f, b.damage + 1, 75 * std::cos(to), 75 * std::sin(to)});
        announce("Đi theo vòng sáng!");
        later(3.45f, [](Run &r, Enemy &self) { r.reel(self, 2, "Lõi mặt trời lộ ra!"); });
        return 3.5f;
    }
    case Skill::Dark:
        dark = 7;
        return .2f;
    case Skill::Embers:
        for (int i = 0; i < 4; ++i) {
            const float a = turn + circle * float(i) / 4;
            helper(Enemy::Ashling, {e.x + 120 * std::cos(a), e.y + 120 * std::sin(a)}, .003f, 16);
        }
        announce("Dụ lính tro nổ sát boss!");
        return .8f;
    case Skill::Echo: {
        const float ox = arena.radius > 0 ? arena.x : player.x, oy = arena.radius > 0 ? arena.y : player.y;
        shade = inside({2 * ox - e.x + 60 * d.y, 2 * oy - e.y - 60 * d.x}, 90);
        shadeTime = 11;
        announce("Bóng lửa lặp lại mọi đòn!");
        return .5f;
    }
    case Skill::Tentacles: {
        if (std::any_of(enemies.begin(), enemies.end(), [](auto &m) { return m.role == Enemy::Tendril && m.hp > 0; })) return 0;
        const int n = 3 + wrath;
        for (int i = 0; i < n; ++i) {
            const float a = turn + circle * float(i) / float(n);
            helper(Enemy::Tendril, {at.x + 240 * std::cos(a), at.y + 240 * std::sin(a)}, .005f, 22);
            stones_.back().cooldown = 1.f + .45f * float(i);
        }
        return .6f;
    }
    case Skill::Ray:
    case Skill::Breath: {
        const bool ice = skill == Skill::Breath;
        if (ice) {
            if (!frosted_) perform(Skill::Frost, e);
            announce("Nấp sau khối băng!");
        } else
            std::erase_if(pools, [&](auto &p) { return std::hypot(p.x - e.x, p.y - e.y) < p.radius + 160; });
        const float side = roll(0, 1) < .5f ? 1.f : -1.f, to = std::atan2(player.y - e.y, player.x - e.x);
        Beam ray{e.x, e.y, to - side * 1.05f, side * (.95f + .08f * float(wrath)), 1.2f, 2.2f, hit, ice ? 28.f : 34.f};
        ray.look = ice ? Beam::Ice : Beam::Ray;
        beams.push_back(ray);
        return .4f;
    }
    case Skill::Sink: {
        const int real = std::uniform_int_distribution<int>(0, 2)(brawl_);
        for (int i = 0; i < 3; ++i) {
            const Vec p = inside({player.x + 230 * std::cos(turn + circle * float(i) / 3), player.y + 230 * std::sin(turn + circle * float(i) / 3)}, 70);
            spill(Pool::Poison, p.x, p.y, 78, 1);
            if (i == real) e.goal = p;
        }
        e.veil = 1.7f;
        later(1.05f, [hit](Run &r, Enemy &self) { r.mark(self.goal.x, self.goal.y, 125, .65f, hit); });
        later(1.75f, [hit, turn, fast, half](Run &r, Enemy &self) {
            r.ring({self.x, self.y}, 20, turn, fast, half);
            r.waves.push_back({self.x, self.y, self.radius, 300, hit, std::atan2(r.player.y - self.y, r.player.x - self.x) + r.roll(-1, 1), .45f});
        });
        return 2.3f;
    }
    case Skill::Toll:
        for (int k = 0; k < 3; ++k)
            later(.7f * float(k), [=](Run &r, Enemy &self) {
                for (int i = 0; i < 18; ++i)
                    r.cast({self.x, self.y}, turn + circle * (float(i) + .5f * float(k % 2)) / 18, fast * (.85f + .1f * float(k)), half, 11);
            });
        return 1.9f;
    case Skill::Scythe:
        if (std::any_of(enemies.begin(), enemies.end(), [](auto &m) { return m.role == Enemy::Scythe && m.hp > 0; })) return 0;
        helper(Enemy::Scythe, {e.x, e.y}, 1, 30);
        stones_.back().cooldown = 1;
        announce("Lưỡi hái rời tay!");
        return .4f;
    case Skill::Hunt: {
        float start = 0;
        announce("Nhìn theo đôi mắt!");
        for (int group = 1; group <= 3; ++group) {
            later(start + .02f, [](Run &r, Enemy &self) { // To the far side of the hero.
                const float x = r.player.x - self.x, y = r.player.y - self.y, far = length(x, y);
                self.goal = r.inside({r.player.x + 330 * x / far, r.player.y + 330 * y / far}, self.radius);
                self.veil = .4f;
                self.cast = self.charge = 0;
                r.rushes_ = 0;
            });
            start += .5f;
            for (int i = 0; i < group; ++i) {
                later(start, [i](Run &r, Enemy &self) {
                    const Vec to = i % 2 ? r.ahead(.4f) : Vec{r.player.x, r.player.y};
                    const float x = to.x - self.x, y = to.y - self.y, far = length(x, y);
                    self.heading = {x / far, y / far};
                    self.charge = 0;
                    self.cast = .5f;
                });
                start += .5f + rushTime + .05f;
            }
        }
        e.hidden = start;
        later(start, [](Run &r, Enemy &self) { r.reel(self, 1.8f, "Tử thần kiệt sức!"); });
        return start + .1f;
    }
    case Skill::Burrow:
        dig(e, 1.9f, false);
        return 2.2f;
    case Skill::Pit:
        pit = inside({player.x + 150 * std::cos(turn), player.y + 150 * std::sin(turn)}, 120);
        pitTime = pull_ = 3.3f;
        mark(pit.x, pit.y, 95, 3.2f, hit);
        dig(e, 2.6f, true);
        announce("Cát lún! Chỉ một vệt cát là thật!");
        return 3.4f;
    case Skill::Pillars:
        for (int k = 0; k < 3; ++k) {
            const int n = 6 + 4 * k, door = std::uniform_int_distribution<int>(0, n - 1)(brawl_);
            const float far = 125.f + 115 * float(k);
            for (int i = 0; i < n; ++i) {
                if (i == door || (k == 2 && i == (door + 1) % n)) continue;
                const float a = turn + circle * float(i) / float(n);
                const Vec p{at.x + far * std::cos(a), at.y + far * std::sin(a)};
                if (arena.radius > 0 && std::hypot(p.x - arena.x, p.y - arena.y) > arena.radius) continue;
                mark(p.x, p.y, 54, warningTime_ + .3f * float(2 - k), hit); // From the outside in.
            }
        }
        later(warningTime_ + .7f, [=](Run &r, Enemy &) { r.ring(at, 12, turn, fast * .9f, half); });
        return 1.7f;
    case Skill::Flyby: {
        const float ox = arena.radius > 0 ? arena.x : at.x, oy = arena.radius > 0 ? arena.y : at.y, warn = 1.8f;
        const Vec to = ahead(.5f);
        const int real = std::uniform_int_distribution<int>(0, 1)(brawl_);
        for (int i = 0; i < 2; ++i) {
            const float a = turn + float(i) * roll(.8f, 1.5f), c = std::cos(a), s = std::sin(a);
            const float off = -(to.x - ox) * s + (to.y - oy) * c; // Both lanes pass through the hero.
            Beam lane{ox - 650 * c - off * s, oy - 650 * s + off * c, a, 0, warn, .4f, hit, 60, true};
            lane.look = Beam::Lane;
            lane.fake = i != real;
            beams.push_back(lane);
            if (lane.fake) continue;
            e.goal = inside({lane.x, lane.y}, e.radius);
            e.veil = warn;
            const Vec end = inside({lane.x + 1300 * c, lane.y + 1300 * s}, e.radius), from = e.goal;
            later(warn + .03f, [end, from](Run &r, Enemy &self) {
                r.leap(self, end, .4f);
                for (int k = 1; k <= 5; ++k)
                    r.spill(r.bossOf(self).pool, from.x + (end.x - from.x) * float(k) / 6, from.y + (end.y - from.y) * float(k) / 6, 58, 1);
            });
        }
        return warn + .6f;
    }
    case Skill::Loom: {
        const float ox = arena.radius > 0 ? arena.x : e.x, oy = arena.radius > 0 ? arena.y : e.y, spin = roll(0, 1) < .5f ? .26f : -.26f;
        for (int axis = 0; axis < 2; ++axis)
            for (int i = 0; i < 4; ++i) {
                const float a = turn + circle * .25f * float(axis), c = std::cos(a), s = std::sin(a), off = 210 * (float(i) - 1.5f);
                Beam ray{player.x - 650 * c - off * s, player.y - 650 * s + off * c, a, spin, 1.1f, 3.4f, hit, 9, true};
                ray.net = true;
                ray.hold = 1;
                ray.pivot = {ox, oy};
                beams.push_back(ray);
            }
        announce("Đi theo ô trống của lưới!");
        return 4.3f;
    }
    case Skill::Pursuit:
        for (int k = 0; k < 16; ++k)
            later(.1f * float(k), [fast, half](Run &r, Enemy &) {
                const float back = std::atan2(-r.direction_.y, -r.direction_.x) + r.roll(-.5f, .5f);
                const Vec from = r.inside({r.player.x + 270 * std::cos(back), r.player.y + 270 * std::sin(back)}, 14);
                if (Shot *s = r.cast(from, back + circle / 2, 4, half, 9)) {
                    s->wait = .5f;
                    s->dart = fast * 1.8f;
                    s->life = 3;
                }
            });
        return 2.1f;
    case Skill::Roots:
        for (int k = 0; k < 9 + 2 * wrath; ++k)
            later(.17f * float(k), [hit, wrath](Run &r, Enemy &) {
                r.mark(r.player.x, r.player.y, 50, .62f, hit);
                if (wrath > 0) {
                    const Vec to = r.ahead(.9f);
                    r.mark(to.x, to.y, 50, .75f, hit);
                }
            });
        return .17f * float(9 + 2 * wrath) + .4f;
    case Skill::Eggs:
        if (std::any_of(enemies.begin(), enemies.end(), [](auto &m) { return m.role == Enemy::Egg && m.hp > 0; })) return 0;
        for (int i = 0; i < 4 + wrath; ++i) {
            const float a = turn + circle * float(i) / float(4 + wrath);
            helper(Enemy::Egg, {at.x + 210 * std::cos(a), at.y + 210 * std::sin(a)}, .004f, 20);
        }
        announce("Đập trứng trước khi chúng nở!");
        return .6f;
    case Skill::Web:
        for (int k = 0; k < 3; ++k) {
            const float a = turn + circle * float(k) / 3, c = std::cos(a), s = std::sin(a);
            Beam thread{player.x + 185 * c + 650 * s, player.y + 185 * s - 650 * c, a + circle / 4, 0, .9f, 3, half, 7, true};
            thread.look = Beam::Silk;
            beams.push_back(thread);
        }
        announce("Lướt qua sợi tơ để thoát!");
        return 1.1f;
    case Skill::Cuts: {
        const int n = 4 + wrath;
        for (int k = 0; k < n; ++k)
            later(.24f * float(k), [=](Run &r, Enemy &) {
                const Vec to = k % 2 ? r.ahead(.7f) : Vec{r.player.x, r.player.y};
                const float a = r.roll(0, circle);
                Beam cut{to.x - 650 * std::cos(a), to.y - 650 * std::sin(a), a, 0, .24f * float(n - k) + .55f, .18f, hit, 20, true};
                cut.look = Beam::Cut;
                r.beams.push_back(cut);
            });
        return .24f * float(n) + .9f;
    }
    case Skill::Rows:
        for (int k = 0; k < 1 + (wrath > 0); ++k)
            later(1.45f * float(k), [=](Run &r, Enemy &) {
                const float ox = r.arena.radius > 0 ? r.arena.x : r.player.x, oy = r.arena.radius > 0 ? r.arena.y : r.player.y;
                const float a = turn + circle * .25f * float(k), c = std::cos(a), s = std::sin(a);
                const float mine = std::round((-(r.player.x - ox) * s + (r.player.y - oy) * c) / 124); // The free row is a step away.
                const float step = r.roll(0, 1) < .5f ? 1.f : -1.f, door = std::abs(mine + step) > 4 ? mine - step : mine + step;
                for (int i = -5; i <= 5; ++i) {
                    if (float(i) == door) continue;
                    const float off = 124 * float(i);
                    Beam row{ox - 650 * c - off * s, oy - 650 * s + off * c, a, 0, 1.35f, .22f, hit, 54, true};
                    row.look = Beam::Rocks;
                    r.beams.push_back(row);
                }
            });
        return 1.5f + 1.45f * float(wrath > 0);
    case Skill::Blobs:
        for (int i = 0; i < 4 + wrath; ++i) {
            const float a = turn + circle * float(i) / float(4 + wrath);
            helper(Enemy::Blob, {e.x + 80 * std::cos(a), e.y + 80 * std::sin(a)}, .005f, 17);
        }
        announce("Diệt slime con trước khi chúng quay về!");
        return .6f;
    case Skill::Clash: {
        bool found = false;
        for (auto &m : enemies)
            if (m.role == Enemy::Second && m.hp > 0) {
                const float x = player.x - m.x, y = player.y - m.y, far = length(x, y);
                m.heading = {x / far, y / far};
                m.charge = 0;
                m.cast = chargeCast;
                m.cooldown = 1.6f;
                found = true;
            }
        if (!found) return perform(Skill::Twin, e);
        e.cast = chargeCast; // Together, so that they may meet.
        e.heading = d;
        rushes_ = 1;
        return .3f;
    }
    }
    return .5f;
}

void Run::helper(Enemy::Role role, Vec at, float hp, float radius) {
    const Enemy *lord = boss();
    Enemy e;
    e.kind = Kind::Walker;
    e.id = nextId_++;
    e.role = role;
    e.small = true;
    e.radius = radius;
    e.hp = e.maxHp = std::max(1.f, lord->maxHp * hp);
    at = inside(at, radius);
    e.x = at.x;
    e.y = at.y;
    e.cooldown = role == Enemy::Second ? 1.4f : role == Enemy::Block ? 5.f : 0;
    stones_.push_back(e);
}

void Run::driveHelper(Enemy &e) {
    const Enemy *lord = boss();
    if (!lord || lord->hp <= 0) return;
    const float hit = bossOf(*lord).damage, dx = player.x - e.x, dy = player.y - e.y, gap = length(dx, dy), aim = std::atan2(dy, dx);
    auto touch = [&](float power) { if (gap < player.radius + e.radius) hurt(power); };
    auto walk = [&](float x, float y, float speed) {
        const float len = length(x, y);
        const Vec to = inside({e.x + x / len * speed * dt, e.y + y / len * speed * dt}, e.radius);
        e.x = to.x;
        e.y = to.y;
        if (std::abs(x) > 4) e.faceLeft = x < 0;
    };
    switch (e.role) {
    case Enemy::Leech: {
        const float x = lord->x - e.x, y = lord->y - e.y;
        if (std::hypot(x, y) < lord->radius + e.radius) { // It heals no more than the bar holds, and little in all.
            mend(.012f);
            e.hp = 0;
        } else
            walk(x, y, 105 * (1 - e.slow));
        touch(1);
        break;
    }
    case Enemy::Block:
        if ((e.cooldown -= dt) <= 0) {
            ring({e.x, e.y}, 10, aim, hostileSpeed_, 1);
            cue({Cue::Blast, e.x, e.y, 1, 0, 60, -1, true});
            spill(bossOf(*lord).pool, e.x, e.y, 60, 1);
            if (bossOf(*lord).pool == Pool::Ice) mend(.006f); // It eats what is left.
            frosted_ = false;
            e.hp = 0;
        }
        break;
    case Enemy::Decoy:
        e.faceLeft = dx < 0;
        if (rite_ <= 0) e.hp = 0;
        break;
    case Enemy::Ashling:
        walk(dx, dy, 178 * (1 - e.slow));
        if (gap < 46 || e.age > 9) e.hp = 0;
        break;
    case Enemy::Tendril:
        e.faceLeft = dx < 0;
        if ((e.cooldown -= dt) <= 0) {
            e.cooldown = 2.3f;
            ring({e.x, e.y}, 9, aim + roll(-.2f, .2f), hostileSpeed_ * .85f, 1);
        }
        touch(1);
        if (e.age > 11) e.hp = 0;
        break;
    case Enemy::Egg:
        if (e.age > 4.5f) {
            for (int side : {-1, 1}) summons_.push_back({e.x + 22 * float(side), e.y});
            cue({Cue::Blast, e.x, e.y, 1, 0, 34, -1, true});
            e.hp = 0;
        }
        break;
    case Enemy::Blob: {
        const float x = lord->x - e.x, y = lord->y - e.y;
        if (e.age < 5.5f) walk(dx, dy, 185 * (1 - e.slow));
        else if (std::hypot(x, y) < lord->radius + e.radius) {
            mend(.008f);
            e.hp = 0;
        } else walk(x, y, 125 * (1 - e.slow));
        touch(1);
        break;
    }
    case Enemy::Scythe: // Three flights, then a rest beside its master.
        if (e.age > 12) {
            e.hp = 0;
            break;
        }
        if (e.cast > 0) {
            if ((e.cast -= dt) <= 0) e.charge = chargeTime;
        } else if (e.charge > 0) {
            walk(e.heading.x, e.heading.y, chargeSpeed(e));
            touch(hit);
            if ((e.charge -= dt) <= 0) e.cooldown = ++e.wrath % 3 ? .15f : 1.3f;
        } else if ((e.cooldown -= dt) <= 0) {
            const Vec to = e.wrath % 2 ? ahead(.5f) : Vec{player.x, player.y};
            const float len = length(to.x - e.x, to.y - e.y);
            e.heading = {(to.x - e.x) / len, (to.y - e.y) / len};
            e.cast = chargeCast;
        }
        break;
    case Enemy::Second: { // Keeps to the other side of the hero, and strikes in its own time.
        if (e.cast > 0) {
            if ((e.cast -= dt) <= 0) e.charge = .5f;
            break;
        }
        if (e.charge > 0) {
            e.charge -= dt;
            walk(e.heading.x, e.heading.y, chargeSpeed(e));
            touch(hit);
            break;
        }
        if ((e.cooldown -= dt) <= 0) {
            e.cooldown = roll(1.3f, 2.4f);
            if (roll(0, 1) < .5f) {
                const Vec to = roll(0, 1) < .5f ? ahead(.5f) : Vec{player.x, player.y};
                const float len = length(to.x - e.x, to.y - e.y);
                e.heading = {(to.x - e.x) / len, (to.y - e.y) / len};
                e.cast = chargeCast;
            } else
                for (int i = -3; i <= 3; ++i) cast({e.x, e.y}, aim + .19f * float(i), hostileSpeed_ * 1.15f, 1, 8);
            break;
        }
        const float x = 2 * player.x - lord->x - e.x, y = 2 * player.y - lord->y - e.y;
        if (std::hypot(x, y) > 30) walk(x, y, 170 * (1 - e.slow));
        e.faceLeft = dx < 0;
        break;
    }
    default: break;
    }
}

bool Run::warded() const {
    return std::any_of(enemies.begin(), enemies.end(), [](auto &e) { return e.ward && e.hp > 0; });
}

void Run::tickHazards() {
    enemies.insert(enemies.end(), stones_.begin(), stones_.end());
    stones_.clear();
    const Enemy *source = boss();
    if (!source) { // Nothing outlives the one who cast it, but for what already lies on the ground.
        std::erase_if(beams, [](auto &b) { return !b.pinned || b.net || b.look; });
        shadeTime = trailTime = pitTime = 0;
        havens.clear();
        waves.clear();
        script_.clear();
        pull_ = gale_ = rite_ = dark = 0;
        frosted_ = false;
        std::erase_if(enemies, [](auto &e) { return e.ward || e.orbit >= 0 || e.role; });
    }
    auto &p = player;
    p.snare = std::max(0.f, p.snare - dt);
    dark = std::max(0.f, dark - dt);
    reeled_ = std::max(0.f, reeled_ - dt);
    shadeTime = std::max(0.f, shadeTime - dt);
    trailTime = std::max(0.f, trailTime - dt);
    pitTime = std::max(0.f, pitTime - dt);
    if (source) { // What the hero can break: the ritual and the ice. Either way the boss reels.
        Enemy *lord = nullptr;
        for (auto &e : enemies)
            if (e.id == source->id) lord = &e;
        const auto left = std::count_if(enemies.begin(), enemies.end(), [](auto &e) { return e.role == Enemy::Block && e.hp > 0; });
        if (frosted_ && left == 0) {
            frosted_ = false;
            lord->tired = 2;
            announce("Boss choáng váng!");
        }
        if (mooned_ && std::none_of(enemies.begin(), enemies.end(), [](auto &e) { return e.orbit >= 0 && e.hp > 0; })) {
            mooned_ = false;
            reel(*lord, 1.5f, "Vệ tinh vỡ hết, lõi hở ra!");
        }
        if (lord->charge > 0)
            for (auto &m : enemies)
                if (m.role == Enemy::Second && m.charge > 0 && std::hypot(m.x - lord->x, m.y - lord->y) < (m.radius + lord->radius) * .8f && reeled_ <= 0) {
                    m.charge = 0;
                    m.cooldown = 2.6f;
                    cue({Cue::Blast, m.x, m.y, 1, 0, 90, -1, true});
                    reel(*lord, 2, "Hai boss đâm vào nhau!");
                }
        if (rite_ > 0 && lord->veil <= 0) {
            if (lord->hp < riteHp_ - lord->maxHp * .008f) {
                rite_ = 0;
                lord->tired = 1.8f;
                announce("Nghi lễ bị phá!");
            } else if ((rite_ -= dt) <= 0)
                for (int k = 0; k < 4; ++k)
                    later(.35f * float(k), [k](Run &r, Enemy &self) {
                        r.ring({self.x, self.y}, 24, .13f * float(k), r.hostileSpeed_ * 1.2f, std::max(1.f, std::floor(r.bossOf(self).damage / 2)));
                    });
        }
    }
    if (gale_ > 0 && pull_ <= 0) {
        if (gale_ > 2.5f && gale_ - dt <= 2.5f) wind_ = {-wind_.y, wind_.x};
        gale_ -= dt;
        if (p.dash <= 0) {
            const Vec at = inside({p.x + wind_.x * 95 * dt, p.y + wind_.y * 95 * dt}, p.radius);
            p.x = at.x;
            p.y = at.y;
        }
    }
    if (pull_ > 0) {
        pull_ -= dt;
        const Vec to = pitTime > 0 ? pit : Vec{source->x, source->y};
        const float dx = to.x - p.x, dy = to.y - p.y, gap = length(dx, dy);
        if (p.dash <= 0 && gap > (pitTime > 0 ? 8.f : source->radius + 30)) {
            p.x += dx / gap * 125 * dt;
            p.y += dy / gap * 125 * dt;
        }
    }
    std::erase_if(beams, [&](Beam &b) {
        if (!b.pinned) {
            b.x = source->x;
            b.y = source->y;
        }
        if (b.warn > 0) {
            b.warn -= dt;
            return b.fake && b.warn < .5f;
        }
        if (b.net && (b.hold -= dt) <= 0) { // The whole net turns.
            const float ct = std::cos(b.spin * dt), st = std::sin(b.spin * dt), x = b.x - b.pivot.x, y = b.y - b.pivot.y;
            b.x = b.pivot.x + x * ct - y * st;
            b.y = b.pivot.y + x * st + y * ct;
        }
        if (!b.net || b.hold <= 0) b.angle += b.spin * dt;
        if (b.look == Beam::Ice) {
            const float ci = std::cos(b.angle), si = std::sin(b.angle);
            Enemy *wall = nullptr;
            b.reach = Beam::length;
            for (auto &e : enemies) {
                const float ex = e.x - b.x, ey = e.y - b.y, along = ex * ci + ey * si;
                if (e.role != Enemy::Block || e.hp <= 0 || along < 0 || along > b.reach || std::abs(ey * ci - ex * si) > b.half + e.radius) continue;
                b.reach = along;
                wall = &e;
            }
            if (wall) wall->hp -= wall->maxHp * 1.6f * dt; // Shelter for a little while.
        }
        const float dx = p.x - b.x, dy = p.y - b.y, c = std::cos(b.angle), s = std::sin(b.angle);
        const float along = dx * c + dy * s, off = std::abs(dy * c - dx * s);
        if (along > 0 && along < b.reach && off < b.half + p.radius * .7f) hurt(b.damage);
        return (b.life -= dt) <= 0;
    });
    std::erase_if(waves, [&](Wave &w) {
        w.radius += w.speed * dt;
        const float dx = p.x - w.x, dy = p.y - w.y;
        if (std::abs(std::hypot(dx, dy) - w.radius) < Wave::edge && std::abs(std::remainder(std::atan2(dy, dx) - w.door, circle)) > w.half)
            hurt(w.damage);
        return w.radius > Wave::reach;
    });
    float worst = 0; // Pools do not add up.
    std::erase_if(pools, [&](Pool &pool) {
        if (std::hypot(p.x - pool.x, p.y + 12 - pool.y) < pool.radius) {
            worst = std::max(worst, pool.power);
            if (pool.kind != Pool::Fire) p.snare = std::max(p.snare, .25f);
        }
        return (pool.remaining -= dt) <= 0;
    });
    if (worst > 0 && p.dash <= 0) drain(worst * dt);
    if (havens.empty()) return;
    for (auto &h : havens) {
        h.remaining -= dt;
        const Vec to{h.x + h.vx * dt, h.y + h.vy * dt}, in = inside(to, h.radius);
        if (in.x != to.x) h.vx = -h.vx;
        if (in.y != to.y) h.vy = -h.vy;
        h.x = in.x;
        h.y = in.y;
    }
    if (havens.front().remaining > 0) return;
    if (std::none_of(havens.begin(), havens.end(), [&](auto &h) { return std::hypot(p.x - h.x, p.y - h.y) < h.radius; }))
        hurt(havens.front().damage);
    cue({Cue::Blast, p.x, p.y, 1, 0, 200, -1, true});
    havens.clear();
}
} // namespace arena
