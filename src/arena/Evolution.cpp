// Evolution: a hero changes form at fixed levels, and a special item gives some heroes another shape.
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr std::size_t maxPulls = 12;
} // namespace

int Run::form() const {
    return int(std::count_if(evolveAt.begin(), evolveAt.end(), [&](int l) { return journal.level >= l; }));
}

const std::string &Run::title() const {
    const Look &look = looks.at(hero);
    const int now = form();
    if (shifted()) return look.shape;
    return now && now <= int(look.forms.size()) ? look.forms[now - 1] : catalog[heroCard(hero)].name;
}

int Run::shapeOf(int card) const {
    const int owner = card - firstShape_;
    return owner >= 0 && owner < int(looks.size()) && !looks[owner].shape.empty() ? owner : -1;
}

bool Run::ownsShape(int id) const { return id >= 0 && id < int(looks.size()) && progress.stones[id] > 0; }

// A trial gives the campaign back as it was, so a stone spent there would return.
bool Run::canShift() const {
    return phase == Phase::Playing && !trial() && !shifted() && player.hp > 0 && shapeOf(shapeCard(hero)) >= 0 && ownsShape(hero);
}

bool Run::useStone() {
    if (!canShift()) return false;
    --progress.stones[hero];
    shapeTime = shapeSpan;
    player.invulnerable = std::max(player.invulnerable, .8f);
    explode(player.x, player.y, 200, player.damage * 2, false, heroCard(hero));
    return true;
}

// The dragon reaches farther. The forms do not.
float Run::formReach() const {
    return shifted() && hero == 1 ? 1.25f : 1.f;
}

// The burst comes from the hero, so it counts as the hero's own attack.
void Run::evolve() {
    evolveTime = evolveSpan;
    player.invulnerable = std::max(player.invulnerable, evolveSpan);
    player.hp = player.maxHp;
    player.shield = player.maxShield;
    explode(player.x, player.y, evolution_.burst, player.damage * evolution_.blow, false, heroCard(hero));
}

std::vector<const Enemy *> Run::nearest(std::size_t most, float range) const {
    const Vec camera = cameraCenter();
    std::vector<std::pair<float, const Enemy *>> near;
    for (const auto &e : enemies) {
        const float gap = std::hypot(e.x - player.x, e.y - player.y);
        if (e.hp > 0 && gap <= range && std::abs(e.x - camera.x) < 640 && std::abs(e.y - camera.y) < 325) near.push_back({gap, &e});
    }
    most = std::min(most, near.size());
    std::partial_sort(near.begin(), near.begin() + std::ptrdiff_t(most), near.end(),
                      [](auto &a, auto &b) { return a.first < b.first; });
    std::vector<const Enemy *> out;
    for (std::size_t i = 0; i < most; ++i)
        out.push_back(near[i].second);
    return out;
}

// More shots of this kind seek the next nearest enemies. The nearest one has the ordinary shot.
void Run::foxfire(Shot shot, int most) {
    const auto near = nearest(std::size_t(most), 2000);
    for (std::size_t i = shot.rune == Rune::None ? 1 : 0; i < near.size(); ++i) {
        const float dx = near[i]->x - player.x, dy = near[i]->y - player.y, gap = std::max(1.f, std::hypot(dx, dy));
        shot.x = player.x;
        shot.y = player.y;
        shot.vx = dx / gap * shotSpeed_;
        shot.vy = dy / gap * shotSpeed_;
        shot.life = shotLife_;
        shots.push_back(shot);
    }
}

// The first form: every attack of the hero brings a second one. Later forms bring more of it.
void Run::formStrike() {
    const int now = form(), card = heroCard(hero);
    const float blow = player.damage * blade_[hero];
    if (shifted() && hero != 3) {
        shotClock_ *= .65f;
        if (hero >= 4 && hero <= 5) { // Ahead of the hero, who stays in sight.
            const float a = std::atan2(player.aimY, player.aimX);
            explode(player.x + 100 * std::cos(a), player.y + 100 * std::sin(a), 105, blow * .6f, false, card);
        }
    }
    if (!now && !(shifted() && hero == 6)) return;
    Shot shot;
    shot.card = card;
    shot.minor = true;
    shot.radius = shotRadius_;
    shot.damage = blow * (.4f + .05f * float(now));
    auto fan = [&](int n, float spread, float speed, float life) {
        const float middle = std::atan2(player.aimY, player.aimX);
        for (int i = 0; i < n; ++i) {
            const float a = middle + spread * (float(i) - float(n - 1) / 2);
            shot.x = player.x;
            shot.y = player.y;
            shot.vx = speed * std::cos(a);
            shot.vy = speed * std::sin(a);
            shot.life = life;
            shots.push_back(shot);
        }
    };
    const int more = now / 3; // The third form widens the strike.
    if (hero == 0) {
        const float middle = std::atan2(player.aimY, player.aimX);
        for (int side : {-1, 1})
            for (int i = 0; i <= more; ++i) {
                const float a = middle + float(side) * (.28f + .2f * float(i));
                shot.x = player.x;
                shot.y = player.y;
                shot.vx = shotSpeed_ * std::cos(a);
                shot.vy = shotSpeed_ * std::sin(a);
                shot.life = shotLife_;
                shot.burning = shifted();
                shots.push_back(shot);
            }
    } else if (hero == 1) {
        shot.rune = Rune::Wave;
        shot.radius = 24;
        shot.pierce = 8;
        fan(1 + 2 * more, .4f, 560, .62f);
    } else if (hero == 2) {
        shot.blast = heroes_[2].radius * .7f;
        foxfire(shot, 3 + more);
    } else if (hero == 3) {
        echoStabs_.push_back({{player.x, player.y}, {player.aimX, player.aimY}, traits_.shadowReach, blow * traits_.shadowDamage, traits_.shadowDelay, false});
    } else if (hero == 4) {
        std::vector<Vec> marks; // The blasts may change the enemies, so remember the places first.
        for (const Enemy *e : nearest(std::size_t(3 + 2 * more), 330))
            marks.push_back({e->x, e->y});
        for (Vec at : marks) {
            explode(at.x, at.y, 48, shot.damage, false, card);
            bolts.push_back({at.x, at.y, 0, .28f});
        }
    } else if (hero == 5) {
        shot.rune = Rune::Bat;
        shot.pierce = 1;
        foxfire(shot, 2 + 2 * more);
        heal(player.maxHp * .005f * float(1 + more));
    } else {
        shot.rune = Rune::Rocket;
        shot.damage *= 1.6f;
        shot.blast = 64;
        foxfire(shot, (now ? 1 + more : 0) + 3 * int(shifted()));
    }
}

// The second form: guards that cut whatever comes close.
std::vector<Vec> Run::guards() const {
    std::vector<Vec> out;
    if (hero == 3) return out;
    const int n = form() < 2 ? 0 : form();
    for (int i = 0; i < n; ++i) {
        const float a = elapsed * 2.6f + 6.2831853f * float(i) / float(n);
        out.push_back({player.x + 82 * std::cos(a), player.y + 70 * std::sin(a)});
    }
    return out;
}

void Run::circleGuards() {
    if (hero == 3 || form() < 2 || (guardClock_ -= dt) > 0) return;
    guardClock_ = .2f;
    const auto around = guards();
    for (auto &e : enemies)
        for (const Vec &g : around)
            if (e.hp > 0 && std::hypot(e.x - g.x, e.y - g.y) < 24 + e.radius) {
                const float gap = std::max(1.f, std::hypot(e.x - player.x, e.y - player.y));
                cue({Cue::Hit, e.x, e.y, (e.x - player.x) / gap, (e.y - player.y) / gap, e.radius, heroCard(hero), false, false, true});
                wound(e, player.damage * blade_[hero] * .22f, heroCard(hero));
                break;
            }
}

// The last form: every few seconds the sky goes dark and strikes everything in view.
void Run::eclipse() {
    const float before = eclipseTime;
    eclipseTime = std::max(0.f, eclipseTime - dt);
    if (before > .7f && eclipseTime <= .7f)
        for (Enemy *e : [&] {
                 std::vector<Enemy *> seen;
                 const Vec camera = cameraCenter();
                 for (auto &foe : enemies)
                     if (foe.hp > 0 && std::abs(foe.x - camera.x) < 640 && std::abs(foe.y - camera.y) < 325) seen.push_back(&foe);
                 return seen;
             }()) {
            wound(*e, player.damage * blade_[hero] * (e->kind == Kind::Boss ? 2.f : 4.f), heroCard(hero));
            bolts.push_back({e->x, e->y, 1, .4f});
        }
    if (form() < 4 || (eclipseClock_ -= dt) > 0 || nearest(1, 2000).empty()) return;
    eclipseClock_ = evolution_.eclipse;
    eclipseTime = eclipseSpan;
}

// Shape of the knight: the cut sets everyone in front burning, and every third one breathes fire farther out.
void Run::dragonCut(float reach) {
    for (auto &e : enemies)
        if (faced(e, reach, sweep_[1])) ignite(e, 1);
    if (++cuts_ % 3) return;
    const float far = reach * 1.6f, half = sweep_[1] * 1.3f;
    for (auto &e : enemies)
        if (faced(e, far, half)) {
            wound(e, player.damage * .9f, 1);
            ignite(e, 1);
        }
    Cue breath{Cue::Slash, player.x, player.y, player.aimX, player.aimY, far, 1, false, true};
    breath.arc = half;
    breath.minor = true; // Fire follows the blade.
    cue(breath);
}

// Shape of the mage: every blast leaves a well that drags the pack together.
void Run::openWell(float x, float y, float radius) {
    if (wells.size() < maxPulls) wells.push_back({x, y, radius, wellSpan});
}

void Run::tickEvolution() {
    evolveTime = std::max(0.f, evolveTime - dt);
    shapeTime = std::max(0.f, shapeTime - dt);
    std::erase_if(bolts, [](Bolt &b) { return (b.remaining -= dt) <= 0; });
    for (std::size_t i = 0; i < echoStabs_.size();) {
        if ((echoStabs_[i].delay -= dt) > 0) {
            ++i;
            continue;
        }
        const EchoStab s = echoStabs_[i];
        echoStabs_.erase(echoStabs_.begin() + std::ptrdiff_t(i));
        stab(s.origin.x, s.origin.y, s.dir, s.reach, traits_.stabWidth, s.power, heroCard(3), s.gold, true);
    }
    if (hero == 3) {
        if (player.dash > lastDash_) dashHits_.clear();
        if (form() >= 3 && player.dash > 0) {
            for (auto &s : shots)
                if (s.water == Water::Bubble && s.life > 0 && std::hypot(s.x - player.x, s.y - player.y) <= player.radius + s.radius)
                    pop(s);
            const float dashPower = player.damage * blade_[3] * traits_.dashStab;
            for (auto &e : enemies) {
                if (e.hp <= 0 || std::hypot(e.x - player.x, e.y - player.y) > player.radius + e.radius) continue;
                if (std::find(dashHits_.begin(), dashHits_.end(), e.id) != dashHits_.end()) continue;
                dashHits_.push_back(e.id);
                if (e.bulwark > 0 && parry(e, {player.x, player.y}, dashPower, heroCard(3), true)) continue;
                wound(e, dashPower, heroCard(3));
                const float dx = e.x - player.x, dy = e.y - player.y, len = std::hypot(dx, dy);
                const Vec away = len > .001f ? Vec{dx / len, dy / len} : Vec{player.aimX, player.aimY};
                cue({Cue::Hit, e.x, e.y, away.x, away.y, e.radius, heroCard(3)});
            }
        }
        if (player.dash <= 0) dashHits_.clear();
    } else if (form() >= 3 && (player.dash > lastDash_ || (lastDash_ > 0 && player.dash <= 0))) {
        // The third form: a blast where a dash begins and another where it ends.
        explode(player.x, player.y, 120, player.damage * blade_[hero] * .8f, false, heroCard(hero), false, true);
    }
    lastDash_ = player.dash;
    circleGuards();
    eclipse();
    for (const auto &w : wells)
        for (auto &e : enemies) {
            if (e.kind == Kind::Boss || e.hp <= 0) continue;
            const float dx = w.x - e.x, dy = w.y - e.y, gap = std::hypot(dx, dy);
            if (gap > w.radius || gap < 6) continue;
            const float step = std::min(gap, (e.affix == Affix::None ? 230.f : 90.f) * dt);
            e.x = std::clamp(e.x + dx / gap * step, left + e.radius, right - e.radius);
            e.y = std::clamp(e.y + dy / gap * step, top + e.radius, bottom - e.radius);
        }
    std::erase_if(wells, [](Well &w) { return (w.remaining -= dt) <= 0; });
}
} // namespace arena
