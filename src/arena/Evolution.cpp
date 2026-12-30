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

bool Run::ownsShape(int id) const { return id >= 0 && id < int(looks.size()) && (progress.shapes >> id & 1); }

bool Run::wear(int id, bool on) {
    if (phase != Phase::Menu || !ownsShape(id)) return false;
    progress.worn = on ? progress.worn | 1 << id : progress.worn & ~(1 << id);
    return true;
}

// Blades and blasts widen with every form, and the dragon reaches farther still.
float Run::formReach() const {
    return (1 + evolution_.reach * float(form())) * (shifted() && hero == 1 ? 1.25f : 1.f);
}

// The burst comes from the hero, so it counts as the hero's own attack.
void Run::evolve() {
    evolveTime = evolveSpan;
    player.invulnerable = std::max(player.invulnerable, evolveSpan);
    player.hp = player.maxHp;
    player.shield = player.maxShield;
    explode(player.x, player.y, evolution_.burst, player.damage * evolution_.blow, false, heroCard(hero));
}

// Shape of the archer: two more foxfires seek the next nearest enemies.
void Run::foxfire(Shot shot) {
    const Vec camera = cameraCenter();
    std::vector<std::pair<float, Vec>> near;
    for (const auto &e : enemies)
        if (e.hp > 0 && std::abs(e.x - camera.x) < 640 && std::abs(e.y - camera.y) < 325)
            near.push_back({std::hypot(e.x - player.x, e.y - player.y), {e.x, e.y}});
    const std::size_t n = std::min<std::size_t>(3, near.size());
    std::partial_sort(near.begin(), near.begin() + std::ptrdiff_t(n), near.end(),
                      [](auto &a, auto &b) { return a.first < b.first; });
    for (std::size_t i = 1; i < n; ++i) { // The first one is the ordinary shot.
        const float gap = std::max(1.f, near[i].first);
        shot.x = player.x;
        shot.y = player.y;
        shot.vx = (near[i].second.x - player.x) / gap * shotSpeed_;
        shot.vy = (near[i].second.y - player.y) / gap * shotSpeed_;
        shot.life = shotLife_;
        shots.push_back(shot);
    }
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
