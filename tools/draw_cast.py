"""Draw the cast of the arena: heroes with their gold-skill forms, soldiers, foes and bosses.

All shapes are original and share the canvas, ramps and body parts of draw_heroes.py, so the
whole cast has one outline, one light and one pixel size. Heroes get sheets of 8 columns and 3
rows (standing, walking, striking) with cells of 72 by 60. Everybody else gets one row of 8
frames, cut to the drawing and centred on the body. frames.json lists the number of columns.
Run with --preview FILE [KEY...] for an enlarged overview.
"""

import json
import sys
from math import cos, pi, radians, sin
from pathlib import Path

import numpy as np
from PIL import Image, ImageColor

import draw_heroes as dh
from draw_heroes import CX, FOOT, FORMS, RAMP, Canvas, Pose, arm, curve, disc, form_line, ring, shape, stroke

OUT = Path(__file__).resolve().parents[1] / "assets_custom/cast"
for key, tones in {
    "pale": "7f6a8f b9a3bd e6d6de fff6f2", "brass": "4a2a2c 7c4a34 b57a3c e6b45a ffe9a6", "leaf": "1f4a34 3f8a3e 7fc850 d8f58a",
    "goblin": "1f3b2c 3d6b36 6fa043 aed05a", "plum": "3b1742 6e2a6c a8478c e07cae", "stalk": "8a6f78 c4a99c ecdcc0 fffbe6",
    "wasp": "7a3a18 c8741c f5b52a ffe873", "rust": "4a2430 7e4236 b06a48 d8a070", "drown": "12323f 1f5a62 35908a 7fd0b4",
    "demon": "3d0d26 761a30 b5343a ea6a4a", "ash": "17141f 2c2634 4a404e 786a72", "abyss": "10183c 1c3466 2c62a0 54a8d8",
    "flesh": "33507a 5b8fb0 9accd0 e0fff0", "coral": "7a1f4c c23a63 f2707a ffc0a8", "toxin": "1f6a48 3cc06a 9cf58a f4ffd8",
}.items():
    RAMP[key] = [ImageColor.getrgb("#" + c) for c in tones.split()]


def at_of(hand, a):
    d, n = (sin(a), -cos(a)), (cos(a), sin(a))
    return lambda along, side=0: (hand[0] + d[0] * along + n[0] * side, hand[1] + d[1] * along + n[1] * side)


# ---------------------------------------------------------------- heads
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


def antlers(c, p, form):
    x, y, r = p.x, p.hy, p.head
    for s, dx, light in ((1, 3, -0.12), (-1, -2, 0.1)):
        root = (x + dx, y - r + 1)
        mid, tip = (root[0] + 4 * s, root[1] - 6), (root[0] + 3 * s, root[1] - 13)
        c.put(curve(root, (root[0] + 6 * s, root[1] - 5), tip, 1.1, 0.5) | stroke(mid, (mid[0] + 4 * s, mid[1] - 3), 0.8, 0.5)
              | stroke((root[0] + 4.4 * s, root[1] - 9), (root[0] - 0.4 * s, root[1] - 11), 0.7, 0.5), form["horn"], light=light)


def huntress(c, p, form):
    antlers(c, p, form)
    dh.maiden(c, p, form)
    x, y, r = p.x, p.hy, p.head
    for i in range(5):  # A laurel wreath.
        a = radians(200 + 32 * i)
        q = (x + 0.6 + (r + 0.4) * cos(a), y - 0.4 + (r + 0.2) * sin(a))
        c.put(stroke(q, (q[0] - 1.6, q[1] - 1.8), 0.9, 0.5), "leaf", line=None, light=0.2 - 0.04 * i)
    c.dots([(x + 4, y - r + 1.4)], form["glow"])


def hellmage(c, p, form):
    x, y, r = p.x, p.hy, p.head
    c.put(curve((x + 3, y - 3), (x + r + 6, y - 4), (x + r + 3, y - r - 7), 1.8, 0.5), "ash", light=0.05)
    # The beard is fire, brightest at the mouth.
    locks = [curve((x - 1 + 1.6 * i, y + 2), (x - 1 + 2 * i, y + 6), (x - 3 + 2.4 * i - p.sway * 0.5 + sin(p.phase * 2 + i), y + 9 + (3 - abs(i - 1.5)) * 2), 1.9, 0.5) for i in range(4)]
    c.heat(np.any(locks, axis=0), "flame", (x + 2, y + 2), 13, form_line("flame"))
    c.put(disc(x + 1.4, y + 0.4, r - 0.3, r - 0.8), "demon", light=0.12)
    c.dots([(x + 1, y), (x + 2, y), (x + 5, y), (x + 4, y)], form["glow"])
    c.dots([(x + 2, y - 1), (x + 5, y - 1)], "ffffff")
    band = y - 2.6
    tip = (x - 9 - p.sway, band - 12)
    c.put(curve((x + 0.5, band - 1), (x + 2, band - 13), tip, r, 0.6), form["hat"])
    for k, side in ((4, -1.4), (7, 1), (9.4, -1)):
        c.dots([(x + side + 0.5, band - k), (x + side - 0.5, band - k + 1), (x + side + 0.5, band - k + 2)], "ff9a3c")
    c.put(shape([(x - r - 6, band + 1.6), (x - r, band - 1.4), (x + r, band - 1.4), (x + r + 5, band + 0.6), (x + r, band + 1.6), (x - r, band + 2)]), form["hat"], light=0.12)
    c.put(curve((x - r, band - 1.4), (x + 1, band - 0.2), (x + r + 0.8, band - 1.6), 0.9, 0.9), form["trim"], line=None, light=0.15)
    flame = [curve(tip, (tip[0] - 2, tip[1] - 2), (tip[0] - 1.5 + 2 * s + sin(p.phase * 2), tip[1] - 6 + abs(s)), 1.6, 0.5) for s in (-1, 0, 1)]
    c.heat(np.any(flame, axis=0), "flame", tip, 7, form_line("flame"))
    c.put(curve((x - 3, y - 3), (x - r - 6, y - 4), (x - r - 4, y - r - 7), 2, 0.5), "ash", light=0.25)


# ---------------------------------------------------------------- weapons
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


def spear(c, p, form):
    thrust = (0, 2, 5, 3, 1, 0)[p.step] if p.action == 2 else sin(p.phase)
    x, y = p.x - 4, p.neck + 6 - thrust * 0.6
    c.put(stroke((x - 1, FOOT), (x + 1, y - form["long"]), 0.7), "wood", light=0.1)
    tip = (x + 1, y - form["long"])
    c.put(shape([(tip[0] - 2.4, tip[1]), (tip[0], tip[1] - 6), (tip[0] + 2.4, tip[1]), (tip[0], tip[1] + 2)]), "silver", light=0.1)
    c.put(stroke((tip[0] - 1, tip[1] + 3), (tip[0] - 4 - p.sway, tip[1] + 5), 1.2, 0.5), form["plume"], line=None)
    arm(c, p, form, (x, y), back=True)
    # The tall shield covers the front.
    sx, sy, k = p.x + 5, p.neck + 6, form["wide"]
    c.put(shape([(sx - k, sy - k), (sx, sy - k - 1.6), (sx + k, sy - k), (sx + k, sy + k * 0.5), (sx, sy + k * 1.6), (sx - k, sy + k * 0.5)]), form["trim"], light=0.1)
    c.put(shape([(sx - k + 1.4, sy - k + 1.4), (sx, sy - k), (sx + k - 1.4, sy - k + 1.4), (sx + k - 1.4, sy + k * 0.4), (sx, sy + k * 1.25), (sx - k + 1.4, sy + k * 0.4)]), form["field"], line=None, light=0.05)
    if form.get("lion"):
        c.put(disc(sx, sy, 2.7), "gold", line=form_line("holy"), light=0.1)
        c.dots([(sx - 1, sy), (sx + 1, sy), (sx, sy + 1)], "6b3420")
    else:
        c.put(stroke((sx, sy - 3), (sx, sy + 3), 0.6) | stroke((sx - 2, sy - 0.6), (sx + 2, sy - 0.6), 0.6), form["trim"], line=None, light=0.25)


# ---------------------------------------------------------------- behind the body
def scarf(c, p, form):
    x, y = p.x - 2, p.neck
    for i, light in ((1, -0.12), (0, 0.05)):
        end = (x - 11 - 2 * p.sway + 3 * i, y + 1 + 5 * i + 1.6 * sin(p.phase + i))
        c.put(curve((x, y), (x - 6, y - 3 + 3 * i + sin(p.phase)), end, 1.9, 1), form["scarf"], light=light)


def fur(c, p, form):
    x, y = p.x, p.neck + 2
    for dx in (-6, -3, 0, 3, 5):
        c.put(disc(x + dx, y + abs(dx) * 0.12, 2.3, 1.9), form["fur"], line=INK if dx in (-6, 5) else None, light=0.1 - 0.02 * dx)


INK = dh.INK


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


EXTRA = {"scarf": scarf, "drums": drums, "pack": pack, "jetpack": jetpack}
dh.HEADS |= {"mask": mask_head, "viking": viking, "vampire": vampire, "hardhat": hardhat, "huntress": huntress, "hellmage": hellmage}
dh.WEAPONS |= {"daggers": daggers, "hammer": hammer, "scythe": scythe, "gun": gun, "spear": spear}

# ---------------------------------------------------------------- heroes and soldiers
SLIM = dict(body="tunic", legs="night", boots="black", glove="black")
HERO = {
    "hero0": FORMS["01"] | dict(feather=None, cape=("green", None, 0.55, 0), limb=None, trim="gold"),
    # Nữ thần săn bắn: antlers, laurel, a white dress and a living bow.
    "hero0e": FORMS["02"] | dict(size=2, head="huntress", crest=None, hair="hair", mane=1.5, main="ivory", cloth="leaf", trim="gold", horn="brass",
                                 cape=("green", "gold", 1.0, 0.8), blade="gold", limb="leaf", arrow="toxin", long=13, glow="9cf58a", sleeve="skin", glove="gold",
                                 shoulder=2, guard="leaf", legs="skin", boots="gold", eyes="1f6a48", halo=("ring", "toxin")),
    "hero1": FORMS["11"] | dict(cape=("red", None, 0.72, 0), shoulder=1, long=15, wide=1.4),
    # Thánh kỵ nhật thực: moonlit plate under a black sun, with wings rooted between the shoulders.
    "hero1e": FORMS["13"] | dict(size=2, main="night", guard="silver", cloth="violet", trim="gold", crest="crown", cape=("night", "gold", 1.05, 0.4), blade="moon",
                                 glow="ffc94a", legs="night", boots="gold", glove="gold", halo=("eclipse", "holy"), wings=("feather", "ivory", 21), burn=None, runes=True, long=21, wide=2.2),
    "hero2": FORMS["21"] | dict(cape=None, beard=7),
    # Đại pháp sư hóa ngục: horns through a burning hat, a beard of fire and cracked robes.
    "hero2e": FORMS["23"] | dict(size=2, main="ash", trim="ember", inner="flame", head="hellmage", hat="demon", orb="flame", rod="claw", long=15, glow="ffe57a", shoulder=2, guard="ember",
                                 cape=("demon", "flame", 1.12, 1), halo=None, orbs=3, shaft="bone", sleeve="ash", glove="ember"),
    "hero3": SLIM | dict(size=0, main="night", cloth="violet", trim="silver", head="mask", hood="night", scarf="red", sleeve="night", weapon="daggers", blade="steel", long=9, glow="7ce6ff", behind="scarf"),
    # Tử thần bóng tối.
    "hero3e": SLIM | dict(size=1, main="black", cloth="void", trim="silver", head="mask", hood="void", skull=True, sleeve="void", weapon="daggers", curved=True, blade="dark", long=12, glow="f07cff",
                          shoulder=3, guard="void", cape=("void", "dark", 1.1, 1), wings=("flame", "dark", 19), glove="bone"),
    "hero4": dict(size=1, body="plate", main="blued", cloth="leather", trim="gold", head="viking", helm="steel", hair="hair", sleeve="skin", glove="leather", shoulder=1, guard="leather", fur="stalk",
                  weapon="hammer", blade="steel", long=13, wide=3.6, glow="7ce6ff", legs="leather", boots="leather", cape=("leather", None, 0.7, 0.8)),
    "hero4e": dict(size=2, body="plate", main="silver", cloth="blued", trim="gold", head="viking", helm="gold", hair="white", horn="holy", crest="bolt", beard=11, sleeve="skin", glove="gold", shoulder=3, guard="gold",
                   fur="white", eyes="2c8cff", weapon="hammer", blade="blued", long=16, wide=4.6, glow="ffe58a", sparks=True, legs="blued", boots="gold", cape=("blued", "wisp", 1.1, 0.8), behind="drums"),
    "hero5": dict(size=1, body="robe", main="black", inner="crimson", trim="red", head="vampire", hair="black", collar="red", sleeve="black", glove="pale", weapon="scythe", blade="steel", long=16, wide=11,
                  glow="ff3b4a", cape=("crimson", None, 1.05, 0.4)),
    "hero5e": dict(size=2, body="robe", main="crimson", inner="black", trim="gold", head="vampire", hair="silver", mane=1.3, crown=True, collar="black", sleeve="crimson", glove="pale", weapon="scythe", blade="ember",
                   shaft="black", long=19, wide=14, glow="ffe07a", shoulder=3, guard="black", cape=("black", "red", 1.1, 1), wings=("dragon", "crimson", 25)),
    "hero6": dict(size=0, body="tunic", main="ember", cloth="leather", trim="brass", head="hardhat", helm="gold", sleeve="ivory", glove="leather", legs="leather", boots="black", weapon="gun", blade="ember", long=11,
                  wide=2.2, glow="ffe07a", pack="steel", behind="pack"),
    "hero6e": dict(size=2, body="plate", main="gold", cloth="steel", trim="blued", head="hardhat", visor=True, helm="gold", sleeve="gold", glove="blued", shoulder=1, guard="gold", legs="blued", boots="gold", weapon="gun",
                   blade="blued", long=17, wide=3.6, glow="7ce6ff", behind="jetpack"),
}
# Soldiers wear the blue of the player's banner. Gold stars bring richer dress.
SOLDIER = {
    "ally3": FORMS["01"] | dict(size=-4, hood="teal", main="blued", cloth="leather", trim="steel", feather=None, cape=("teal", None, 0.6, 0), limb=None, long=6, hair="wood"),
    "evo3": FORMS["01"] | dict(size=-3, hood="violet", main="blued", cloth="violet", trim="gold", feather="gold", cape=("violet", "gold", 0.9, 0.4), blade="gold", limb="holy", arrow="holy", long=7, shoulder=1, guard="gold", hair="silver"),
    "ally5": FORMS["11"] | dict(size=-4, main="steel", cloth="blued", crest="none", plume="blued", trim="steel", shoulder=1, cape=None, weapon="spear", field="blued", long=9, wide=3.4),
    "evo5": FORMS["12"] | dict(size=-3, main="gold", cloth="blued", crest="plume", plume="blued", trim="gold", shoulder=2, cape=("blued", "gold", 0.9, 0.2), weapon="spear", field="abyss", lion=True, long=11, wide=4.4, legs="blued"),
}


def canvas(w, h):
    dh.W, dh.H = w, h
    c = Canvas()
    c.px = np.zeros((h, w, 4), np.uint8)
    return c


def person(form, action, step):
    c, p = canvas(72, 60), Pose(form, action, step)
    if form.get("behind") in ("drums", "jetpack"):
        EXTRA[form["behind"]](c, p, form)
    if form.get("wings"):
        dh.wing(c, p, *form["wings"], far=True)
        dh.wing(c, p, *form["wings"])
    if form.get("halo"):
        dh.halo(c, p, *form["halo"])
    if form.get("cape"):
        dh.cape(c, p, *form["cape"])
    if form.get("behind") in ("scarf", "pack"):
        EXTRA[form["behind"]](c, p, form)
    if form.get("quiver"):
        dh.quiver(c, p, form)
    if form["head"] in ("maiden", "huntress"):
        dh.hair(c, p, form)
    dh.orbs(c, p, form, False)
    if form["body"] != "robe":
        dh.legs(c, p, form["legs"], form["boots"])
    dh.torso(c, p, form)
    dh.pauldron(c, p, form)
    if form.get("fur"):
        fur(c, p, form)
    dh.HEADS[form["head"]](c, p, form)
    dh.WEAPONS[form["weapon"]](c, p, form)
    dh.orbs(c, p, form, True)
    return Image.fromarray(c.px, "RGBA")


def hero_sheet(form):
    image = Image.new("RGBA", (72 * 8, 60 * 3))
    for row, count in enumerate(dh.COUNTS):
        for n in range(count):
            image.paste(person(form, row, n), (n * 72, row * 60))
    return image


# One row, cut so that the body stays in the middle and the feet at the bottom.
def strip(frames, middle):
    boxes = [f.getbbox() for f in frames]
    half = max(max(middle - b[0], b[2] - middle) for b in boxes)
    top, low = min(b[1] for b in boxes), max(b[3] for b in boxes)
    image = Image.new("RGBA", (2 * half * len(frames), low - top))
    for i, f in enumerate(frames):
        image.paste(f.crop((middle - half, top, middle + half, low)), (2 * half * i, 0))
    return image


# ---------------------------------------------------------------- cannons
def cannon(gold):
    def draw(n):
        c = canvas(72, 60)
        t = 2 * pi * n / 8
        x, y, jolt = 34, 46, (n % 4 == 1) * 1
        tube, trim = ("ember", "gold") if gold else ("blued", "steel")
        c.put(stroke((x - 4, y + 2), (x - 15, y + 5), 1.2), "wood")
        if gold:  # A dragon's head and mane at the muzzle.
            for i in range(3):
                c.put(curve((x + 4 - 3 * i, y - 7 - jolt), (x - 1 - 3 * i, y - 13), (x - 6 - 3 * i, y - 13 + i + sin(t + i)), 1.8, 0.5), "flame", line=form_line("flame"), light=0.05)
        c.put(stroke((x - 9, y - 2 - jolt), (x + 9, y - 7 - jolt), 4.2, 3.4), tube, light=0.08)
        c.put(disc(x - 11, y - 1.4 - jolt, 1.8), trim, light=0.1)
        for k in (-5, 2):
            c.put(stroke((x + k, y - 7.4 - 0.28 * k - jolt), (x + k + 1.4, y + 1 - 0.28 * k - jolt), 0.8), trim, line=None, light=0.15)
        if gold:
            hx, hy = x + 12, y - 9 - jolt
            c.put(shape([(hx - 5, hy - 4), (hx + 1, hy - 5), (hx + 8, hy - 2), (hx + 8, hy), (hx + 1, hy + 1), (hx + 7, hy + 4), (hx - 1, hy + 6), (hx - 5, hy + 4)]), tube, light=0.12)
            c.put(disc(hx + 3, hy + 1.6, 1.8, 1.2), "flame", line=None, light=0.25)
            c.dots([(hx, hy - 2), (hx + 1, hy - 2)], "fff3b0")
            c.dots([(hx + 7, hy + 1), (hx + 4, hy)], "fff8e2")
            c.put(curve((hx - 2, hy - 4), (hx - 4, hy - 9), (hx - 9, hy - 9), 1.3, 0.5), "gold", light=0.1)
        else:
            c.put(stroke((x + 10, y - 11 - jolt), (x + 11.6, y - 3.4 - jolt), 1.2), trim, light=0.1)
            c.put(disc(x + 12, y - 7.4 - jolt, 1.2, 2), "black", line=None, light=-0.3)
        c.put(disc(x - 1, y + 2, 6), "wood", light=0.05)
        c.put(disc(x - 1, y + 2, 3.6), "leather", line=None, light=-0.25)
        for i in range(3):
            a = t / 2 + pi * i / 3
            c.put(stroke((x - 1 - 5 * cos(a), y + 2 - 5 * sin(a)), (x - 1 + 5 * cos(a), y + 2 + 5 * sin(a)), 0.5), "wood", line=None, light=0.2)
        c.put(disc(x - 1, y + 2, 1.6), trim, light=0.2)
        return Image.fromarray(c.px, "RGBA")

    return draw


# ---------------------------------------------------------------- foes, 60 by 56, feet at 50
class Step:
    def __init__(self, n, w=60, h=56, foot=50):
        self.c = canvas(w, h)
        self.n, self.t = n, 2 * pi * n / 8
        self.x, self.y = w // 2, foot
        self.s = sin(self.t)
        self.bob = abs(sin(self.t)) * 1.4

    def leg(self, side, hip, ramp, boot, wide=2.0, reach=3.6, toe=3):
        far = side > 0
        x, swing = self.x + 2.6 * side, reach * self.s * side
        lift = 2.4 * max(0, cos(self.t) * side)
        foot = (x + swing, self.y - lift)
        self.c.put(curve((x, hip), ((x + foot[0]) / 2 + 1, (hip + foot[1]) / 2), (foot[0], foot[1] - 2), wide, wide * 0.8), ramp, light=-0.18 * far)
        fx, fy = foot
        self.c.put(shape([(fx - 2, fy - 3), (fx + 1, fy - 3), (fx + toe, fy - 1), (fx + toe, fy), (fx - 2, fy)]), boot, light=-0.12 * far)

    def limb(self, a, b, c, ramp, wide=1.8, light=0.0, fist=None, size=2.0):
        self.c.put(curve(a, b, c, wide, wide * 0.8), ramp, light=light)
        self.c.put(disc(*c, size), fist or ramp, light=light + 0.05)

    def image(self):
        return Image.fromarray(self.c.px, "RGBA")


def goblin(n):  # A pot-bellied brute with a spiked club.
    k = Step(n)
    c, x, y = k.c, k.x, k.y - k.bob
    k.limb((x + 5, y - 17), (x + 10, y - 14), (x + 10 + k.s, y - 9), "goblin", light=-0.2)
    k.leg(1, y - 8, "goblin", "leather")
    k.leg(-1, y - 8, "goblin", "leather")
    c.put(disc(x, y - 13, 7.4, 6.8), "goblin")
    c.put(disc(x + 2, y - 12, 4.4, 4.4), "goblin", line=None, light=0.25)
    c.put(shape([(x - 7, y - 9), (x + 7, y - 9), (x + 5, y - 4), (x + 1, y - 6), (x - 2, y - 3), (x - 5, y - 6)]), "leather")
    c.put(stroke((x - 6, y - 9), (x + 6, y - 9), 0.7), "brass", light=0.1)
    c.put(stroke((x - 5, y - 19), (x + 6, y - 10), 0.8), "leather", light=0.1)
    hx, hy = x + 2, y - 23
    for s, light in ((1, -0.15), (-1, 0.1)):
        c.put(shape([(hx + 3 * s, hy - 2), (hx + 12 * s, hy - 5 + k.s), (hx + 4 * s, hy + 3)]), "goblin", light=light)
    c.put(disc(hx, hy, 6, 5.2), "goblin", light=0.05)
    c.put(shape([(hx - 5, hy - 2), (hx - 3, hy - 6), (hx + 4, hy - 6), (hx + 6, hy - 2), (hx + 1, hy - 3)]), "rust", light=0.05)
    c.dots([(hx + 1, hy), (hx + 2, hy), (hx + 5, hy)], "ffe45c")
    c.dots([(hx + 2, hy + 1), (hx + 5, hy + 1)], "d8323f")
    c.put(stroke((hx, hy + 3), (hx + 5, hy + 3), 0.5), "black", line=None)
    c.dots([(hx + 1, hy + 2), (hx + 4, hy + 2), (hx + 1, hy + 1), (hx + 4, hy + 1)][:2], "fff8e2")
    hand = (x - 7 - k.s, y - 10)
    a = radians(-28 + 8 * k.s)
    at = at_of(hand, a)
    c.put(stroke(at(-2), at(9), 1, 1.8) | stroke(at(9), at(16), 2.4, 3), "wood", light=0.08)
    for q in (at(10, -3), at(14, -3.6), at(15, 3), at(11, 3), at(18, 0)):
        c.put(disc(*q, 0.9), "steel", light=0.3)
    k.limb((x - 5, y - 18), (x - 10, y - 15), hand, "goblin", light=0.1)
    return k.image()


def hornet(n):
    k = Step(n)
    c, x, y = k.c, k.x, k.y - 17 + 2 * k.s
    up = n % 2
    for far in (1, 0):
        r = (x + 1 - 2 * far, y - 5)
        tips = ((-9, -13), (-15, -7)) if up else ((-14, -5), (-15, 1))
        for i, (dx, dy) in enumerate(tips):
            c.put(curve(r, (r[0] + dx * 0.6 + 2, r[1] + dy * 0.9 - 1), (r[0] + dx + 5 * far, r[1] + dy), 1, 2.4 - 0.5 * i), "silver", line="4b5a94", light=0.18 - 0.2 * far)
    c.put(curve((x - 3, y), (x - 11, y + 1), (x - 11, y + 9), 4.4, 1.4), "wasp")
    body = c.px.copy()
    for q in ((-7, 0), (-10, 4)):
        band = curve((x + q[0] - 2, y + q[1] - 5), (x + q[0], y + q[1]), (x + q[0] + 3, y + q[1] + 5), 0.8, 0.8)
        band &= (body[..., 0] > 120) & (body[..., 2] < 120)
        c.put(band, "black", line=None, light=-0.1)
    c.put(shape([(x - 12, y + 9), (x - 9, y + 9), (x - 9 + k.s, y + 14)]), "silver", light=0.1)
    c.put(disc(x + 1, y - 1, 4.6, 4.2), "rust", light=-0.05)
    c.put(disc(x + 1, y - 3, 3, 1.6), "wasp", line=None, light=0.2)
    for i in range(3):
        c.put(curve((x - 1 + 2 * i, y + 3), (x + 2 * i, y + 6), (x - 3 + 2 * i - k.s, y + 8), 0.6, 0.5), "black", line=None, light=0.1)
    c.put(disc(x + 7, y - 1, 4.2, 4), "wasp", light=0.05)
    c.put(disc(x + 8.6, y - 2, 2, 2.4), "red", light=0.1)
    c.dots([(x + 8, y - 3)], "ffffff")
    c.put(curve((x + 9, y + 2), (x + 12, y + 2), (x + 11, y + 5), 0.9, 0.5), "black", light=0.1)
    c.put(curve((x + 8, y - 5), (x + 11, y - 9), (x + 14, y - 8 + k.s), 0.5, 0.5), "black", line=None, light=0.1)
    return k.image()


def mushroom(n):  # A toadstool shaman with a spore staff.
    k = Step(n)
    c, x, y = k.c, k.x, k.y - k.bob
    k.leg(1, y - 5, "stalk", "leather", 1.6, 2.4, 2)
    k.leg(-1, y - 5, "stalk", "leather", 1.6, 2.4, 2)
    c.put(shape([(x - 4, y - 18), (x + 4, y - 18), (x + 6, y - 6), (x + 3, y - 3), (x - 4, y - 3), (x - 6, y - 6)]), "stalk")
    c.put(shape([(x - 5, y - 9), (x + 6, y - 9), (x + 5, y - 3), (x + 2, y - 5), (x, y - 2), (x - 3, y - 5), (x - 5, y - 3)]), "leaf", light=-0.05)
    c.dots([(x + 1, y - 14), (x + 1, y - 13), (x + 4, y - 14), (x + 4, y - 13)], "2a2140")
    c.dots([(x + 1, y - 15), (x + 4, y - 15)], "9cf58a")
    c.dots([(x + 2, y - 11), (x + 3, y - 11)], "8a6f78")
    c.put(shape([(x - 14, y - 17), (x - 12, y - 23), (x - 6, y - 28), (x + 1, y - 30), (x + 8, y - 27), (x + 13, y - 22), (x + 14, y - 17), (x + 7, y - 15.6), (x - 7, y - 15.6)]), "plum")
    c.put(stroke((x - 11, y - 16.4), (x + 11, y - 16.4), 0.6), "stalk", line=None, light=0.1)
    for dx, dy, r in ((-7, -22, 2), (1, -26, 2.2), (8, -21, 1.8), (1, -20, 1.2)):
        c.put(disc(x + dx, y + dy, r, r * 0.8), "stalk", line=None, light=0.25)
    hand = (x + 9, y - 9)
    c.put(curve((x + 10, k.y), (x + 9, y - 12), (x + 11, y - 24), 0.9, 0.8), "wood", light=0.05)
    c.put(curve((x + 11, y - 23), (x + 17, y - 23), (x + 16, y - 29), 1, 0.5), "wood", light=0.05)
    c.put(disc(x + 12, y - 28, 2.8 + 0.5 * k.s), "toxin", line="1a4a34", light=0.15)
    c.dots([(x + 11, y - 29)], "ffffff")
    for i in range(3):
        q = (n / 8 + i / 3) % 1
        c.dots([(x + 8 + 5 * i, y - 30 - 8 * q)], "9cf58a")
    k.limb((x + 4, y - 12), (x + 7, y - 9), hand, "stalk", 1.3, size=1.5)
    k.limb((x - 5, y - 12), (x - 8, y - 9), (x - 7 - k.s, y - 6), "stalk", 1.3, 0.05, size=1.5)
    return k.image()


def skull(c, x, y, r, glow, ramp="bone"):
    c.put(disc(x, y, r, r * 0.92), ramp, light=0.08, soft=0.8)
    c.put(shape([(x - r * 0.1, y + r * 0.5), (x + r * 0.9, y + r * 0.5), (x + r * 0.75, y + r * 1.25), (x, y + r * 1.25)]), ramp, light=0)
    for dx in (0.15, 0.78):
        c.put(disc(x + dx * r, y + 0.1 * r, max(1.1, r * 0.25), max(1.2, r * 0.3)), "black", line=None, light=-0.4)
        c.dots([(x + dx * r, y + 0.1 * r)], glow)
    c.dots([(x + r * 0.5, y + r * 0.6)] + [(x + r * k, y + r) for k in (0.1, 0.4, 0.7)], "3a2a4a")


def soldier(n):  # A drowned legionary: bones, a barnacled shield and a notched blade.
    k = Step(n)
    c, x, y = k.c, k.x, k.y - k.bob
    c.put(curve((x - 3, y - 21), (x - 10, y - 16), (x - 11 - 1.5 * k.s, y - 5), 2.8, 1), "drown", light=-0.1)
    k.leg(1, y - 9, "bone", "drown", 1.2)
    k.leg(-1, y - 9, "bone", "drown", 1.2)
    c.put(shape([(x - 4, y - 20), (x + 4, y - 20), (x + 3, y - 10), (x - 3, y - 10)]), "black", light=0.05)
    for i in range(3):
        c.put(curve((x - 4, y - 19 + 3 * i), (x, y - 17.4 + 3 * i), (x + 4, y - 19 + 3 * i), 0.6, 0.6), "bone", line=None, light=0.15 - 0.06 * i)
    c.put(shape([(x - 5, y - 11), (x + 5, y - 11), (x + 6, y - 5), (x + 2, y - 7), (x, y - 4), (x - 3, y - 7), (x - 6, y - 4)]), "drown")
    c.put(stroke((x - 4, y - 11), (x + 4, y - 11), 0.7), "brass", light=0.05)
    skull(c, x + 1, y - 26, 5.2, "7ce6ff")
    c.put(shape([(x - 6, y - 26), (x - 5, y - 31), (x, y - 33), (x + 5, y - 31), (x + 7, y - 27), (x + 1, y - 28.6)]), "brass", light=0.05)
    c.put(curve((x + 1, y - 33), (x - 4, y - 38), (x - 10 - k.s, y - 31), 1.8, 0.6), "drown", light=0.1)
    hand = (x + 9 + k.s, y - 13)
    at = at_of(hand, radians(35 + 6 * k.s))
    c.put(shape([at(1, -1.4), at(13, -1.6), at(16, 0.6), at(12, 1.6), at(9, 0.8), at(7, 1.7), at(1, 1.4)]), "steel", light=0.12)
    c.put(stroke(at(0.6, -2.6), at(0.6, 2.6), 0.7), "brass")
    k.limb((x + 4, y - 19), (x + 8, y - 17), hand, "bone", 1, size=1.4)
    k.limb((x - 4, y - 19), (x - 8, y - 16), (x - 6, y - 12), "bone", 1, size=1.2)
    c.put(disc(x - 5 - 0.6 * k.s, y - 12, 5.6), "brass", light=-0.05)
    c.put(disc(x - 5 - 0.6 * k.s, y - 12, 4.2), "drown", line=None, light=0.08)
    c.put(disc(x - 5 - 0.6 * k.s, y - 12, 1.5), "brass", light=0.2)
    return k.image()


def wraith(n):  # A fast ghost with a trailing shroud.
    k = Step(n)
    c, x, y = k.c, k.x, k.y - 8 + 1.6 * k.s
    tails = [curve((x - 2, y - 12), (x - 8 - 2 * i, y - 3 + 2 * i), (x - 17 + 4 * i - 2 * sin(k.t + i), y + 5 - 2 * i + 2 * sin(k.t + 1.7 * i)), 4 - 0.5 * i, 0.5) for i in range(4)]
    c.heat(np.any(tails, axis=0), "wisp", (x + 3, y - 14), 26, "152a70")
    c.put(curve((x - 1, y - 14), (x + 5, y - 9), (x + 11 + k.s, y - 11), 1.7, 1), "wisp", line="152a70", light=-0.1)
    c.put(shape([(x - 6, y - 20), (x + 5, y - 20), (x + 7, y - 9), (x + 3, y - 4), (x - 2, y - 7), (x - 6, y - 2), (x - 9, y - 9)]), "abyss", light=0.05)
    c.put(curve((x + 1, y - 28), (x - 8, y - 29), (x - 11 - k.s, y - 20), 3, 0.7), "abyss", light=0.05)
    c.put(disc(x + 1, y - 22, 6.6, 6.2), "abyss", light=0.08)
    c.put(disc(x + 3, y - 21, 4, 4.2), "black", line=None, light=-0.3)
    c.dots([(x + 2, y - 22), (x + 2, y - 21), (x + 5, y - 22), (x + 5, y - 21)], "f0ffff")
    c.dots([(x + 1, y - 22), (x + 6, y - 22)], "3c9cf0")
    c.put(disc(x + 4, y - 18, 1.2, 1.4), "wisp", line=None, light=0.2)
    hand = (x + 12, y - 15 + 2 * sin(k.t + 1))
    c.put(curve((x - 1, y - 16), (x + 5, y - 11), hand, 2, 1), "wisp", line="152a70", light=0.1)
    for i in (-1, 0, 1):
        c.put(stroke(hand, (hand[0] + 4, hand[1] + 2 * i - 0.5), 0.7, 0.5), "wisp", line="152a70", light=0.35)
    return k.image()


def priest(n):  # An abyssal priest with an anglerfish lantern.
    k = Step(n)
    c, x, y = k.c, k.x, k.y - 0.5 * k.bob
    w = 1.4 * k.s
    c.put(shape([(x - 4, y - 21), (x + 4, y - 21), (x + 7, y - 9), (x + 9 + w, k.y), (x - 9 + w, k.y), (x - 7, y - 9)]), "plum", light=-0.1)
    c.put(shape([(x, y - 19), (x + 4, y - 19), (x + 5 + w, k.y - 1), (x - 1 + w, k.y - 1)]), "drown", line=None, light=0.05)
    c.put(stroke((x - 8 + w, k.y - 1), (x + 8 + w, k.y - 1), 0.9), "gold", line=None, light=0.05)
    c.put(shape([(x - 8, y - 17), (x - 3, y - 22), (x + 4, y - 22), (x + 8, y - 17), (x + 2, y - 15), (x - 3, y - 15)]), "plum", light=0.1)
    c.put(disc(x + 1, y - 25, 4.8, 4.8), "flesh")
    for i in range(3):  # Barbels instead of a beard.
        c.put(curve((x + 2 + 1.6 * i, y - 22), (x + 2 + 1.8 * i, y - 19), (x + 1 + 2 * i + sin(k.t + i), y - 15), 0.9, 0.5), "flesh", light=0.05)
    c.dots([(x + 2, y - 26), (x + 2, y - 25), (x + 5, y - 26), (x + 5, y - 25)], "ffe45c")
    c.put(shape([(x - 5, y - 27), (x - 7, y - 33), (x + 1, y - 41), (x + 7, y - 33), (x + 6, y - 27), (x + 1, y - 28.4)]), "plum", light=0.08)
    c.put(shape([(x + 1, y - 29), (x - 1, y - 33), (x + 1.4, y - 38), (x + 4, y - 33)]), "gold", line=None, light=0.05)
    c.dots([(x + 1, y - 33), (x + 2, y - 33), (x + 1, y - 34), (x + 2, y - 34)], "7ce6ff")
    hand = (x + 9, y - 14)
    c.put(stroke((x + 9, k.y), (x + 9, y - 28), 0.8), "brass", light=0.05)
    end = (x + 17, y - 25 + k.s)
    c.put(curve((x + 9, y - 27), (x + 14, y - 36), end, 0.9, 0.5), "brass", light=0.1)
    c.put(disc(end[0], end[1] + 2, 3), "wisp", line="152a70", light=0.15)
    c.dots([(end[0] - 1, end[1] + 1)], "ffffff")
    k.limb((x + 4, y - 19), (x + 8, y - 13), hand, "plum", 1.8, 0.05, "flesh", 1.5)
    return k.image()


def brute(n):  # A demon of cooling lava.
    k = Step(n)
    c, x, y = k.c, k.x, k.y - k.bob
    c.put(curve((x - 4, y - 8), (x - 13, y - 5), (x - 14 - k.s, y - 13), 1.6, 0.7), "demon", light=-0.1)
    c.put(shape([(x - 17 - k.s, y - 12), (x - 14 - k.s, y - 18), (x - 11 - k.s, y - 13)]), "ember")
    k.limb((x + 6, y - 24), (x + 13, y - 20), (x + 12 - 2 * k.s, y - 11), "demon", 2.4, -0.2, "ash", 3.2)
    k.leg(1, y - 11, "demon", "ash", 2.6, 4, 4)
    k.leg(-1, y - 11, "demon", "ash", 2.6, 4, 4)
    c.put(shape([(x - 9, y - 27), (x + 8, y - 27), (x + 9, y - 20), (x + 5, y - 10), (x - 5, y - 10), (x - 9, y - 20)]), "demon")
    c.put(shape([(x - 5, y - 12), (x + 5, y - 12), (x + 4, y - 5), (x, y - 7), (x - 4, y - 5)]), "ash", light=0.05)
    cracks = stroke((x + 1, y - 25), (x + 3, y - 20), 0.5) | stroke((x + 3, y - 20), (x, y - 16), 0.5) | stroke((x + 3, y - 20), (x + 6, y - 18), 0.5) | stroke((x - 5, y - 23), (x - 3, y - 19), 0.5)
    c.put(cracks, "flame", line=None, light=0.25)
    hx, hy = x + 4, y - 30
    c.put(curve((hx + 2, hy - 3), (hx + 8, hy - 4), (hx + 9, hy - 11), 1.7, 0.5), "bone", light=-0.15)
    c.put(disc(hx, hy, 5, 4.8), "demon", light=0.08)
    c.put(shape([(hx, hy + 1), (hx + 6, hy + 1), (hx + 5, hy + 5), (hx + 1, hy + 5)]), "ash", light=0.05)
    c.dots([(hx + 1, hy), (hx + 2, hy), (hx + 5, hy)], "ffe57a")
    c.dots([(hx + 1, hy + 2), (hx + 5, hy + 2), (hx + 1, hy + 1), (hx + 5, hy + 1)], "fff8e2")
    c.put(curve((hx - 2, hy - 3), (hx - 9, hy - 4), (hx - 9, hy - 12), 1.9, 0.5), "bone", light=0.05)
    for s in (0, 1):
        c.put(disc(x - 8 + 16 * s, y - 25, 3.4, 3), "ash", light=0.1 - 0.15 * s)
    k.limb((x - 8, y - 24), (x - 15, y - 19), (x - 11 + 2 * k.s, y - 10), "demon", 2.6, 0.08, "ash", 3.6)
    c.dots([(x - 12 + 2 * k.s, y - 11), (x - 10 + 2 * k.s, y - 9)], "ff9a3c")
    return k.image()


def hound(n):  # A hell hound at full gallop.
    k = Step(n)
    c, x, t = k.c, k.x, k.t
    y = k.y - 2 * max(0, sin(t))
    pitch = 1.4 * cos(t)
    tail = [curve((x - 10, y - 13 - pitch), (x - 16, y - 16 + i), (x - 19 + i - k.s, y - 22 + 4 * i), 1.8, 0.5) for i in range(3)]
    c.heat(np.any(tail, axis=0), "flame", (x - 10, y - 13), 13, form_line("flame"))
    for far in (1, 0):
        for bx, phase in ((-8, 0.0), (6, pi * 0.9)):
            a = t + phase + 0.5 * far
            foot = (x + bx + 2 * far + 6 * cos(a), k.y - 3.4 * max(0, sin(a)))
            hip = (x + bx + 2 * far, y - 9 + (pitch if bx > 0 else -pitch))
            knee = ((hip[0] + foot[0]) / 2 + (2 if bx < 0 else -1.4), (hip[1] + foot[1]) / 2)
            c.put(curve(hip, knee, (foot[0], foot[1] - 1), 2.1, 1.1), "ash", light=0.05 - 0.2 * far)
            c.put(stroke((foot[0] - 0.6, foot[1] - 0.6), (foot[0] + 1.6, foot[1] - 0.6), 0.9), "ember", light=-0.15 * far)
    c.put(curve((x - 9, y - 12 - pitch), (x - 1, y - 9), (x + 7, y - 13 + pitch), 3.6, 5), "ash", light=0.08)
    ribs = np.any([stroke((x - 3 + 3 * i, y - 14), (x - 4 + 3 * i, y - 9), 0.5) for i in range(3)], axis=0)
    c.put(ribs, "flame", line=None, light=-0.05)
    hx, hy = x + 13, y - 18 + pitch
    mane = [curve((hx - 4 - 2 * i, hy + 3 + i), (hx - 8 - 2 * i, hy - 3 + i), (hx - 9 - 3 * i - k.s, hy - 9 + 3 * i + sin(t * 2 + i)), 2.6, 0.5) for i in range(4)]
    c.heat(np.any(mane, axis=0), "flame", (hx - 5, hy + 3), 14, form_line("flame"))
    c.put(disc(hx, hy, 4.4, 4), "ash", light=0.1)
    c.put(shape([(hx + 1, hy - 2), (hx + 9, hy), (hx + 9, hy + 2), (hx + 2, hy + 2)]), "ash", light=0.12)
    c.put(shape([(hx + 1, hy + 3), (hx + 7, hy + 4), (hx + 6, hy + 6), (hx, hy + 5)]), "ash", light=-0.05)
    c.dots([(hx + 3, hy + 3), (hx + 5, hy + 3), (hx + 7, hy + 3)], "fff8e2")
    c.dots([(hx + 4, hy + 3), (hx + 6, hy + 3)], "ff9a3c")
    c.dots([(hx + 2, hy - 1), (hx + 3, hy - 1)], "ffe57a")
    c.put(shape([(hx - 3, hy - 3), (hx - 3, hy - 9), (hx + 1, hy - 4)]), "ash", light=0.1)
    return k.image()


def cultist(n):  # A goat-skulled warlock that floats over embers and juggles fire.
    k = Step(n)
    c, x, y = k.c, k.x, k.y - 4 + 1.4 * k.s
    hem = [(x - 9 + 3 * i - k.s, y + (3 if i % 2 else 0) + sin(k.t + i)) for i in range(7)]
    c.put(shape([(x + 4, y - 22), (x - 4, y - 22), (x - 7, y - 10), *hem, (x + 7, y - 10)]), "ash", light=-0.02)
    c.put(shape([(x + 1, y - 20), (x + 4, y - 20), (x + 6, y - 3), (x + 2, y - 1)]), "crimson", line=None, light=0.05)
    c.put(stroke((x - 5, y - 12), (x + 6, y - 12), 0.8), "gold", light=0.05)
    c.put(shape([(x - 8, y - 17), (x - 4, y - 23), (x + 4, y - 23), (x + 8, y - 17), (x, y - 15.6)]), "crimson", light=0.05)
    hx, hy = x + 1, y - 27
    c.put(curve((hx + 2, hy - 2), (hx + 11, hy - 5), (hx + 8, hy - 14), 1.6, 0.5), "ash", light=0.05)
    c.put(disc(hx - 0.6, hy, 5.6, 5.4), "crimson", light=-0.05)
    c.put(shape([(hx - 2, hy - 3), (hx + 5, hy - 3), (hx + 6, hy), (hx + 4, hy + 6), (hx + 2, hy + 6), (hx - 1, hy + 1)]), "bone", light=0.1)
    c.dots([(hx, hy - 1), (hx + 1, hy - 1), (hx + 4, hy - 1), (hx + 5, hy - 1)], "17162b")
    c.dots([(hx + 1, hy - 1), (hx + 4, hy - 1)], "ff5a3c")
    c.dots([(hx + 2, hy + 4), (hx + 4, hy + 4)], "3a2a4a")
    c.put(curve((hx - 2, hy - 3), (hx - 11, hy - 5), (hx - 9, hy - 15), 1.8, 0.5), "ash", light=0.25)
    for s in (1, -1):
        hand = (x + 10 * s + 1, y - 16 + 1.5 * sin(k.t + s))
        k.limb((x + 5 * s, y - 20), (x + 8 * s, y - 14), hand, "crimson", 1.7, -0.08 * s, "bone", 1.4)
        q = (hand[0], hand[1] - 4)
        fire = disc(*q, 2.4) | stroke(q, (q[0] + sin(k.t * 2 + s), q[1] - 5 - k.s * s), 1.8, 0.5)
        c.heat(fire, "flame", (q[0], q[1] + 1), 7, form_line("flame"))
    return k.image()


# ---------------------------------------------------------------- bosses, 132 by 116, feet at 108
def ash_lord(cast):
    def draw(n):
        k = Step(n, 132, 116, 108)
        c, x, t = k.c, k.x, k.t
        rise = (0, 1, 2, 3, 3, 2, 1, 0)[n] if cast else 0
        y = k.y - 1.2 * (1 - cos(2 * t)) * (not cast)
        sway = 3 * sin(t)
        # Torn cape, burning along the hem.
        hem = [(x - 34 + 7 * i - sway, k.y - 6 - (6 if i % 2 else 0) + 2 * sin(t + i)) for i in range(8)]
        cape = shape([(x + 12, y - 68), (x - 14, y - 68), (x - 26 - sway * 0.6, y - 34), *hem])
        fire = np.any([stroke(q, (q[0] - 2 + 2 * sin(t * 2 + i), q[1] - 9 - 3 * (i % 2)), 2.6, 0.6) for i, q in enumerate(hem)], axis=0)
        c.put(cape, "crimson", light=-0.08)
        for i in range(3):
            c.put(stroke((x - 10 + 5 * i, y - 60), (x - 26 + 13 * i - sway, k.y - 14), 0.8) & cape, "crimson", line=None, light=-0.35)
        c.heat(fire, "flame", (x - 10, k.y - 2), 34, form_line("flame"))
        # Far arm.
        far = (x + 25, y - 34 - 7 * rise)
        c.put(curve((x + 15, y - 60), (x + 28, y - 52), far, 5.4, 4.6), "ash", light=-0.15)
        c.put(disc(*far, 5.4), "black", light=0.15)
        if cast:
            q = (far[0] + 3, far[1] - 10)
            ball = disc(*q, 5 + rise) | stroke(q, (q[0] + 2 * sin(2 * t), q[1] - 14 - 2 * rise), 4 + rise, 0.6)
            c.heat(ball, "flame", (q[0], q[1] + 2), 15 + 2 * rise, form_line("flame"))
        for s in (1, -1):  # Legs with molten knees.
            step = 5 * sin(t) * s * (not cast)
            lift = 3.4 * max(0, cos(t) * s) * (not cast)
            foot = (x + 8 * s + step, k.y - lift)
            c.put(curve((x + 7 * s, y - 32), (x + 9 * s + step * 0.5 + 2, y - 19), (foot[0], foot[1] - 6), 6.2, 5), "ash", light=-0.12 * s)
            c.put(disc(x + 9 * s + step * 0.5 + 2, y - 19, 4.4), "black", light=0.2 - 0.1 * s)
            c.dots([(x + 9 * s + step * 0.5 + d, y - 19) for d in (1, 2, 3, 4)], "ff9a3c")
            c.put(shape([(foot[0] - 6, foot[1] - 9), (foot[0] + 4, foot[1] - 9), (foot[0] + 11, foot[1] - 2), (foot[0] + 11, foot[1]), (foot[0] - 6, foot[1])]), "black", light=0.15 - 0.1 * s)
            c.put(stroke((foot[0] - 5, foot[1] - 1), (foot[0] + 9, foot[1] - 1), 0.6), "brass", line=None, light=0.05)
        c.put(shape([(x - 13, y - 38), (x + 13, y - 38), (x + 17, y - 23), (x + 6, y - 27), (x + 1, y - 17), (x - 5, y - 27), (x - 17, y - 22)]), "black", light=0.1)
        c.put(shape([(x - 4, y - 37), (x + 7, y - 37), (x + 5, y - 15), (x + 1, y - 10), (x - 2, y - 15)]), "red", light=-0.05)
        # Breastplate with an ember heart.
        c.put(shape([(x - 19, y - 68), (x + 18, y - 68), (x + 20, y - 57), (x + 12, y - 38), (x - 12, y - 38), (x - 20, y - 57)]), "ash", light=0.06)
        c.put(shape([(x - 2, y - 66), (x + 16, y - 66), (x + 17, y - 57), (x + 10, y - 45), (x + 3, y - 47)]), "ash", line=None, light=0.2)
        glow = disc(x + 3, y - 54, 5.4)
        cracks = np.any([stroke((x + 3, y - 54), (x + 3 + a, y - 54 + b), 1.1, 0.5) for a, b in ((-13, -7), (12, -8), (-11, 9), (8, 11), (0, -12), (0, 14))], axis=0)
        c.heat(cracks | glow, "flame", (x + 3, y - 54), 15 + 2 * sin(2 * t), None)
        c.put(stroke((x - 12, y - 38), (x + 12, y - 38), 1.6), "brass", light=0.1)
        c.put(disc(x + 2, y - 38, 3.2), "gold", light=0.1)
        # Pauldrons with spikes.
        for s in (1, -1):
            px, py = x + 20 * s, y - 65
            for i in range(3):
                c.put(curve((px + (2 + 2 * i) * s, py - 5 + 3 * i), (px + (7 + 3 * i) * s, py - 11 + 5 * i), (px + (8 + 5 * i) * s, py - 19 + 8 * i), 2.4, 0.5), "bone", light=0.05 - 0.12 * s)
            c.put(disc(px, py, 10, 8.4), "black", light=0.2 - 0.12 * s)
            c.put(curve((px - 9, py + 4), (px, py + 8), (px + 9, py + 4), 1.2, 1.2), "brass", light=0.12 - 0.1 * s)
            c.dots([(px - 2, py - 1), (px - 1, py), (px, py + 1), (px + 1, py), (px + 2, py - 1)], "ff9a3c")
        # Helm: four horns and a burning crown.
        hx, hy = x + 4, y - 79
        blaze = np.any([curve((hx - 7 + 3.4 * i, hy - 5), (hx - 9 + 3.4 * i, hy - 14), (hx - 13 + 4.4 * i + 2 * sin(2 * t + i), hy - 21 - 5 * sin(pi * i / 4) + 2 * sin(3 * t + 2 * i)), 3.4, 0.6) for i in range(5)], axis=0)
        c.heat(blaze, "flame", (hx, hy - 4), 25, form_line("flame"))
        for s in (1, -1):
            c.put(curve((hx + 6 * s, hy - 4), (hx + 20 * s, hy - 7), (hx + 18 * s, hy - 24), 3.2, 0.6), "bone", light=0.05 - 0.14 * s)
            c.put(curve((hx + 7 * s, hy + 1), (hx + 17 * s, hy + 2), (hx + 19 * s, hy - 7), 2.2, 0.5), "bone", light=-0.05 - 0.1 * s)
        c.put(shape([(hx - 9, hy - 6), (hx - 3, hy - 11), (hx + 5, hy - 11), (hx + 10, hy - 5), (hx + 10, hy + 4), (hx + 4, hy + 11), (hx - 3, hy + 9), (hx - 9, hy + 3)]), "ash", light=0.12)
        c.put(shape([(hx - 1, hy - 2), (hx + 10, hy - 2), (hx + 10, hy + 2), (hx + 5, hy + 3), (hx + 5, hy + 9), (hx + 3, hy + 9), (hx + 3, hy + 3), (hx - 1, hy + 1)]), "black", line=None, light=-0.4)
        c.put(stroke((hx, hy - 0.4), (hx + 3, hy + 0.8), 0.9) | stroke((hx + 9, hy - 0.4), (hx + 6, hy + 0.8), 0.9), "flame", line=None, light=0.35)
        c.put(curve((hx - 8, hy - 3), (hx + 3, hy - 6), (hx + 10, hy - 4), 1.1, 1.1), "gold", light=0.1)
        # The great axe.
        a = radians(-16 - 9 * rise + (3 * sin(t) if not cast else 0))
        hand = (x - 26 + 1.4 * sin(t), y - 38 - 6 * rise)
        at = at_of(hand, a)
        c.put(stroke(at(-24), at(44), 1.7), "wood", light=0.05)
        for q in (-14, -8, 14, 20):
            c.put(stroke(at(q, -2), at(q + 1, 2), 0.8), "brass", light=0.1)
        for s in (-1, 1):
            c.put(shape([at(28, 2 * s), at(24, 13 * s), at(31, 18 * s), at(39, 18.6 * s), at(47, 14 * s), at(42, 2 * s)]), "ash", light=0.15)
            edge = curve(at(24, 13 * s), at(36, 23 * s), at(47, 14 * s), 2, 2)
            c.heat(edge, "flame", at(36, 19 * s), 12, form_line("flame"))
        c.put(disc(*at(35), 4), "gold", light=0.1)
        c.put(disc(*at(35), 1.8), "flame", line=None, light=0.3)
        c.put(shape([at(44, -2.6), at(54), at(44, 2.6)]), "bone", light=0.1)
        c.put(curve((x - 17, y - 60), (x - 31, y - 52), hand, 6, 5), "ash", light=0.08)
        c.put(stroke((x - 28, y - 49), (x - 25, y - 42), 5.2, 5.6), "black", light=0.22)
        c.put(disc(*hand, 5.4), "black", light=0.3)
        return k.image()

    return draw


def abyss_queen(cast):
    def draw(n):
        k = Step(n, 132, 116, 108)
        c, x, t = k.c, k.x, k.t
        rise = (0, 1, 2, 3, 3, 2, 1, 0)[n] if cast else 0
        y = k.y - 2 + 1.6 * sin(t)
        # Hair floats as if under water.
        for i in range(5):
            c.put(curve((x - 1, y - 80), (x - 18 - 3 * i, y - 84 + 9 * i), (x - 25 - 2 * i + 4 * sin(t + i), y - 62 + 11 * i), 5 - 0.5 * i, 1), "abyss", light=0.05 - 0.04 * i)
        # A great fin collar.
        rays = [(x + 1 + 31 * cos(radians(a)), y - 66 + 29 * sin(radians(a)) - 2 * rise) for a in range(196, 350, 22)]
        web = []
        for i, q in enumerate(rays):
            web.append(q)
            if i + 1 < len(rays):
                m = rays[i + 1]
                web.append(((q[0] + m[0]) / 2 * 0.84 + (x + 1) * 0.16, (q[1] + m[1]) / 2 * 0.84 + (y - 66) * 0.16))
        c.put(shape([(x + 10, y - 60), (x - 9, y - 60), *web]), "plum", light=0.02)
        for q in rays:
            c.put(stroke((x + 1, y - 62), q, 1, 0.6), "coral", light=0.1)
        # Tentacles, back row then front row.
        for row in (0, 1):
            for i in range(4 + row):
                u = (i + 0.5 * (1 - row)) / (3.5 + 0.5 * row) * 2 - 1 if row == 0 else i / 4 * 2 - 1
                end = (x + 45 * u + 3 * sin(t + i * 1.3), k.y - (9 if row == 0 else 2) - 5 * abs(u) + 1.5 * sin(t * 1 + i))
                bend = (x + 27 * u + 5 * sin(t + i), y - 15 + 9 * (1 - abs(u)))
                body = curve((x + 7 * u, y - 36), bend, end, 7, 2)
                tip = curve(end, (end[0] + 7 * (1 if u >= 0 else -1), end[1] - 1), (end[0] + 6 * (1 if u >= 0 else -1), end[1] - 9 - 2 * sin(t + i)), 2, 0.6)
                c.put(body | tip, "drown", light=-0.18 + 0.2 * row)
                if row:
                    for j in range(5):  # Suckers.
                        v = 0.35 + 0.13 * j
                        w = 1 - v
                        q = (w * w * (x + 7 * u) + 2 * w * v * bend[0] + v * v * end[0], w * w * (y - 36) + 2 * w * v * bend[1] + v * v * end[1] + 2.4)
                        c.put(disc(*q, 1.5 - 0.12 * j), "coral", line=None, light=0.25)
        # Body: scales, a pearl belt and armour.
        c.put(shape([(x - 8, y - 63), (x + 9, y - 63), (x + 7, y - 50), (x + 11, y - 36), (x + 6, y - 28), (x - 6, y - 28), (x - 11, y - 36), (x - 6, y - 50)]), "flesh", light=0.05)
        c.put(shape([(x - 9, y - 42), (x + 9, y - 42), (x + 12, y - 33), (x + 6, y - 25), (x + 1, y - 21), (x - 5, y - 25), (x - 12, y - 33)]), "drown", light=0.12)
        for i in range(3):
            for j in range(4 - i):
                c.dots([(x - 6 + 4 * j + 2 * i, y - 36 + 4 * i), (x - 5 + 4 * j + 2 * i, y - 35 + 4 * i), (x - 4 + 4 * j + 2 * i, y - 36 + 4 * i)], "7fd0b4")
        for i in range(6):
            c.put(disc(x - 8 + 3.4 * i, y - 42 + 0.8 * sin(pi * i / 5), 1.7), "pale", line=None if i % 5 else INK, light=0.2)
        # A high-necked cuirass of scales with a gold gorget.
        c.put(shape([(x - 9, y - 64), (x + 10, y - 64), (x + 10, y - 56), (x + 8, y - 44), (x - 7, y - 44), (x - 9, y - 56)]), "abyss", light=0.08)
        for i in range(4):
            c.dots([(x - 6 + 4 * j + 2 * (i % 2), y - 57 + 3 * i) for j in range(4)], "54a8d8")
        c.put(stroke((x + 1, y - 60), (x + 1, y - 45), 0.6), "gold", line=None, light=0.1)
        c.put(curve((x - 9, y - 63), (x + 1, y - 55), (x + 10, y - 63), 1.6, 1.6), "gold", light=0.12)
        c.put(disc(x + 1, y - 58.6, 2), "wisp", line="152a70", light=0.2)
        # Far arm calls the water.
        far = (x + 25 + rise, y - 52 - 6 * rise)
        c.put(curve((x + 9, y - 61), (x + 18, y - 48), far, 3, 2.3), "flesh", light=-0.12)
        c.put(stroke((x + 17, y - 53), (x + 20, y - 49), 3.4), "gold", light=-0.05)
        orb = (far[0] + 2, far[1] - 8)
        r = 4 + 1.6 * rise + 0.5 * sin(2 * t)
        c.put(disc(*orb, r), "wisp", line="152a70", light=0.12)
        c.put(disc(orb[0] - r * 0.3, orb[1] - r * 0.35, r * 0.3), "wisp", line=None, light=0.5)
        for i in range(3):
            a = t + 2 * pi * i / 3
            c.put(disc(orb[0] + (r + 4) * cos(a), orb[1] + (r + 4) * 0.5 * sin(a), 1.2), "wisp", line="152a70", light=0.3)
        c.put(disc(*far, 2.6), "flesh", light=0)
        # Head with a coral crown.
        hx, hy = x + 2, y - 75
        for i, (dx, up) in enumerate(((-9, 12), (-5, 18), (1, 23), (7, 18), (11, 11))):
            root, tip = (hx + dx * 0.7, hy - 7), (hx + dx * 1.35, hy - 8 - up)
            branch = stroke(root, tip, 1.6, 0.6) | stroke(((root[0] + tip[0]) / 2, (root[1] + tip[1]) / 2), (tip[0] + (4 if dx > 0 else -4), tip[1] + up * 0.32), 1, 0.5)
            c.put(branch, "coral", light=0.12 - 0.05 * i)
        c.put(disc(hx - 1, hy - 1, 10, 10.4), "abyss", light=0.05)
        c.put(disc(hx + 1.6, hy + 1, 7.8, 8.2), "flesh", light=0.16, soft=0.7)
        c.put(shape([(hx - 9, hy + 6), (hx - 9, hy - 5), (hx - 2, hy - 10), (hx + 9, hy - 6), (hx + 10, hy - 1), (hx + 6, hy - 4), (hx + 1, hy - 5), (hx - 3, hy - 1), (hx - 5, hy + 8)]), "abyss", line=None, light=0.18)
        c.put(shape([(hx - 14, hy + 3), (hx - 6, hy - 1), (hx - 5, hy + 4)]), "coral", light=0.05)
        for dx in (0, 6):
            c.put(shape([(hx + dx - 1, hy - 0.6), (hx + dx + 2, hy + 0.4), (hx + dx + 2, hy + 2), (hx + dx - 1, hy + 1.6)]), "holy", line=None, light=0.4)
            c.dots([(hx + dx - 2, hy - 1), (hx + dx - 1, hy - 1), (hx + dx, hy - 1), (hx + dx + 1, hy), (hx + dx + 1, hy + 1)], "17162b")
        c.dots([(hx + 3, hy + 6), (hx + 4, hy + 6), (hx + 5, hy + 6), (hx + 4, hy + 7)], "a03a78")
        c.put(curve((hx - 8, hy - 5), (hx + 1, hy - 9), (hx + 10, hy - 5), 1.3, 1.3), "gold", light=0.12)
        c.put(disc(hx + 2, hy - 7.6, 1.8), "wisp", line="152a70", light=0.25)
        # Trident.
        hand = (x - 21, y - 44 - 5 * rise)
        at = at_of(hand, radians(-5 - 4 * rise + 2 * sin(t)))
        c.put(stroke(at(-34), at(34), 1.4), "gold", light=0.05)
        c.put(curve(at(48, -10), at(30, -12), at(34), 1.8, 1.6) | curve(at(48, 10), at(30, 12), at(34), 1.8, 1.6) | stroke(at(34), at(50), 1.6), "gold", light=0.12)
        for q in (-10, 0, 10):
            c.put(shape([at(46 + (4 if not q else 0), q - 2.8), at(55 + (4 if not q else 0), q), at(46 + (4 if not q else 0), q + 2.8)]), "silver", light=0.12)
        c.put(disc(*at(33), 2.6), "wisp", line="152a70", light=0.2)
        c.put(curve((x - 8, y - 61), (x - 18, y - 53), hand, 3.2, 2.4), "flesh", light=0.08)
        c.put(stroke((x - 19, y - 51 - 2 * rise), (x - 20, y - 48 - 4 * rise), 3.2), "gold", light=0.1)
        c.put(disc(*hand, 3), "flesh", light=0.15)
        return k.image()

    return draw


def eclipse_reaper(cast):
    def draw(n):
        k = Step(n, 148, 126, 118)
        c, x, t = k.c, k.x, k.t
        rise = (0, 1, 2, 3, 3, 2, 1, 0)[n] if cast else 0
        y = k.y - 8 + 2 * sin(t)
        # The eclipse behind the skull.
        hx, hy = x + 2, y - 74
        rays = np.any([stroke((hx + 24 * cos(a), hy + 24 * sin(a)), (hx + b * cos(a), hy + b * sin(a)), 2.6, 0.6) for a, b in
                       ((2 * pi * i / 16 + t / 16, (32 if i % 2 else 37) + 1.2 * rise + sin(2 * t + i)) for i in range(16))], axis=0)
        c.heat(rays | ring(hx, hy, 26.5, 23), "holy", (hx, hy), 40, form_line("holy"))
        c.put(disc(hx, hy, 23.4), "void", line=None, light=-0.3)
        # Wings of bare bone with ragged webs.
        for s in (1, -1):
            root, up = (x + 7 * s, y - 56), 3 * sin(t) + 2.6 * rise
            elbow = (x + 34 * s, y - 80 - up)
            tips = [(x + 62 * s, y - 72 - up), (x + 60 * s, y - 46 - up * 0.6), (x + 48 * s, y - 26 - up * 0.3), (x + 31 * s, y - 22)]
            web = [root, elbow]
            for i, q in enumerate(tips):
                web.append(q)
                m = tips[i + 1] if i < 3 else root
                web.append(((q[0] + m[0]) / 2 * 0.86 + elbow[0] * 0.14, (q[1] + m[1]) / 2 * 0.86 + elbow[1] * 0.14))
            c.put(shape(web), "void", light=0.05 - 0.08 * s)
            for q in tips:
                c.put(stroke(elbow, q, 1.3, 0.6), "bone", light=0.02 - 0.12 * s)
            c.put(stroke(root, elbow, 2.6, 2), "bone", light=0.05 - 0.12 * s)
            c.put(curve(elbow, (elbow[0], elbow[1] - 7), (elbow[0] - 5 * s, elbow[1] - 12), 2, 0.5), "bone", light=0.1)
        # Robe that ends in smoke.
        hem = [(x - 23 + 5.7 * i - 3 * sin(t), k.y - 3 + (0 if i % 2 else 7) - 2 * abs(i - 4) + 2 * sin(t + 1.4 * i)) for i in range(9)]
        robe = shape([(x + 12, y - 60), (x - 12, y - 60), (x - 15, y - 38), *hem, (x + 15, y - 38)])
        c.put(robe, "night", light=-0.02)
        for i in range(4):
            c.put(stroke((x - 7 + 4.6 * i, y - 34), (x - 16 + 10.6 * i - 3 * sin(t), k.y - 8), 0.9) & robe, "night", line=None, light=-0.4)
        glow = np.any([stroke((x - 14 + 9.4 * i - 3 * sin(t), k.y - 3), (x - 12 + 8.6 * i - 2 * sin(t), k.y - 15 - 3 * sin(t + i)), 2, 0.5) for i in range(4)], axis=0) & robe
        c.put(glow, "dark", line=None, light=0.05)
        c.put(shape([(x - 9, y - 56), (x + 11, y - 56), (x + 7, y - 36), (x - 5, y - 36)]), "black", light=-0.05)
        for i in range(4):
            c.put(curve((x - 8 + i, y - 54 + 4.6 * i), (x + 1, y - 50.6 + 4.6 * i), (x + 10 - i, y - 54 + 4.6 * i), 1.2, 1.2), "bone", light=0.1 - 0.05 * i)
        c.heat(disc(x + 1, y - 45, 3 + 0.5 * sin(2 * t)), "holy", (x + 1, y - 45), 5, form_line("holy"))
        c.put(stroke((x - 13, y - 35), (x + 14, y - 35), 1.8), "gold", light=0.08)
        c.put(disc(x + 1, y - 35, 4.4), "gold", light=0.12)
        c.put(disc(x + 1, y - 35, 2.6), "black", line=None, light=-0.3)
        # Mantle.
        c.put(shape([(x - 24, y - 50), (x - 18, y - 62), (x - 5, y - 67), (x + 8, y - 67), (x + 20, y - 62), (x + 25, y - 50), (x + 14, y - 53), (x + 8, y - 57), (x - 6, y - 57), (x - 13, y - 52)]), "violet", light=-0.12)
        c.put(curve((x - 21, y - 52), (x - 14, y - 57), (x - 6, y - 58), 0.9, 0.9) | curve((x + 22, y - 52), (x + 15, y - 57), (x + 8, y - 58), 0.9, 0.9), "gold", line=None, light=0.1)
        # Hood and skull.
        c.put(shape([(hx - 14, hy + 9), (hx - 15, hy - 5), (hx - 9, hy - 16), (hx + 1, hy - 21), (hx + 9, hy - 15), (hx + 13, hy - 5), (hx + 12, hy + 9), (hx + 4, hy + 13), (hx - 6, hy + 13)]), "night", light=0.08)
        c.put(disc(hx + 1.4, hy, 10, 11), "black", line=None, light=-0.35)
        skull(c, hx + 1.6, hy, 7.6, "ffc94a")
        for dx in (0.15, 0.78):
            q = (hx + 1.6 + dx * 7.6, hy + 0.8)
            c.put(disc(*q, 1.2), "holy", line=None, light=0.35)
        for i, (dx, tall) in enumerate(((-9, 8), (-4, 12), (1, 16), (6, 12), (11, 8))):  # Crown.
            c.put(stroke((hx + dx * 0.9, hy - 12 + abs(dx - 1) * 0.35), (hx + dx * 1.15, hy - 13 - tall), 1.6, 0.5), "gold", light=0.15 - 0.05 * i)
        c.put(curve((hx - 10, hy - 8), (hx + 1, hy - 15), (hx + 12, hy - 8), 1.5, 1.5), "gold", light=0.12)
        c.dots([(hx + 1, hy - 12), (hx + 2, hy - 12), (hx + 1, hy - 11), (hx + 2, hy - 11)], "f07cff")
        # Scythe of moonlight. It rises while he casts.
        a = radians(4 - 7 * rise + 3 * sin(t))
        hand = (x + 25, y - 40 - 5 * rise)
        at = at_of(hand, a)
        c.put(stroke(at(-34), at(42), 1.6), "bone", light=-0.05)
        for q in (-20, -10, 12, 22):
            c.put(stroke(at(q, -2), at(q, 2), 0.8), "gold", light=0.05)
        blade = curve(at(41, -4), at(52, 18), at(25, 39), 6.4, 0.6)
        c.put(blade, "dark", line="1a0b36", light=0.02)
        c.put(curve(at(37.6, 0), at(44, 18), at(24, 38), 1, 0.6) & blade, "holy", line=None, light=0.35)
        c.put(curve(at(42, -3), at(46, -9), at(40, -14), 2.2, 0.5), "bone", light=0.05)
        c.put(disc(*at(41), 3.6), "gold", light=0.12)
        c.put(disc(*at(41), 1.6), "dark", line=None, light=0.3)
        for s, where in ((1, hand), (-1, (x - 25, y - 38 - 7 * rise))):
            c.put(curve((x + 17 * s, y - 56), (x + 27 * s, y - 50), where, 5, 4), "night", light=0.02 - 0.1 * s)
            c.put(disc(*where, 2.8), "bone", light=0.08)
            if s < 0:
                for i in (-1, 0, 1):
                    c.put(curve(where, (where[0] - 4, where[1] + 2 * i - 1), (where[0] - 6 + abs(i), where[1] + 4 * i - 5), 1.2, 0.5), "bone", light=0.12)
                if cast:
                    q = (where[0] - 4, where[1] - 13)
                    c.put(disc(*q, 3 + 1.6 * rise), "dark", line="1a0b36", light=0.1)
                    c.put(disc(*q, 1 + rise), "black", line=None, light=-0.4)
            else:
                for i in range(3):
                    c.put(stroke((where[0] - 2, where[1] - 2 + 2 * i), (where[0] + 2.4, where[1] - 2 + 2 * i), 0.6), "bone", line=None, light=0.25 - 0.1 * i)
        return k.image()

    return draw


FOES = {
    "ally4": (cannon(False), 34), "evo4": (cannon(True), 34),
    "enemy0": (goblin, 30), "enemy1": (hornet, 30), "enemy2": (mushroom, 30),
    "enemy3": (soldier, 30), "enemy4": (wraith, 30), "enemy5": (priest, 30),
    "enemy6": (brute, 30), "enemy7": (hound, 30), "enemy8": (cultist, 30),
    "boss0": (ash_lord(False), 66), "boss0c": (ash_lord(True), 66),
    "boss1": (abyss_queen(False), 66), "boss1c": (abyss_queen(True), 66),
    "boss2": (eclipse_reaper(False), 74), "boss2c": (eclipse_reaper(True), 74),
}


def build():
    out = {k: (hero_sheet(f), 8) for k, f in HERO.items()}
    for k, f in SOLDIER.items():
        out[k] = (strip([person(f, 1, n) for n in range(8)], CX), 8)
    for k, (draw, middle) in FOES.items():
        out[k] = (strip([draw(n) for n in range(8)], middle), 8)
    return out


def preview(path, keys):
    rows = []
    for k in keys:
        if k in HERO:
            shots = [person(HERO[k], a, s) for a, s in ((0, 0), (1, 1), (1, 4), (2, 1), (2, 3))]
        elif k in SOLDIER:
            shots = [person(SOLDIER[k], 1, s) for s in (0, 1, 3, 5)]
        else:
            shots = [FOES[k][0](s) for s in (0, 2, 4, 6)]
        rows.append(shots)
    cols = 2 if rows[0][0].width < 90 else 1
    w, h, n = max(s.width for r in rows for s in r), max(s.height for r in rows for s in r), max(map(len, rows))
    image = Image.new("RGBA", (w * n * cols, h * ((len(rows) + cols - 1) // cols)), "#5b9a57")
    for i, r in enumerate(rows):
        for j, s in enumerate(r):
            image.paste(s, ((i % cols * n + j) * w, i // cols * h), s)
    image.resize((image.width * 3, image.height * 3), Image.NEAREST).save(path)


if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--preview":
        preview(sys.argv[2], sys.argv[3:] or list(HERO))
    else:
        OUT.mkdir(parents=True, exist_ok=True)
        made = build()
        for k, (image, _) in made.items():
            image.save(OUT / f"{k}.png", optimize=True)
        (OUT / "frames.json").write_text(json.dumps({k: n for k, (_, n) in made.items()}, indent=2) + "\n", newline="\n")
