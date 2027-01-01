#pragma once
#include "Run.hpp"

namespace arena {
// A single event drives both the weapon's sound and its visible signature.
// The engineer's turrets are minor shots but still have a muzzle and a report.
inline bool heroStrike(const Cue &c, int hero) {
    return !c.hostile && c.card == Run::heroCard(hero) && (!c.minor || hero == 6) &&
           c.type == (hero == 3 ? Cue::Stab : Run::melee(hero) ? Cue::Slash : Cue::Shot);
}

inline int soldierStrike(const Cue &c) {
    if (c.hostile || !troop(c.card) || c.card >= Shieldman) return -1;
    return c.type == (c.card == 5 ? Cue::Slash : Cue::Shot) ? c.card - 3 : -1;
}

void rangerMagic(const Cue &, float age, const Run &);
void meleeFlair(const Cue &, float age, const Run &);
void bloodTech(const Cue &, float age, const Run &);
} // namespace arena
