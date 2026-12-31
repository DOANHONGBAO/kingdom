"""Draw every chief and soldier in the big-headed style, eight looping frames each.

The ordinary monsters and elites are in draw_monsters.py.
Run without arguments to write assets_custom/cast, or with --preview FILE [KEY...].
"""

import json
import sys
from math import cos, pi, radians, sin
from pathlib import Path

from PIL import Image

from chibi import INK, TONES, Canvas, strip, turn

OUT = Path(__file__).resolve().parents[1] / "assets_custom/cast"
W, H, X, F = 96, 84, 46, 72  # Cell, middle and the ground line.


class Step:
    def __init__(self, n):
        self.n = n
        self.p = p = 2 * pi * n / 8
        self.sin, self.cos = sin(p), cos(p)
        self.hop = max(0, sin(p)) * 4
        self.flat = 1 if n in (5, 6) else 0  # Squashed on landing.
        self.flap = sin(2 * p)
        self.float = 1.6 * sin(p)
        self.feet = [(2.6 * cos(p), 2.6 * max(0, sin(p))), (-2.6 * cos(p), 2.6 * max(0, -sin(p)))]


def tone(name, k=1):
    return "%02x%02x%02x" % TONES[name][k]


def feet(c, s, x, wide, color, y=F, size=2):
    for i, side in enumerate((-1, 1)):
        dx, up = s.feet[i]
        c.put(c.blob(x + side * wide + dx, y - size * 0.8 - up, size + 0.7, size), color, depth=1)


def slime(c, s, color, r=11, extra=None, eye=INK):
    y = F - s.hop
    rx, ry = r * (1 + 0.1 * s.flat), r * (0.82 - 0.1 * s.flat + 0.02 * s.hop)
    m = c.blob(X, y - ry * 0.85, rx, ry, 2.4, cut=y)
    if extra == "ice" or extra == "crystal":
        for k, (dx, a, l) in enumerate(((-0.6, -0.5, 0.8), (0.55, 0.5, 0.7), (-0.05, 0, 1.15))):
            b = (X + dx * r, y - ry * 1.4)
            t = turn(b, a, r * l)
            c.put(c.line(b, t, r * 0.24, 0.6), "ice" if extra == "ice" else "pink", depth=1)
    if extra == "leaf":
        c.put(c.curve((X, y - ry * 1.7), (X + 1, y - ry * 1.7 - 6), (X + 7, y - ry * 1.7 - 6 + s.flap), 1, 2), "forest", depth=1)
    c.put(m, color, depth=max(2, r // 5), shine=1 + r // 16)
    c.flat(c.blob(X - r * 0.5, y - ry * 1.3, r * 0.17, r * 0.12), "ffffff")
    c.dot(tone(color, 2), (X - 3, y - 3), (X + r * 0.7, y - 5), (X - r * 0.6, y - 5))
    k = max(1, r / 11)
    c.eyes(X + 1 * k, y - ry * 0.95, round(6 * k), eye, round(4 * k), round(2 * k))
    c.flat(c.box(X + 3 * k, y - ry * 0.95 + 5 * k, X + 6 * k, y - ry * 0.95 + 5 * k + k - 1), INK)


def brute(c, s, skin, wear, head, weapon=None, size=0, eye=INK, belly=None):
    """A walker on two legs: small feet, thick body, a big head and a weapon."""
    x, b = X, size
    lift = abs(s.sin) * 1.5
    by = F - 6 - b * 0.7 - lift
    hy = by - 8 - b * 0.9
    feet(c, s, x, 3.4 + b * 0.5, skin if wear != "bone" else "bone", size=2 + b * 0.18)
    hand = (x + 9 + b, by + 1 + s.sin)
    off = (x - 8 - b, by + 1 - s.sin)
    if weapon and weapon[0] == "shieldback":
        weapon = weapon[1:]
    c.put(c.blob(x, by, 6.4 + b, 5.2 + b * 0.8, 2.6), wear, depth=2 + b // 4)
    if belly:
        c.put(c.blob(x + 2, by + 1, 4 + b * 0.7, 3.4 + b * 0.6), belly, line=None, depth=0, shine=0)
    c.put(c.line((x - 6 - b * 0.7, by - 2), off, 1.6 + b * 0.25, 2 + b * 0.3), skin, depth=1)
    head(c, s, x + 1, hy, skin, eye, b)
    if weapon:
        weapon[0](c, s, hand, *weapon[1:])
    c.put(c.blob(*hand, 2.2 + b * 0.25), skin, depth=1)


def w_sword(c, s, h, color="steel", long=15, wide=1.7):
    a = radians(36) + 0.16 * s.sin
    c.put(c.line(turn(h, a, 2), turn(h, a, long), wide, wide * 0.7), color, depth=1)
    q = turn(h, a, 3)
    c.put(c.line(turn(q, a + pi / 2, 3.4), turn(q, a - pi / 2, 3.4), 0.9), "gold", depth=0)


def w_staff(c, s, h, glow="lime", wood="wood", long=15):
    a = radians(8) + 0.08 * s.sin
    t = turn(h, a, long)
    c.put(c.line(turn(h, a + pi, 7), t, 1), wood, depth=1)
    c.put(c.blob(*t, 3.4), glow, depth=1)
    c.dot("ffffff", (t[0] - 1, t[1] - 1))


# ---------------------------------------------------------------- heads for walkers
def hd_samurai(gold):
    def head(c, s, x, y, skin, eye, b):
        c.put(c.blob(x, y + 1, 9, 7.6, 3), "black")
        c.flat(c.box(x - 1, y - 1, x + 9, y + 2), "120c20")
        c.flat(c.box(x + 1, y - 1, x + 3, y), eye)
        c.flat(c.box(x + 6, y - 1, x + 8, y), eye)
        c.put(c.box(x - 1, y + 4, x + 8, y + 7), "bone", depth=1)
        for k in (1, 3, 5, 7):
            c.dot(INK, (x + k, y + 5), (x + k, y + 6))
        c.put(c.poly((x - 13, y + 4), (x - 10, y - 6), (x, y - 10), (x + 10, y - 6), (x + 12, y - 2), (x - 6, y - 2)), skin)
        for side in (-1, 1):
            c.put(c.curve((x + 2 + side, y - 7), (x + 2 + side * 9, y - 9), (x + 2 + side * 11, y - 19), 1.9, 0.6), gold, depth=1)
        c.put(c.blob(x + 2, y - 7, 2.2), gold, depth=1)
    return head


def hd_tengu(c, s, x, y, skin, eye, b):
    c.put(c.poly((x - 6, y - 7), (x - 14, y - 2), (x - 13, y + 10), (x - 4, y + 7)), "white")
    c.put(c.blob(x, y, 9, 7.8, 2.8), skin)
    c.put(c.line((x + 7, y + 1), (x + 18, y - 1), 1.9, 1.3), skin, depth=1)
    c.flat(c.box(x + 0, y - 2, x + 2, y), eye)
    c.flat(c.box(x + 6, y - 2, x + 8, y - 1), eye)
    c.put(c.line((x - 2, y - 4), (x + 3, y - 3), 0.9), "white", line=None, depth=0)
    c.put(c.line((x + 5, y - 3), (x + 9, y - 5), 0.9), "white", line=None, depth=0)
    c.put(c.box(x - 1, y - 12, x + 5, y - 8), "black", depth=1)
    c.flat(c.box(x + 1, y + 4, x + 6, y + 5), "120c20")


# ---------------------------------------------------------------- beasts on four legs
def beast(c, s, fur, light, kind, size=0, eye=INK, tail=None):
    b = size
    y = F - 9 - b * 0.7 - abs(s.sin) * 1.5
    x = X - 3
    if tail:
        tail(c, s, x - 9 - b, y)
    for i, dx in enumerate((-6 - b * 0.6, 5 + b * 0.5)):
        far = s.feet[i]
        c.put(c.line((x + dx - 2, y + 3), (x + dx - 2 - far[0], F - 1 - far[1]), 2 + b * 0.15), fur, depth=1)
    c.put(c.blob(x, y, 11 + b, 6.6 + b * 0.8, 2.6), fur, depth=2 + b // 4)
    for i, dx in enumerate((-6 - b * 0.6, 5 + b * 0.5)):
        far = s.feet[1 - i]
        c.put(c.line((x + dx + 2, y + 4), (x + dx + 2 + far[0], F - 1 - far[1]), 2.2 + b * 0.15), fur, depth=1)
    hx, hy = x + 10 + b, y - 5 - b * 0.4 + 0.5 * s.sin
    kind(c, s, hx, hy, fur, light, eye, b)


def ears(c, x, y, fur, gap, tall, inner="ffa8b8", pointed=False):
    for side in (-1, 1):
        if pointed:
            c.put(c.poly((x + side * gap - 3, y), (x + side * (gap + 1), y - tall), (x + side * gap + 3, y + 1)), fur, depth=1)
        else:
            c.put(c.blob(x + side * gap, y - tall * 0.4, tall * 0.55), fur, depth=1)
            c.flat(c.blob(x + side * gap, y - tall * 0.4, tall * 0.25), inner)


def b_racoon(c, s, x, y, fur, light, eye, b):
    k = 1 + b * 0.06
    ears(c, x, y - 5 * k, fur, 6 * k, 6 * k, pointed=True)
    c.put(c.blob(x, y, 9.5 * k, 7.4 * k, 2.4), fur)
    c.flat(c.blob(x + 1, y, 8.4 * k, 2.6 * k) & c.blob(x, y, 9 * k, 7 * k, 2.4), "35314f")
    c.put(c.blob(x + 5 * k, y + 3 * k, 4.4 * k, 2.8 * k), light, line=None, depth=1)
    c.eyes(x + 1, y - 1, round(5 * k), "ffee90", 3, 2)
    c.flat(c.box(x + 7 * k, y + 2, x + 9 * k, y + 3), INK)


def t_bushy(color, ring):
    def tail(c, s, x, y):
        tip = (x - 8, y - 11 + 2 * s.sin)
        c.put(c.curve((x + 2, y), (x - 9, y + 1), tip, 2.4, 4), color)
        for k in (0.45, 0.8):
            q = (x - 5 - 3 * k, y - 1 - 8 * k + s.sin)
            c.tint(c.blob(*q, 4.4, 1.4), tone(ring))
    return tail


# ---------------------------------------------------------------- lizards on two legs
# ---------------------------------------------------------------- fliers and floaters
def flame(c, s, tones, line, face="120c20", size=9, crown=False, arms=False):
    x, y = X, F - 9 + s.float
    c.fire(x, y, size, size * 2.7, s.p, tones, line)
    ey = y - size * 0.8
    k = max(1, size / 9)
    if arms:
        for side in (-1, 1):
            q = (x + side * (size + 7), y - size * 0.8 + 3 * side * s.sin)
            c.fire(q[0], q[1] + 4, size * 0.32, size * 0.9, s.p + side, tones, line)
    c.flat(c.box(x, ey, x + 2 * k, ey + 3 * k), face)
    c.flat(c.box(x + 5 * k, ey, x + 7 * k, ey + 3 * k), face)
    c.dot("ffffff", (x, ey), (x + 5 * k, ey))
    c.flat(c.box(x + 2 * k, ey + 5 * k, x + 5 * k, ey + 6 * k), face)
    if crown:
        c.put(c.poly((x - 8, y - size * 1.7), (x - 9, y - size * 2.2 - 4), (x - 3, y - size * 1.9 - 1), (x + 1, y - size * 2.2 - 7), (x + 5, y - size * 1.9 - 1), (x + 11, y - size * 2.2 - 4), (x + 10, y - size * 1.7)), "gold", depth=1)


# ---------------------------------------------------------------- crawlers
def crab(c, s, shell, light, size=0):
    b, x = size, X
    y = F - 9 - b * 0.6 + 0.6 * s.sin
    for side in (-1, 1):
        for i in range(3):
            c.put(c.curve((x + side * 6, y + 2), (x + side * (12 + b + 2 * i), y - 2 + 2 * i), (x + side * (13 + b + 2 * i) + sin(s.p + i), F - 1 - 2 * i), 1.4, 0.8), shell, depth=0)
        q = (x + side * (15 + b), y - 9 - b * 0.4 + 2 * s.sin * side)
        c.put(c.line((x + side * (9 + b * 0.6), y - 1), q, 2), shell, depth=1)
        c.put(c.blob(*q, 5.4 + b * 0.4) & ~c.poly((q[0] - 1.5, q[1] - 9), (q[0] + 2.5, q[1] - 9), q), light)
    c.put(c.blob(x, y, 12 + b, 8 + b * 0.6, 2.4), shell, depth=3)
    c.put(c.line((x + 2, y - 6), (x + 2, y - 11 - b * 0.4), 1.4), shell, depth=0)
    c.put(c.blob(x + 2, y - 13 - b * 0.4, 4.6), "white", depth=1)
    c.flat(c.blob(x + 3, y - 13 - b * 0.4, 2), "c41f3c")
    c.flat(c.box(x - 1, y + 2, x + 7, y + 4), "120c20")
    c.dot("ffffff", (x, y + 2), (x + 2, y + 4), (x + 4, y + 2), (x + 6, y + 4))


def squid(c, s, skin, light, size=0, crown=False, eye="ffe25c"):
    b, x = size, X
    y = F - 16 - b * 0.9 + 0.7 * s.sin
    n = 5 if not b else 6
    for i in range(n):
        t = -1 + 2 * i / (n - 1)
        q = (x + t * (8 + b * 0.8), y + 6 + b * 0.4)
        end = (x + t * (15 + b * 1.7) + 2 * sin(s.p + i * 1.4), F - 1 - 2 * (i % 2))
        c.put(c.curve(q, (q[0] + t * 3, F + 2), end, 2.6 + b * 0.16, 1), skin if i % 2 else light, depth=1)
    c.put(c.blob(x, y - 1, 10.4 + b, 10 + b, 2.4), skin, depth=2 + b // 5, shine=1 + b // 9)
    for dx, dy in ((-6, -5), (-3, -8), (5, -8)):
        c.put(c.blob(x + dx * (1 + b * 0.08), y + dy * (1 + b * 0.08), 1.6 + b * 0.1), light, line=None, depth=0, shine=0)
    k = 1 + b * 0.07
    c.eyes(x + 0, y - 1, round(6 * k), eye, round(4 * k), round(3 * k), False)
    for q in (0, round(6 * k)):
        c.flat(c.box(x + q + 1, y, x + q + 1 + b // 6, y + 2 * k), INK)
        c.flat(c.box(x + q, y - 2, x + q + 3 * k - 1, y - 2), INK)
    if crown:
        c.put(c.poly((x - 7, y - 9 - b), (x - 9, y - 17 - b), (x - 3, y - 13 - b), (x, y - 20 - b), (x + 3, y - 13 - b), (x + 9, y - 17 - b), (x + 7, y - 9 - b)), "gold", depth=1)


def frog(c, s):
    y = F - s.hop * 0.7
    for side in (-1, 1):
        c.put(c.blob(X + side * 14, y - 5, 6.4, 5), "forest")
        c.put(c.blob(X + side * 16, y - 1, 6, 1.8), "green", depth=0)
    c.put(c.blob(X, y - 12 + s.flat, 17, 12.5 - s.flat, 2.5), "green", depth=3, shine=2)
    c.put(c.blob(X + 3, y - 6, 11, 6), "lime", line=None, depth=1, shine=0)
    for dx in (-5, 9):
        c.put(c.blob(X + dx, y - 24 + s.flat, 5), "green")
        c.put(c.blob(X + dx + 0.6, y - 24 + s.flat, 3.2), "yellow", line=None, depth=0, shine=0)
        c.flat(c.box(X + dx, y - 25 + s.flat, X + dx + 2, y - 23 + s.flat), INK)
    c.flat(c.box(X - 7, y - 14, X + 14, y - 13), INK)
    c.dot(tone("forest"), (X - 12, y - 14), (X - 11, y - 10), (X - 13, y - 9))
    c.put(c.poly((X - 5, y - 28), (X - 7, y - 36), (X - 2, y - 32), (X + 2, y - 38), (X + 6, y - 32), (X + 11, y - 36), (X + 9, y - 28)), "gold", depth=1)


def bamboo(c, s):
    x, y = X, F - 2
    for i in range(6):
        a = radians(-75 + 30 * i) + 0.09 * sin(s.p + i)
        q = (x, y - 30)
        t = turn(q, a, 15 + 3 * (i % 2))
        c.put(c.line(q, t, 2.6, 0.5), "forest" if i % 2 else "green", depth=1)
    feet(c, s, x, 6, "wood", size=3)
    for i in range(3):
        c.put(c.blob(x, y - 6 - 9 * i, 10 - i * 0.6, 5.6, 4), "lime" if i % 2 else "green", depth=2)
    for side in (-1, 1):
        q = (x + side * 18, y - 14 + 3 * s.sin * side)
        c.put(c.curve((x + side * 9, y - 17), (x + side * 16, y - 20), q, 2), "green", depth=1)
        for k in (-0.5, 0.1, 0.7):
            c.put(c.line(q, turn(q, side * (1.2 + k), 7), 1.3, 0.5), "bone", depth=0)
    c.glare(x, y - 22, "ffe25c", 6)
    c.flat(c.box(x - 1, y - 16, x + 8, y - 13), "120c20")
    c.dot("fffdf0", (x, y - 16), (x + 3, y - 16), (x + 6, y - 16), (x + 1, y - 13), (x + 4, y - 13), (x + 7, y - 13))


def tengu(skin, robe, wing):
    def draw(c, s):
        for side in (-1, 1):
            for i in range(4):
                a = radians(50 + 22 * i) - 0.16 * s.flap
                r = (X + side * 4, F - 18)
                c.put(c.line(r, (r[0] + side * (24 - 3 * i) * sin(a), r[1] - (24 - 3 * i) * cos(a)), 2, 2.8), wing, depth=1)
        brute(c, s, skin, robe, hd_tengu, (w_staff, "yellow", "bronze", 20), 3, "ffe25c")
    return draw


BLUEFIRE = ("2a48a0", "74d4f8", "f0ffff")
VIOLETFIRE = ("4c2a92", "c08cff", "ffffff")
GREENFIRE = ("1c6070", "7ae8cc", "f0ffff")
FIRE = ("c8321e", "ff8a2a", "ffe25c")


# ---------------------------------------------------------------- soldiers
def trooper(kind, gold):
    def draw(c, s):
        x = X
        lift = abs(s.sin) * 1.5
        y = F - 5 - lift
        cloth = {3: "green", 4: "blue", 5: "red"}[kind]
        if gold:
            c.put(c.poly((x + 1, y - 4), (x - 4, y - 4), (x - 8 - s.sin, y + 4), (x, y + 4)), {3: "yellow", 4: "red", 5: "white"}[kind], depth=1)
        feet(c, s, x, 2.6, "leather", size=1.6)
        c.put(c.blob(x, y, 5, 4.2, 3), cloth)
        hx, hy = x, y - 8.6
        c.put(c.blob(hx, hy, 7.2, 6, 2.8), "skin")
        c.eyes(hx + 1, hy, 4)
        metal = "gold" if gold else "steel"
        if kind == 3:  # Hooded archer.
            c.put(c.blob(hx - 1, hy - 0.6, 8.2, 7, 2.6) & ~c.blob(hx + 3, hy + 1.6, 6, 5, 2.6), "forest" if not gold else "gold")
            c.put(c.curve((hx - 2, hy - 6), (hx - 5, hy - 11), (hx - 9, hy - 10), 1.3, 0.5), "red" if gold else "lime", depth=0)
            bx, by = x + 8, y - 1
            c.put(c.curve((bx - 1, by - 8), (bx + 5, by), (bx - 1, by + 8), 1.1), "gold" if gold else "wood", depth=0)
            c.flat(c.line((bx - 1, by - 8), (bx - 1, by + 8), 0.5), "ffffff")
            c.put(c.line((bx - 2, by), (bx + 7, by), 0.5), "bone", depth=0)
            c.put(c.blob(bx + 1, by, 1.7), "skin", depth=0)
        elif kind == 4:  # Bombardier or wizard: a bucket helmet and a mortar.
            c.put(c.blob(hx, hy - 2, 7.8, 6, 2.6, cut=hy - 2), metal)
            c.put(c.box(hx - 7, hy - 2, hx + 9, hy - 1), metal, depth=1)
            gx, gy = x + 4, y
            c.put(c.box(gx - 2, gy - 2, gx + 9, gy + 2), "iron", depth=1)
            c.put(c.box(gx + 8, gy - 3, gx + 10, gy + 3), "gold" if gold else "bronze", depth=1)
            c.put(c.blob(gx + 1, gy + 2, 1.7), "skin", depth=0)
        else:  # Swordsman with a shield.
            c.put(c.blob(hx, hy - 1.4, 7.8, 6.4, 2.6, cut=hy - 2), metal)
            c.put(c.box(hx - 7, hy - 2, hx - 4, hy + 4), metal, line=None, depth=1)
            c.put(c.box(hx - 1, hy - 11, hx + 1, hy - 7), "red", depth=1)
            w_sword(c, s, (x + 8, y), "yellow" if gold else "steel", 12, 1.4)
            c.put(c.blob(x + 8, y, 1.7), "skin", depth=0)
            c.put(c.blob(x - 6, y + 0.5, 4, 4.6, 2.6), "gold" if gold else "navy", depth=1)
            c.flat(c.box(x - 7, y - 1, x - 6, y + 2), "ffffff")
    return draw


FOES = {
    # Chiefs.
    "frog": frog,
    "bamboo": bamboo,
    "wisp": lambda c, s: flame(c, s, GREENFIRE, "1c4a3c", size=16, crown=True, arms=True),
    "bluetengu": tengu("blue", "navy", "sky"),
    "blaze": lambda c, s: flame(c, s, FIRE, "5a1434", size=16, crown=True, arms=True),
    "redsamurai": lambda c, s: brute(c, s, "red", "crimson", hd_samurai("gold"), (w_sword, "steel", 27, 2.2), 6, "ffe25c"),
    "goldracoon": lambda c, s: beast(c, s, "gold", "white", b_racoon, 7, tail=t_bushy("gold", "brown")),
    "crab": lambda c, s: crab(c, s, "orange", "red", 7),
    "bigslime": lambda c, s: slime(c, s, "blue", 21, "ice"),
    "bluesamurai": lambda c, s: brute(c, s, "blue", "navy", hd_samurai("steel"), (w_sword, "ice", 27, 2.2), 6, "ccf8ff"),
    "redtengu": tengu("red", "black", "black"),
    "kraken": lambda c, s: squid(c, s, "crimson", "rose", 9, True),
}
SOLDIERS = {f"{name}{k}": trooper(k, name == "evo") for name in ("ally", "evo") for k in (3, 4, 5)}


def frames(draw, w=W, h=H):
    out = []
    for n in range(8):
        c = Canvas(w, h)
        draw(c, Step(n))
        out.append(c)
    return out


def book():
    from draw_bosses import BOSSES, frames_of
    out = {k: strip(frames(d), X, F) for k, d in {**FOES, **SOLDIERS}.items()}
    for key in BOSSES:
        out[key] = frames_of(key)
    return out


if __name__ == "__main__":
    if "--preview" in sys.argv:
        at = sys.argv.index("--preview")
        keys = sys.argv[at + 2 :] or [*FOES, *SOLDIERS]
        cols, z = 10, 2
        page = Image.new("RGBA", (cols * W, (len(keys) + cols - 1) // cols * H), "#5b9a57")
        for i, k in enumerate(keys):
            c = Canvas(W, H)
            {**FOES, **SOLDIERS}[k](c, Step(1))
            page.alpha_composite(c.image(), (i % cols * W, i // cols * H))
        page.resize((page.width * z, page.height * z), 0).save(sys.argv[at + 1])
    else:
        sheets = book()
        for key, im in sheets.items():
            im.save(OUT / f"{key}.png", optimize=True)
        index = json.loads((OUT / "frames.json").read_text())
        (OUT / "frames.json").write_text(json.dumps({**index, **{f"hero{h}{e}": 8 for h in range(7) for e in ("", "e")}, **{k: 8 for k in sheets}}, indent=1) + "\n")
