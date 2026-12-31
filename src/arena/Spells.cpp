// The four spells. One is spent for good on every use, and strikes whatever monster is on the screen.
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr int rockCount = 10, shockCount = 3;
constexpr float boltPause = .16f, shockPause = .7f, boltReach = 70;
} // namespace

bool Run::inView(const Enemy &e) const {
    const Vec c = cameraCenter();
    return std::abs(e.x - c.x) < 640 + e.radius && std::abs(e.y - c.y) < 325 + e.radius;
}

// Holds a body still whether or not it was stunned a moment ago. Nothing reaches one in the air or out of sight.
void Run::daze(Enemy &e, float seconds) {
    if (e.hop > 0 || e.veil > 0) return;
    e.daze = std::max(e.daze, seconds);
    e.steady = std::max(e.steady, e.daze + (e.kind == Kind::Boss ? traits_.bossRest : traits_.rest));
    e.charge = e.slash = 0;
}

// The share of all health keeps a spell worth its price in the last stage, whatever the hero can do.
void Run::blastOf(Enemy &e, Spell spell) {
    const auto &m = magics_[std::size_t(spell)];
    const bool big = e.kind == Kind::Boss || e.role == Enemy::Second;
    const float part = big ? m.bossPart : e.affix != Affix::None || e.sentinel ? m.part / 3 : m.part;
    strike(e, (player.damage * m.power + e.maxHp * part) * (1 + bonus(Sorcery)), spellCard(spell));
}

bool Run::castSpell(Spell spell) {
    const auto kind = std::size_t(spell);
    if (phase != Phase::Playing || kind >= spells.size() || spells[kind] < 1) return false;
    if (ritual) {
        announce("Phép trước vẫn đang thi triển");
        return false;
    }
    if (std::none_of(enemies.begin(), enemies.end(), [&](auto &e) { return e.hp > 0 && inView(e); })) {
        announce("Chưa có quái nào trên màn hình");
        return false;
    }
    --spells[kind];
    // Spent for good: a lost room does not bring it back.
    entryDeck_.spells[kind] = std::min(entryDeck_.spells[kind], spells[kind]);
    const float span = magics_[kind].seconds;
    ritual = Ritual{spell, span, span, 0};
    const Vec c = cameraCenter();
    cue({Cue::Magic, c.x, c.y, 1, 0, 0, spellCard(spell)});
    return true;
}

void Run::tickSpells() {
    auto wide = [this](float min, float max) { return std::uniform_real_distribution<float>(min, max)(magic_); };
    const Vec c = cameraCenter();
    // Rocks and ice outlast the spell that brought them.
    std::erase_if(rocks, [&](Rock &rock) {
        if ((rock.remaining -= dt) > 0) return false;
        const auto &m = magics_[std::size_t(Spell::Meteor)];
        const int card = spellCard(Spell::Meteor);
        for (auto &e : enemies)
            if (e.hp > 0 && std::hypot(e.x - rock.x, e.y - rock.y) < rockRadius + e.radius) {
                blastOf(e, Spell::Meteor);
                scorch(e, player.damage * .5f, 3, card);
                if (e.kind != Kind::Boss) daze(e, m.stun);
            }
        cue({Cue::Blast, rock.x, rock.y, 1, 0, rockRadius, card, false, true});
        return true;
    });
    for (auto &e : enemies)
        if (e.ice > 0 && (e.ice -= dt) <= 0 && e.hp > 0) {
            blastOf(e, Spell::Freeze);
            cue({Cue::Shatter, e.x, e.y, 1, 0, e.radius, spellCard(Spell::Freeze)});
        }
    if (!ritual) return;
    auto &rite = *ritual;
    const auto &m = magics_[std::size_t(rite.kind)];
    const float gone = rite.span - rite.time;
    const int card = spellCard(rite.kind);
    switch (rite.kind) {
    case Spell::Freeze: // Whoever walks into the cold freezes too. A boss breaks free early, and only once.
        for (auto &e : enemies) {
            const bool big = e.kind == Kind::Boss || e.role == Enemy::Second;
            if (e.hp <= 0 || e.ice > 0 || e.hop > 0 || e.veil > 0 || !inView(e) || rite.time < .1f || (big && gone > .5f)) continue;
            e.ice = big ? m.stun : rite.time;
            daze(e, e.ice);
        }
        break;
    case Spell::Meteor:
        while (rite.beats < rockCount && gone >= rite.span * float(rite.beats) / rockCount) {
            ++rite.beats;
            rocks.push_back({std::clamp(c.x + wide(-580, 580), left, right), std::clamp(c.y + wide(-265, 265), top, bottom), rockFall});
        }
        break;
    case Spell::Storm:
        while (gone >= boltPause * float(rite.beats)) {
            ++rite.beats;
            std::vector<Vec> seen;
            for (auto &e : enemies)
                if (e.hp > 0 && inView(e)) seen.push_back({e.x, e.y});
            const Vec at = seen.empty() ? Vec{c.x + wide(-580, 580), c.y + wide(-265, 265)}
                                        : seen[std::uniform_int_distribution<std::size_t>(0, seen.size() - 1)(magic_)];
            cue({Cue::Lightning, at.x, at.y, 1, 0, boltReach, card});
            for (auto &e : enemies)
                if (e.hp > 0 && std::hypot(e.x - at.x, e.y - at.y) < boltReach + e.radius) {
                    blastOf(e, Spell::Storm);
                    if (e.kind != Kind::Boss) daze(e, m.stun);
                }
        }
        break;
    case Spell::Quake:
        while (rite.beats < shockCount && gone >= .15f + shockPause * float(rite.beats)) {
            ++rite.beats;
            cue({Cue::Shock, c.x, c.y, float(rite.beats), 0, 640, card});
            for (auto &e : enemies)
                if (e.hp > 0 && e.hop <= 0 && inView(e)) {
                    blastOf(e, Spell::Quake);
                    daze(e, e.kind == Kind::Boss ? m.stun / 2 : m.stun);
                    e.chill = std::max(e.chill, 2.f);
                    e.slow = std::max(e.slow, e.kind == Kind::Boss ? .2f : .5f);
                }
        }
        break;
    }
    if ((rite.time -= dt) <= 0) ritual.reset();
}

void Run::modernize(std::vector<Pick> &cards, Spells &spells) {
    int turn = 0;
    std::erase_if(cards, [&](Pick &p) {
        if (p.card >= 3 && p.card < 6) return false;
        for (int i = 0; i < spellCount; ++i)
            if (p.card == spellCard(Spell(i))) {
                spells[i] = std::min(maxSpells, spells[i] + 1);
                return true;
            }
        p.card = 3 + turn++ % 3;
        return false;
    });
}
} // namespace arena
