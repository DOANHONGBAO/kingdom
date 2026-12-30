"""Draw the evolved forms of the assassin, the thunder warlord, the blood count and the engineer.

All shapes are original. This uses the canvas, body parts and sheet layout of draw_heroes.py, with
the heads and weapons that tools/draw_cast.py gives the same heroes, so every form matches its base.
Run with --preview FILE [HEROES] for an enlarged overview.
"""

import sys
from math import cos, radians, sin
from pathlib import Path

import numpy as np
from PIL import Image, ImageColor

import draw_heroes as dh
from draw_heroes import RAMP, Canvas, Pose, arm, curve, disc, form_line, ring, shape, stroke

for key, tones in {
    "pale": "7f6a8f b9a3bd e6d6de fff6f2", "brass": "4a2a2c 7c4a34 b57a3c e6b45a ffe9a6",
    "stalk": "8a6f78 c4a99c ecdcc0 fffbe6",
}.items():
    RAMP[key] = [ImageColor.getrgb("#" + c) for c in tones.split()]


def at_of(hand, a):
    d, n = (sin(a), -cos(a)), (cos(a), sin(a))
    return lambda along, side=0: (hand[0] + d[0] * along + n[0] * side, hand[1] + d[1] * along + n[1] * side)


def mask_head(c, p, form):
    x, y, r = p.x, p.hy, p.head
    ramp = form["hood"]
    c.put(curve((x + 1, y - r + 1), (x - r - 2, y - r), (x - r - 5 - p.sway * 0.4, y - 1), 2.6, 0.6), ramp, light=-0.1)
    c.put(disc(x, y, r + 1.2, r + 1), ramp)
    if form.get("skull"):
        c.put(disc(x + 1.8, y + 0.2, r - 0.9, r - 0.8), "bone", light=0.12, soft=0.7)
        for dx in (1, 4.6):
            c.put(disc(x + dx, y, 1.1, 1.3), "black", line=None, light=-0.4)
            c.dots([(x + dx, y)], form["glow"])
        c.dots([(x + 1, y + 3), (x + 3, y + 3), (x + 5, y + 3), (x + 3, y + 1.6)], "3a2a4a")
        c.put(curve((x + r, y - 3.4), (x, y - r - 2.4), (x - r + 1, y - 2), 0.6, 0.6), form["trim"], line=None, light=0.2)
        for s, light in ((1, -0.1), (-1, 0.1)):
            c.put(curve((x + 1 + 3 * s, y - r + 1), (x + 1 + 8 * s, y - r - 1), (x + 1 + 6 * s, y - r - 7), 1.3, 0.5), "bone", light=light)
    else:
        c.put(disc(x + 2, y + 0.4, r - 1, r - 1.4), "black", line=None, light=-0.3)
        c.dots([(x + 1, y), (x + 2, y), (x + 5, y), (x + 4, y)], form["glow"])
        c.dots([(x + 2, y - 1), (x + 5, y - 1)], "ffffff")
    if form.get("scarf"):
        c.put(curve((x - 3, y + 3.4), (x + 2, y + 5.4), (x + r + 0.4, y + 2.6), 1.6, 1.4), form["scarf"], light=0.05)


def viking(c, p, form):
    x, y, r = p.x, p.hy, p.head
    metal, beard = form["helm"], form["hair"]
    horn = form.get("horn", "bone")
    c.put(curve((x + 3, y - 3), (x + r + 5, y - 3), (x + r + 4, y - r - 5), 1.8, 0.5), horn, light=-0.12)
    c.put(curve((x - 2, y), (x - r - 2, y + 4), (x - r - 1 - p.sway * 0.6, y + 9), 2.2, 0.8), beard, light=-0.1)
    c.put(disc(x + 1, y + 0.6, r - 0.2, r - 0.6), "skin", light=0.1, soft=0.6)
    long = form.get("beard", 7)
    c.put(shape([(x - 3, y + 1), (x, y + 2), (x + 3, y + 1.4), (x + 6, y + 2), (x + 6, y + 4), (x + 4, y + long * 0.8), (x + 2 - p.sway * 0.3, y + 2 + long), (x - 1, y + long * 0.8), (x - 3, y + 4)]),
          beard, light=0.08)
    c.dots([(x + 1, y + 5), (x + 3, y + 6), (x + 3, y + 8)], "%02x%02x%02x" % RAMP[beard][1])
    c.dots([(x + 2, y), (x + 2, y + 1), (x + 5, y), (x + 5, y + 1)], form.get("eyes", "2a2140"))
    c.put(shape([(x - r - 0.6, y - 1), (x - r, y - 4), (x - 1, y - r - 2), (x + 3, y - r - 1.4), (x + r + 1, y - 3), (x + r + 1.4, y - 1)]), metal)
    c.put(stroke((x - r, y - 1.4), (x + r + 1, y - 1.4), 0.7), form["trim"], line=None, light=0.2)
    c.put(stroke((x + 2, y - r - 1), (x + 3.4, y + 0.6), 0.6), form["trim"], line=None, light=0.25)
    c.put(curve((x - 3, y - 2.6), (x - r - 5, y - 2.6), (x - r - 5, y - r - 5), 2, 0.5), horn, light=0.1)
    if form.get("crest") == "bolt":
        c.put(shape([(x + 3, y - r - 10), (x - 2, y - r - 4), (x + 1, y - r - 4), (x, y - r), (x + 5, y - r - 6), (x + 2, y - r - 6)]), "holy", line=form_line("holy"), light=0.2)


def vampire(c, p, form):
    x, y, r, ramp = p.x, p.hy, p.head, form["hair"]
    if form.get("mane"):
        dh.hair(c, p, form)
    # A stiff collar stands behind the jaw.
    for s in (1, -1):
        c.put(shape([(x + s * 2, y + r + 3), (x + s * (r + 4.4), y - 1.4), (x + s * (r + 1.4), y + r + 3)]), form["collar"], light=0.08 * -s)
    c.put(disc(x - 0.4, y - 0.4, r + 0.7, r + 0.5), ramp)
    c.put(disc(x + 1.2, y + 0.8, r - 0.6, r - 0.7), "pale", line=None, light=0.18, soft=0.6)
    # Slicked hair with a widow's peak.
    c.put(shape([(x - r, y + 1), (x - r, y - 2), (x - 2, y - r - 1), (x + 3, y - r - 1), (x + r + 1, y - 2.4), (x + 4.6, y - 3), (x + 2.6, y - 1.4), (x + 0.6, y - 3), (x - 2, y - 1), (x - 2.6, y + 2.4)]), ramp, line=None, light=0.15)
    c.dots([(x + 1, y), (x + 2, y), (x + 5, y)], form["glow"])
    c.dots([(x + 1, y - 1), (x + 5, y - 1)], "2a1530")
    c.dots([(x + 2, y + 3), (x + 3, y + 3), (x + 4, y + 3)], "8a2338")
    c.dots([(x + 2, y + 4), (x + 4, y + 4)], "ffffff")
    if form.get("crown"):
        for dx, up in ((-4, 2), (-1, 4), (2, 6.4), (5, 3)):
            c.put(stroke((x + dx, y - r + 0.8), (x + dx * 1.15, y - r - up), 1.1, 0.5), form["trim"], light=0.12)
        c.dots([(x + 2, y - r - 1), (x + 2, y - r)], form["glow"])


def hardhat(c, p, form):
    x, y, r = p.x, p.hy, p.head
    if form.get("visor"):  # A closed helmet with one wide lit pane.
        c.put(disc(x, y, r + 1, r + 0.8), form["helm"])
        c.put(shape([(x - 1, y - 2), (x + r + 1.4, y - 2), (x + r + 1, y + 2), (x, y + 2)]), "wisp", light=0.1)
        c.dots([(x + 1, y - 1), (x + 2, y - 1)], "ffffff")
        c.put(stroke((x - r, y + 3.6), (x + r, y + 3.6), 0.6), form["trim"], line=None, light=0.1)
        c.put(stroke((x - 4, y - 2), (x - 5.4, y - r - 6), 0.6), "steel", light=0.1)
        c.put(disc(x - 5.6, y - r - 7, 1.3), "ember", light=0.25)
        c.put(disc(x - 3.4, y + 0.6, 1.8), form["trim"], light=0.1)
        return
    c.put(disc(x + 1, y + 0.8, r - 0.2, r - 0.6), "skin", light=0.12, soft=0.6)
    c.put(shape([(x - 4, y + 0.6), (x - 2, y + 0.6), (x - 2, y + 4), (x - 4, y + 3)]), "hair", line=None)
    # Goggles, then the hat with a lamp.
    for dx in (1.4, 5):
        c.put(disc(x + dx, y + 0.8, 1.7, 1.7), "wisp", light=0.15)
        c.dots([(x + dx - 0.6, y)], "ffffff")
    c.dots([(x + 2, y + 4), (x + 3, y + 4)], "a8644e")
    c.put(shape([(x - r - 0.6, y - 2), (x - r, y - 4.6), (x - 1, y - r - 3), (x + 3, y - r - 2.4), (x + r + 0.6, y - 3), (x + r + 1, y - 2)]), form["helm"], light=0.08)
    c.put(stroke((x - r - 1, y - 1.4), (x + r + 3, y - 1.4), 0.8), form["helm"], light=-0.05)
    c.put(disc(x + 3.4, y - r - 0.2, 1.7), "holy", light=0.25)


def turn_of(p, rest, wide=1.0):
    if p.action == 2:
        return radians((-30, -62, 30, 100, 112, 55)[p.step] * wide)
    return radians(rest + (5 * sin(p.phase) if p.action else 2 * sin(p.phase)))


def grip(p, a, reach=6):
    ahead = p.action == 2
    return (p.shoulder[0] + reach * (max(0.5, abs(sin(a))) if ahead else 0.9), p.shoulder[1] + 4 - (4 * max(0, cos(a)) if ahead else 0))


def daggers(c, p, form):
    a = turn_of(p, 60)
    hand = grip(p, a, 5)
    size = form["long"]
    ramp = form["blade"]

    def knife(where, angle, light):
        at = at_of(where, angle)
        if form.get("curved"):
            body = curve(at(1), at(size * 0.7, -4), at(size, 3), 1.7, 0.5)
        else:
            body = shape([at(1, -1.2), at(size - 3, -1.3), at(size, 0.4), at(1, 1.2)]) | stroke(at(1), at(size), 0.5)
        c.put(body, ramp, line=form_line(ramp), light=light)
        c.put(stroke(at(1, -2), at(1, 2), 0.6), form["trim"], light=0.1)
        c.put(stroke(at(0), at(-2.4), 0.6), "leather")

    rear = (p.x - 6 - (2 if p.action == 2 and p.step in (2, 3) else 0), p.neck + 7)
    knife(rear, -radians(70) if p.action != 2 else -a * 0.8 - 0.6, 0.0)
    arm(c, p, form, rear, back=True)
    knife(hand, a, 0.15)
    arm(c, p, form, hand)


def hammer(c, p, form):
    a = turn_of(p, 47)
    hand = grip(p, a, 7)
    at = at_of(hand, a)
    size, k = form["long"], form["wide"]
    c.put(stroke(at(-7), at(size), 0.8), "wood", light=0.08)
    c.put(disc(*at(-7.4), 1.2), form["trim"], light=0.2)
    c.put(shape([at(size - k, -k * 1.7), at(size + k, -k * 1.7), at(size + k, k * 1.7), at(size - k, k * 1.7)]), form["blade"], light=0.08)
    for s in (-1, 1):
        c.put(shape([at(size - k - 0.6, s * k * 1.2), at(size + k + 0.6, s * k * 1.2), at(size + k + 0.6, s * k * 1.9), at(size - k - 0.6, s * k * 1.9)]), form["trim"], light=0.1)
    c.dots([at(size + 1, -1.6), at(size, -0.6), at(size, 0.6), at(size - 1, 1.6)], form["glow"])
    c.dots([at(size)], "ffffff")
    if form.get("sparks"):
        for i in range(3):
            q = at(size + k + 1, (i - 1) * k * 1.4)
            j = sin(p.phase * 3 + 2 * i) * 1.6
            m = at(size + k + 3.4, (i - 1) * k * 1.6 + j)
            e = at(size + k + 6 - abs(i - 1), (i - 1) * k * 1.9 - j)
            c.put(stroke(q, m, 0.5) | stroke(m, e, 0.5), "holy", line=form_line("wisp"), light=0.3)
    arm(c, p, form, hand)


def scythe(c, p, form):
    a = turn_of(p, 8)
    hand = grip(p, a)
    at = at_of(hand, a)
    size, k, ramp = form["long"], form["wide"], form["blade"]
    c.put(stroke(at(-11), at(size), 0.8), form.get("shaft", "wood"), light=0.1)
    edge = curve(at(size - 1, -1), at(size + k * 0.55, k * 0.8), at(size - k * 0.42, k * 1.35), 2.5, 0.5)
    c.put(edge, ramp, line=form_line(ramp), light=0.1)
    c.put(curve(at(size - 1.6, 0), at(size + k * 0.3, k * 0.75), at(size - k * 0.42, k * 1.3), 0.6, 0.5) & edge, "silver" if ramp == "steel" else ramp, line=None, light=0.4)
    c.put(disc(*at(size), 1.7), form["trim"], light=0.15)
    c.dots([at(size)], form["glow"])
    arm(c, p, form, hand)


def gun(c, p, form):
    kick = (0, -3, -4, -2, -1, 0)[p.step] if p.action == 2 else 0
    x, y = p.shoulder[0] + 6 + kick, p.shoulder[1] + 4 + (0.8 * sin(p.phase) if p.action != 2 else 0)
    k, size = form["wide"], form["long"]
    c.put(shape([(x - 5, y - k), (x + size * 0.55, y - k), (x + size * 0.55, y + k), (x - 5, y + k)]), form["blade"], light=0.05)
    c.put(shape([(x - 4, y + k), (x - 1, y + k), (x - 2, y + k + 4), (x - 5, y + k + 4)]), "leather")
    c.put(shape([(x + size * 0.55, y - k * 0.55), (x + size, y - k * 0.55), (x + size, y + k * 0.55), (x + size * 0.55, y + k * 0.55)]), "steel", light=0.1)
    c.put(stroke((x + size, y - k), (x + size, y + k), 0.8), form["trim"], light=0.15)
    c.put(stroke((x - 4, y), (x + size * 0.4, y), 0.5), form["trim"], line=None, light=0.2)
    c.dots([(x - 1, y - k + 1), (x + 1, y - k + 1)], form["glow"])
    if k > 3:  # The heavy barrel carries a drum.
        c.put(disc(x + 1, y + k, 3), form["trim"], light=0.05)
        c.dots([(x + 1, y + k)], form["glow"])
    if p.action == 2 and p.step in (1, 2):
        q = (x + size + 2, y)
        rays = [stroke(q, (q[0] + (7 if s == 0 else 5), q[1] + 4 * s), 1.6, 0.5) for s in (-1, 0, 1)]
        c.heat(np.any(rays, axis=0), "flame", q, 8, None)
    arm(c, p, form, (x + size * 0.35, y + k + 0.6), back=True)
    arm(c, p, form, (x - 2, y + k + 0.6))


def scarf(c, p, form):
    x, y = p.x - 2, p.neck
    for i, light in ((1, -0.12), (0, 0.05)):
        end = (x - 11 - 2 * p.sway + 3 * i, y + 1 + 5 * i + 1.6 * sin(p.phase + i))
        c.put(curve((x, y), (x - 6, y - 3 + 3 * i + sin(p.phase)), end, 1.9, 1), form["scarf"], light=light)


def fur(c, p, form):
    x, y = p.x, p.neck + 2
    for dx in (-6, -3, 0, 3, 5):
        c.put(disc(x + dx, y + abs(dx) * 0.12, 2.3, 1.9), form["fur"], line=dh.INK if dx in (-6, 5) else None, light=0.1 - 0.02 * dx)


def drums(c, p, form):  # Thunder drums on a ring behind the shoulders.
    x, y = p.x - 1, p.neck - 1
    c.put(ring(x, y, 16.5, 15), "gold", light=0.1)
    for i in range(6):
        a = radians(168 + 41 * i)
        q = (x + 16 * cos(a), y + 16 * sin(a))
        c.put(disc(*q, 3.4), "blued", light=0.05)
        c.put(disc(*q, 2), "ivory", line=None, light=0.2)
        if (i + p.step) % 3 == 0:
            c.dots([(q[0], q[1] - 1), q, (q[0] - 1, q[1])], "7ce6ff")


def pack(c, p, form):
    x, y = p.x - 6, p.neck + 6
    c.put(shape([(x - 4, y - 5), (x + 2, y - 6), (x + 2, y + 5), (x - 4, y + 4)]), form["pack"], light=0.05)
    c.put(stroke((x - 4, y), (x + 1, y), 0.5), "gold", line=None, light=0.2)
    c.put(stroke((x - 3, y - 6), (x - 3, y - 10), 0.8), "steel", light=0.1)
    c.dots([(x - 3, y - 11 - p.step % 2)], "d8dcec")


def jetpack(c, p, form):
    x, y = p.x - 7, p.neck + 5
    for i, dx in enumerate((-4, 1)):
        flame = curve((x + dx, y + 6), (x + dx - 1, y + 10), (x + dx - 2 - p.sway * 0.5, y + 14 + 2 * sin(p.phase * 2 + i)), 2, 0.5)
        c.heat(flame, "flame", (x + dx, y + 6), 10, form_line("flame"))
        c.put(shape([(x + dx - 2.4, y - 5), (x + dx, y - 8), (x + dx + 2.4, y - 5), (x + dx + 2.4, y + 4), (x + dx + 1.4, y + 6), (x + dx - 1.4, y + 6), (x + dx - 2.4, y + 4)]), "blued", light=0.05 - 0.1 * i)
        c.put(stroke((x + dx - 2, y), (x + dx + 2, y), 0.6), "ember", line=None, light=0.2)
    # A rack of small rockets over the shoulder.
    rx, ry = p.x - 8, p.neck - 4
    c.put(shape([(rx - 6, ry - 3), (rx + 4, ry - 5), (rx + 4, ry + 2), (rx - 6, ry + 4)]), "brass", light=0.1)
    for i in range(3):
        c.put(disc(rx + 4.6, ry - 3.6 + 2.4 * i, 1.2), "red", light=0.15)


HEADS = {"mask": mask_head, "viking": viking, "vampire": vampire, "hardhat": hardhat}
WEAPONS = {"daggers": daggers, "hammer": hammer, "scythe": scythe, "gun": gun}
BEHIND = {"scarf": scarf, "drums": drums, "pack": pack, "jetpack": jetpack}
SLIM = dict(body="tunic", head="mask", weapon="daggers", legs="night", boots="black", glove="black")
THUNDER = dict(body="plate", head="viking", weapon="hammer", eyes="2c8cff")
BLOOD = dict(body="robe", head="vampire", weapon="scythe", glove="pale")
MAKER = dict(head="hardhat", weapon="gun")
FORMS = {
    # Sát thủ bóng đêm
    "31": SLIM | dict(size=0, main="violet", cloth="night", trim="silver", hood="violet", scarf="crimson", sleeve="night", blade="silver", long=10, glow="7ce6ff", shoulder=1, guard="night",
                      behind="scarf", cape=("night", None, 0.6, 0.6)),
    "32": SLIM | dict(size=1, main="night", cloth="violet", trim="silver", hood="night", scarf="violet", sleeve="violet", blade="wisp", curved=True, long=12, glow="7ce6ff", shoulder=2, guard="silver",
                      behind="scarf", cape=("violet", "moon", 0.95, 1), boots="silver", halo=("crescent", "moon")),
    "33": SLIM | dict(size=2, main="black", cloth="violet", trim="gold", hood="black", scarf="dark", sleeve="void", blade="dark", curved=True, long=14, glow="f07cff", shoulder=3, guard="violet",
                      behind="scarf", cape=("void", "dark", 1.05, 1), wings=("feather", "night", 21), boots="gold"),
    "34": SLIM | dict(size=3, main="black", cloth="dark", trim="gold", hood="void", skull=True, sleeve="black", blade="wisp", curved=True, long=17, glow="7ce6ff", shoulder=4, guard="gold",
                      cape=("void", "dark", 1.15, 1), wings=("flame", "dark", 28), halo=("eclipse", "dark"), glove="bone", boots="gold", legs="black", orbs=3, orb="dark"),
    # Chiến tướng búa sấm
    "41": THUNDER | dict(size=1, main="steel", cloth="blued", trim="gold", helm="blued", hair="hair", beard=8, sleeve="skin", glove="leather", shoulder=2, guard="steel", fur="stalk",
                         blade="steel", long=14, wide=3.9, glow="7ce6ff", legs="leather", boots="steel", cape=("blued", None, 0.8, 0.8)),
    "42": THUNDER | dict(size=2, main="blued", cloth="red", trim="gold", helm="gold", hair="hair", beard=10, sleeve="skin", glove="gold", shoulder=3, guard="blued", fur="stalk",
                         blade="blued", long=15, wide=4.2, glow="ffe58a", sparks=True, legs="blued", boots="gold", cape=("red", "gold", 1.0, 0.8)),
    "43": THUNDER | dict(size=2, main="gold", cloth="blued", trim="white", helm="silver", hair="silver", horn="holy", beard=12, sleeve="gold", glove="white", shoulder=3, guard="gold", fur="white",
                         blade="silver", long=15, wide=4.4, glow="7ce6ff", sparks=True, legs="gold", boots="blued", cape=("blued", "wisp", 1.1, 0.6), behind="drums"),
    "44": THUNDER | dict(size=3, main="black", cloth="blued", trim="gold", helm="gold", hair="white", horn="wisp", crest="bolt", beard=13, sleeve="black", glove="gold", shoulder=4, guard="gold", fur="white",
                         blade="wisp", long=15, wide=4.7, glow="ffe58a", sparks=True, legs="black", boots="gold", cape=("blued", "wisp", 1.15, 1), wings=("feather", "wisp", 28), halo=("eclipse", "wisp")),
    # Bá tước máu
    "51": BLOOD | dict(size=1, main="crimson", inner="black", trim="silver", hair="black", collar="black", sleeve="crimson", blade="silver", long=17, wide=11, glow="ff3b4a",
                       shoulder=1, guard="black", cape=("black", "red", 1.05, 0.4)),
    "52": BLOOD | dict(size=1, main="black", inner="red", trim="gold", hair="silver", mane=0.9, collar="crimson", sleeve="black", blade="crimson", shaft="black", long=17, wide=11, glow="ff5a6e",
                       shoulder=2, guard="crimson", cape=("crimson", "gold", 1.1, 0.7), orbs=2, orb="red"),
    "53": BLOOD | dict(size=2, main="red", inner="black", trim="gold", hair="silver", mane=1.3, crown=True, collar="black", sleeve="red", blade="ember", shaft="black", long=17, wide=12, glow="ffe07a",
                       shoulder=3, guard="gold", cape=("black", "red", 1.1, 1), wings=("dragon", "crimson", 22)),
    "54": BLOOD | dict(size=3, main="black", inner="flame", trim="gold", hair="white", mane=1.6, crown=True, collar="red", sleeve="black", blade="red", shaft="gold", long=18, wide=13, glow="ffe07a",
                       shoulder=4, guard="crimson", cape=("crimson", "flame", 1.15, 1), wings=("dragon", "red", 29), halo=("eclipse", "ember"), orbs=3, orb="red"),
    # Thợ máy
    "61": MAKER | dict(size=0, body="tunic", main="blued", cloth="leather", trim="brass", helm="ember", sleeve="ivory", glove="leather", legs="leather", boots="steel", shoulder=1, guard="steel",
                       blade="ember", long=13, wide=2.7, glow="7ce6ff", pack="brass", behind="pack"),
    "62": MAKER | dict(size=1, body="plate", main="ember", cloth="steel", trim="gold", helm="steel", sleeve="steel", glove="blued", legs="steel", boots="ember", shoulder=2, guard="ember",
                       blade="steel", long=15, wide=3.2, glow="7ce6ff", behind="jetpack"),
    "63": MAKER | dict(size=2, body="plate", main="gold", cloth="blued", trim="white", helm="gold", visor=True, sleeve="gold", glove="blued", legs="blued", boots="gold", shoulder=3, guard="white",
                       blade="blued", long=17, wide=3.7, glow="7ce6ff", behind="jetpack", halo=("ring", "wisp")),
    "64": MAKER | dict(size=3, body="plate", main="black", cloth="ember", trim="gold", helm="black", visor=True, sleeve="black", glove="gold", legs="black", boots="gold", shoulder=4, guard="ember",
                       blade="gold", long=20, wide=4.3, glow="ffb52e", behind="jetpack", wings=("flame", "wisp", 27), halo=("eclipse", "ember")),
}


def frame(name, action, step):
    form = FORMS[name]
    c, p = Canvas(), Pose(form, action, step)
    if "halo" in form:
        dh.halo(c, p, *form["halo"])
    if "wings" in form:
        dh.wing(c, p, *form["wings"], far=True)
        dh.wing(c, p, *form["wings"])
    behind = form.get("behind")
    if behind in ("drums", "jetpack"):
        BEHIND[behind](c, p, form)
    if "cape" in form:
        dh.cape(c, p, *form["cape"])
    if behind in ("scarf", "pack"):
        BEHIND[behind](c, p, form)
    dh.orbs(c, p, form, False)
    if form["body"] != "robe":
        dh.legs(c, p, form["legs"], form["boots"])
    dh.torso(c, p, form)
    dh.pauldron(c, p, form)
    if form.get("fur"):
        fur(c, p, form)
    HEADS[form["head"]](c, p, form)
    WEAPONS[form["weapon"]](c, p, form)
    dh.orbs(c, p, form, True)
    return Image.fromarray(c.px, "RGBA")


if __name__ == "__main__":
    dh.frame, dh.FORMS = frame, FORMS
    if len(sys.argv) > 2 and sys.argv[1] == "--preview":
        keys = [k for k in FORMS if len(sys.argv) < 4 or k[0] in sys.argv[3]]
        dh.preview(sys.argv[2], keys, [(0, 0), (1, 1), (2, 2), (2, 3)], 4)
    else:
        dh.OUT.mkdir(parents=True, exist_ok=True)
        for key in FORMS:
            dh.sheet(key).save(dh.OUT / f"hero{key}.png", optimize=True)
