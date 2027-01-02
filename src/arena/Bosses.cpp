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
// Struck with the body or a weapon. The rest is called or shot.
bool bodily(Skill s) {
    switch (s) {
    case Skill::Fissure: case Skill::Cross: case Skill::Rush: case Skill::Pincer: case Skill::Slam: case Skill::Blink: case Skill::Blades:
    case Skill::Shatter: case Skill::Quake: case Skill::Sweep: case Skill::Checker: case Skill::InOut: case Skill::Dive: case Skill::Lances: return true;
    default: return false;
    }
}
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
    if (warnings.size() < maxWarnings) warnings.push_back({x, y, radius, time, time, damage, voice_});
}

Shot *Run::cast(Vec from, float angle, float speed, float damage, float radius) {
    if (std::size_t(std::count_if(shots.begin(), shots.end(), [](auto &s) { return s.hostile; })) >= maxHostile) return nullptr;
    shots.push_back({from.x, from.y, std::cos(angle) * speed, std::sin(angle) * speed, radius, damage, 6, true});
    shots.back().style = voice_;
    shots.back().sway = sway_;
    if (voice_ != Style::None && voice_ != Style::Abyss && reaper.move!=Reaper::Souls && ticks_ - volley_ >= 6) { // One for all that leave together.
        volley_ = ticks_;
        cue({Cue::Volley, from.x, from.y, std::cos(angle), std::sin(angle), radius, -1, true});
    }
    return &shots.back();
}

// Share of its speed that a shot has at this age, and its speed to the side. Nobody's shots stray from their mean
// path for long, and shots of one cast move alike, so every gap stays as wide as it was cast.
Vec Run::flight(Style style, float age) {
    auto swing = [&](float wide, float rate) { return wide * rate * std::cos(rate * age); };
    switch (style) {
    case Style::Ember: return {.6f + .65f * std::min(1.f, age / .8f), 0}; // Catches fire and speeds up.
    case Style::Abyss: return {1, 42*6.981317f*std::cos(age*6.981317f)};                        // Swims like an eel.
    case Style::Scythe: return {1, swing(44, 2.6f)};                      // Swings out wide and comes back.
    case Style::Sand: return {1 - .4f * std::sin(9 * age), swing(13, 9)};  // Drills through the air.
    case Style::Frost: return {age < .4f ? 1.7f - 2.75f * age : age < .6f ? .15f : 1.15f, 0}; // Freezes in the air, then goes on.
    case Style::Sun: return {1 + .6f * std::sin(3.4f * age), 0};          // Swells and holds its breath.
    case Style::Rot: return {.75f + .85f * std::exp(-2.2f * age), swing(10, 3)}; // Puffed out, then drifts.
    case Style::Silk: return {1, std::fmod(age + .16f, .64f) < .32f ? 112.f : -112.f}; // Scurries left and right.
    case Style::Blade: return {age > .35f && age < .47f ? .5f : 1.03f, age > .35f && age < .47f ? 280.f : 0}; // One quick step aside.
    case Style::Rune: return {std::fmod(age, .4f) < .24f ? 1.6f : .1f, 0}; // Marches.
    case Style::Crystal: return {1 - std::cos(circle * age / .55f), 0};    // Hops.
    case Style::Feather:
    case Style::Gale: return {1 - .3f * std::cos(6.8f * age), swing(28, 3.4f)}; // Sinks from side to side.
    default: return {1, 0};
    }
}

Style Run::manner(const Enemy &e) const {
    if (e.kind != Kind::Boss && !e.role && e.orbit < 0) return Style::None;
    const Enemy *lord = e.kind == Kind::Boss ? &e : boss();
    const Style style = lord ? bossOf(*lord).style : Style::None;
    return style == Style::Feather && e.role == Enemy::Second ? Style::Gale : style;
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

// How each manner strikes at close range. Every blow is marked before it lands, and there is always a way around it:
// step out of reach, slip behind, or dash through.
namespace {
struct Blow {
    float wait, turn, half, reach, wind; // Seconds until the wind-up, then the sector and the wind-up itself.
};
const std::vector<Blow> &blowsOf(Style style) {
    static const std::vector<std::vector<Blow>> table{
        {{0, 0, .9f, 180, .45f}},
        {{0, -.25f, 1.05f, 200, .45f}, {.55f, .25f, 1.05f, 215, .4f}},                                    // Greatsword, left and right.
        {{0, 0, 3.2f, 185, .6f}},                                                                          // Tentacles all around.
        {{0, 0, 1.75f, 230, .55f}},                                                                        // One huge reap.
        {{0, -.4f, .6f, 185, .4f}, {.35f, .4f, .6f, 185, .35f}, {.8f, 0, .2f, 330, .45f}},                 // Claw, claw, sting.
        {{0, 0, .55f, 220, .45f}, {.6f, 0, 3.2f, 180, .55f}},                                              // Bite, then the tail.
        {{0, 0, 3.2f, 175, .5f}, {.6f, 0, 3.2f, 235, .55f}},                                               // The corona flares twice.
        {{0, 0, .3f, 330, .5f}, {.5f, 0, .3f, 330, .45f}},                                                 // Roots along the ground.
        {{0, 0, .28f, 235, .38f}, {.32f, 0, .28f, 235, .32f}, {.64f, 0, .28f, 235, .32f}},                 // Three legs stab.
        {{0, -.3f, .8f, 200, .38f}, {.38f, .3f, .8f, 200, .32f}, {.8f, 0, .3f, 300, .4f}},                 // Two cuts and a thrust.
        {{0, -.2f, .5f, 230, .5f}, {.6f, .2f, .5f, 230, .45f}},                                            // Fists.
        {{0, 0, 3.2f, 190, .55f}},                                                                         // Belly flop.
        {{0, -.35f, .8f, 205, .4f}, {.3f, .35f, .8f, 205, .4f}},                                           // Fans that cross.
        {{0, .35f, .8f, 205, .4f}, {.3f, -.35f, .8f, 205, .4f}}};
    return table.at(std::size_t(style));
}
} // namespace

float Run::reachOf(const Enemy &e) const { return blowsOf(bossOf(e).style).front().reach; }

void Run::swing(Enemy &e, float turn, float half, float reach, float wind, float lead) {
    const Vec to = ahead(lead);
    const float hit = std::max(1.f, bossOf(e).damage - 1);
    swings.push_back({e.x, e.y, std::atan2(to.y - e.y, to.x - e.x) + turn, half, reach, wind, wind, hit, voice_});
    e.swing = e.swingSpan = wind;
    e.bodily = true;
    e.faceLeft = to.x < e.x;
}

float Run::strikeClose(Enemy &e) {
    float time = 0;
    for (const Blow &blow : blowsOf(bossOf(e).style)) {
        later(blow.wait, [blow](Run &r, Enemy &self) { r.swing(self, blow.turn, blow.half, blow.reach, blow.wind, blow.half < 1 ? .15f : 0); });
        time = std::max(time, blow.wait + blow.wind + .12f);
    }
    return hold_ = time;
}

// The hero and the boss are locked in, so walls count, and running away for good does not.
void Run::beginArena() {
    queen = {};
    reaper = {};
    sand = {};
    sun = {}; slime = {}; dragon = {};
    sea = {};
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
    for (auto &s : due)
        s.act(*this, e);
}

int Run::basic(Chain &q, std::vector<float> weights, int preview) {
    if (!q.left) q.left=std::uniform_int_distribution<int>(1,3)(brawl_);
    q.special=--q.left==0;
    if (q.repeats>=2 && q.last>=0 && q.last<int(weights.size())) weights[q.last]=0;
    int move=std::discrete_distribution<int>(weights.begin(),weights.end())(brawl_);
    if (preview>=0) move=preview;
    q.repeats=q.last==move ? q.repeats+1 : 1;
    return q.last=move;
}

const Cast &Run::special(Chain &q, const Enemy &e, bool randomFirst, std::optional<Skill> skip) {
    const auto &moves=bossOf(e).phases.at(e.wrath);
    q.special=false;
    std::vector<int> options;
    for (int i=0;i<int(moves.size());++i) {
        bool repeat=skip && std::find(moves[i].begin(),moves[i].end(),*skip)!=moves[i].end();
        if (cast_>=0 && cast_<int(moves.size()))
            for (auto skill:moves[i])
                repeat |= std::find(moves[cast_].begin(),moves[cast_].end(),skill)!=moves[cast_].end();
        if (!repeat) options.push_back(i);
    }
    cast_=(!randomFirst && fresh_) || options.empty() ? 0 : options[std::uniform_int_distribution<int>(0,int(options.size())-1)(brawl_)];
    fresh_=false;
    return moves[cast_];
}

float Run::driveBoss(Enemy &e, Vec &toward, float &look) {
    const Boss &b = bossOf(e);
    const int phases = int(b.phases.size());
    e.guard = std::max(0.f, e.guard - dt);
    e.strike = std::max(0.f, e.strike - dt);
    if (e.shift > 0) { // Gathers itself, untouchable, then goes on harder.
        e.shift -= dt;
        return 0;
    }
    if (e.wrath + 1 < phases && e.hp <= e.maxHp * (1 - float(e.wrath + 1) / float(phases)) + 1) {
        ++e.wrath;
        e.shift = 1.5f;
        e.cast = e.charge = e.tell = e.tired = e.guard = e.strike = 0;
        rushes_ = combo_ = 0;
        cast_ = -1;
        close_ = false;
        hold_ = e.swing = 0;
        swings.clear();
        bossClock_ = .4f;
        script_.clear();
        std::erase_if(beams, [](auto &ray) { return !ray.pinned; });
        std::erase_if(shots, [](auto &shot) { return shot.hostile; });
        havens.clear();
        waves.clear();
        fresh_ = true;
        healed_ = rite_ = 0;
        if (e.wrath + 1 == phases && phases > 2) arena.radius -= 90; // The last bar is fought close.
        announce(b.name + (e.wrath + 1 < phases ? " nổi giận!" : " cuồng nộ tột cùng!"));
        cue({voice_ == Style::None ? Cue::Cast : Cue::Break, e.x, e.y, 1, 0, e.radius, -1, true});
        if (!chief(e)) cue({Cue::Roar, e.x, e.y});
        if (b.style==Style::Sun) {
            sun.zones.clear();
            sun.pair=sun.exposed=false;
            dark=.5f;
            e.shift=.9f;
            sunMove(e,BlackSun::Shift);
            return 0;
        }
        if (b.style==Style::Crystal) {
            slime={};
            e.radius=b.radius;
            e.shift=.8f;
            for (auto &m:enemies) if (m.role==Enemy::Mirror || m.role==Enemy::Half) m.hp=0;
            stones_.clear();
            slimeMove(e,Slime::Shift);
            return 0;
        }
        if (b.style==Style::Frost) {
            const int singles=dragon.singles;
            dragon={};
            dragon.singles=singles;
            warnings.clear();
            for (auto &m:enemies) if (m.role>=Enemy::IceWall) m.hp=0;
            stones_.clear();
            dragonMove(e,Dragon::Shift);
            return 0;
        }
        if (b.style==Style::Sand) {
            sand = {};
            warnings.clear();
            for (auto &m:enemies) if (m.role==Enemy::Pillar || m.role==Enemy::Stinger) m.hp=0;
            stones_.clear();
            sandMove(e,Scorpion::Shift);
            return 0;
        }
        if (b.style == Style::Scythe) {
            reaper = {};
            dark = 0;
            warnings.clear();
            reaper.skill=Reaper::Shift;
            // Let both rings pass the edge of the sweep before clearing the floor.
            reaper.span=e.shift=2.5f;
            for (int i=0;i<2;++i)
                reaper.fans.push_back({{e.x,e.y},i*.392699f,.785398f,260,1.f+i*.32f,8});
            reapSound(e,Reaper::Shift,false);
            swings.push_back({e.x,e.y,0,3.15f,260,.9f,.9f,b.damage,b.style});
            later(.9f,[](Run &r, Enemy &self){ r.reapSound(self,Reaper::Shift,true); });
            return 0;
        }
        if (b.style == Style::Abyss) {
            sea = {};
            queen = {};
            warnings.clear();
            seaCast(Skill::Spiral,e);
            sea.shifting=true;
            sea.span=(sea.wind=.9f)+1.f;
            bossClock_=0;
            return 0;
        }
        mark(e.x, e.y, 170, 1.5f, b.damage);
        if (chief(e)) return 0;
        later(1.5f, [](Run &r, Enemy &self) { r.ring({self.x, self.y}, 22, r.roll(0, 1), 250, std::max(1.f, std::floor(r.bossOf(self).damage / 2))); });
        return 0;
    }
    // A rooted lord cannot walk up to an archer, so its roots do. They never rest, and only spare those who come close.
    if (b.rooted && ticks_ % (e.wrath ? 48 : 60) == 0 && std::hypot(player.x - e.x, player.y - e.y) > e.radius + 150) {
        const Vec at = roll(0, 1) < .5f ? Vec{player.x, player.y} : ahead(warningTime_ * .8f);
        mark(at.x, at.y, 72, warningTime_, b.damage);
        if (b.pool && e.wrath) later(warningTime_, [at](Run &r, Enemy &self) { r.spill(r.bossOf(self).pool, at.x, at.y, 60, 1); });
    }
    if (e.tired > 0) {
        e.tired -= dt;
        return 0;
    }
    e.swing = std::max(0.f, e.swing - dt);
    if (hold_ > 0) {
        hold_ -= dt;
        return 0;
    }
    if (b.style==Style::Sun) return driftSun(e,toward);
    if (b.style==Style::Crystal) return crawl(e,toward);
    if (b.style==Style::Frost) return soar(e,toward);
    if (b.style==Style::Sand) return scuttle(e,toward);
    if (b.style == Style::Scythe) return reap(e,toward);
    if (b.style == Style::Abyss) return swim(e,toward);
    if (e.tell > 0 && close_) { // Closes in, then strikes.
        const float gap = std::hypot(player.x - e.x, player.y - e.y), want = reachOf(e) * .6f;
        if ((e.tell -= dt) <= 0 || gap < want) {
            e.tell = 0;
            close_ = false;
            bossClock_ = strikeClose(e) + roll(.2f, .5f) / climb().tempo;
        }
        return b.rooted && e.wrath == 0 ? 0 : 430;
    }
    if (e.tell > 0) { // It may creep on, so a held blow still finds its mark.
        if ((e.tell -= dt) <= 0) {
            const auto &casts = b.phases.at(e.wrath);
            float time = 0;
            sway_ = -sway_;
            for (const Skill skill : casts.at(cast_))
                time = std::max(time, perform(skill, e));
            // At the end of its strength a blow comes back once more.
            const Skill first = casts.at(cast_).front();
            if (rage(e) > 1 && first != Skill::Rush && first != Skill::Slam && first != Skill::Blink && first != Skill::Beam &&
                first != Skill::Ward && first != Skill::Doom && first != Skill::Moons && first < Skill::Storm && roll(0, 1) < .4f) {
                later(.6f, [first](Run &r, Enemy &self) { r.perform(first, self); });
                time += .6f;
            }
            e.strike = e.strikeSpan = std::max(.45f, time);
            const float haste = b.period / 2.7f * (1 - .12f * float(rage(e))) / climb().tempo;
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
    // Whoever comes near is met with steel, and now and then it comes near by itself.
    const float space = std::hypot(player.x - e.x, player.y - e.y);
    const bool stuck = b.rooted && e.wrath == 0;
    if (b.style != Style::None && !fresh_ && space < reachOf(e) + (stuck ? 0.f : 150.f) && roll(0, 1) < (space < reachOf(e) ? .5f : .3f)) {
        close_ = e.bodily = true;
        e.tell = e.tellSpan = .5f;
        cue({Cue::Tell, e.x, e.y, 1, 0, e.radius, -1, true, false, true});
        return;
    }
    const auto &casts = b.phases.at(e.wrath);
    const bool far = std::hypot(player.x - e.x, player.y - e.y) > 330;
    // Suited to the distance, and never the same twice in a row.
    std::vector<float> odds;
    for (int i = 0; i < int(casts.size()); ++i) {
        const Skill s = casts[i].front();
        const bool closes = s == Skill::Rush || s == Skill::Slam || s == Skill::Blink || s == Skill::Volley || s == Skill::Lances ||
                            s == Skill::Homing || s == Skill::Meteors;
        const bool near = s == Skill::Nova || s == Skill::Quake || s == Skill::Blades || s == Skill::Vortex || s == Skill::Guard;
        odds.push_back(i == cast_ && casts.size() > 1 ? 0 : far == closes || !near ? (far && closes ? 2.2f : 1.f) : far ? .4f : 1.6f);
    }
    cast_ = fresh_ ? 0 : std::discrete_distribution<int>(odds.begin(), odds.end())(brawl_);
    fresh_ = false;
    e.bodily = bodily(casts[cast_].front());
    // Mostly a short breath. Now and then it holds the pose, and whoever dashes early is caught.
    e.tell = e.tellSpan = roll(0, 1) < .25f ? roll(.85f, 1.3f) : roll(.45f, .6f);
    cue({voice_ == Style::None ? Cue::Cast : Cue::Tell, e.x, e.y, 1, 0, e.radius, -1, true});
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
    case Skill::Flyby: case Skill::Breath: case Skill::Pillars: case Skill::Sandballs: return 0;
    case Skill::Reap: case Skill::Hunt: case Skill::Return: case Skill::Crescent: return 0; // Handled by reap.
    case Skill::Arms: case Skill::Tide: case Skill::Maelstrom: case Skill::Trident: case Skill::Flood:
        return seaCast(skill, e);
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
            ray({e.x, e.y, std::atan2(player.y - e.y, player.x - e.x) + circle * (float(i) + .5f) / float(n), spin, 1.f, 3.f, hit});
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
        return 1.05f * float(jumps);
    }
    case Skill::Blink: {
        const float wait = .75f - .08f * float(wrath);
        const float face = std::atan2(direction_.y, direction_.x) + (roll(0, 1) < .5f ? 0 : circle / 2);
        std::array<Vec, 3> spots;
        for (int i = 0; i < 3; ++i)
            spots[i] = inside({player.x + 140 * std::cos(face + circle * float(i) / 3), player.y + 140 * std::sin(face + circle * float(i) / 3)}, e.radius);
        const Vec goal = spots[std::uniform_int_distribution<int>(0, 2)(brawl_)];
        for (const Vec &s : spots)
            mark(s.x, s.y, 64, wait, half);
        e.veil = wait;
        e.goal = goal;
        const float hold = roll(0, 1) < .5f ? .28f : .75f; // Quick, or a moment late.
        // It steps out beside the hero to cut him down, and the blade throws a few splinters after whoever got away.
        later(wait + hold - .24f, [](Run &r, Enemy &self) {
            r.hold_ = .6f;
            r.swing(self, 0, 1.15f, 225, .42f);
        });
        later(wait + hold + .2f, [fast, half](Run &r, Enemy &self) {
            const float a = std::atan2(r.player.y - self.y, r.player.x - self.x);
            for (int i = -2; i <= 2; ++i)
                r.cast({self.x, self.y}, a + .22f * float(i), fast * 1.35f, half);
        });
        return wait + hold + .4f;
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
                r.ray({self.x, self.y, std::atan2(to.y - self.y, to.x - self.x), 0, .6f, .16f, hit, 13, true});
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
    case Skill::Cage: {
        // The way out must not lead into the wall of the arena.
        const float cx = arena.x - player.x, cy = arena.y - player.y;
        const float open = arena.radius > 0 && std::hypot(cx, cy) > 200 ? std::atan2(cy, cx) - circle * 1.5f / 30 : turn;
        for (int i = 4; i < 30; ++i) {
            const float a = open + circle * float(i) / 30;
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
    }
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
            later(.55f * float(k), [k, hit](Run &r, Enemy &self) {
                // The next door is never far from the last one, so whoever reads the first can walk through them all.
                const float door = k && !r.waves.empty() ? r.waves.back().door + r.roll(-.7f, .7f)
                                                         : std::atan2(r.player.y - self.y, r.player.x - self.x) + r.roll(-1.1f, 1.1f);
                r.waves.push_back({self.x, self.y, self.radius, 300, hit, door, .42f, r.voice_});
                if (r.voice_ != Style::None) r.cue({Cue::Wave, self.x, self.y, 1, 0, self.radius, -1, true});
            });
        return .55f * float(2 + wrath) + .4f;
    case Skill::Pull:
        pull_ = 1.7f;
        announce("Bị hút về phía boss!");
        for (int k = 0; k < 3; ++k)
            later(.45f + .5f * float(k), [k, turn, fast, half](Run &r, Enemy &self) { r.ring({self.x, self.y}, 12, turn + .26f * float(k), fast, half); });
        mark(e.x, e.y, 150, 1.8f, hit);
        return 2;
    case Skill::Sweep: {
        // They snap shut on the hero and stop short of each other: stand in the gap, or dash through one. Then again.
        const float spin = 1.6f + .2f * float(wrath), open = 1.15f, gap = .23f;
        for (int k = 0; k < 2; ++k)
            later(1.55f * float(k), [=](Run &r, Enemy &self) {
                const float to = std::atan2(r.player.y - self.y, r.player.x - self.x);
                for (int side : {-1, 1})
                    r.ray({self.x, self.y, to + float(side) * open, -float(side) * spin, .7f, (open - gap) / spin, hit});
            });
        return 2.9f;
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
        const int n = b.style==Style::Scythe ? 4 : 3 + wrath, real = std::uniform_int_distribution<int>(0, n - 1)(brawl_);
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
                r.ray({self.x, self.y, a, 0, 1.1f, .3f, hit, 62, true});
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
                    r.ray({at.x - 650 * c - off * s, at.y - 650 * s + off * c, a, 0, .85f, .2f, hit, 14, true});
                }
            });
        return .95f * float(2 + wrath) + .3f;
    case Skill::Spears:
        for (int k = 0; k < 10 + 2 * wrath; ++k)
            later(.11f * float(k), [hit](Run &r, Enemy &) {
                const Vec to = r.ahead(r.roll(.1f, .9f));
                const float a = r.roll(0, circle);
                r.ray({to.x - 480 * std::cos(a), to.y - 480 * std::sin(a), a, 0, .7f, .12f, hit, 9, true});
            });
        return .11f * float(10 + 2 * wrath) + .5f;
    case Skill::Eclipse: {
        if (!havens.empty()) return 0;
        const Vec p = inside({player.x + 200 * std::cos(turn), player.y + 200 * std::sin(turn)}, 130);
        const float to = roll(0, circle);
        havens.push_back({p.x, p.y, 105, 3.4f, 3.4f, b.damage + 1, 75 * std::cos(to), 75 * std::sin(to)});
        announce("Đi theo vòng sáng!");
        return 3.5f;
    }
    case Skill::Dark:
        dark = 7;
        return .2f;
    case Skill::Barrels: {
        if (e.armor > 0 || std::any_of(enemies.begin(), enemies.end(), [](auto &m) { return m.role == Enemy::Barrel && m.hp > 0; })) return 0;
        e.armor = e.maxArmor = e.maxHp * .03f;
        for (int i = 0; i < 4; ++i) {
            const float a = turn + circle * float(i) / 4, far = roll(150, 260);
            helper(Enemy::Barrel, {e.x + far * std::cos(a), e.y + far * std::sin(a)}, .0025f, 22);
        }
        announce("Đánh nổ thùng thuốc súng cạnh boss để phá giáp!");
        return .5f;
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
    e.cooldown = role == Enemy::Second ? 1.4f : role == Enemy::Block ? 5.f : role == Enemy::Barrel ? 12.f : 0;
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
    case Enemy::Satellite: case Enemy::Mirror: case Enemy::Half: case Enemy::Snowball: case Enemy::IceWall: case Enemy::ShadowDragon: case Enemy::Pillar: case Enemy::Stinger: break;
    case Enemy::Tentacle: armTick(e); break;
    case Enemy::Leech: {
        const float x = lord->x - e.x, y = lord->y - e.y;
        if (std::hypot(x, y) < lord->radius + e.radius) { // It heals no more than the bar holds, and little in all.
            for (auto &big : enemies)
                if (big.id == lord->id) {
                    const float phases = float(bossOf(big).phases.size()), top = big.maxHp * (1 - float(big.wrath) / phases);
                    const float gain = std::clamp(big.maxHp * .012f, 0.f, std::max(0.f, std::min(top - big.hp, big.maxHp * .05f - healed_)));
                    big.hp += gain;
                    healed_ += gain;
                }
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
            frosted_ = false;
            e.hp = 0;
        }
        break;
    case Enemy::Barrel: // In the end it goes off by itself.
        if ((e.cooldown -= dt) <= 0) e.hp = 0;
        break;
    case Enemy::Decoy:
        e.faceLeft = dx < 0;
        if (rite_ <= 0) e.hp = 0;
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
                cue({Cue::Tell, e.x, e.y, e.heading.x, e.heading.y, e.radius, -1, true, false, true});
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
    if (!sea.active(Skill::Arms))
        std::erase_if(enemies, [](const Enemy &arm) { return arm.role == Enemy::Tentacle; });
    const Enemy *source = boss();
    if (!source) { // Nothing outlives the one who cast it, but for what already lies on the ground.
        std::erase_if(beams, [](auto &b) { return !b.pinned; });
        sea = {};
        queen = {};
        reaper = {};
        sand = {};
        sun = {}; slime = {}; dragon = {};
        havens.clear();
        waves.clear();
        swings.clear();
        script_.clear();
        hold_ = 0;
        close_ = false;
        pull_ = gale_ = rite_ = dark = 0;
        frosted_ = false;
        std::erase_if(enemies, [](auto &e) { return e.ward || e.orbit >= 0 || e.role; });
    }
    auto &p = player;
    p.snare = std::max(0.f, p.snare - dt);
    dark = std::max(0.f, dark - dt);
    if (source) { // What the hero can break: the ritual and the ice. Either way the boss reels.
        Enemy *lord = nullptr;
        for (auto &e : enemies)
            if (e.id == source->id) lord = &e;
        if (bossOf(*lord).style==Style::Sun) sunTick(*lord);
        if (bossOf(*lord).style==Style::Crystal) slimeTick(*lord);
        if (bossOf(*lord).style==Style::Frost) dragonTick(*lord);
        if (bossOf(*lord).style==Style::Sand) sandTick(*lord);
        if (bossOf(*lord).style == Style::Scythe) reapTick(*lord);
        if (bossOf(*lord).style == Style::Abyss) seaTick(*lord);
        const auto left = std::count_if(enemies.begin(), enemies.end(), [](auto &e) { return e.role == Enemy::Block && e.hp > 0; });
        if (frosted_ && left == 0) {
            frosted_ = false;
            lord->tired = 2;
            announce("Boss choáng váng!");
        }
        if (rite_ > 0 && lord->veil <= 0) {
            if (lord->hp < riteHp_ - lord->maxHp * .008f) {
                rite_ = 0;
                if (bossOf(*lord).style == Style::Scythe) reaper.span=0;
                else lord->tired = 1.8f;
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
        const float dx = source->x - p.x, dy = source->y - p.y, gap = length(dx, dy);
        if (p.dash <= 0 && gap > source->radius + 30) {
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
            if ((b.warn -= dt) <= 0 && b.style != Style::None) {
                voice_ = b.style;
                cue({Cue::Ray, b.x, b.y, std::cos(b.angle), std::sin(b.angle), b.half, -1, true});
                voice_ = Style::None;
            }
            return false;
        }
        b.angle += b.spin * dt;
        const float dx = p.x - b.x, dy = p.y - b.y, c = std::cos(b.angle), s = std::sin(b.angle);
        const float along = dx * c + dy * s, off = std::abs(dy * c - dx * s);
        if (along > 0 && along < Beam::length && off < b.half + p.radius * .7f) hurt(b.damage);
        return (b.life -= dt) <= 0;
    });
    std::erase_if(swings, [&](Swing &s) {
        if ((s.remaining -= dt) > 0) return false;
        voice_ = s.style;
        Cue cut{Cue::Slash, s.x, s.y, std::cos(s.angle), std::sin(s.angle), s.reach, -1, true};
        cut.arc = std::min(s.half, circle / 2);
        cue(cut);
        voice_ = Style::None;
        for (auto &e : enemies)
            if (e.id == source->id) e.strike = e.strikeSpan = .3f;
        if (s.covers(p.x, p.y, p.radius * .6f)) hurt(s.damage, {std::cos(s.angle), std::sin(s.angle)});
        return true;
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
    voice_ = source ? manner(*source) : Style::None;
    cue({Cue::Blast, p.x, p.y, 1, 0, 200, -1, true});
    voice_ = Style::None;
    havens.clear();
}
} // namespace arena
