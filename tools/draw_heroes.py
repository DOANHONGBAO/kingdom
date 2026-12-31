"""Draw every hero and every form as a sheet of 72x60 cells: 6 standing, 8 walking, 6 striking.

A form is one entry of FORMS. Run without arguments to write the sheets, or with
--preview FILE [KEY...] for an enlarged picture.
"""

import sys
from math import cos, pi, radians, sin
from pathlib import Path

import numpy as np
from PIL import Image

from chibi import INK, TONES, Canvas, rgb, turn
from redraw_adventurers import ADVENTURER_KEYS, adventurer_frame
from redraw_heroes import KNIGHT_KEYS, knight_frame
from redraw_shapeshifts import SHAPE_KEYS, shape_frame

ROOT = Path(__file__).resolve().parents[1] / "assets_custom"
W, H, CX, FOOT = 72, 60, 34, 52
COUNTS = (6, 8, 6)


class Pose:
    def __init__(self, f, action, step):
        self.action, self.step, self.f = action, step, f
        self.phase = p = 2 * pi * step / COUNTS[action]
        walk, hit = action == 1, action == 2
        self.lift = [3 * max(0, sin(p)), 3 * max(0, -sin(p))] if walk else [0, 0]
        self.reach = [2.4 * cos(p), -2.4 * cos(p)] if walk else [0, 0]
        hop = abs(sin(p)) * 2 if walk else 0
        self.squash = 1 if (action == 0 and step in (3, 4)) else 0
        self.big = f.get("size", 0)
        lean = (-1, -2, 2, 3, 2, 0)[step] if hit else int(walk)
        self.x = CX + lean
        self.body = FOOT - 6 - self.big * 0.5 - hop
        self.head = self.body - 9.5 - self.big * 0.7 + self.squash
        self.hx = self.x + (0.6 * lean if hit else 0)
        self.sway = 2 * sin(p) + (2 if walk else 0) + (0, 2, 4, 5, 3, 1, 0, 0)[step] * hit
        self.flap = (sin(p) if not hit else (0, 0.6, -1, -1, 0, 0.3)[step])
        self.swing = (-0.5, -1.0, 0.45, 1.0, 0.75, 0.2)[step] if hit else 0.1 * sin(p)
        self.hand = (self.x + 7 + (0, -2, 4, 4, 2, 0, 0, 0)[step] * hit, self.body + 0.5 - (2, 4, 1, 0, 0, 0, 0, 0)[step] * hit)
        self.off = (self.x - 6 - (0, 0, 1, 1, 0, 0, 0, 0)[step] * hit, self.body + 1)


# ------------------------------------------------------------ behind the body
def wings(c, p, kind, tone, span):
    for side in (1, -1):
        k = 0.72 if side > 0 else 1
        x, y, s = p.x + side * 3, p.body - 3, span * k
        up = p.flap * 0.16
        if kind == "feather":
            for i in range(5, -1, -1):
                a = radians(38 + 19 * i) - up * (2 - i * 0.2)
                far = s * (1 - 0.1 * i)
                c.put(c.line((x, y), (x + side * far * sin(a), y - far * cos(a)), 1.4, 2.4 - 0.15 * i), tone, depth=1)
        elif kind == "bat":
            top = (x + side * s * 0.55, y - s * 0.75 - up * 14)
            tips = [(x + side * s * 1.05, y - s * 0.2 - up * 10), (x + side * s * 0.8, y + s * 0.3), (x + side * s * 0.35, y + s * 0.42)]
            pts = [(x, y - 2), top]
            for i, t in enumerate(tips):
                pts.append(t)
                if i < 2:
                    n = tips[i + 1]
                    pts.append(((t[0] + n[0]) / 2 - side * s * 0.12, (t[1] + n[1]) / 2 - s * 0.14))
            c.put(c.poly(*pts, (x, y + 4)), tone, depth=2)
            for t in tips:
                c.tint(c.line(top, t, 0.5), "%02x%02x%02x" % TONES[tone][0])
            c.put(c.line((x, y - 1), top, 1.2, 0.8), tone, depth=1)
        elif kind == "metal":  # Jet fins.
            for i in range(3):
                a = radians(52 + 30 * i) - up
                far = s * (1 - 0.16 * i)
                tip = (x + side * far * sin(a), y - far * cos(a))
                c.put(c.poly((x, y - 2 + 2 * i), (tip[0] - side * 2, tip[1] - 2), tip, (x, y + 2 + 2 * i)), tone, depth=1)
        else:  # Flames.
            for i in range(4):
                a = radians(30 + 30 * i) - up
                far = s * (1 - 0.13 * i) * (1 + 0.1 * sin(p.phase * 2 + i))
                tip = (x + side * far * sin(a), y - far * cos(a) - 2)
                bend = (x + side * far * 0.7 * sin(a + 0.5), y - far * 0.4 * cos(a + 0.5) + 2)
                c.put(c.curve((x, y), bend, tip, 3, 0.6), tone, depth=1)


def halo(c, p, kind, tone):
    x, y, r = p.hx - 1, p.head - 1, 13 + p.big * 0.6
    if kind == "eclipse":
        for i in range(10):
            a = pi * i / 5 + p.phase / 10
            c.put(c.line((x + r * cos(a), y + r * sin(a)), (x + (r + 5 - 2 * (i % 2)) * cos(a), y + (r + 5 - 2 * (i % 2)) * sin(a)), 1.4, 0.5), tone, depth=0)
        c.put(c.blob(x, y, r), tone, depth=1)
        c.flat(c.blob(x, y, r - 2), "120c20")
    elif kind == "moon":
        c.put(c.blob(x, y + 3, r + 4), tone, depth=4)
        for dx, dy, q in ((-8, -7, 2.4), (7, -10, 1.8), (-11, 3, 1.6)):
            c.flat(c.blob(x + dx, y + 4 + dy, q), "%02x%02x%02x" % TONES[tone][0])
    elif kind == "ring":
        c.put(c.blob(x, y, r) & ~c.blob(x, y, r - 2.2), tone, depth=1)
    elif kind == "drums":
        for i in range(6):
            a = pi * (1.0 + i / 5) + 0.05 * p.flap
            c.put(c.blob(x + (r + 3) * cos(a), y + 5 + (r + 3) * sin(a), 3), "bronze", depth=1)
            c.flat(c.blob(x + (r + 3) * cos(a), y + 5 + (r + 3) * sin(a), 1.4), "ffee90")


def cape(c, p, tone, trim, torn):
    x, top, low = p.x, p.body - 4, FOOT - 1 - 1.5 * (p.action == 1)
    s = p.sway
    c.put(c.poly((x + 2, top), (x - 4, top), (x - 9 - s, low - 1), (x - 7 - s, low - 3 * torn), (x - 4 - s * 0.6, low), (x - 1, low - 2 * torn), (x + 3, low)), tone)
    if trim and not torn:
        c.tint(c.poly((x - 9 - s, low - 1), (x - 4 - s * 0.6, low), (x + 3, low), (x + 3, low - 1), (x - 4 - s * 0.6, low - 1), (x - 9 - s, low - 2)),
               "%02x%02x%02x" % TONES[trim][1])


# ------------------------------------------------------------ body
def body(c, p):
    f = p.f
    x, y, b = p.x, p.body, p.big
    robe = f.get("robe")
    if not robe:
        for i, side in enumerate((-1, 1)):
            fx, fy = x + side * 3 + p.reach[i], FOOT - p.lift[i]
            c.put(c.box(fx - 1.5, fy - 3, fx + 1.5, fy), f.get("boot", "leather"), depth=1)
            c.put(c.box(fx - 1, fy - 1, fx + 2, fy), f.get("boot", "leather"), line=None, depth=1)
        c.put(c.blob(x, y, 5.6 + b * 0.5, 4.8 + b * 0.5, 3), f["main"])
    else:
        s = p.sway * 0.5
        c.put(c.poly((x - 4, y - 4), (x + 4, y - 4), (x + 7 + b * 0.5 - s * 0.3, FOOT), (x - 7 - b * 0.5 - s, FOOT)), f["main"])
        c.tint(c.box(x - 11, FOOT - 1, x + 11, FOOT) & c.poly((x - 4, y - 4), (x + 4, y - 4), (x + 7 + b * 0.5 - s * 0.3, FOOT), (x - 7 - b * 0.5 - s, FOOT)),
               "%02x%02x%02x" % TONES[f["trim"]][1])
    trim = f["trim"]
    # A belt and a chest mark.
    c.tint(c.box(x - 6, y + 2, x + 6, y + 2) & c.blob(x, y, 5.6 + b * 0.5, 4.8 + b * 0.5, 3), "%02x%02x%02x" % TONES[trim][0])
    c.dot("%02x%02x%02x" % TONES[trim][2], (x + 2, y + 2), (x + 3, y + 2))
    if f.get("chest"):
        c.flat(c.blob(x + 2, y - 1.4, 1.5), f["chest"])
        c.dot("ffffff", (x + 2, y - 2))
    if f.get("scarf"):
        s = p.sway
        c.put(c.curve((x - 4, y - 4), (x - 10, y - 6 + p.flap), (x - 14 - s, y - 2 + 2 * p.flap), 1.8, 1), f["scarf"], depth=1)
        c.put(c.box(x - 5, y - 5, x + 5, y - 3), f["scarf"], depth=1)


def hands(c, p, at, tone=None):
    c.put(c.blob(at[0], at[1], 1.8), tone or p.f.get("glove", "skin"), depth=1)


def shoulders(c, p):
    n = p.f.get("pads", 0)
    if n:
        for side in (-1, 1):
            c.put(c.blob(p.x + side * (5.5 + 0.5 * n), p.body - 2.5, 2.4 + 0.5 * n, 2 + 0.4 * n), p.f.get("pad", p.f["trim"]), depth=1)
            if n > 2:
                c.put(c.line((p.x + side * 8, p.body - 4), (p.x + side * 12, p.body - 8), 1.3, 0.5), p.f.get("spike", "bone"), depth=0)


# ------------------------------------------------------------ heads. (x, y) is the middle, 8.5 x 7 the size.
def skull_of(p):
    return p.hx, p.head, 8.4 + 0.3 * p.big, 7 + 0.2 * p.big


def face(c, p, tone="skin", eyes=INK):
    x, y, rx, ry = skull_of(p)
    c.put(c.blob(x, y, rx, ry, 2.8), tone)
    c.eyes(x + 1, y, 5, eyes)
    c.dot("f0887a" if tone == "skin" else "b890d0", (x, y + 4), (x + 7, y + 4))


def h_archer(c, p):
    f = p.f
    x, y, rx, ry = skull_of(p)
    k = f["crest"]
    hair = f["hair"]
    c.put(c.curve((x - 5, y - 3), (x - 13, y - 1), (x - 11 - p.sway, y + 11), 3.4, 1), hair)
    if k == "antler":
        for s in (-1, 1):
            c.put(c.curve((x + s * 4, y - 5), (x + s * 9, y - 8), (x + s * 8, y - 14 - f["size"]), 1.2, 0.7), "bronze" if f["size"] < 2 else "gold", depth=0)
            c.put(c.line((x + s * 7, y - 9), (x + s * 11, y - 12), 1, 0.6), "bronze" if f["size"] < 2 else "gold", depth=0)
    face(c, p, "skin" if k != "fox" else "pale")
    if k == "hood":
        c.put(c.blob(x - 1, y - 1, rx + 1.4, ry + 1.4, 2.6) & ~c.blob(x + 3, y + 2, rx - 2, ry - 1.4, 2.6), f["main"])
        c.put(c.poly((x - 9, y - 5), (x - 14 - p.sway * 0.4, y - 7), (x - 8, y + 1)), f["main"], depth=1)
        c.put(c.curve((x - 3, y - 7), (x - 6, y - 13), (x - 11 - p.sway * 0.4, y - 13), 1.6, 0.6), "red", depth=1)
    else:
        c.put(c.blob(x - 1, y - 1.5, rx + 0.8, ry + 0.8, 2.6) & ~c.blob(x + 4, y + 3.4, rx - 1.6, ry - 0.8, 2.4), hair)
        c.put(c.poly((x + 1, y - 7), (x + 9, y - 3), (x + 5, y - 1), (x + 2, y - 3), (x, y - 1)), hair, line=None, depth=1)
    if k in ("leaf", "antler"):
        for i in (0, 1, 2):
            c.put(c.line((x - 4 + 4 * i, y - 6 - (i == 1)), (x - 6 + 4.4 * i, y - 10 - (i == 1)), 1.4, 0.6), "lime", depth=1)
    if k == "moon":
        c.put(c.blob(x + 1, y - 11, 5) & ~c.blob(x + 1, y - 13.6, 4.6), "gold", depth=1)
        c.put(c.box(x - 7, y - 6, x + 7, y - 5), "gold", line=None, depth=0)
    if k == "crown":
        crown(c, x + 0.5, y - 7, 7, "gold", f["glow"])
    if k == "fox":
        for s, d in ((-1, 0), (1, 1)):
            c.put(c.poly((x + s * 7, y - 3), (x + s * 8 - d, y - 13), (x + s * 1.5, y - 7)), hair, depth=1)
            c.flat(c.poly((x + s * 6, y - 6), (x + s * 7 - d, y - 10), (x + s * 4, y - 7)), "ff9ab0")
        c.dot("e03a42", (x + 1, y - 2), (x + 2, y - 2), (x + 6, y - 2), (x + 7, y - 2), (x + 4, y + 4))


def crown(c, x, y, wide, tone, gem):
    c.put(c.poly((x - wide, y + 1), (x - wide - 1, y - 5), (x - wide / 2, y - 2), (x, y - 7), (x + wide / 2, y - 2), (x + wide + 1, y - 5), (x + wide, y + 1)), tone, depth=1)
    c.flat(c.box(x - 0.5, y - 2, x + 0.5, y - 1), gem)


def h_knight(c, p):
    f = p.f
    x, y, rx, ry = skull_of(p)
    k, tone, trim = f["crest"], f.get("helm", "steel"), f["trim"]
    if k in ("plume", "bigplume"):
        n = 1.4 if k == "bigplume" else 1
        c.put(c.curve((x + 1, y - 7), (x - 6 * n, y - 17 * n), (x - 14 * n - p.sway, y - 5), 3.6 * n, 1.4), f.get("plume", "red"))
    if k == "mane":
        for i in range(9):
            a = radians(-150 + 33 * i)
            c.put(c.line((x, y), (x + 12.5 * sin(a), y - 11.5 * cos(a)), 3.4, 1.4), f.get("plume", "orange"), depth=1)
    c.put(c.blob(x, y, rx + 0.6, ry + 0.8, 3), tone)
    if k == "dragon":
        c.put(c.poly((x, y - 6), (x + 14, y - 3), (x + 14, y + 1), (x, y + 1)), tone)
        c.flat(c.box(x, y + 2, x + 8, y + 5), "120c20")
        c.dot("fffdf0", (x + 12, y + 2), (x + 9, y + 2), (x + 6, y + 2), (x + 3, y + 2))
        c.flat(c.box(x + 6, y - 3, x + 8, y - 2), f["glow"])
        c.dot(f["glow"], (x + 2, y + 4), (x + 6, y + 4))
        for i in range(3):
            c.put(c.line((x - 2 - 3 * i, y - 6 + 2 * i), (x - 6 - 4 * i, y - 13 + 4 * i), 1.6, 0.6), "gold", depth=1)
        return
    # A dark visor with lit eyes under a trimmed brow.
    c.flat(c.box(x - 1, y - 1, x + 8, y + 2) & c.blob(x, y, rx + 0.6, ry + 0.8, 3), "120c20")
    c.flat(c.box(x + 3, y + 3, x + 4, y + 6), "120c20")
    c.flat(c.box(x + 1, y - 1, x + 2, y + 1), f["glow"])
    c.flat(c.box(x + 6, y - 1, x + 7, y + 1), f["glow"])
    m = "%02x%02x%02x" % TONES[trim][1]
    c.tint(c.box(x - 8, y - 3, x + 9, y - 2) & c.blob(x, y, rx + 0.6, ry + 0.8, 3), m)
    c.tint(c.box(x + 3, y - 7, x + 4, y - 3) & c.blob(x, y, rx + 0.6, ry + 0.8, 3), m)
    if k == "wings":
        for s in (-1, 1):
            for i in range(3):
                c.put(c.line((x + s * 7, y - 2 + i), (x + s * (13 - 1.5 * i), y - 11 + 4 * i), 1.8, 0.9), "white", depth=1)
    if k == "crown":
        crown(c, x + 0.5, y - 7, 8, "gold", f["glow"])


def h_mage(c, p):
    f = p.f
    x, y, rx, ry = skull_of(p)
    k = f["crest"]
    if k == "blaze":
        c.fire(x - 1, y + 4, 10, 22, p.phase, line="5a1434")
        c.put(c.blob(x + 0.5, y, rx - 0.6, ry - 0.6, 2.8), "black")
        c.eyes(x + 1, y, 5, "ffe25c")
        crown(c, x + 0.5, y - 5, 7, "gold", "ff4030")
        return
    if k == "demon":
        for s in (-1, 1):
            c.put(c.curve((x + s * 5, y - 4), (x + s * 14, y - 5), (x + s * 11, y - 16), 2.2, 0.6), "bone", depth=1)
        c.put(c.blob(x, y, rx, ry, 2.8), "void")
        c.flat(c.box(x + 1, y, x + 2, y + 2), "ff5ae0")
        c.flat(c.box(x + 6, y, x + 7, y + 2), "ff5ae0")
        c.dot(INK, (x + 1, y), (x + 7, y))
        c.dot("fffdf0", (x + 2, y + 5), (x + 6, y + 5))
        c.put(c.poly((x - 8, y - 2), (x - 4, y - 8), (x + 2, y - 5), (x + 8, y - 7), (x + 6, y - 3), (x + 3, y - 2), (x, y - 3), (x - 5, y + 3)), "black", line=None, depth=1)
        return
    face(c, p)
    if k in ("beard", "sage"):
        c.put(c.poly((x - 3, y + 3), (x + 9, y + 3), (x + 7, y + 9), (x + 3, y + 13), (x - 1, y + 8)), "white")
        c.eyes(x + 1, y, 5, INK, 2)
    else:
        c.put(c.poly((x - 9, y - 2), (x - 3, y - 3), (x - 5, y + 5), (x - 9, y + 4)), f.get("hair", "crimson"), line=None, depth=1)
    hat, trim = f.get("hat", f["main"]), f["trim"]
    tall = 14 + 2 * f["size"]
    bend = p.sway * 0.5
    if k == "phoenix":
        for i in range(4):
            c.put(c.curve((x - 4 + 2 * i, y - 6), (x - 8 + 3 * i, y - 13), (x - 13 + 5 * i - bend, y - 15 - 3 * (i % 3)), 2, 0.7), ("red", "orange", "yellow", "orange")[i], depth=1)
        c.put(c.blob(x, y - 5, rx + 1, 3.4, 2.6), hat)
        c.put(c.blob(x + 4, y - 5, 2), "sky", depth=1)
        return
    c.put(c.poly((x - 7, y - 5), (x - 3, y - tall * 0.8), (x - 7 - bend, y - tall - 3), (x - 1, y - tall - 1), (x + 5, y - 11), (x + 8, y - 5)), hat)
    c.put(c.blob(x + 0.5, y - 4.5, rx + 4.5, 2.2, 2.4), hat, depth=1)
    c.tint(c.box(x - 6, y - 8, x + 7, y - 7) & c.poly((x - 7, y - 5), (x - 3, y - tall * 0.8), (x + 5, y - 11), (x + 8, y - 5)), "%02x%02x%02x" % TONES[trim][1])
    if k in ("star", "sage"):
        c.put(c.blob(x + 2, y - 8, 1.6), "yellow", depth=0)
    if k == "imp":
        for s in (-1, 1):
            c.put(c.curve((x + s * 7, y - 6), (x + s * 13, y - 8), (x + s * 11, y - 14), 1.6, 0.5), "bone", depth=1)


def h_assassin(c, p):
    f = p.f
    x, y, rx, ry = skull_of(p)
    k, tone = f["crest"], f.get("hood", f["main"])
    if k in ("tail", "blossom"):
        c.put(c.curve((x - 3, y - 6), (x - 12, y - 14), (x - 15 - p.sway, y + 2), 3, 0.8), f.get("hair", "black"))
    for s in (0, 1):
        c.put(c.curve((x - 6, y - 1), (x - 12, y - 1 + 3 * s), (x - 16 - p.sway, y + 4 * s + p.flap * 2), 1.3, 0.8), f["trim"], depth=1)
    if k == "fiend":  # A burning shadow with a jagged grin.
        c.fire(x - 1, y + 5, 10, 24, p.phase, ("4c2a92", "8a4ae0", "c08cff"), INK)
        c.put(c.blob(x, y, rx, ry, 2.8), "black")
        for s in (-1, 1):
            c.put(c.curve((x + s * 5, y - 5), (x + s * 11, y - 8), (x + s * 8, y - 15), 2, 0.5), "violet", depth=1)
        c.flat(c.poly((x, y - 2), (x + 3, y), (x + 3, y + 2), (x, y + 1)), f["glow"])
        c.flat(c.poly((x + 8, y - 2), (x + 5, y), (x + 5, y + 2), (x + 8, y + 1)), f["glow"])
        c.dot("ffffff", *[(x + i, y + 4 + i % 2) for i in range(0, 9)])
        return
    c.put(c.blob(x, y, rx, ry, 2.8), tone)
    if k == "reaper":
        c.put(c.poly((x - 10, y + 3), (x - 9, y - 8), (x + 2, y - 12), (x + 11, y - 5), (x + 7, y - 4), (x - 2, y - 3), (x - 4, y + 6)), tone)
        c.put(c.blob(x + 2.5, y + 1, 6, 5.4, 2.6), "bone")
        c.flat(c.box(x + 1, y, x + 3, y + 2), "120c20")
        c.flat(c.box(x + 5, y, x + 7, y + 2), "120c20")
        c.dot(f["glow"], (x + 2, y + 1), (x + 6, y + 1))
        c.dot(INK, (x + 2, y + 5), (x + 4, y + 5), (x + 6, y + 5))
        return
    if k == "mask":  # A fox-white mask.
        c.put(c.blob(x + 2, y + 1, 6.4, 5.6, 2.8), "white")
        c.flat(c.box(x + 1, y, x + 3, y + 1), f["glow"])
        c.flat(c.box(x + 6, y, x + 8, y + 1), f["glow"])
        c.dot("e03a42", (x + 4, y + 3), (x + 5, y + 3), (x, y + 3), (x + 8, y + 3))
        for s in (-1, 1):
            c.put(c.line((x + s * 5, y - 5), (x + s * 9, y - 12), 1.8, 0.5), "crimson", depth=1)
    else:
        c.flat(c.box(x - 2, y - 1, x + 8, y + 3) & c.blob(x, y, rx, ry, 2.8), "ffc99a")
        c.eyes(x + 1, y, 5, f.get("iris", INK))
        c.put(c.box(x - 8, y - 4, x + 8, y - 2) & c.blob(x, y, rx, ry, 2.8), f["trim"], line=None, depth=1)
        c.put(c.box(x + 2, y - 5, x + 6, y - 2), "steel", depth=1)
    if k == "horn":
        c.put(c.line((x + 4, y - 6), (x + 7, y - 14), 1.8, 0.5), "red", depth=1)
    if k == "blossom":
        for i in range(5):
            a = i * 1.257
            c.put(c.blob(x - 5 + 2.4 * cos(a), y - 6 + 2.4 * sin(a), 1.5), "pink", line=None, depth=0)
        c.dot("ffee90", (x - 5, y - 6))


def h_viking(c, p):
    f = p.f
    x, y, rx, ry = skull_of(p)
    k, tone = f["crest"], f.get("helm", "iron")
    beard = f.get("beard", "orange")
    if k == "titan":  # A head of cracked rock with lightning inside.
        for s in (-1, 1):
            c.put(c.poly((x + s * 5, y - 4), (x + s * 13, y - 8), (x + s * 11, y - 17), (x + s * 8, y - 9), (x + s * 3, y - 8)), "sky", depth=1)
        c.put(c.blob(x, y, rx + 1, ry + 1, 4), "stone", depth=2)
        c.put(c.box(x - 4, y + 5, x + 9, y + 9), "stone", depth=1)
        c.flat(c.box(x, y - 1, x + 2, y + 1), "74d4f8")
        c.flat(c.box(x + 6, y - 1, x + 8, y + 1), "74d4f8")
        c.dot("ffffff", (x + 1, y), (x + 7, y))
        c.dot("74d4f8", (x - 3, y - 7), (x - 4, y - 6), (x - 3, y - 5), (x - 5, y - 4), (x - 6, y - 3), (x - 5, y - 2), (x, y + 6), (x + 1, y + 7), (x + 2, y + 6))
        return
    face(c, p)
    c.put(c.poly((x - 7, y + 2), (x - 1, y + 3), (x + 4, y + 2.6), (x + 9, y + 2), (x + 9, y + 6), (x + 5, y + 10), (x + 2, y + 8), (x - 2, y + 10), (x - 6, y + 6)), beard)
    c.eyes(x + 1, y - 1, 5, f.get("iris", INK))
    c.put(c.blob(x, y - 3, rx + 0.8, ry - 0.4, 2.6, cut=y - 3), tone)
    c.put(c.box(x - 8, y - 4, x + 9, y - 3), f["trim"], depth=1)
    big = {"horns": 1, "bighorns": 1.5, "storm": 1.3}.get(k, 0)
    if big:
        for s in (-1, 1):
            c.put(c.curve((x + s * 7, y - 5), (x + s * 14 * big ** 0.5, y - 5), (x + s * (10 + 2 * big), y - 9 - 6 * big), 2 + 0.4 * big, 0.6), "bone" if k != "storm" else "gold", depth=1)
    if k == "wolf":
        c.put(c.poly((x - 9, y - 2), (x - 8, y - 12), (x - 3, y - 9), (x + 4, y - 12), (x + 6, y - 8), (x + 13, y - 5), (x + 12, y - 3), (x - 9, y - 2)), "gray")
        c.dot("ffd23c", (x + 6, y - 6), (x + 7, y - 6))
        c.dot("fffdf0", (x + 11, y - 2), (x + 8, y - 2))
    if k == "crown":
        crown(c, x + 0.5, y - 7, 8, "gold", f["glow"])
    if k in ("storm", "crown"):
        c.dot("fffbd0", (x + 1, y - 1), (x + 6, y - 1))


def h_vampire(c, p):
    f = p.f
    x, y, rx, ry = skull_of(p)
    k = f["crest"]
    hair = f.get("hair", "black")
    if k in ("long", "crown", "halo"):
        c.put(c.poly((x - 9, y - 4), (x - 2, y - 7), (x - 3, y + 12), (x - 10 - p.sway, y + 13), (x - 12 - p.sway * 0.5, y + 4)), hair)
    if k == "bat":
        for s in (-1, 1):
            c.put(c.poly((x + s * 2, y - 5), (x + s * 9, y - 18), (x + s * 9, y - 1)), "gray")
            c.flat(c.poly((x + s * 5, y - 7), (x + s * 8, y - 13), (x + s * 8, y - 5)), "a4243e")
        c.put(c.blob(x, y, rx, ry, 2.6), "gray")
        c.put(c.blob(x + 4, y + 3, 4.6, 3), "pale", line=None, depth=1)
        c.eyes(x + 0, y - 2, 6, "ff5a5c", 3, 3)
        c.flat(c.box(x + 1, y + 3, x + 8, y + 4), "120c20")
        c.dot("ffffff", (x + 1, y + 4), (x + 1, y + 5), (x + 8, y + 4), (x + 8, y + 5), (x + 4, y + 3))
        return
    # A high collar behind the head.
    for s in (-1, 1):
        c.put(c.poly((x + s * 3, y + 9), (x + s * 12, y - 1), (x + s * 9, y + 10)), f.get("collar", "crimson"), depth=1)
    c.put(c.blob(x, y, rx, ry, 2.8), "pale")
    c.put(c.poly((x - 9, y + 3), (x - 9, y - 5), (x - 3, y - 9), (x + 5, y - 9), (x + 9, y - 4), (x + 8, y - 1), (x + 4, y - 4), (x + 3, y - 1), (x, y - 4), (x - 5, y - 2), (x - 5, y + 3)), hair)
    c.eyes(x + 1, y, 5, "e01f3c")
    c.dot("ffffff", (x + 3, y + 5), (x + 6, y + 5))
    c.dot("8c1f3a", (x + 4, y + 4), (x + 5, y + 4))
    if k == "hat":
        c.put(c.box(x - 6, y - 15, x + 6, y - 7), "black")
        c.put(c.box(x - 6, y - 9, x + 6, y - 8), "red", line=None, depth=0)
        c.put(c.blob(x, y - 6.5, 11, 1.6), "black", depth=1)
    if k in ("crown", "halo"):
        crown(c, x + 0.5, y - 7, 7, f.get("crown", "gold"), "e01f3c")
    if k == "horn":
        for s in (-1, 1):
            c.put(c.curve((x + s * 4, y - 6), (x + s * 10, y - 8), (x + s * 7, y - 15), 1.8, 0.5), "crimson", depth=1)


def h_engineer(c, p):
    f = p.f
    x, y, rx, ry = skull_of(p)
    k, tone = f["crest"], f.get("helm", "yellow")
    if k in ("robot", "titan", "core", "mech"):
        c.put(c.blob(x, y, rx + 0.6, ry + 0.6, 4), tone)
        c.flat(c.blob(x + 2, y + 0.4, 6.6, 3.4, 4), "120c20")
        c.flat(c.box(x + 0, y - 1, x + 2, y + 1), f["glow"])
        c.flat(c.box(x + 5, y - 1, x + 7, y + 1), f["glow"])
        c.dot("ffffff", (x, y - 1), (x + 5, y - 1))
        c.put(c.blob(x - 8, y, 2.4, 3), f["trim"], depth=1)
        c.put(c.line((x - 7, y - 6), (x - 8, y - 14), 0.6), "iron", depth=0)
        c.put(c.blob(x - 8, y - 15, 1.8), "red", depth=0)
        if k == "mech":
            c.put(c.poly((x + 1, y - 5), (x - 8, y - 15), (x + 3, y - 9), (x + 14, y - 15), (x + 6, y - 5)), "yellow", depth=1)
            c.put(c.box(x + 2, y + 4, x + 6, y + 7), "white", depth=1)
        elif k != "robot":
            for s in (-1, 1):
                c.put(c.poly((x + s * 3, y - 7), (x + s * 11, y - 15), (x + s * 8, y - 5)), "gold", depth=1)
        if k == "core":
            c.put(c.poly((x, y - 6), (x + 3, y - 16), (x + 6, y - 6)), "gold", depth=1)
        return
    face(c, p)
    c.put(c.poly((x - 8, y + 2), (x - 5, y + 3), (x + 2, y + 5), (x + 8, y + 3), (x + 7, y + 7), (x - 4, y + 7)), f.get("hair", "brown"), line=None, depth=1)
    c.put(c.blob(x, y - 2, rx + 0.8, ry + 0.4, 2.4, cut=y - 3), tone)
    c.put(c.box(x - 8, y - 3, x + 11, y - 2), tone, depth=1)
    c.put(c.box(x, y - 9, x + 2, y - 4), "gold" if tone != "gold" else "white", line=None, depth=0)
    if k == "lamp":
        c.put(c.blob(x + 6, y - 6, 2.6), "sky", depth=1)
    if k == "goggles":
        for d in (2, 7):
            c.put(c.blob(x + d, y + 0.6, 2.6), "sky", depth=1)
            c.dot("ffffff", (x + d - 1, y - 0.4))


HEADS = [h_archer, h_knight, h_mage, h_assassin, h_viking, h_vampire, h_engineer]


# ------------------------------------------------------------ weapons
def bow(c, p, w):
    n, tone, glow = w
    x, y = p.hand[0] + 2, p.hand[1] - 2
    pull = (0, 3, 5, 0, 0, 0)[p.step] if p.action == 2 else 0
    r = 10 + n
    c.put(c.curve((x - 2, y - r), (x + 7 + n * 0.5, y), (x - 2, y + r), 1.4 + 0.15 * n, 1.4 + 0.15 * n), tone, depth=1)
    if n > 2:
        for s in (-1, 1):
            c.put(c.line((x + 1, y + s * r * 0.7), (x + 7, y + s * (r + 1)), 1.6, 0.5), tone, depth=1)
    for s in (-1, 1):
        c.flat(c.line((x - 2, y + s * r), (x - 2 - pull, y), 0.5), "ffffff")
    if p.action != 2 or p.step < 3:
        c.flat(c.line((x - 3 - pull, y), (x + 9 - pull, y), 0.5), glow)
        c.put(c.poly((x + 8 - pull, y - 2), (x + 12 - pull, y), (x + 8 - pull, y + 2)), "steel" if n < 2 else "yellow", depth=0)
    hands(c, p, (x + 2, y))
    hands(c, p, (x - 3 - pull, y))


def sword(c, p, w):
    n, tone, glow = w
    a = radians(58) + p.swing * 1.5
    h, long, wide = p.hand, 15 + 1.8 * n, 1.9 + 0.28 * n
    tip = turn(h, a, long)
    c.put(c.line(turn(h, a, 3), turn(h, a, long - 2), wide, wide) | c.line(turn(h, a, long - 2), tip, wide * 0.8, 0.5), tone, depth=1)
    c.flat(c.line(turn(h, a, 4), turn(h, a, long - 3), 0.5), glow)
    side = (turn(h, a + pi / 2, 4 + 0.4 * n), turn(h, a - pi / 2, 4 + 0.4 * n))
    base = turn(h, a, 3)
    c.put(c.line((side[0][0] + base[0] - h[0], side[0][1] + base[1] - h[1]), (side[1][0] + base[0] - h[0], side[1][1] + base[1] - h[1]), 1.1), "gold", depth=1)
    c.put(c.line(h, turn(h, a + pi, 3), 0.9), "leather", depth=0)
    hands(c, p, h, p.f.get("glove", "steel"))


def shield(c, p, tone, mark):
    x, y = p.off[0] + 1, p.off[1]
    c.put(c.poly((x - 5, y - 6), (x + 4, y - 6), (x + 4, y + 1), (x - 0.5, y + 6), (x - 5, y + 1)), tone)
    c.flat(c.box(x - 1, y - 4, x, y + 3), mark)
    c.flat(c.box(x - 3, y - 2, x + 2, y - 1), mark)


def staff(c, p, w):
    n, tone, glow = w
    a = radians(8) + p.swing * 0.5
    h = p.hand
    top, low = turn(h, a, 14 + n), turn(h, a + pi, 9)
    c.put(c.line(low, top, 1), tone, depth=1)
    orb = 3 + 0.45 * n + (0.8 if p.action == 2 and p.step in (2, 3) else 0)
    if n > 1:
        for s in (-1, 1):
            c.put(c.curve(top, (top[0] + s * (orb + 5), top[1] - 1), (top[0] + s * (orb + 1), top[1] - orb * 2 - 2), 1.3, 0.5), "gold", depth=1)
    x, y = top[0], top[1] - orb * 0.7
    if p.f.get("dark"):
        c.put(c.blob(x, y, orb), "violet", depth=1)
        c.flat(c.blob(x, y, orb * 0.5), "120c20")
    else:
        c.fire(x, y + orb, orb + 0.6, orb * 3.2, p.phase + 1, line=INK)
    hands(c, p, h)


def daggers(c, p, w):
    n, tone, glow = w
    for h, a in ((p.off, radians(-55) - p.swing * 0.8), (p.hand, radians(62) + p.swing * 1.3)):
        long = 9 + 1.3 * n
        bend = turn(h, a + 0.3, long * 0.6)
        c.put(c.curve(turn(h, a, 2), bend, turn(h, a - 0.12, long), 1.7 + 0.12 * n, 0.5), tone, depth=1)
        c.flat(c.line(turn(h, a, 3), turn(h, a + 0.06, long - 3), 0.5), glow)
        g = turn(h, a, 2)
        c.put(c.line(turn(g, a + pi / 2, 2.4), turn(g, a - pi / 2, 2.4), 0.8), "gold" if n > 1 else "iron", depth=0)
        hands(c, p, h, p.f.get("glove", "black"))


def hammer(c, p, w):
    n, tone, glow = w
    a = radians(52) + p.swing * 1.45
    h = p.hand
    c.put(c.line(turn(h, a + pi, 6), turn(h, a, 11 + n), 1.1), "wood" if n < 3 else "bronze", depth=1)
    m = turn(h, a, 12.5 + n)
    across, along, half = (cos(a), sin(a)), (sin(a), -cos(a)), (6 + 0.7 * n, 3.6 + 0.35 * n)
    c.put(c.poly(*[(m[0] + s * half[0] * across[0] + t * half[1] * along[0], m[1] + s * half[0] * across[1] + t * half[1] * along[1])
                   for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]), tone)
    for s in (-1, 1):
        q = (m[0] + s * half[0] * across[0], m[1] + s * half[0] * across[1])
        c.put(c.line((q[0] - half[1] * along[0], q[1] - half[1] * along[1]), (q[0] + half[1] * along[0], q[1] + half[1] * along[1]), 1.1), "gold" if n else "iron", depth=1)
    c.flat(c.blob(*m, 1.7), glow)
    c.dot("ffffff", m)
    hands(c, p, h, p.f.get("glove", "leather"))


def scythe(c, p, w):
    n, tone, glow = w
    a = radians(12) + p.swing * 1.4
    h = p.hand
    top = turn(h, a, 16 + n)
    c.put(c.line(turn(h, a + pi, 10), top, 1), "black" if n < 3 else "bronze", depth=0)
    tip = turn(turn(h, a, 7 + n), a - pi / 2, -(15 + 1.6 * n))
    bend = turn(top, a + pi / 2, 13 + n)
    c.put(c.curve(top, bend, tip, 2.8 + 0.25 * n, 0.5), tone, depth=1)
    c.flat(c.curve(turn(top, a, 1), turn(bend, a, 1.4), tip, 0.5), glow)
    c.put(c.blob(*top, 2), "gold" if n else "iron", depth=1)
    hands(c, p, h, "pale")


def gun(c, p, w):
    n, tone, glow = w
    kick = (0, 0, -3, -3, -1, 0)[p.step] if p.action == 2 else 0
    x, y = p.x + 5 + kick, p.body - 0.5
    long, thick = 11 + 1.5 * n, 2.4 + 0.4 * n
    c.put(c.box(x - 4, y - thick, x + 4, y + thick), tone)
    c.put(c.box(x + 4, y - thick + 1, x + long, y + thick - 1), "iron" if tone != "iron" else "steel", depth=1)
    c.put(c.box(x + long - 1, y - thick, x + long + 2, y + thick), "gold" if n > 1 else "bronze", depth=1)
    c.flat(c.box(x - 2, y - 1, x + 2, y), glow)
    c.put(c.box(x - 1, y + thick + 1, x + 1, y + thick + 3), "leather", depth=0)
    if n > 2:
        c.put(c.box(x, y - thick - 4, x + long - 2, y - thick - 2), tone, depth=1)
        c.flat(c.box(x + long - 3, y - thick - 3, x + long - 2, y - thick - 3), glow)
    if p.action == 2 and p.step in (2, 3):
        c.put(c.poly((x + long + 3, y - 4), (x + long + 10, y), (x + long + 3, y + 4)), "flame", line=None, depth=0)
        c.flat(c.blob(x + long + 5, y, 2), "ffffff")
    hands(c, p, (x + 1, y + thick), p.f.get("glove", "leather"))


ARMS = [bow, sword, staff, daggers, hammer, scythe, gun]


def pack(c, p, level):
    x, y = p.x - 7, p.body - 1
    c.put(c.blob(x, y, 3.4 + 0.3 * level, 5 + 0.3 * level, 3), "iron" if level < 3 else "gold")
    c.flat(c.box(x - 1, y - 2, x, y), "74d4f8")
    if p.action == 1 or level > 1:
        c.fire(x, y + 9 + level, 2, 5, p.phase, tones=("ff8a2a", "ffe25c", "ffffff"))


def frame(form, action, step, key=None):
    if key in KNIGHT_KEYS:
        return knight_frame(W, H, key, Pose(form, action, step))
    if key in ADVENTURER_KEYS:
        return adventurer_frame(W, H, key, Pose(form, action, step))
    if key in SHAPE_KEYS:
        return shape_frame(W, H, key, Pose(form, action, step))
    c, p = Canvas(W, H), Pose(form, action, step)
    f = form
    if f.get("halo"):
        halo(c, p, *f["halo"])
    if f.get("wings"):
        wings(c, p, *f["wings"])
    if f.get("tails"):
        for i in range(f["tails"]):
            a = radians(-28 - 24 * i) + 0.1 * sin(p.phase + i)
            root = (p.x - 3, p.body + 3)
            c.put(c.curve(root, turn(root, a - 0.6, 11), turn(root, a, 19), 1.8, 3), f["hair"], depth=1)
            c.put(c.blob(*turn(root, a, 19), 2), "white", line=None, depth=0)
    if f.get("cape"):
        cape(c, p, *f["cape"])
    if f.get("pack") is not None:
        pack(c, p, f["pack"])
    hero = f["hero"]
    if hero == 1 and f.get("shield"):
        shield(c, p, *f["shield"])
    body(c, p)
    shoulders(c, p)
    HEADS[hero](c, p)
    if hero not in (0, 3, 6):
        if not (hero == 1 and f.get("shield")):
            hands(c, p, p.off)
    ARMS[hero](c, p, f["arm"])
    return c


def F(hero, size, main, trim, crest, arm, glow, **more):
    return dict(hero=hero, size=size, main=main, trim=trim, crest=crest, arm=arm, glow=glow, **more)


FORMS = {
    # Archer
    "0": F(0, 0, "green", "leather", "hood", (0, "wood", "c88e52"), "98e66e", hair="orange"),
    "0e": F(0, 1, "yellow", "gold", "leaf", (1, "gold", "ffee90"), "ffee90", hair="orange", cape=("lime", "gold", 0), pads=1),
    "01": F(0, 0, "forest", "gold", "antler", (1, "bronze", "98e66e"), "98e66e", hair="orange", scarf="lime"),
    "02": F(0, 1, "teal", "white", "leaf", (2, "teal", "ccf8ff"), "ccf8ff", hair="lime", cape=("sky", "white", 0), scarf="white", wings=("feather", "sky", 13)),
    "03": F(0, 2, "navy", "gold", "moon", (3, "sky", "ffffff"), "ccf8ff", hair="ice", cape=("violet", "gold", 0), pads=1, robe=1),
    "04": F(0, 3, "white", "gold", "crown", (4, "gold", "ffffff"), "ff86b0", hair="yellow", wings=("feather", "white", 21), halo=("eclipse", "yellow"), robe=1),
    "0x": F(0, 1, "blue", "ice", "fox", (3, "sky", "f0ffff"), "74d4f8", hair="sky", tails=5, scarf="white"),
    # Knight
    "1": F(1, 0, "red", "gold", "plume", (0, "steel", "ffffff"), "ffe25c", shield=("blue", "ffb830")),
    "1e": F(1, 1, "white", "gold", "wings", (1, "gold", "ffffff"), "ffe25c", helm="gold", cape=("red", "gold", 0), shield=("gold", "ffffff"), pads=1),
    "11": F(1, 0, "iron", "steel", "bigplume", (1, "steel", "ccf8ff"), "74d4f8", plume="blue", cape=("navy", "steel", 0), shield=("steel", "3f82e8"), pads=1),
    "12": F(1, 1, "crimson", "gold", "mane", (2, "bronze", "ffee90"), "ffe25c", helm="gold", cape=("red", "gold", 0), pads=2, shield=("crimson", "ffb830")),
    "13": F(1, 2, "gold", "white", "wings", (3, "yellow", "ffffff"), "74d4f8", helm="gold", cape=("white", "gold", 0), wings=("feather", "white", 15), pads=2, shield=("white", "ffb830")),
    "14": F(1, 3, "black", "gold", "crown", (4, "orange", "ffffff"), "ff7030", helm="night", cape=("crimson", "gold", 1), halo=("eclipse", "orange"), pads=3, pad="gold", spike="gold"),
    "1x": F(1, 2, "crimson", "gold", "dragon", (3, "orange", "ffee90"), "ffe25c", helm="red", wings=("bat", "red", 20), pads=2, pad="red"),
    # Mage
    "2": F(2, 0, "red", "gold", "star", (0, "wood", ""), "ff9a2a", robe=1, hair="brown"),
    "2e": F(2, 1, "crimson", "gold", "imp", (1, "gold", ""), "ffe25c", robe=1, hair="orange", cape=("orange", "gold", 0), pads=1),
    "21": F(2, 0, "orange", "yellow", "imp", (1, "wood", ""), "ff9a2a", robe=1, hat="crimson", hair="orange"),
    "22": F(2, 1, "red", "yellow", "phoenix", (2, "bronze", ""), "ffe25c", robe=1, wings=("flame", "orange", 14)),
    "23": F(2, 2, "navy", "gold", "sage", (3, "gold", ""), "ffe25c", robe=1, halo=("ring", "gold"), pads=1, cape=("blue", "gold", 0)),
    "24": F(2, 3, "lava", "orange", "blaze", (4, "gold", ""), "ffe25c", robe=1, wings=("flame", "flame", 21), pads=2, pad="gold"),
    "2x": F(2, 2, "black", "violet", "demon", (3, "bone", ""), "ff5ae0", robe=1, dark=1, wings=("bat", "void", 20), pads=2, pad="void", glove="void"),
    # Assassin
    "3": F(3, 0, "night", "violet", "tail", (0, "steel", "ffffff"), "c08cff", boot="black"),
    "3e": F(3, 1, "black", "gold", "horn", (1, "gold", "ffffff"), "ffe25c", boot="black", scarf="gold", pads=1),
    "31": F(3, 0, "black", "red", "horn", (1, "steel", "ff7c62"), "ff7c62", boot="black", scarf="red"),
    "32": F(3, 1, "navy", "sky", "blossom", (2, "ice", "ffffff"), "ccf8ff", hair="ice", iris="3f82e8", scarf="pink", boot="black"),
    "33": F(3, 2, "void", "magenta", "mask", (3, "violet", "ff88cc"), "dc3c9c", cape=("night", None, 1), pads=1, wings=("bat", "night", 14), boot="black"),
    "34": F(3, 3, "black", "violet", "reaper", (4, "violet", "ffffff"), "ff5ae0", hood="night", cape=("void", None, 1), halo=("eclipse", "violet"), pads=2, pad="bone"),
    "3x": F(3, 3, "void", "violet", "fiend", (3, "violet", "ffffff"), "ff5ae0", hood="black", scarf="violet", wings=("flame", "violet", 21), boot="black", glove="void"),
    # Hammer warrior
    "4": F(4, 1, "leather", "gold", "horns", (0, "iron", "74d4f8"), "74d4f8"),
    "4e": F(4, 1, "bronze", "gold", "bighorns", (1, "gold", "ffffff"), "ffe25c", helm="gold", beard="yellow", cape=("red", "gold", 0), pads=1),
    "41": F(4, 1, "navy", "steel", "horns", (1, "steel", "74d4f8"), "74d4f8", helm="steel", pads=1, cape=("blue", "steel", 0)),
    "42": F(4, 2, "brown", "gray", "wolf", (2, "iron", "ffe25c"), "ffe25c", beard="crimson", pads=2, pad="gray"),
    "43": F(4, 2, "blue", "gold", "storm", (3, "sky", "ffffff"), "ffffff", helm="navy", beard="white", iris="3f82e8", pads=2, cape=("yellow", "gold", 0), halo=("ring", "sky")),
    "44": F(4, 3, "night", "gold", "crown", (4, "gold", "ffffff"), "74d4f8", helm="gold", beard="ice", iris="ffd23c", pads=3, halo=("drums", "gold"), cape=("violet", "gold", 0)),
    "4x": F(4, 4, "stone", "sky", "titan", (4, "stone", "74d4f8"), "74d4f8", pads=3, pad="stone", spike="sky", chest="74d4f8", glove="stone", boot="stone"),
    # Vampire
    "5": F(5, 0, "crimson", "gold", "slick", (0, "steel", "ffffff"), "e01f3c", cape=("black", "crimson", 0), boot="black"),
    "5e": F(5, 1, "white", "gold", "long", (1, "gold", "ffffff"), "e01f3c", hair="yellow", cape=("crimson", "gold", 0), boot="black", collar="gold"),
    "51": F(5, 0, "black", "red", "hat", (1, "blood", "ffa8a8"), "e01f3c", cape=("crimson", "red", 0), boot="black"),
    "52": F(5, 1, "red", "gold", "long", (2, "blood", "ffffff"), "e01f3c", hair="white", cape=("black", "gold", 0), wings=("bat", "crimson", 14), boot="black"),
    "53": F(5, 2, "night", "gold", "horn", (3, "blood", "ffa8a8"), "e01f3c", hair="crimson", cape=("crimson", None, 1), wings=("bat", "black", 20), pads=2, pad="crimson", boot="black"),
    "54": F(5, 3, "blood", "gold", "crown", (4, "rose", "ffffff"), "e01f3c", hair="white", wings=("bat", "blood", 23), halo=("eclipse", "blood"), pads=2, robe=1, collar="gold"),
    "5x": F(5, 3, "black", "red", "bat", (3, "blood", "ffffff"), "ff5a5c", wings=("bat", "crimson", 26), halo=("moon", "red"), pads=2, pad="crimson", boot="black", glove="gray"),
    # Engineer
    "6": F(6, 0, "orange", "iron", "lamp", (0, "iron", "ffd23c"), "ffd23c", pack=0),
    "6e": F(6, 1, "yellow", "white", "goggles", (1, "gold", "ffffff"), "74d4f8", helm="gold", pack=2, pads=1),
    "61": F(6, 1, "steel", "orange", "goggles", (1, "steel", "ffd23c"), "ffd23c", helm="orange", pack=1, pads=2),
    "62": F(6, 1, "red", "white", "robot", (2, "red", "ccf8ff"), "74d4f8", helm="white", pack=2, pads=2, wings=("metal", "steel", 13)),
    "63": F(6, 2, "gold", "white", "titan", (3, "gold", "ffffff"), "74d4f8", helm="gold", pack=3, pads=3, pad="white", spike="gold", wings=("metal", "gold", 16)),
    "64": F(6, 3, "night", "gold", "core", (4, "violet", "ff88cc"), "ff5ae0", helm="night", pack=3, pads=3, pad="gold", spike="gold", halo=("eclipse", "magenta"), wings=("metal", "violet", 20)),
    "6x": F(6, 4, "red", "white", "mech", (4, "white", "74d4f8"), "74d4f8", helm="red", pack=3, pads=3, pad="red", spike="yellow", chest="74d4f8", boot="iron", wings=("metal", "white", 20)),
}


def i_mask(c):
    c.put(c.blob(12, 13, 8, 7, 2.6), "white")
    for s in (-1, 1):
        c.put(c.poly((12 + s * 8, 10), (12 + s * 8, 2), (12 + s * 2, 7)), "sky", depth=1)
        c.flat(c.box(12 + s * 4 - 1, 12, 12 + s * 4 + 1, 13), INK)
        c.dot("e03a42", (12 + s * 6, 16), (12 + s * 5, 16), (12 + s * 2, 9))
    c.dot(INK, (12, 17), (11, 17), (13, 17))


def i_orb(c):
    for k in range(3):
        c.put(c.line((6 + 6 * k, 17), (4 + 8 * k, 21), 2, 0.7), "gold", depth=1)
    c.put(c.blob(12, 11, 8.6), "red", depth=3)
    c.fire(12, 17, 4, 11, 1)
    c.dot("ffffff", (8, 7), (9, 6), (8, 6))


def i_tome(c):
    c.put(c.box(4, 3, 19, 21), "void", depth=2)
    c.put(c.box(18, 5, 20, 20), "bone", depth=1)
    c.flat(c.box(6, 3, 6, 21), "ffb830")
    c.put(c.blob(12.5, 12, 4.4), "magenta", depth=1)
    c.flat(c.blob(12.5, 12, 1.6, 3), "120c20")


def i_fang(c):
    c.put(c.curve((7, 5), (19, 8), (15, 21), 4.6, 0.6), "black", depth=2)
    c.flat(c.curve((8, 6), (16, 9), (15, 17), 0.5), "c08cff")
    c.put(c.box(3, 2, 11, 6), "violet", depth=1)
    c.dot("ff5ae0", (18, 4), (20, 7), (6, 13), (9, 18))


def i_heart(c):
    c.put(c.blob(8, 9, 5.4) | c.blob(16, 9, 5.4) | c.poly((3, 11), (21, 11), (12, 21)), "stone", depth=3)
    for a, b in (((13, 5), (9, 11)), ((9, 11), (14, 12)), ((14, 12), (11, 18))):
        c.flat(c.line(a, b, 0.7), "74d4f8")
    c.dot("ffffff", (9, 11), (14, 12))


def i_moon(c):
    c.put(c.blob(12, 12, 9), "blood", depth=3)
    c.flat(c.blob(8, 9, 2) | c.blob(15, 15, 1.6), "6a0f2c")
    c.put(c.poly((5, 13), (8, 10), (10, 12), (12, 10), (14, 12), (16, 10), (19, 13), (15, 14), (12, 17), (9, 14)), "black", line=None, depth=0, shine=0)


def i_core(c):
    for k in range(6):
        a = k * pi / 3
        c.put(c.line((12, 12), (12 + 9 * cos(a), 12 + 9 * sin(a)), 2), "iron", depth=1)
    c.put(c.blob(12, 12, 7.4), "steel", depth=2)
    c.put(c.blob(12, 12, 4.6), "sky", depth=1)
    c.flat(c.blob(12, 12, 2), "ffffff")


ITEMS = [i_mask, i_orb, i_tome, i_fang, i_heart, i_moon, i_core]


def sheet(key):
    out = Image.new("RGBA", (8 * W, 3 * H))
    for row, n in enumerate(COUNTS):
        for i in range(n):
            out.paste(frame(FORMS[key], row, i, key).image(), (W * i, H * row))
    return out


if __name__ == "__main__":
    if "--preview" in sys.argv:
        at = sys.argv.index("--preview")
        keys = sys.argv[at + 2 :] or [k for h in "0123456" for k in (h, h + "e", h + "1", h + "2", h + "3", h + "4", h + "x")]
        z, cols = 3, 7
        rows = (len(keys) + cols - 1) // cols
        page = Image.new("RGBA", (cols * W, rows * H), "#5b9a57")
        for i, k in enumerate(keys):
            im = frame(FORMS[k], 2 if "hit" in sys.argv[at + 1] else 0, 3 if "hit" in sys.argv[at + 1] else 0, k).image()
            page.alpha_composite(im, (i % cols * W, i // cols * H))
        page.resize((page.width * z, page.height * z), 0).save(sys.argv[at + 1])
    else:
        selected = sys.argv[2:] if len(sys.argv) > 1 and sys.argv[1] == "--only" else list(FORMS)
        for key in selected:
            if key in ("1", "1e"):  # The knight comes from draw_style_sample.py.
                continue
            folder = "cast" if len(key) == 1 or key.endswith("e") else "heroes"
            sheet(key).save(ROOT / folder / f"hero{key}.png", optimize=True)
        if len(sys.argv) == 1:
            for i, draw in enumerate(ITEMS):
                c = Canvas(24, 24)
                draw(c)
                c.image().save(ROOT / "heroes" / f"item{i}.png", optimize=True)
