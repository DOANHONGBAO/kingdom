#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
struct Attack {
    float range, radius, power, period, duration;
};

// Power is a fraction of the hero's current damage. A dash uses the hero's
// own recovery timer, independent of the weapon's automatic attack.
Attack attackFor(Weapon type, bool dash) {
    switch (type) {
    case Weapon::Chakram: return dash ? Attack{0, 190, .20f, 0, .4f} : Attack{155, 155, .43f, 1.5f, .35f};
    case Weapon::Spear: return dash ? Attack{490, 24, .28f, 0, .35f} : Attack{400, 18, .65f, 2, .3f};
    case Weapon::Lantern: return dash ? Attack{0, 135, .14f, 0, .5f} : Attack{420, 90, .24f, 2.5f, .45f};
    case Weapon::Frost: return dash ? Attack{0, 155, .17f, 0, .5f} : Attack{330, 115, .40f, 2, .45f};
    default: return {};
    }
}
} // namespace

void Run::tickWeapon(bool dashed) {
    std::erase_if(weaponFx, [](WeaponFx &fx) { return (fx.remaining -= dt) <= 0; });
    weaponCooldown = std::max(0.f, weaponCooldown - dt);
    if (weapon == Weapon::None || (!dashed && weaponCooldown > .00001f)) return;

    const Attack attack = attackFor(weapon, dashed);
    const Vec from{player.x, player.y};
    Vec to = from, aim = direction_;
    if (!dashed) {
        const Vec camera = cameraCenter();
        float nearest = attack.range * attack.range;
        const Enemy *target = nullptr;
        for (const Enemy &e : enemies) {
            if (e.hp <= 0 || std::abs(e.x - camera.x) > 640 || std::abs(e.y - camera.y) > 325) continue;
            const float dx = e.x - from.x, dy = e.y - from.y, d = dx * dx + dy * dy;
            if (d > nearest) continue;
            nearest = d;
            target = &e;
        }
        if (!target) return;
        weaponCooldown = attack.period;
        if (weapon == Weapon::Lantern || weapon == Weapon::Frost) to = {target->x, target->y};
        if (weapon == Weapon::Spear && nearest > 0) {
            const float distance = std::sqrt(nearest);
            aim = {(target->x - from.x) / distance, (target->y - from.y) / distance};
        }
    }

    float length = attack.range;
    if (weapon == Weapon::Spear) {
        // Clip the ray, keeping its heading even at a corner of the arena.
        if (aim.x != 0) length = std::min(length, ((aim.x > 0 ? right : left) - from.x) / aim.x);
        if (aim.y != 0) length = std::min(length, ((aim.y > 0 ? bottom : top) - from.y) / aim.y);
        to = {from.x + length * aim.x, from.y + length * aim.y};
    }
    weaponFx.push_back({weapon, from, to, attack.radius, attack.duration, attack.duration, dashed});
    const int card = heroCard(hero);
    for (Enemy &e : enemies) {
        if (e.hp <= 0) continue;
        Vec center = to;
        if (weapon == Weapon::Spear) {
            const float along = std::clamp((e.x - from.x) * aim.x + (e.y - from.y) * aim.y, 0.f, length);
            center = {from.x + along * aim.x, from.y + along * aim.y};
        }
        const float dx = e.x - center.x, dy = e.y - center.y, reach = attack.radius + e.radius;
        if (dx * dx + dy * dy > reach * reach) continue;
        // Attribute secondary damage to the hero without triggering the
        // primary weapon's elemental reactions a second time.
        strike(e, player.damage * attack.power, card);
        if (e.hp <= 0) continue;
        if (weapon == Weapon::Chakram && dashed && e.kind != Kind::Boss) {
            const float gap = std::hypot(dx, dy);
            const Vec away = gap > 0 ? Vec{dx / gap, dy / gap} : aim;
            e.x = std::clamp(e.x + away.x * 65, left + e.radius, right - e.radius);
            e.y = std::clamp(e.y + away.y * 65, top + e.radius, bottom - e.radius);
        } else if (weapon == Weapon::Lantern) {
            scorch(e, player.damage * (dashed ? .12f : .22f), dashed ? 1.2f : 2.f, card);
        } else if (weapon == Weapon::Frost) {
            e.chill = std::max(e.chill, elements_.slowTime);
            e.slow = std::max(e.slow, elements_.slow * (e.kind == Kind::Boss ? elements_.bossSlow : 1));
            if (dashed) stun(e, .75f);
        }
    }
}
} // namespace arena
