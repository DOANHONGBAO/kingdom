"""Draw the ten bosses: a looping strip and an attack strip ("c") of eight frames each.

draw_foes.py writes them with the rest. Run with --preview FILE [KEY...] to look at them.
"""

import sys
from math import cos, pi, radians, sin

from PIL import Image

from chibi import INK, TONES, Canvas, strip, turn

W, H, X, F = 150, 124, 74, 112


class Step:
    def __init__(self, n, cast):
        self.n, self.cast = n, cast
        self.p = p = 2 * pi * n / 8
        self.sin, self.cos = sin(p), cos(p)
        self.k = (0.4, 0.8, 1, 1, 1, 1, 0.9, 0.6)[n] if cast else 0  # How far the attack pose is raised.
        self.jolt = (n % 2) * 1.0 if cast else 0
        self.float = 2 * sin(p)


def tone(name, k=1):
    return "%02x%02x%02x" % TONES[name][k]


def mixed(a, b, k):
    return a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k


def glow_eyes(c, x, y, color, gap, w=4, h=3):
    for q in (0, gap):
        c.flat(c.box(x + q, y, x + q + w - 1, y + h - 1), color)
        c.flat(c.box(x + q + 1, y + 1, x + q + w - 2, y + h - 2 if h > 2 else y + 1), "ffffff")
    c.dot("120c20", (x, y), (x + gap + w - 1, y))


def crown(c, x, y, wide, tall, metal="gold", gem="e03a42"):
    pts = [(x - wide, y)]
    for i in range(5):
        t = -1 + i / 2
        pts += [(x + t * wide * 1.15, y - tall * (1 - 0.3 * abs(t)))]
        if i < 4:
            pts += [(x + (t + 0.25) * wide, y - tall * 0.4)]
    c.put(c.poly(*pts, (x + wide, y)), metal, depth=2)
    for d in (-0.55, 0, 0.55):
        c.flat(c.blob(x + d * wide, y - tall * 0.2, 1.3), gem)


def ash_lord(c, s):  # A furnace of a knight with a magma greatsword.
    x, y = X - 4, F - 25 - s.jolt * 0.6 + 0.8 * s.sin
    c.put(c.poly((x - 12, y - 12), (x + 8, y - 12), (x + 6, F - 1), (x - 6, F - 5), (x - 14 - 2 * s.sin, F), (x - 20 - 3 * s.sin, F - 6), (x - 25 - 3 * s.sin, F - 1)), "crimson", depth=3)
    for i, side in enumerate((-1, 1)):
        c.put(c.box(x + side * 9 - 6, F - 11, x + side * 9 + 6, F), "black", depth=2)
        c.flat(c.box(x + side * 9 - 3, F - 7, x + side * 9 + 4, F - 6), "ff8130")
    c.put(c.blob(x, y, 19, 15, 3), "black", depth=4, shine=2)
    c.put(c.blob(x + 4, y + 1, 8, 7), "flame", depth=2)
    c.flat(c.blob(x + 4, y + 2, 4, 3.4 + 0.6 * s.sin), "fff6b0")
    for k in (-1, 3, 7):
        c.flat(c.box(x + k + 1, y - 7, x + k + 1, y + 8), INK)
    hx, hy = x + 3, y - 24
    c.fire(hx - 2, hy + 4, 15, 40 + 6 * s.k, s.p, line="5a1434")
    for side in (-1, 1):
        c.put(c.curve((hx + side * 10, hy - 4), (hx + side * 25, hy - 5), (hx + side * 21, hy - 24), 4, 0.8), "bone", depth=2)
    c.put(c.blob(hx, hy, 15, 12.6, 3), "black", depth=3, shine=2)
    c.tint(c.box(hx - 15, hy - 6, hx + 15, hy - 5) & c.blob(hx, hy, 15, 12.6, 3), "ffb830")
    c.flat(c.box(hx - 4, hy - 2, hx + 14, hy + 3), "120c20")
    glow_eyes(c, hx - 1, hy - 2, "ffe25c", 9)
    for i in range(4):
        c.flat(c.box(hx - 1 + 4 * i, hy + 6, hx + 4 * i, hy + 10), "ff8130")
    for side in (-1, 1):
        c.put(c.blob(x + side * 20, y - 9, 8, 7), "iron", depth=2, shine=2)
        c.put(c.line((x + side * 22, y - 14), (x + side * 29, y - 23), 2.4, 0.6), "orange", depth=1)
    hand = mixed((x + 27, y + 5), (x + 22, y - 16), s.k)
    a = radians(24 + 4 * s.sin) - s.k * radians(40)
    tip = turn(hand, a, 47)
    c.put(c.line(turn(hand, a, 5), turn(hand, a, 40), 4.6, 5.4) | c.line(turn(hand, a, 40), tip, 5, 0.6), "lava", depth=2)
    c.flat(c.line(turn(hand, a, 8), turn(hand, a, 41), 1.7), "ff8130")
    c.flat(c.line(turn(hand, a, 9), turn(hand, a, 36), 0.7), "ffe25c")
    c.put(c.line(turn(turn(hand, a, 4), a + pi / 2, 9), turn(turn(hand, a, 4), a - pi / 2, 9), 2), "gold", depth=1)
    c.put(c.line((x + 21, y - 6), hand, 4, 4.4), "black", depth=1)
    c.put(c.blob(*hand, 5), "iron", depth=2)
    off = mixed((x - 26, y + 7), (x - 27, y - 10), s.k)
    c.put(c.line((x - 20, y - 5), off, 4, 4.4), "black", depth=1)
    c.put(c.blob(*off, 5), "iron", depth=2)
    if s.cast:
        c.fire(off[0], off[1] - 3, 5, 17, s.p)


def abyss_queen(c, s):  # An octopus empress with a trident.
    x, y = X - 2, F - 38 + 0.5 * s.float
    for i in range(7):
        t = -1 + i / 3
        end = (x + t * 40 + 3 * sin(s.p + i * 1.3), F - 2 - 3 * (i % 2) - 16 * s.k * abs(t) * (i % 2))
        c.put(c.curve((x + t * 11, y + 14), (x + t * 24, F + 8), end, 5.6, 1.6), "teal" if i % 2 else "violet", depth=2)
        for k in (0.5, 0.75):
            c.flat(c.blob(x + t * (11 + 26 * k), F - 5 - 2 * (i % 2), 1), "ffc4d6")
    c.put(c.poly((x - 9, y - 2), (x + 9, y - 2), (x + 15, y + 19), (x - 15, y + 19)), "violet", depth=3)
    for r in range(3):
        for k in range(-2, 3):
            c.tint(c.blob(x + 5 * k + (r % 2) * 2.5, y + 3 + 5 * r, 1.8, 1), "c08cff")
    hx, hy = x + 2, y - 18
    for side in (-1, 1):  # Fins as a collar.
        c.put(c.poly((hx + side * 5, hy + 14), (hx + side * 27, hy + 2 + 1.5 * s.sin), (hx + side * 23, hy + 9), (hx + side * 27, hy + 16), (hx + side * 6, hy + 18)), "magenta", depth=2)
    c.put(c.curve((hx - 8, hy - 8), (hx - 25, hy - 2), (hx - 20 - 2 * s.sin, hy + 22), 7, 2), "teal", depth=2)
    c.put(c.blob(hx, hy, 16, 13.4, 2.8), "sky", depth=3, shine=2)
    c.put(c.poly((hx - 17, hy + 5), (hx - 16, hy - 8), (hx - 6, hy - 15), (hx + 8, hy - 15), (hx + 17, hy - 6), (hx + 16, hy - 1), (hx + 9, hy - 8), (hx + 6, hy - 3), (hx, hy - 8), (hx - 9, hy - 3), (hx - 10, hy + 7)), "teal", depth=2)
    c.eyes(hx + 0, hy, 9, "8c1f70", 6, 4)
    c.flat(c.box(hx - 1, hy - 2, hx + 3, hy - 2) | c.box(hx + 9, hy - 2, hx + 13, hy - 2), INK)
    c.flat(c.box(hx + 5, hy + 8, hx + 9, hy + (10 if s.cast else 8)), "8c1f70")
    c.dot("ff86b0", (hx - 3, hy + 6), (hx - 2, hy + 6), (hx + 14, hy + 6), (hx + 15, hy + 6))
    crown(c, hx, hy - 12, 13, 15, "gold", "ff86b0")
    hand = mixed((x + 22, y + 5), (x + 22, y - 10), s.k)
    a = radians(6 + 3 * s.sin)
    top = turn(hand, a, 30)
    c.put(c.line(turn(hand, a + pi, 24), top, 1.6), "gold", depth=1)
    for d in (-1, 0, 1):
        q = turn(top, a + pi / 2, d * 7)
        c.put(c.line(turn(q, a, -2 + 2 * (d == 0)), turn(q, a, 12 + 4 * (d == 0)), 1.9, 0.6), "gold", depth=1)
    c.put(c.line(turn(top, a + pi / 2, 8), turn(top, a - pi / 2, 8), 1.5), "gold", depth=1)
    c.put(c.line((x + 9, y + 1), hand, 3, 2.6), "sky", depth=1)
    off = mixed((x - 20, y + 8), (x - 24, y - 12), s.k)
    c.put(c.line((x - 9, y + 1), off, 3, 2.6), "sky", depth=1)
    if s.cast:
        c.put(c.blob(off[0] - 1, off[1] - 9, 6 + s.jolt), "blue", depth=2)
        c.flat(c.blob(off[0] - 2, off[1] - 10, 2.4), "ccf8ff")


def reaper(c, s):  # Death in front of an eclipsed sun.
    x, y = X - 3, F - 40 + s.float
    ex, ey = x + 1, y - 13
    for i in range(12):
        a = pi * i / 6 + s.p / 12
        r = 36 + (6 if i % 2 else 2) + 3 * s.k
        c.put(c.line((ex + 30 * cos(a), ey + 30 * sin(a)), (ex + r * cos(a), ey + r * sin(a)), 3, 0.6), "violet", depth=0)
    c.put(c.blob(ex, ey, 32), "violet", depth=3)
    c.flat(c.blob(ex, ey, 28.4), "120c20")
    hem = [(x - 27 + 9 * i, F - (6 if i % 2 else 0) - 4 + 2 * sin(s.p + i)) for i in range(7)]
    c.put(c.poly((x - 11, y - 6), (x + 11, y - 6), (x + 21, y + 14), (x + 27, F - 8), *hem[::-1]), "night", depth=4, shine=2)
    c.put(c.poly((x + 1, y + 2), (x + 8, y + 2), (x + 14, F - 9), (x + 6, F - 5), (x, F - 10)), "void", line=None, depth=2)
    c.put(c.box(x - 12, y + 6, x + 13, y + 9), "gold", depth=1)
    hx, hy = x + 2, y - 14
    c.put(c.poly((hx - 21, hy + 14), (hx - 19, hy - 9), (hx - 5, hy - 20), (hx + 12, hy - 16), (hx + 20, hy - 3), (hx + 17, hy + 14)), "night", depth=3, shine=2)
    c.flat(c.blob(hx + 3, hy + 2, 14.6, 12, 2.6), "120c20")
    c.put(c.blob(hx + 4, hy, 12, 10, 2.6), "bone", depth=2)
    c.put(c.box(hx - 1, hy + 8, hx + 11, hy + 12 + 2 * s.k), "bone", depth=1)
    for q in (0, 9):
        c.flat(c.blob(hx + q, hy + 0.6, 3.4, 3.4), "120c20")
        c.flat(c.blob(hx + q + 0.6, hy + 0.6, 1.7), "ff5ae0")
        c.dot("ffffff", (hx + q + 1, hy))
    c.flat(c.poly((hx + 4, hy + 6), (hx + 6, hy + 6), (hx + 5, hy + 4)), "120c20")
    for k in range(5):
        c.flat(c.box(hx + 2 * k + 1, hy + 9, hx + 2 * k + 1, hy + 11), INK)
    crown(c, hx + 1, hy - 14, 11, 12, "gold", "ff5ae0")
    hand = mixed((x + 24, y + 7), (x + 24, y - 7), s.k)
    a = radians(8 + 3 * s.sin) + s.k * radians(16)
    top = turn(hand, a, 42)
    c.put(c.line(turn(hand, a + pi, 26), top, 1.7), "bronze", depth=1)
    bend, tip = turn(top, a - pi / 2 + 0.12, 32), turn(turn(hand, a, 22), a - pi / 2, 42)
    c.put(c.curve(top, bend, tip, 6, 0.7), "steel", depth=2, shine=2)
    c.flat(c.curve(turn(top, a, 3), turn(bend, a, 2), tip, 0.6), "ff88cc")
    c.put(c.blob(*top, 4), "gold", depth=2)
    for h in (hand, mixed((x - 21, y + 9), (x + 14, y + 8), s.k)):
        c.put(c.line((x + (9 if h is hand else -9), y - 1), h, 5, 4), "night", depth=2)
        c.put(c.blob(*h, 3.4), "bone", depth=1)


def scorpion(c, s):
    x, y = X - 6, F - 18 + 0.8 * s.sin
    pts = [(x - 20, y - 2), (x - 36, y - 10), (x - 41, y - 26), (x - 35, y - 42), (x - 20, y - 52)]
    pts = [(q[0] + (i * 1.2) * s.sin + i * 2.5 * s.k, q[1] + i * 1.5 * s.k) for i, q in enumerate(pts)]
    end = (pts[-1][0] + 15, pts[-1][1] + 9)
    c.put(c.curve((pts[-1][0] + 5, pts[-1][1]), (pts[-1][0] + 17, pts[-1][1] - 3), end, 5, 0.7), "magenta", depth=2)
    for a, b in zip(pts, pts[1:]):
        c.put(c.line(a, b, 4), "bronze", depth=1)
    for i, q in enumerate(pts):
        c.put(c.blob(*q, 9.4 - 0.6 * i), "gold", depth=3, shine=1)
    for side in (-1, 1):
        for i in range(3):
            q = x - 12 + 11 * i
            c.put(c.curve((q, y + 3), (q + side * 13, y - 16 + 2 * i), (q + side * 19 + 2 * sin(s.p + i * 2 + side), F - 2 * (side < 0)), 2.8, 1.2), "bronze", depth=1)
    c.put(c.blob(x - 6, y - 2, 21, 12, 2.4), "gold", depth=4, shine=2)
    for k in (-17, -9, -1):
        c.tint(c.curve((x + k, y - 13), (x + k - 4, y - 2), (x + k, y + 9), 0.6), tone("gold", 0))
    hx, hy = x + 15, y - 7
    c.put(c.blob(hx, hy, 15, 12.6, 2.8), "gold", depth=3, shine=2)
    c.put(c.poly((hx - 12, hy - 7), (hx - 7, hy - 19), (hx, hy - 11), (hx + 4, hy - 21), (hx + 8, hy - 11), (hx + 16, hy - 16), (hx + 13, hy - 5)), "sky", depth=2)
    c.flat(c.box(hx - 5, hy - 3, hx + 14, hy + 2), "120c20")
    glow_eyes(c, hx - 2, hy - 2, "ff5a5c", 10)
    for k in (0, 8):
        c.put(c.line((hx + k, hy + 9), (hx + k + 3, hy + 15), 2, 0.7), "bone", depth=1)
    for side, far in ((-1, 0), (1, 1)):
        q = mixed((hx + 17 + 7 * far, y + 6 - 7 * (side < 0)), (hx + 13 + 14 * far, y - 30 + 13 * far), s.k)
        q = (q[0], q[1] + 1.5 * s.sin * side)
        c.put(c.line((hx + 4 + 4 * far, y + 3), q, 3.6), "bronze", depth=1)
        up = -0.3 - 0.5 * s.k
        for d in (-1, 1):
            a = up + pi / 2 + d * (0.55 - 0.1 * s.jolt)
            c.put(c.curve(q, turn(q, a + 0.4 * d, 11), turn(q, up + pi / 2 + d * 0.16, 20), 5.4, 0.8), "gold", depth=2)
        c.put(c.blob(*q, 5.4), "gold", depth=2)


def ice_dragon(c, s):
    x, y = X - 6, F - 24 + 0.8 * s.sin
    up = 6 * s.sin + 10 * s.k
    for side in (1, -1):
        k = 0.72 if side > 0 else 1
        r, el = (x - 3 + 4 * side, y - 9), (x - 3 + side * 20 * k, y - 40 - up)
        tips = [(x - 3 + side * 46 * k, y - 30 - up), (x - 3 + side * 44 * k, y - 8 - up * 0.5), (x - 3 + side * 28 * k, y + 5)]
        web = [r, el]
        for i, t in enumerate(tips):
            web.append(t)
            if i < 2:
                web.append(((t[0] + tips[i + 1][0]) / 2 - side * 6, (t[1] + tips[i + 1][1]) / 2 - 4))
        c.put(c.poly(*web, (x - 3, y + 2)), "blue", depth=4, shine=2)
        for t in tips:
            c.tint(c.line(el, t, 0.9), tone("ice"))
        c.put(c.line(r, el, 2.6, 1.8), "ice", depth=1)
    c.put(c.curve((x - 12, y + 10), (x - 30, F + 4), (x - 42, F - 14 + 3 * s.sin), 8, 1.4), "sky", depth=3)
    c.put(c.poly((x - 45, F - 20 + 3 * s.sin), (x - 36, F - 20 + 3 * s.sin), (x - 41, F - 9 + 3 * s.sin)), "ice", depth=1)
    for side in (-1, 1):
        c.put(c.blob(x + side * 12, F - 6, 8, 6, 2.6), "sky", depth=2)
        for k in (-4, 1, 6):
            c.put(c.line((x + side * 12 + k, F - 2), (x + side * 12 + k + 2, F), 1.3, 0.6), "ice", depth=0)
    c.put(c.blob(x, y, 18, 18, 2.4), "sky", depth=4, shine=2)
    c.put(c.blob(x + 6, y + 3, 10, 13), "ice", line=None, depth=2)
    for k in range(4):
        c.tint(c.box(x - 2, y - 5 + 5 * k, x + 14, y - 5 + 5 * k), tone("ice", 0))
    hx, hy = x + 12 + 2 * s.k, y - 27 - 2 * s.k + 0.6 * s.sin
    for i in range(3):
        c.put(c.line((hx - 11 - 1 * i, hy + 1 + 8 * i), (hx - 22 - 1 * i, hy - 4 + 9 * i), 3, 0.7), "ice", depth=1)
    for side in (-1, 1):
        c.put(c.curve((hx - 3 + side * 6, hy - 8), (hx - 6 + side * 12, hy - 18), (hx - 14 + side * 13, hy - 27), 3, 0.7), "ice", depth=1)
    c.put(c.blob(hx, hy, 16, 12, 2.8), "sky", depth=3, shine=2)
    jaw = 6 * s.k
    if s.cast:
        c.put(c.poly((hx + 1, hy + 7), (hx + 22, hy + 9 + jaw), (hx + 16, hy + 14 + jaw), (hx, hy + 12)), "sky", depth=1)
        c.flat(c.poly((hx + 4, hy + 6), (hx + 22, hy + 6), (hx + 19, hy + 8 + jaw), (hx + 4, hy + 9)), "2a48a0")
        c.put(c.blob(hx + 25, hy + 8, 6 + s.jolt), "ice", depth=0)
        c.flat(c.blob(hx + 25, hy + 8, 3), "ffffff")
    c.put(c.blob(hx + 12, hy + 2, 12, 6.4, 3), "sky", depth=2)
    c.flat(c.box(hx + 3, hy + 5, hx + 23, hy + 6), "2a48a0")
    for k in range(5):
        c.dot("ffffff", (hx + 5 + 4 * k, hy + 7), (hx + 5 + 4 * k, hy + 6))
    c.flat(c.blob(hx + 20, hy - 1, 1.2), "2a48a0")
    c.flat(c.box(hx + 1, hy - 6, hx + 6, hy - 2), "ffe25c")
    c.flat(c.box(hx + 4, hy - 6, hx + 5, hy - 2), INK)
    c.put(c.line((hx - 1, hy - 8), (hx + 8, hy - 6), 1.2), "sky", line=None, depth=0)
    for h in ((x + 17, y + 2), (x + 10, y + 5)):
        c.put(c.line((h[0] - 6, h[1] - 4), (h[0] + 6, h[1] + 2 - 9 * s.k), 3, 2.6), "sky", depth=1)


def black_sun(c, s):
    x, y = X, F - 47 + s.float
    n = 16
    for i in range(n):
        a = 2 * pi * i / n + s.p / n
        r = 48 + (7 if i % 2 else 0) + 4 * s.k + 1.5 * sin(s.p * 2 + i)
        b = (x + 33 * cos(a), y + 33 * sin(a))
        c.put(c.curve(b, (x + 42 * cos(a + 0.14), y + 42 * sin(a + 0.14)), (x + r * cos(a + 0.05), y + r * sin(a + 0.05)), 5, 0.7), "orange" if i % 2 else "yellow", depth=1)
    c.put(c.blob(x, y, 37), "flame", depth=3)
    c.put(c.blob(x, y, 33), "black", depth=5, shine=3)
    for a, r in ((2.4, 24), (3.6, 26), (0.6, 27), (5.2, 25)):
        q = (x + r * cos(a), y + r * sin(a))
        c.flat(c.line(q, (q[0] + 5 * cos(a * 3), q[1] + 5 * sin(a * 3)), 0.8), "ff8130")
    for side, q in ((-1, x - 10), (1, x + 14)):
        c.flat(c.poly((q - 8, y - 9 + (side > 0) * 6), (q + 8, y - 9 + (side < 0) * 6), (q + 6, y + 4), (q - 6, y + 4)), "ffe25c")
        c.flat(c.blob(q + 1, y - 1, 2.6, 4), "c41f3c")
        c.flat(c.box(q, y - 3, q + 1, y - 2), "ffffff")
    if s.cast:
        c.flat(c.blob(x + 2, y + 17, 11, 7 + s.jolt), "ff8130")
        c.flat(c.blob(x + 2, y + 18, 7, 4), "ffe25c")
    else:
        c.flat(c.poly((x - 14, y + 11), (x + 18, y + 11), (x + 9, y + 21), (x - 5, y + 21)), "ff8130")
    for k in range(5):
        c.flat(c.poly((x - 11 + 6 * k, y + 10), (x - 6 + 6 * k, y + 10), (x - 8.5 + 6 * k, y + 15)), "35314f")
    for side in (-1, 1):
        q = (x + side * 56, y + 14 - 26 * s.k + 3 * s.sin * side)
        c.put(c.blob(*q, 7.6), "black", depth=2)
        for d in (-1, 0, 1):
            c.put(c.line((q[0] + d * 4, q[1] - 5), (q[0] + d * 7, q[1] - 13), 2, 0.8), "flame", depth=0)


def golem(c, s):  # Runes, stone and one big gun.
    x, y = X - 6, F - 32 + 0.7 * s.sin
    for side in (-1, 1):
        c.put(c.box(x + side * 12 - 8, F - 16, x + side * 12 + 8, F), "stone", depth=3)
        c.flat(c.box(x + side * 12 - 3, F - 10, x + side * 12 + 4, F - 9), "7ae8cc")
    c.put(c.box(x - 23, y - 15, x + 23, y + 15) & c.blob(x, y, 24, 17, 5), "stone", depth=4, shine=2)
    c.put(c.blob(x + 4, y + 1, 9), "teal", depth=2)
    c.flat(c.blob(x + 4, y + 1, 5 + s.jolt), "c8fff0")
    c.flat(c.box(x + 3, y - 5, x + 4, y + 7) | c.box(x - 1, y, x + 9, y + 1), "2ea8a0")
    for q in ((x - 17, y - 9), (x - 15, y + 9), (x + 18, y + 9)):
        c.flat(c.box(q[0], q[1], q[0] + 1, q[1] + 4) | c.box(q[0] - 2, q[1] + 1, q[0] + 3, q[1] + 1), "7ae8cc")
    c.put(c.blob(x - 14, y - 15, 8, 3), "moss", depth=1)
    hx, hy = x + 6, y - 27
    c.put(c.box(hx - 15, hy - 12, hx + 15, hy + 11) & c.blob(hx, hy, 16, 12.6, 5), "stone", depth=3, shine=2)
    c.put(c.box(hx - 16, hy - 13, hx + 16, hy - 8), "bronze", depth=2)
    c.put(c.poly((hx - 3, hy - 13), (hx, hy - 24), (hx + 6, hy - 24), (hx + 9, hy - 13)), "bronze", depth=2)
    c.flat(c.blob(hx + 3, hy - 17, 2.4), "7ae8cc")
    c.flat(c.box(hx - 6, hy - 4, hx + 14, hy + 2), "120c20")
    glow_eyes(c, hx - 3, hy - 3, "7ae8cc", 11, 5, 4)
    for k in range(4):
        c.flat(c.box(hx - 3 + 5 * k, hy + 6, hx - 1 + 5 * k, hy + 8), tone("stone", 0))
    off = mixed((x - 34, y + 9), (x - 32, y - 26), s.k)
    c.put(c.blob(x - 27, y - 8, 9, 8), "stone", depth=2)
    c.put(c.line((x - 29, y - 4), off, 5), "bronze", depth=1)
    c.put(c.box(off[0] - 9, off[1] - 7, off[0] + 8, off[1] + 8), "stone", depth=3)
    c.flat(c.box(off[0] - 3, off[1] - 1, off[0] + 2, off[1]), "7ae8cc")
    c.put(c.blob(x + 25, y - 8, 9, 8), "stone", depth=2)
    gx, gy = x + 27 - 3 * s.jolt, y + 1 - 2 * s.k
    c.put(c.box(gx - 7, gy - 9, gx + 16, gy + 9), "bronze", depth=3, shine=2)
    c.put(c.box(gx + 15, gy - 11, gx + 21, gy + 11), "stone", depth=2)
    for k in (0, 6):
        c.flat(c.box(gx + k, gy - 6, gx + k + 2, gy + 5), "7ae8cc")
    c.flat(c.box(gx + 21, gy - 8, gx + 22, gy + 8), "120c20")
    if s.cast:
        c.put(c.blob(gx + 27, gy, 7 + 2 * s.jolt), "teal", depth=0)
        c.flat(c.blob(gx + 27, gy, 4 + s.jolt), "f0ffff")


def tree_king(c, s):  # Rooted: only the crown and the branches move.
    x, y = X - 2, F - 34
    for i in range(7):
        t = -1 + i / 3
        c.put(c.curve((x + t * 14, F - 16), (x + t * 24, F - 12), (x + t * 44, F - 1 + (i % 2)), 5, 1.2), "brown", depth=2)
    c.put(c.poly((x - 18, y - 20), (x + 19, y - 20), (x + 17, y + 6), (x + 25, F - 1), (x - 25, F - 1), (x - 17, y + 6)), "brown", depth=4, shine=2)
    for k, (a, b) in ((-13, (-6, 26)), (-6, (12, 30)), (13, (-10, 18)), (17, (20, 31))):
        c.tint(c.box(x + k, y + a, x + k, y + b), tone("brown", 0))
    sway = 1.5 * s.sin
    for side in (-1, 1):
        q = mixed((x + side * 41, y - 4), (x + side * 37, y - 40), s.k)
        q = (q[0], q[1] + 2 * s.sin * side)
        c.put(c.curve((x + side * 16, y - 6), (x + side * 32, y - 10), q, 5, 3.4), "brown", depth=2)
        for d in (-0.7, 0, 0.7):
            c.put(c.line(q, turn(q, side * (1.7 - 1.3 * s.k) + d, 12), 2.2, 0.7), "brown", depth=1)
        c.put(c.blob(x + side * 27, y - 11, 6, 3.6), "moss", depth=1)
    for dx, dy, r in ((-26, -29, 15), (26, -30, 15), (-12, -42, 16), (13, -43, 16), (0, -33, 17)):
        c.put(c.blob(x + dx + sway * (-dy / 40), y + dy, r, r * 0.8), "swamp", depth=4, shine=2)
    for dx, dy in ((-31, -31), (-18, -47), (4, -49), (20, -38), (33, -29), (-6, -36)):
        c.put(c.blob(x + dx + sway, y + dy, 3), "moss", line=None, depth=1)
    for dx, dy, col in ((-23, -22, "violet"), (22, -21, "violet"), (27, -39, "magenta"), (-9, -52, "magenta")):
        c.put(c.blob(x + dx + sway, y + dy, 3.6 + 0.8 * s.k), col, depth=1)
    for q in (x - 9, x + 11):
        c.flat(c.blob(q, y - 10, 6.4, 5.4), "120c20")
        c.flat(c.blob(q + 1, y - 10, 3 + 0.6 * s.jolt), "dcff86")
        c.flat(c.blob(q + 1, y - 10, 1.2), "ffffff")
    c.flat(c.poly((x - 17, y - 19), (x - 2, y - 13), (x - 3, y - 11), (x - 17, y - 16)) | c.poly((x + 19, y - 19), (x + 4, y - 13), (x + 5, y - 11), (x + 19, y - 16)), tone("brown", 0))
    m = 5 * s.k
    c.flat(c.poly((x - 13, y + 1), (x - 5, y + 4), (x + 1, y + 2), (x + 7, y + 4), (x + 15, y + 1), (x + 11, y + 12 + m), (x + 1, y + 15 + m), (x - 9, y + 12 + m)), "120c20")
    if s.cast:
        c.flat(c.blob(x + 1, y + 11 + m * 0.5, 6, 4), "a0dc48")
    for k in (-8, 0, 8):
        c.flat(c.poly((x + k - 2, y + 2), (x + k + 3, y + 2), (x + k, y + 8)), "ece0c4")
    for dx in (-14, 17):
        c.put(c.blob(x + dx, F - 13, 5.4, 3), "magenta", depth=1)
        c.put(c.box(x + dx - 1, F - 11, x + dx + 1, F - 7), "bone", depth=0)


def slime_king(c, s):
    squash = (0, 1, 2, 1, 0, -1, -2, -1)[s.n] * (1.6 if s.cast else 1)
    rx, ry = 41 + squash, 28 - squash
    y = F
    for dx, a, l in ((-30, -0.7, 20), (29, 0.7, 20), (-19, -0.35, 28), (18, 0.35, 28)):
        b = (X + dx, y - ry * 1.35)
        c.put(c.line(b, turn(b, a, l + 5 * s.k), 6, 0.8), "pink", depth=3)
        c.flat(c.line(turn(b, a, 4), turn(b, a, l - 6), 0.8), "ffffff")
    body = c.blob(X, y - ry * 0.95, rx, ry, 2.5, cut=y)
    c.put(body, "violet", depth=6, shine=2)
    c.flat(c.blob(X - 4, y - ry * 0.75, rx * 0.72, ry * 0.62), "9d5cf0")
    for dx, dy, r in ((-25, -13, 4), (-15, -8, 2), (27, -12, 3), (20, -40, 2.4), (-29, -30, 2)):
        c.flat(c.blob(X + dx, y + dy, r) & ~c.blob(X + dx + 0.8, y + dy + 0.8, r - 1.2), "e0c4ff")
    for dx, dy, t in ((-20, -20, 0.5), (24, -22, -0.4)):  # Swallowed bones.
        q = (X + dx, y + dy + s.sin)
        c.flat(c.line(turn(q, t, 5), turn(q, t + pi, 5), 1) | c.blob(*turn(q, t, 6), 2) | c.blob(*turn(q, t + pi, 6), 2), "e6d4ff")
    c.flat(c.blob(X - 19, y - ry * 1.5, 7, 3.6), "ffffff")
    c.flat(c.blob(X - 28, y - ry * 1.2, 2, 2.4), "ffffff")
    ey = y - ry * 1.05
    for q in (X - 4, X + 17):
        c.flat(c.box(q - 4, ey - 6, q + 4, ey + 6) & c.blob(q, ey, 5, 7, 2.6), INK)
        c.flat(c.box(q - 2, ey - 4, q, ey - 1), "ffffff")
        c.dot("ff86b0", (q + 2, ey + 4), (q + 1, ey + 4), (q + 2, ey + 3))
    c.flat(c.poly((X - 10, ey - 11), (X + 3, ey - 6), (X + 3, ey - 4), (X - 10, ey - 8)) | c.poly((X + 24, ey - 11), (X + 11, ey - 6), (X + 11, ey - 4), (X + 24, ey - 8)), INK)
    m = 6 * s.k
    c.flat(c.poly((X - 3, ey + 10), (X + 17, ey + 10), (X + 13, ey + 14 + m), (X + 1, ey + 14 + m)), INK)
    c.flat(c.poly((X, ey + 10), (X + 4, ey + 10), (X + 2, ey + 13)) | c.poly((X + 10, ey + 10), (X + 14, ey + 10), (X + 12, ey + 13)), "ffffff")
    crown(c, X + 4, y - ry * 1.88, 17, 19, "gold", "74d4f8")


def spider_queen(c, s):
    x, y = X - 4, F - 29 + 0.9 * s.sin
    for side in (-1, 1):
        for i in range(4):
            q = 2.2 * sin(s.p + i * 2.1 + side)
            far = 23 + 8 * i
            lift = 26 * s.k * (i == 3)
            c.put(c.curve((x + side * 6, y + 6), (x + side * (far - 1), y - 30 + 8 * i - lift), (x + side * (far + 7) + q, F - 1 - 2 * (3 - i) - lift * 1.6), 2.8, 0.9), "black", depth=1)
            if not lift:
                c.flat(c.blob(x + side * (far - 5), y - 11 + 7 * i - lift * 0.6, 1.4), "dc3c9c")
    c.put(c.blob(x - 15, y - 5, 21, 19, 2.3), "black", depth=5, shine=2)
    c.flat(c.poly((x - 23, y - 18), (x - 9, y - 18), (x - 15, y - 7), (x - 9, y + 4), (x - 23, y + 4), (x - 17, y - 7)), "dc3c9c")
    for dx, dy in ((-29, -10), (-28, 2), (-3, -14)):
        c.flat(c.blob(x + dx, y + dy, 1.8), "ff88cc")
    c.put(c.blob(x + 9, y + 8, 11, 9, 2.4), "night", depth=2)
    c.put(c.poly((x + 2, y - 5), (x + 16, y - 5), (x + 19, y + 9), (x + 1, y + 9)), "magenta", depth=2)
    hx, hy = x + 11, y - 18
    c.put(c.poly((hx - 13, hy - 7), (hx - 21, hy + 5), (hx - 19 - s.sin, hy + 20), (hx - 6, hy + 11)), "white", depth=2)
    c.put(c.blob(hx, hy, 14.4, 12, 2.8), "pale", depth=2, shine=2)
    c.put(c.poly((hx - 15, hy + 4), (hx - 14, hy - 8), (hx - 5, hy - 14), (hx + 8, hy - 14), (hx + 15, hy - 5), (hx + 12, hy - 4), (hx + 6, hy - 9), (hx, hy - 4), (hx - 8, hy - 4), (hx - 10, hy + 6)), "white", depth=2)
    c.eyes(hx + 0, hy, 8, "dc3c9c", 5, 4)
    c.dot("dc3c9c", (hx + 2, hy - 4), (hx + 3, hy - 4), (hx + 9, hy - 4), (hx + 10, hy - 4), (hx + 6, hy - 6), (hx + 6, hy - 7))
    c.dot("ffffff", (hx + 4, hy + 8), (hx + 9, hy + 8), (hx + 4, hy + 9), (hx + 9, hy + 9))
    c.flat(c.box(hx + 4, hy + 7, hx + 9, hy + 7), "8c1f70")
    crown(c, hx, hy - 11, 11, 13, "violet", "ff88cc")
    for side in (-1, 1):
        q = mixed((x + 9 + side * 15, y + 5), (x + 9 + side * 17, y - 17), s.k)
        c.put(c.line((x + 9 + side * 6, y - 1), q, 2.6, 2.2), "pale", depth=1)
        if s.cast:
            c.put(c.blob(q[0], q[1] - 7, 5 + s.jolt), "white", depth=1)
            c.flat(c.line((q[0] - 4, q[1] - 7), (q[0] + 4, q[1] - 7), 0.5) | c.line((q[0], q[1] - 11), (q[0], q[1] - 3), 0.5), "a99cc4")


KINDS = [ash_lord, abyss_queen, reaper, scorpion, ice_dragon, black_sun, golem, tree_king, slime_king, spider_queen]
# The game shows boss0 to boss5 from draw_style_sample.py and draw_boss_video.py, so those are not written here.
BOSSES = {f"boss{i}{pose}": (draw, pose == "c") for i, draw in enumerate(KINDS) if i > 5 for pose in ("", "c")}


def drawn(key, n):
    c = Canvas(W, H)
    draw, cast = BOSSES[key]
    draw(c, Step(n, cast))
    return c


def frames_of(key):
    """Both poses share one frame size, so a boss never jumps when it attacks."""
    return strip([drawn(key, n) for n in range(8)], X, F)


if __name__ == "__main__":
    at = sys.argv.index("--preview")
    keys = sys.argv[at + 2 :] or [*BOSSES]
    cols, z = 5, 2
    keys = sorted(keys, key=lambda k: (int(k[4]) // 5, len(k), k)) if len(keys) == 20 else keys
    page = Image.new("RGBA", (cols * W, (len(keys) + cols - 1) // cols * H), "#5b9a57")
    for i, k in enumerate(keys):
        page.alpha_composite(drawn(k, 2 if "c" in k else 1).image(), (i % cols * W, i // cols * H))
    page.resize((page.width * z, page.height * z), 0).save(sys.argv[at + 1])
