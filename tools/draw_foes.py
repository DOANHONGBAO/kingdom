"""Draw every monster, chief and soldier in the big-headed style, eight looping frames each.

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


def w_club(c, s, h, color="wood", long=13, spike="bone"):
    a = radians(24) + 0.16 * s.sin
    t = turn(h, a, long)
    for k in (0.62, 0.85, 1.05):
        q = turn(h, a, long * k)
        c.put(c.line(turn(q, a + pi / 2, 5), turn(q, a - pi / 2, 5), 0.8, 0.8), spike, depth=0)
    c.put(c.line(turn(h, a + pi, 3), t, 1.2, 3.2), color, depth=2)


def w_sword(c, s, h, color="steel", long=15, wide=1.7):
    a = radians(36) + 0.16 * s.sin
    c.put(c.line(turn(h, a, 2), turn(h, a, long), wide, wide * 0.7), color, depth=1)
    q = turn(h, a, 3)
    c.put(c.line(turn(q, a + pi / 2, 3.4), turn(q, a - pi / 2, 3.4), 0.9), "gold", depth=0)


def w_axe(c, s, h, color="iron", long=14):
    a = radians(20) + 0.16 * s.sin
    t = turn(h, a, long)
    c.put(c.line(turn(h, a + pi, 5), t, 1.1), "wood", depth=1)
    c.put(c.poly(turn(t, a + pi / 2, 1), turn(turn(t, a, 5), a + pi / 2, 8), turn(turn(t, a, -6), a + pi / 2, 8)), color, depth=2)


def w_staff(c, s, h, glow="lime", wood="wood", long=15):
    a = radians(8) + 0.08 * s.sin
    t = turn(h, a, long)
    c.put(c.line(turn(h, a + pi, 7), t, 1), wood, depth=1)
    c.put(c.blob(*t, 3.4), glow, depth=1)
    c.dot("ffffff", (t[0] - 1, t[1] - 1))


# ---------------------------------------------------------------- heads for walkers
def hd_goblin(c, s, x, y, skin, eye, b):
    for side in (-1, 1):
        c.put(c.poly((x + side * 6, y - 3), (x + side * 16, y - 6 + s.flap), (x + side * 7, y + 4)), skin, depth=2)
    c.put(c.blob(x, y, 8.6, 7, 2.6), skin)
    c.eyes(x, y - 2, 5, "ffe25c", 3, 3, False)
    c.dot(INK, (x + 2, y - 1), (x + 7, y - 1), (x + 2, y), (x + 7, y))
    c.flat(c.box(x, y + 4, x + 7, y + 4), INK)
    c.dot("fffdf0", (x + 1, y + 3), (x + 6, y + 3))
    c.put(c.box(x - 7, y - 7, x + 7, y - 5) & c.blob(x, y, 8.6, 7, 2.6), "red", line=None, depth=1)


def hd_skeleton(c, s, x, y, skin, eye, b):
    c.put(c.box(x - 2, y + 5, x + 6, y + 8), skin, depth=1)
    c.put(c.blob(x, y, 8.6, 7, 2.6), skin)
    for k in (0, 6):
        c.flat(c.box(x + k, y - 1, x + k + 2, y + 2), "120c20")
        c.dot(eye, (x + k + 1, y), (x + k + 1, y + 1))
    c.dot(INK, (x, y + 7), (x + 2, y + 7), (x + 4, y + 7), (x + 4, y + 4))
    c.put(c.blob(x, y - 3, 9.4, 6, 2.6, cut=y - 3), "teal", depth=1)
    c.put(c.curve((x, y - 8), (x - 5, y - 14), (x - 11, y - 7 + s.flap), 2, 0.8), "red", depth=1)


def hd_cap(cap, spot, wide=12.5):
    def head(c, s, x, y, skin, eye, b):
        c.put(c.blob(x, y + 2, 7, 6, 2.8), skin)
        c.eyes(x + 1, y + 2, 5, eye)
        c.put(c.blob(x, y - 1, wide, 9, 2.2, cut=y), cap)
        for dx, dy, r in ((-6, -5, 2), (1, -7, 2.4), (7, -4, 1.7)):
            c.put(c.blob(x + dx, y + dy, r), spot, line=None, depth=1, shine=0)
    return head


def hd_horned(horn="bone", mouth="flame", ears=False):
    def head(c, s, x, y, skin, eye, b):
        k = 1 + b * 0.05
        for side in (-1, 1):
            c.put(c.curve((x + side * 6 * k, y - 4), (x + side * 14 * k, y - 5), (x + side * 12 * k, y - 14 * k), 2.4, 0.6), horn, depth=1)
        c.put(c.blob(x, y, 9 * k, 7.4 * k, 2.8), skin, depth=2)
        c.flat(c.box(x + 0, y - 2, x + 2, y), eye)
        c.flat(c.box(x + 6, y - 2, x + 8, y), eye)
        c.dot(INK, (x, y - 2), (x + 1, y - 2), (x + 8, y - 2), (x + 7, y - 2))
        c.flat(c.box(x, y + 3, x + 8, y + 5), "120c20")
        c.dot("fffdf0", (x + 1, y + 3), (x + 3, y + 5), (x + 5, y + 3), (x + 7, y + 5), (x + 1, y + 4), (x + 7, y + 4))
    return head


def hd_cyclops(c, s, x, y, skin, eye, b):
    c.put(c.line((x, y - 6), (x + 2, y - 14), 2, 0.6), "bone", depth=1)
    c.put(c.blob(x, y, 9.6, 8, 2.8), skin)
    c.put(c.blob(x + 3.5, y - 1, 4, 3.8), "white", depth=0, shine=0)
    c.flat(c.blob(x + 4.6, y - 1, 1.8), "c41f3c")
    c.dot(INK, (x + 5, y - 1), (x + 4, y - 1))
    c.flat(c.box(x, y + 5, x + 7, y + 5), INK)
    c.dot("fffdf0", (x + 1, y + 4), (x + 6, y + 4))


def hd_angler(c, s, x, y, skin, eye, b):
    c.put(c.poly((x - 5, y - 4), (x - 13, y - 8 + s.flap), (x - 10, y), (x - 13, y + 6 - s.flap), (x - 5, y + 4)), "sky", depth=1)
    c.put(c.blob(x, y, 9, 7.6, 2.6), skin)
    c.put(c.curve((x - 1, y - 7), (x + 4, y - 17), (x + 11, y - 11 + s.float), 0.7), skin, depth=0)
    c.put(c.blob(x + 11, y - 9 + s.float, 2.4), "yellow", depth=0)
    c.eyes(x + 1, y - 3, 5, "ffe25c", 3, 2, False)
    c.flat(c.poly((x, y + 2), (x + 9, y + 1), (x + 8, y + 5), (x + 1, y + 5)), "120c20")
    c.dot("ffffff", (x + 1, y + 2), (x + 3, y + 2), (x + 5, y + 2), (x + 7, y + 2), (x + 2, y + 5), (x + 6, y + 5))


def hd_goat(c, s, x, y, skin, eye, b):
    c.put(c.poly((x - 10, y + 6), (x - 9, y - 6), (x, y - 10), (x + 8, y - 6), (x + 7, y + 7)), "crimson")
    for side in (-1, 1):
        c.put(c.curve((x + side * 4, y - 6), (x + side * 13, y - 12), (x + side * 13, y - 2), 2.2, 0.8), "bronze", depth=1)
    c.put(c.poly((x - 4, y - 5), (x + 8, y - 5), (x + 8, y + 1), (x + 5, y + 8), (x + 1, y + 8), (x - 3, y + 1)), "bone")
    c.flat(c.box(x - 1, y - 2, x + 1, y), "120c20")
    c.flat(c.box(x + 5, y - 2, x + 7, y), "120c20")
    c.dot("ff8a2a", (x, y - 1), (x + 6, y - 1))
    c.dot(INK, (x + 2, y + 5), (x + 4, y + 5))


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


def b_bear(c, s, x, y, fur, light, eye, b):
    k = 1 + b * 0.05
    ears(c, x, y - 6 * k, fur, 7 * k, 6 * k)
    c.put(c.blob(x, y, 10 * k, 8.4 * k, 2.6), fur)
    c.put(c.blob(x + 4.5 * k, y + 3 * k, 5 * k, 3.8 * k), light, line=None, depth=1)
    c.eyes(x + 1, y - 2, round(6 * k), "c41f3c")
    c.flat(c.box(x + 5 * k, y + 0.5 * k, x + 8 * k, y + 2 * k), INK)
    c.flat(c.box(x + 2 * k, y + 5 * k, x + 8 * k, y + 5 * k), INK)
    c.dot("ffffff", (x + 3 * k, y + 4 * k), (x + 7 * k, y + 4 * k))


def b_hound(c, s, x, y, fur, light, eye, b):
    ears(c, x - 2, y - 4, fur, 5, 10, pointed=True)
    c.put(c.blob(x, y, 8.4, 6.8, 2.6), fur)
    c.put(c.poly((x + 3, y - 2), (x + 13, y), (x + 13, y + 2), (x + 3, y + 3)), fur, depth=1)
    c.put(c.poly((x + 2, y + 5), (x + 11, y + 6), (x + 4, y + 8)), fur, depth=1)
    c.flat(c.poly((x + 4, y + 3), (x + 12, y + 3), (x + 4, y + 5)), "ff8a2a")
    c.dot("fffdf0", (x + 6, y + 3), (x + 9, y + 3), (x + 11, y + 3), (x + 7, y + 5))
    c.flat(c.box(x + 1, y - 2, x + 3, y), "ffe25c")
    for i in range(4):
        c.fire(x - 7 - 4 * i, y + 1 - i * 0.5, 3, 9 - i, s.p + i)


def b_yak(c, s, x, y, fur, light, eye, b):
    for side in (-1, 1):
        c.put(c.curve((x + side * 5, y - 5), (x + side * 13, y - 5), (x + side * 12, y - 13), 2.2, 0.6), "bone", depth=1)
    c.put(c.poly((x - 9, y - 6), (x, y - 9), (x + 9, y - 6), (x + 9, y + 7), (x + 5, y + 5), (x + 2, y + 10), (x - 2, y + 6), (x - 6, y + 10), (x - 9, y + 5)), fur)
    c.put(c.blob(x + 5, y + 3, 4.6, 3.4), light, line=None, depth=1)
    c.eyes(x + 1, y - 2, 6, "3f82e8")
    c.dot(INK, (x + 4, y + 3), (x + 7, y + 3))


def b_rat(c, s, x, y, fur, light, eye, b):
    ears(c, x - 1, y - 5, fur, 5, 9)
    c.put(c.blob(x, y, 8, 6.4, 2.4), fur)
    c.put(c.poly((x + 4, y - 2), (x + 12, y + 2), (x + 4, y + 5)), fur, depth=1)
    c.flat(c.blob(x + 12, y + 2, 1.2), "ff86b0")
    c.eyes(x + 1, y - 2, 5, "e01f3c")
    c.dot("ffffff", (x + 8, y + 5), (x + 8, y + 6), (x + 9, y + 5))


def b_mole(c, s, x, y, fur, light, eye, b):
    c.put(c.blob(x, y, 9, 7.4, 2.4), fur)
    c.put(c.line((x + 7, y + 2), (x + 17, y + 2 + s.flap * 0.6), 4.4, 0.6), "steel", depth=1)
    for k in (9, 12):
        c.tint(c.box(x + k, y - 3, x + k, y + 7), "5a6a96")
    c.put(c.blob(x, y - 3, 10, 6, 2.6, cut=y - 3), "yellow")
    c.put(c.blob(x + 3, y - 6, 2.4), "sky", depth=0)
    c.eyes(x + 1, y - 1, 4, INK)


def t_bushy(color, ring):
    def tail(c, s, x, y):
        tip = (x - 8, y - 11 + 2 * s.sin)
        c.put(c.curve((x + 2, y), (x - 9, y + 1), tip, 2.4, 4), color)
        for k in (0.45, 0.8):
            q = (x - 5 - 3 * k, y - 1 - 8 * k + s.sin)
            c.tint(c.blob(*q, 4.4, 1.4), tone(ring))
    return tail


def t_thin(color):
    return lambda c, s, x, y: c.put(c.curve((x + 2, y + 2), (x - 8, y + 6), (x - 12, y - 4 + 2 * s.sin), 1.2, 0.6), color, depth=0)


# ---------------------------------------------------------------- lizards on two legs
def lizard(c, s, skin, belly, size=0, plate="orange", frill=False, eye="ffe25c", big=True):
    b, x = size, X - 2
    y = F - 9 - b - abs(s.sin) * 1.5
    c.put(c.curve((x - 4, y + 2), (x - 13 - b, y + 4), (x - 18 - b, y - 5 + 2 * s.sin), 4 + b * 0.4, 0.8), skin)
    feet(c, s, x, 4 + b * 0.4, skin, size=2.6 + b * 0.2)
    c.put(c.blob(x - 1, y + 1, 7 + b, 6.4 + b, 2.4), skin, depth=2)
    c.put(c.blob(x + 3, y + 2, 4 + b * 0.6, 4.6 + b * 0.8), belly, line=None, depth=1, shine=0)
    hx, hy, k = x + 6 + b * 0.5, y - 9 - b * 0.5 + 0.5 * s.sin, 1 + b * 0.07
    for i in range(4):
        c.put(c.poly((hx - 6 - 3 * i, hy - 5 + 5 * i), (hx - 11 - 3 * i, hy - 8 + 5 * i), (hx - 8 - 2.6 * i, hy + 5 * i)), plate, depth=1)
    if frill:
        for side in (-1, 0, 1):
            c.put(c.line((hx - 5, hy), (hx - 13, hy + 6 * side + s.flap), 1.8, 1), plate, depth=1)
    c.put(c.blob(hx, hy, 9 * k, 6.6 * k, 2.8), skin)
    c.put(c.blob(hx + 6 * k, hy + 1.5 * k, 6 * k, 4 * k, 3), skin, line=None, depth=0, shine=0)
    c.put(c.blob(hx + 6 * k, hy + 1.5 * k, 6 * k, 4 * k, 3) & ~c.blob(hx, hy, 9 * k, 6.6 * k, 2.8), skin, depth=1)
    c.flat(c.box(hx + 2, hy + 2.6 * k, hx + 11 * k, hy + 3.4 * k), "120c20")
    if big:
        c.dot("fffdf0", *[(hx + 3 + 2 * i, hy + 2.6 * k) for i in range(5)])
    c.flat(c.box(hx + 1, hy - 3 * k, hx + 3, hy - 3 * k + 2), eye)
    c.dot(INK, (hx + 3, hy - 3 * k + 1), (hx + 3, hy - 3 * k + 2))
    c.dot(INK, (hx + 11 * k, hy - 1))
    c.put(c.line((x + 4, y), (x + 9 + b, y + 2 + s.sin), 1.5, 1.2), skin, depth=1)


# ---------------------------------------------------------------- fliers and floaters
def flier(c, s, kind, color, belly, wing, eye=INK, size=0):
    x, y, b = X, F - 18 + s.float * 1.4, size
    up = s.flap
    for side in (-1, 1):
        r = (x + side * 5, y - 1)
        if kind == "bee":
            c.put(c.blob(x - 3 + side * 3, y - 11 - 1.4 * up * side, 4, 6), "ice", depth=0)
        elif kind == "owl":
            c.put(c.poly(r, (x + side * 17, y - 8 - 7 * up), (x + side * 16, y + 1 - 4 * up), (x + side * 12, y + 5 - up), (x + side * 6, y + 6)), wing)
        else:
            tip = (x + side * 20, y - 6 - 8 * up)
            c.put(c.poly(r, (x + side * 11, y - 11 - 5 * up), tip, (x + side * 16, y + 1 - 2 * up), (x + side * 12, y + 0), (x + side * 9, y + 6), (x + side * 5, y + 5)), wing)
    if kind == "bee":
        c.put(c.poly((x - 9, y + 2), (x - 15, y + 6), (x - 8, y + 6)), "black", depth=0)
        c.put(c.blob(x - 1, y + 1, 9.6, 7.6, 2.4), color)
        for k in (-7, -3):
            c.tint(c.box(x + k, y - 7, x + k + 1, y + 9) & c.blob(x - 1, y + 1, 9.6, 7.6, 2.4), INK)
        c.eyes(x + 1, y - 1, 5, "c41f3c", 4, 3)
        for k in (2, 6):
            c.put(c.curve((x + k, y - 6), (x + k + 1, y - 11), (x + k + 4, y - 11 + up), 0.5), "black", depth=0)
        c.flat(c.box(x + 3, y + 5, x + 6, y + 5), INK)
        return
    if kind == "owl":
        ears(c, x, y - 6, color, 6, 7, pointed=True)
        c.put(c.blob(x, y, 9.4, 9, 2.6), color)
        c.put(c.blob(x + 1, y + 5, 5.4, 3.6), belly, line=None, depth=0, shine=0)
        for k in (-2, 6):
            c.put(c.blob(x + k, y - 2, 3.6), "white", depth=0, shine=0)
            c.flat(c.blob(x + k + 0.6, y - 2, 1.7), eye)
            c.dot("ffffff", (x + k, y - 3))
        c.put(c.poly((x + 1, y), (x + 4, y), (x + 2.4, y + 4)), "orange", depth=0)
        return
    ears(c, x, y - 4, color, 6, 10, pointed=True)
    c.put(c.blob(x, y, 8.6, 7.6, 2.5), color)
    c.put(c.blob(x + 1, y + 4.6, 5, 2.8), belly, line=None, depth=0, shine=0)
    c.eyes(x + 1, y - 2, 5, eye)
    c.dot("ffffff", (x + 2, y + 3), (x + 2, y + 4), (x + 6, y + 3), (x + 6, y + 4))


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


def ghost(c, s, color, eye=INK, size=0, hood=None, blade=None):
    b = size
    x, y = X, F - 17 - b * 0.5 + s.float
    w = 10 + b
    low = [(x - w + 2 * w * i / 6 - (2 if i == 0 else 0), y + (13 if i % 2 == 0 else 9) + b + 1.5 * sin(s.p + i)) for i in range(7)]
    m = c.blob(x, y - 1, w, 10 + b * 0.7, 2.4, cut=y) | c.poly((x - w, y - 1), *low, (x + w, y - 1))
    c.put(m, hood or color)
    if hood:
        c.flat(c.blob(x + 3, y + 1, 7 + b * 0.4, 6 + b * 0.3, 2.6), "120c20")
        c.flat(c.box(x + 1, y - 1, x + 3, y + 1), eye)
        c.flat(c.box(x + 6, y - 1, x + 8, y + 1), eye)
        c.dot("ffffff", (x + 2, y), (x + 7, y))
    else:
        c.eyes(x + 1, y - 2, 6, eye, 4, 3)
        c.flat(c.blob(x + 5, y + 4.5, 2, 1.6), eye)
        c.dot("ff9ab0", (x - 1, y + 3), (x + 10, y + 3))
    for side in (-1, 1):
        c.put(c.blob(x + side * (w + 1.5), y + 4 + 1.5 * s.sin * side, 2.6), hood or color, depth=1)
    if blade:
        h = (x + w + 3, y + 4 + 1.5 * s.sin)
        w_sword(c, s, h, blade, 12)


def skull(c, s, tones, line, bone="bone", eye="ffe25c"):
    x, y = X, F - 15 + s.float
    c.fire(x - 1, y + 8, 10, 25, s.p, tones, line)
    c.put(c.box(x - 3, y + 4, x + 7, y + 9 + (s.sin > 0)), bone, depth=1)
    c.put(c.blob(x + 1, y, 9.4, 7.6, 2.5), bone)
    for k in (0, 6):
        c.flat(c.blob(x + 1 + k, y + 0.5, 2, 2.4), "120c20")
        c.dot(eye, (x + 1 + k, y), (x + 1 + k, y + 1), (x + 2 + k, y))
    c.dot(INK, (x + 4, y + 4), (x, y + 7), (x + 2, y + 7), (x + 4, y + 7), (x + 6, y + 7), (x, y + 8), (x + 2, y + 8), (x + 4, y + 8), (x + 6, y + 8))


def eyeball(c, s, white, iris, lid):
    x, y = X, F - 18 + s.float
    for i in range(3):
        a = radians(155 + 26 * i)
        q = (x - 3 + 4 * i - 1, y + 7)
        c.put(c.curve(q, (q[0] - 2, q[1] + 5), (q[0] + 2 * sin(s.p + i), q[1] + 9 - abs(i - 1) * 2), 1.5, 0.6), lid, depth=0)
    for side in (-1, 1):
        c.put(c.poly((x + side * 7, y - 3), (x + side * 17, y - 11 - 5 * s.flap), (x + side * 17, y - 1 - 2 * s.flap), (x + side * 8, y + 4)), lid)
    c.put(c.blob(x, y, 10, 9.4), white)
    c.put(c.blob(x + 3, y + 1, 5), iris, line=None, depth=1, shine=0)
    c.flat(c.blob(x + 4, y + 1, 2.2), "120c20")
    c.flat(c.box(x + 1, y - 2, x + 2, y - 1), "ffffff")
    c.put(c.blob(x, y, 10, 9.4, cut=y - 4), lid, line=None, depth=1)
    c.dot("e03a42", (x - 7, y + 1), (x - 6, y + 2), (x - 6, y + 4), (x - 4, y + 6))


# ---------------------------------------------------------------- crawlers
def spider(c, s, body, mark, eye="ff5a5c", size=0):
    b, x = size, X - 2
    y = F - 11 - b * 0.7 + 0.6 * s.sin
    for side in (-1, 1):
        for i in range(4):
            q = 1.8 * sin(s.p + i * 2.1 + side)
            far = 10 + b * 1.3 + 4 * i
            knee = (x + side * (far - 1), y - 17 - b + 4 * i)
            c.put(c.curve((x + side * 3, y), knee, (x + side * (far + 3) + q, F - 1 - (3 - i)), 1.3 + b * 0.08, 0.7), body, depth=0)
    c.put(c.blob(x - 5 - b * 0.4, y - 4 - b * 0.4, 8.4 + b, 7.4 + b * 0.8, 2.3), body)
    c.flat(c.poly((x - 8 - b * 0.4, y - 9 - b * 0.5), (x - 2 - b * 0.4, y - 9 - b * 0.5), (x - 5 - b * 0.4, y - 5 - b * 0.4), (x - 2 - b * 0.4, y), (x - 8 - b * 0.4, y)), tone(mark))
    hx = x + 6 + b * 0.6
    c.put(c.blob(hx, y, 6.6 + b * 0.5, 5.4 + b * 0.4, 2.5), body)
    c.flat(c.box(hx + 0, y - 2, hx + 1, y), eye)
    c.flat(c.box(hx + 4, y - 2, hx + 5, y), eye)
    c.dot(eye, (hx - 2, y - 3), (hx + 2, y - 4), (hx + 6, y - 4))
    for k in (1, 5):
        c.put(c.line((hx + k, y + 4), (hx + k + 1, y + 7), 0.9, 0.5), "bone", depth=0)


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


def scarab(c, s, shell, mark):
    x, y = X, F - 9 + 0.6 * s.sin
    for i in range(3):
        for side in (-1, 1):
            c.put(c.line((x - 6 + 5 * i, y + 3), (x - 8 + 6 * i + 1.6 * sin(s.p + i + side), F - 1), 1.2, 0.8), "black", depth=0)
    c.put(c.blob(x + 8, y, 6, 5.4, 2.4), "black")
    c.put(c.curve((x + 10, y - 3), (x + 18, y - 6), (x + 15, y - 14 + s.flap), 2, 0.7), "gold", depth=1)
    c.put(c.blob(x - 3, y - 3, 11, 9.4, 2.3), shell, depth=3)
    c.tint(c.curve((x + 2, y - 12), (x - 3, y - 6), (x - 6, y + 6), 0.5), INK)
    c.put(c.blob(x - 3, y - 6, 2.8), mark, depth=1)
    c.eyes(x + 8, y - 1, 4, "ff5a5c", 2)


def cobra(c, s, skin, belly):
    x, y = X - 2, F
    c.put(c.blob(x - 3, y - 4, 11, 4, 2.4), skin)
    c.put(c.curve((x - 11, y - 4), (x - 18, y - 6), (x - 17, y - 12 + s.sin), 2, 0.7), skin, depth=1)
    c.put(c.blob(x - 1, y - 8, 7.6, 3.4, 2.4), skin, depth=1)
    hx, hy = x + 4 + 1.5 * s.sin, y - 21
    c.put(c.curve((x - 2, y - 8), (x - 5, y - 15), (hx - 2, hy + 4), 3.4, 3.4), skin)
    c.put(c.poly((hx - 5, hy - 8), (hx - 13, hy), (hx - 10, hy + 8), (hx - 3, hy + 13), (hx + 5, hy + 12), (hx + 12, hy + 7), (hx + 14, hy), (hx + 7, hy - 8)), skin)
    c.put(c.poly((hx - 1, hy + 2), (hx + 5, hy + 2), (hx + 2, hy + 9), (hx - 1, hy + 9)), belly, line=None, depth=1)
    c.put(c.blob(hx + 2, hy - 3, 7.4, 5.4, 2.6), skin)
    c.eyes(hx + 2, hy - 5, 4, "ffe25c", 3, 2, False)
    c.dot(INK, (hx + 3, hy - 4), (hx + 7, hy - 4))
    c.dot("ffffff", (hx + 4, hy + 2), (hx + 7, hy + 2), (hx + 4, hy + 3), (hx + 7, hy + 3))
    if s.n % 4 < 2:
        c.flat(c.box(hx + 9, hy, hx + 13, hy), "e03a42")


def grub(c, s, skin, plate):
    y = F - 5
    for i in range(4):
        q = X - 13 + 6 * i
        c.put(c.blob(q, y - 1 - 1.6 * sin(s.p - i), 5.4, 5 + 0.3 * i), skin if i % 2 else plate, depth=1)
        c.put(c.blob(q, y + 4, 1.4, 1.2), "bronze", depth=0)
    x, y = X + 11, y - 5 + s.sin
    c.put(c.blob(x, y, 8, 7.4, 2.4), skin)
    for k in (-3, 3):
        c.put(c.line((x + k, y - 6), (x + k * 1.6, y - 11), 1, 0.6), plate, depth=0)
    c.eyes(x, y - 2, 5, INK, 4, 2)
    for k in (1, 6):
        c.put(c.line((x + k, y + 5), (x + k + (1 if k < 3 else -1), y + 9), 1.2, 0.6), "bone", depth=0)


def turtle(c, s, skin, shell, rim):
    x, y = X - 2, F - 7 + 0.5 * s.sin
    feet(c, s, x, 8, skin, size=3)
    c.put(c.blob(x + 14, y - 4 + s.sin, 7, 6, 2.4), skin)
    c.eyes(x + 14, y - 6 + s.sin, 4, INK)
    c.flat(c.box(x + 15, y - 1 + s.sin, x + 20, y - 1 + s.sin), INK)
    c.put(c.blob(x - 1, y - 1, 15, 14, 2.3, cut=y), shell, depth=3)
    for dx, dy in ((-8, -5), (-1, -8), (6, -5)):
        c.put(c.blob(x + dx, y + dy, 2.8, 2.4), rim, line=None, depth=1)
    for dx in (-10, -1, 8):
        c.put(c.poly((x + dx - 3, y - 11 + abs(dx + 1) * 0.35), (x + dx, y - 18 + abs(dx + 1) * 0.35), (x + dx + 3, y - 11 + abs(dx + 1) * 0.35)), "bone", depth=1)
    c.put(c.blob(x - 1, y + 1, 16, 2.4, 3), rim, depth=1)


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


def heart(c, s):
    beat = 1 + 0.08 * max(0, sin(s.p * 2))
    x, y = X, F - 16 + s.float
    for dx, up in ((-3, 0), (4, 2)):
        c.put(c.curve((x + dx, y - 6), (x + dx, y - 13), (x + dx * 2.4, y - 14 - up), 2, 1.8), "crimson", depth=1)
    m = c.blob(x - 5, y - 3, 6.6 * beat, 6.4 * beat) | c.blob(x + 5, y - 3, 6.6 * beat, 6.4 * beat) | c.poly((x - 11 * beat, y), (x + 11 * beat, y), (x, y + 13))
    c.put(m, "blood")
    c.glare(x, y - 3, "ffe25c", 6)
    c.flat(c.box(x + 1, y + 3, x + 7, y + 4), "120c20")
    c.dot("ffffff", (x + 1, y + 3), (x + 3, y + 3), (x + 5, y + 3), (x + 7, y + 3))


def ghost_of(*a, **k):
    return lambda c, s: ghost(c, s, *a, **k)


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
    "enemy0": lambda c, s: brute(c, s, "green", "leather", hd_goblin, (w_club,)),
    "enemy1": lambda c, s: flier(c, s, "bee", "yellow", "white", "ice"),
    "enemy2": lambda c, s: brute(c, s, "bone", "violet", hd_cap("magenta", "white"), (w_staff, "lime")),
    "enemy3": lambda c, s: brute(c, s, "bone", "navy", hd_skeleton, (w_sword,), 0, "7ae8cc"),
    "enemy4": ghost_of("teal", "7ae8cc", hood="navy", blade="teal"),
    "enemy5": lambda c, s: brute(c, s, "teal", "violet", hd_angler, (w_staff, "sky", "bronze")),
    "enemy6": lambda c, s: brute(c, s, "lava", "black", hd_horned("orange"), (w_axe, "orange"), 3, "ffe25c", "flame"),
    "enemy7": lambda c, s: beast(c, s, "crimson", "orange", b_hound, 0, tail=lambda c, s, x, y: c.fire(x - 3, y + 2, 3, 13, s.p, FIRE)),
    "enemy8": lambda c, s: brute(c, s, "black", "crimson", hd_goat, (w_staff, "orange", "bone"), 0),
    "slime": lambda c, s: slime(c, s, "green", 10, "leaf"),
    "racoon": lambda c, s: beast(c, s, "gray", "white", b_racoon, 0, tail=t_bushy("gray", "black")),
    "shroom": lambda c, s: brute(c, s, "bone", "bone", hd_cap("red", "white", 13), None, 0),
    "bear": lambda c, s: beast(c, s, "brown", "sand", b_bear, 4),
    "ghost": ghost_of("white"),
    "mole": lambda c, s: beast(c, s, "navy", "pink", b_mole, 3),
    "frostskull": lambda c, s: skull(c, s, BLUEFIRE, "1e2a62", "white", "74d4f8"),
    "nightowl": lambda c, s: flier(c, s, "owl", "navy", "sky", "night", "8a4ae0"),
    "ember": lambda c, s: flame(c, s, FIRE, "5a1434"),
    "cyclops": lambda c, s: brute(c, s, "orange", "leather", hd_cyclops, (w_club, "stone", 16, "bone"), 4),
    "fireskull": lambda c, s: skull(c, s, FIRE, "5a1434"),
    "redeye": lambda c, s: eyeball(c, s, "white", "red", "crimson"),
    "viper": lambda c, s: cobra(c, s, "lime", "sand"),
    "sandspider": lambda c, s: spider(c, s, "fur", "yellow", "a0dc48"),
    "fireowl": lambda c, s: flier(c, s, "owl", "orange", "yellow", "red", "c41f3c"),
    "grub": lambda c, s: grub(c, s, "yellow", "orange"),
    "sandbat": lambda c, s: flier(c, s, "bat", "fur", "sand", "brown", INK),
    "scarab": lambda c, s: scarab(c, s, "teal", "gold"),
    "trex": lambda c, s: lizard(c, s, "green", "sand", 4, "red"),
    "turtle": lambda c, s: turtle(c, s, "lime", "bronze", "sand"),
    "iceslime": lambda c, s: slime(c, s, "sky", 10, "ice"),
    "icebat": lambda c, s: flier(c, s, "bat", "sky", "white", "blue", "2a48a0"),
    "axolotl": lambda c, s: lizard(c, s, "pink", "white", 0, "magenta", True, INK, False),
    "icelizard": lambda c, s: lizard(c, s, "blue", "ice", 1, "ice"),
    "iceflame": lambda c, s: flame(c, s, BLUEFIRE, "1e2a62"),
    "iceshroom": lambda c, s: brute(c, s, "white", "ice", hd_cap("blue", "ice", 13), None, 0),
    "yak": lambda c, s: beast(c, s, "white", "pale", b_yak, 5),
    "rat": lambda c, s: beast(c, s, "violet", "pink", b_rat, -1, tail=t_thin("pink")),
    "brute": lambda c, s: brute(c, s, "violet", "black", hd_horned("bone"), (w_club, "iron", 16, "steel"), 4, "ffe25c"),
    "paleeye": lambda c, s: eyeball(c, s, "pale", "violet", "night"),
    "redspider": lambda c, s: spider(c, s, "crimson", "black", "ffe25c"),
    "heart": heart,
    "octopus": lambda c, s: squid(c, s, "magenta", "pink"),
    "greytrex": lambda c, s: lizard(c, s, "gray", "pale", 4, "violet", eye="ff5a5c"),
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
        (OUT / "frames.json").write_text(json.dumps({**{f"hero{h}{e}": 8 for h in range(7) for e in ("", "e")}, **{k: 8 for k in sheets}}, indent=1) + "\n")
