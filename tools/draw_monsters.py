"""Draw the ordinary monsters and their elites, eight looping frames each.

Run without arguments to write assets_custom/cast, or with --preview FILE [KEY...]. An elite is the
same creature drawn larger with its own armour, horns and trophies, in a sheet named KEY + "x".
"""

import json
import sys
from math import radians
from pathlib import Path

from PIL import Image

from grim import Canvas, cos, pi, sin, strip, turn

OUT = Path(__file__).resolve().parents[1] / "assets_custom/cast"
ELITE = 1.42

BLUE = ("1c2f86", "3f86e8", "9be4ff", "f4ffff")
GREEN = ("12503c", "2fae62", "a8f56a", "f8ffd8")
VIOLET = ("3a1470", "8a3ee0", "d79aff", "fff0ff")
FIRE = ("a01c28", "f0641e", "ffc040", "fff6b0")


class Step:
    def __init__(self, n):
        self.n = n
        self.p = p = 2 * pi * n / 8
        self.sin, self.cos, self.flap = sin(p), cos(p), sin(2 * p)
        self.bob = abs(sin(p)) * 1.4
        self.float = 1.6 * sin(p)


# ---------------------------------------------------------------- weapons, held at h
def blade(c, h, a, long, tone="steel", wide=2.0, guard="bronze", hook=0.0):
    tip = turn(h, a, long)
    c.put(c.limb([turn(h, a + pi, 3), turn(h, a, 2)], 0.9), "leather", 1.5)
    n = a + pi / 2
    p, q = turn(h, a, 2), turn(h, a, long * 0.78)
    c.put(c.poly(turn(p, n, wide * 0.7), turn(q, n, wide), turn(tip, n, hook), turn(q, n, -wide * 0.8), turn(p, n, -wide * 0.7)), tone, 1.6, "metal")
    c.put(c.limb([turn(p, n, 3.2), turn(p, n, -3.2)], 0.8), guard, 1)


def cleaver(c, h, a, long=13):
    n = a + pi / 2
    c.put(c.limb([turn(h, a + pi, 3), turn(h, a, 4)], 0.9), "wood", 1.5)
    p, q = turn(h, a, 3), turn(h, a, long)
    c.put(c.poly(turn(p, n, 1.6), turn(q, n, 4.4), turn(turn(h, a, long + 2.5), n, -1), turn(p, n, -1.6)), "steel", 1.6, "metal")
    c.tint(c.blob(*turn(turn(h, a, long * 0.8), n, 3.4), 1.9), "a82a30", 0.75)


def axe(c, h, a, long=17, tone="steel", size=1.0, double=False):
    c.put(c.limb([turn(h, a + pi, 6), turn(h, a, long + 1)], 0.95), "wood", 1.5)
    top = turn(h, a, long - 2)
    n = a + pi / 2
    for side in (1, -1) if double else (1,):
        e = turn(top, n, side * 7.5 * size)
        c.put(c.poly(turn(top, a, 1.8), turn(e, a, 6 * size), turn(turn(top, n, side * 8.6 * size), a, 0), turn(e, a, -6 * size), turn(top, a, -1.8)), tone, 2, "metal")
    c.put(c.blob(*top, 1.7), "iron", 1)


def club(c, h, a, long=16, tone="wood", spike="bone", fat=3.0):
    for k in (0.62, 0.82, 1.0):
        q, n = turn(h, a, long * k), a + pi / 2
        c.put(c.limb([turn(q, n, fat + 2.4), turn(q, n, -fat - 2.4)], 0.7), spike, 1)
    c.put(c.limb([turn(h, a + pi, 3), turn(h, a, long)], 1.2, fat), tone, 2.5, "rough")


def staff(c, h, a, s, tones=GREEN, long=17, head="claw", wood="wood"):
    top = turn(h, a, long)
    c.put(c.limb([turn(h, a + pi, 10), top], 0.95), wood, 1.5)
    if head == "claw":
        for side in (-1, 1):
            c.put(c.limb([top, turn(top, a + side * 1.1, 5), turn(top, a + side * 0.35, 7.5)], 0.9, 0.5), wood, 1)
        c.orb(*turn(top, a, 3.6), 2.6 + 0.3 * s.sin, (tones[0], tones[2], tones[3]))
    elif head == "skull":
        q = turn(top, a, 2)
        skullface(c, q[0], q[1], 3.4, tones[2], small=True)
        c.fire(q[0], q[1] - 3, 2.4, 6, s.p, tones)
    elif head == "fire":
        c.put(c.limb([turn(top, a + pi / 2, 3), turn(top, a - pi / 2, 3)], 1.2), "iron", 1)
        c.fire(top[0], top[1], 3, 10, s.p, tones)


def scythe(c, h, a, long=20, tone="steel"):
    c.put(c.limb([turn(h, a + pi, 12), turn(h, a, long)], 0.95), "wood", 1.5)
    t = turn(h, a, long - 1)
    e = (t[0] + 13, t[1] + 8)
    c.put(c.limb([(t[0] - 2, t[1]), (t[0] + 9, t[1] - 3), e], 2.6, 0.5) & ~c.limb([(t[0] - 2, t[1] + 3.6), (t[0] + 8, t[1] + 1.4), (e[0] - 1, e[1] + 2)], 2.2, 0.6), tone, 1.6, "metal")


def bow(c, h, s, tone="wood", arrow="bone", glow=None):
    x, y = h
    c.flat(c.limb([(x - 1, y - 9), (x - 4 - s.sin, y), (x - 1, y + 9)], 0.5), "b8a890")
    c.put(c.limb([(x - 1, y - 9.5), (x + 6.5, y), (x - 1, y + 9.5)], 1.15), tone, 1)
    c.put(c.limb([(x - 5, y), (x + 8, y)], 0.55), arrow, 1)
    c.dot(glow or "e4eef2", (x + 8, y - 1), (x + 9, y - 1), (x + 8, y), (x + 7, y - 2))
    if glow:
        c.glow(x + 8, y - 1, glow, 4)


def crossbow(c, h, s):
    x, y = h
    c.put(c.limb([(x - 7, y + 0.5), (x + 6, y - 0.5)], 1.5), "wood", 1.5)
    c.put(c.limb([(x + 4, y - 8), (x + 9, y - 0.5), (x + 4, y + 7)], 1.1), "steel", 1)
    c.put(c.limb([(x - 2, y - 2), (x + 11, y - 2)], 0.5), "bone", 1)


def shield(c, x, y, r, tone="wood", trim="iron", mark=None):
    c.put(c.blob(x, y, r, r * 1.12), trim, 2, "metal")
    c.put(c.blob(x, y, r - 1.4, r * 1.12 - 1.5), tone, 3, "rough", line=False)
    c.put(c.blob(x + 0.3, y, 1.6), trim, 1)
    if mark:
        c.tint(c.limb([(x - r * 0.5, y - r * 0.6), (x + r * 0.5, y + r * 0.5)], 0.7), mark, 0.8)


# ---------------------------------------------------------------- heads
def skullface(c, x, y, r, glow="7ce8c8", tone="bone", small=False, jaw=0.0):
    k = r / 7
    c.put(c.poly((x - r * 0.3, y + r * 0.4), (x + r * 0.95, y + r * 0.4), (x + r * 0.8, y + r * 1.3 + jaw), (x + r * 0.05, y + r * 1.3 + jaw)), tone, 1.5, bias=-0.4)
    c.put(c.blob(x, y - r * 0.12, r, r * 0.86, 2.2) | c.box(x - 0.2 * r, y, x + r * 0.95, y + r * 0.72), tone, r * 0.8, "rough" if not small else None, bias=0.5)
    if small:
        c.dot("180e1c", (x, y), (x, y + 1), (x + 2, y), (x + 2, y + 1), (x + 1, y + 2))
        return
    # Deep sockets under a hard brow, with one spark in each.
    for dx, w in ((-1.4, 3), (3.6, 3)):
        c.flat(c.poly((x + dx * k - 0.6, y - 1.4 * k), (x + (dx + w) * k, y - (0.5 if dx < 0 else 1.6) * k), (x + (dx + w) * k, y + 1.9 * k), (x + dx * k, y + 2.4 * k)), "140a18")
    c.dot(glow, (x - 0.2 * k, y), (x + 5 * k, y))
    c.dot(glow, (x - 0.2 * k, y + 1), (x + 5 * k, y + 1))
    c.dot("ffffff", (x - 0.2 * k, y))
    c.dot("241420", (x + 2.6 * k, y + 2.6 * k), (x + 2.6 * k, y + 3.4 * k), (x + 3.4 * k, y + 3.4 * k))
    c.flat(c.box(x + 0.2, y + r * 0.72, x + r * 0.86, y + r * 0.72 + 1 + jaw * 0.6), "2a1420")
    for i in range(3):
        c.dot("fff6dc", (x + 1 + 2 * i * k, y + r * 0.72))
    c.tint(c.blob(x - r * 0.45, y + r * 0.35, 1.4 * k), "4a3440", 0.5)


def horns(c, x, y, w, tone="bone", up=9.0, out=6.0, fat=2.0, down=False):
    for side in (-1, 1):
        a = (x + side * w, y)
        if down:
            c.put(c.limb([a, (a[0] + side * (out + 4), y - up), (a[0] + side * out, y + 4)], fat, 0.6), tone, 1.6, "rough")
        else:
            c.put(c.limb([a, (a[0] + side * out * 1.3, y - 1), (a[0] + side * out, y - up)], fat, 0.5), tone, 1.6, "rough")


def crownspikes(c, x, y, w, tone="gold", n=5, tall=5.0):
    """An iron circlet with uneven spikes, worn by elites."""
    for i in range(n):
        t = -1 + 2 * i / (n - 1)
        top = tall * (1.25 if i % 2 == 0 else 0.7)
        c.put(c.poly((x + t * w - 1.5, y), (x + t * w * 1.12, y - top), (x + t * w + 1.5, y)), tone, 1, "metal")
    c.put(c.box(x - w - 0.6, y - 0.8, x + w + 0.6, y + 0.9), tone, 1, "metal")


def hd_goblin(gear="hood", skin="goblin", eye="ffd23c"):
    def head(c, s, x, y, k):
        c.put(c.blob(x, y, 7, 5.8, 2.3), skin, 5, "rough", bias=0.3)
        c.put(c.poly((x - 1, y + 2), (x + 7, y + 2), (x + 5, y + 7.4), (x + 2, y + 7.4)), skin, 2)
        if c.elite:
            horns(c, x, y - 5, 5, "bone", 9, 5, 1.9)
            c.put(c.blob(x - 0.3, y - 3, 7.2, 5.6, 2.4) & (c.yy < y - 2.6), "iron", 3, "metal")
            c.put(c.box(x - 7.4, y - 3.4, x + 7.4, y - 2), "gold", 1, "metal")
        elif gear == "hood":
            c.put((c.blob(x - 1, y - 1.4, 7.8, 7, 2.2) & ~c.blob(x + 3, y + 1.8, 7, 5.4, 2.2)) & (c.yy < y + 5) | c.poly((x - 6, y - 5), (x - 11, y - 8 + s.flap), (x + 1, y - 7.6)), "rust", 3, "cloth")
        elif gear == "helm":
            c.put(c.blob(x - 0.2, y - 3, 6.9, 5.4, 2.3) & (c.yy < y - 2.4), "iron", 3.4, "metal")
            c.put(c.box(x - 7, y - 3.4, x + 7, y - 2.2), "rust", 1)
            c.put(c.limb([(x + 0.4, y - 7), (x - 0.6, y - 12)], 1.7, 0.5), "iron", 1, "metal")
        elif gear == "bone":
            horns(c, x, y - 4, 5, "oldbone", 7, 3.5, 1.5)
            skull_cap(c, x, y - 4.6, s)
        for side, far in ((-1, 15), (1, 13)):  # Long torn ears.
            ear = c.poly((x + side * 4.6, y - 2.6), (x + side * (far - 4), y - 5.4 + s.flap), (x + side * far, y - 7 + 1.4 * s.flap), (x + side * (far - 4), y - 1), (x + side * 5.4, y + 2.4))
            c.put(ear, skin, 2, bias=-0.3 if side < 0 else 0.2)
            c.tint(c.limb([(x + side * 6.4, y - 1), (x + side * (far - 4), y - 3.4 + s.flap)], 0.7), "8a3a3c", 0.7)
        c.flat(c.poly((x + 0.4, y + 3.2), (x + 7, y + 2.4), (x + 5.4, y + 5.4), (x + 2, y + 5.4)), "3a0a1a")
        c.dot("f4ecc8", (x + 1, y + 3), (x + 3, y + 3), (x + 5, y + 3), (x + 2, y + 5), (x + 4, y + 5))
        c.eye(x - 0.5, y - 1, eye)
        c.eye(x + 5.2, y - 1, eye, w=1)
        c.put(c.poly((x + 2.4, y - 1), (x + 4.4, y - 1), (x + 8.8, y + 2.6), (x + 4, y + 2.4)), skin, 1.4, bias=1)  # Hooked nose.
        c.tint(c.box(x - 3, y - 2, x + 8, y - 1.2), "1c1a18", 0.6)
    return head


def skull_cap(c, x, y, s):
    for i, a in enumerate((-0.9, -0.45, 0.05, 0.5)):
        c.put(c.limb([(x - 2 + 1.5 * i, y - 2), turn((x - 2 + 1.5 * i, y - 2), a + 0.06 * s.sin, 9 - abs(i - 1.5))], 1.2, 0.6), ("red", "teal", "wine", "bronze")[i], 1)
    c.put(c.blob(x + 0.5, y, 6, 3.6), "bone", 3, "rough")
    c.dot("180e1c", (x - 1, y), (x, y), (x + 4, y), (x + 5, y), (x + 2, y + 1))


def hd_skeleton(gear="helm", eye="7ce8c8", tone="bone", cloth="moss"):
    def head(c, s, x, y, k):
        skullface(c, x, y, 7, eye, tone, jaw=0.6 * (s.sin > 0))
        if gear == "hood":
            c.put(c.blob(x - 1.2, y - 0.6, 8.8, 8.6, 2.3) & ~c.blob(x + 3, y + 1.8, 7, 7, 2.3), cloth if not c.elite else "wine", 3, "cloth")
        elif gear == "helm" or c.elite:
            metal = "iron" if not c.elite else "black"
            c.put(c.box(x - 7.6, y - 3, x - 3.4, y + 5.4), metal, 2, "metal", bias=-0.4)  # Cheek plate.
            c.put(c.poly((x - 7.6, y - 1.6), (x - 7, y - 6), (x - 3, y - 9.6), (x + 0.6, y - 11), (x + 4, y - 9), (x + 7, y - 5.6), (x + 7.6, y - 1.6)), metal, 4, "metal")
            c.put(c.box(x + 2, y - 5, x + 3.4, y + 2), "bronze" if not c.elite else "gold", 1)
            c.put(c.box(x - 8, y - 2.8, x + 8, y - 1.4), "bronze" if not c.elite else "gold", 1)
        if c.elite:
            horns(c, x, y - 4, 6.6, "oldbone", 9, 4, 2)
    return head


def hd_orc(tusk=True, skin="orc", eye="ff6a2a", helm=False):
    def head(c, s, x, y, k):
        for side in (-1, 1):
            c.put(c.poly((x + side * 6, y - 1.6), (x + side * 11, y - 3.4), (x + side * 6.5, y + 1.6)), skin, 1.5)
        c.put(c.blob(x, y - 0.5, 7.4, 6.6, 2.6), skin, 5, "rough", bias=0.3)
        c.tint(c.limb([(x - 4, y - 3), (x - 1, y + 2)], 0.5), "7a2a30", 0.8)  # An old scar.
        c.put(c.blob(x + 2.4, y + 4, 6.6, 4, 2.6), skin, 3, bias=0.2)  # Underbite.
        c.flat(c.box(x - 1.5, y + 2.4, x + 7.5, y + 3.6), "200c18")
        c.dot("efe3b4", (x + 1, y + 2), (x + 3, y + 3), (x + 5, y + 2))
        if tusk:
            for dx in (-0.6, 6.4):
                c.put(c.limb([(x + dx, y + 3.4), (x + dx - (0.4 if dx < 0 else -0.6), y + 0.6)], 0.9, 0.5), "bone", 1)
        c.eye(x - 0.6, y - 2, eye)
        c.eye(x + 5.2, y - 2, eye, w=1)
        c.put(c.poly((x - 4, y - 5), (x + 2, y - 2.6), (x + 8, y - 5), (x + 5, y - 7), (x - 3, y - 7)), skin, 1.5)
        if helm or c.elite:
            c.put(c.blob(x - 0.2, y - 3.6, 8.2, 6, 2.5) & (c.yy < y - 3.6), "iron" if not c.elite else "black", 4, "metal")
            horns(c, x, y - 5, 6.6, "bone", 11 if c.elite else 7, 6, 2.4)
            c.put(c.box(x - 8, y - 4.6, x + 8, y - 3.2), "bronze" if not c.elite else "gold", 1)
        else:
            c.put(c.limb([(x - 1, y - 6), (x - 6, y - 13), (x - 11, y - 7 + s.sin)], 2, 0.8), "black", 1.5, "fur")
    return head


def hd_demon(skin="demon", eye="ffd23c", horn="oldbone", goat=False):
    def head(c, s, x, y, k):
        horns(c, x, y - 4, 5.4, horn, 12 if c.elite else 9, 6.5, 2.6)
        if goat:
            horns(c, x, y - 2, 6, horn, 6, 5, 2.2, True)
        c.put(c.blob(x, y, 7, 6.4, 2.4), skin, 5, "rough")
        c.put(c.poly((x - 1, y), (x + 8, y), (x + 9, y + 5), (x + 5, y + 8), (x, y + 6)), skin, 2.5, bias=0.2)
        c.flat(c.poly((x + 1, y + 4), (x + 9, y + 3.4), (x + 7, y + 6.4), (x + 2, y + 6)), "200c18")
        c.dot("efe3b4", (x + 1, y + 4), (x + 3, y + 4), (x + 5, y + 4), (x + 7, y + 4), (x + 4, y + 5), (x + 6, y + 5))
        c.eye(x - 0.4, y - 1, eye)
        c.eye(x + 5.4, y - 1, eye, w=1)
        c.put(c.poly((x - 4, y - 4), (x + 2.4, y - 1.6), (x + 8, y - 4), (x + 5, y - 6.4), (x - 3, y - 6.4)), skin, 1.5)
        if c.elite:
            c.put(c.poly((x - 4, y - 6), (x + 6, y - 6), (x + 3, y - 2.6)), "gold", 1.4, "metal")
    return head


def hd_hood(cloth="indigo", eye="7ce8c8", face=None, tall=0.0):
    """Nothing but two lights under a cowl, or a skull when face is set."""
    def head(c, s, x, y, k):
        cowl = c.blob(x - 0.6, y - 0.4, 8.4, 8.4, 2.2) | c.poly((x - 7, y - 4), (x - 6 - tall, y - 10 - tall + s.flap * 0.6), (x + 5, y - 6))
        c.put(cowl, cloth, 4.5, "cloth")
        c.flat(c.blob(x + 2.2, y + 1.2, 5.6, 5.8, 2.3), "120a18")
        if face:
            c.put(c.blob(x + 2.6, y + 1, 4.6, 5, 2.4), face, 3, "rough", line=False)
            c.flat(c.poly((x - 1.4, y - 2), (x + 2.6, y - 0.6), (x + 2.4, y + 2), (x - 0.6, y + 2)), "140a18")
            c.flat(c.poly((x + 4.4, y - 0.8), (x + 7, y - 2), (x + 6.6, y + 2), (x + 4.4, y + 2)), "140a18")
            c.flat(c.blob(x + 3.6, y + 4.6, 2, 1.7), "200c18")
            c.dot("fff6dc", (x + 2, y + 3), (x + 4, y + 3))
        else:
            c.glow(x + 1, y, eye, 3.4, 0.2)
            c.glow(x + 5, y, eye, 3.4, 0.2)
        c.bar(eye, x, y, 2, 1)
        c.bar(eye, x + 5, y, 1, 1)
        c.dot("ffffff", (x + 1, y))
        if c.elite:
            crownspikes(c, x - 0.4, y - 5.4, 6.6, "gold", 5, 6.5)
    return head


def hd_jackal(tone="black", trim="gold", eye="ff5a3c"):
    def head(c, s, x, y, k):
        for dx in (-4, 1.5):
            c.put(c.poly((x + dx - 2, y - 4), (x + dx - 1, y - 15), (x + dx + 3, y - 4)), tone, 1.6)
        c.put(c.poly((x - 8, y + 8), (x - 7, y - 5), (x, y - 8), (x + 5, y - 5), (x + 4, y + 8)), "indigo" if not c.elite else "wine", 4, "cloth")
        for i in range(4):
            c.tint(c.box(x - 8, y - 3 + 3 * i, x - 2, y - 2 + 3 * i), "ffcf5a", 0.8)
        c.put(c.blob(x + 1, y - 1.4, 5.8, 5, 2.4), tone, 4)
        c.put(c.poly((x + 3, y - 3), (x + 13, y + 1.4), (x + 12.4, y + 4), (x + 2, y + 4)), tone, 2.2, bias=0.5)
        c.flat(c.box(x + 5, y + 2.4, x + 12, y + 3.2), "200c18")
        c.eye(x + 2.6, y - 2, eye)
        c.put(c.box(x - 4, y - 7, x + 6, y - 5), trim, 1, "metal")
        if c.elite:
            crownspikes(c, x + 1, y - 6, 5, "gold", 5, 5)
    return head


def hd_bull(skin="brownfur", eye="ff5a3c"):
    def head(c, s, x, y, k):
        horns(c, x + 1, y - 4, 6, "bone", 12 if c.elite else 9, 7, 2.8)
        c.put(c.blob(x, y - 1, 7.6, 6.6, 2.4), skin, 5, "fur")
        c.put(c.blob(x + 5, y + 3.4, 5.6, 4.6, 2.5), skin, 3, bias=0.4)
        c.flat(c.box(x + 2, y + 5.4, x + 10, y + 6.4), "200c18")
        c.dot("180e1c", (x + 6, y + 2), (x + 9, y + 2))
        c.put(c.blob(x + 8, y + 5, 2.2) & ~c.blob(x + 8, y + 4.6, 1.1), "gold", 1)
        c.eye(x + 0.6, y - 2, eye)
        c.eye(x + 6, y - 2, eye, w=1)
        c.put(c.blob(x - 1, y - 6, 5.4, 3), "black", 2, "fur")
        if c.elite:
            c.put(c.poly((x - 5, y - 6), (x + 7, y - 6), (x + 4, y - 1), (x + 2.4, y + 2), (x + 1, y - 1)), "gold", 2, "metal")
    return head


def hd_visor(tone="black", eye="d79aff", plume="purple"):
    """A great helm with a burning slit."""
    def head(c, s, x, y, k):
        c.put(c.limb([(x - 1, y - 7), (x - 9, y - 15), (x - 13, y - 3 + 1.6 * s.sin)], 2.6, 1), plume, 2, "fur")
        if c.elite:
            horns(c, x, y - 4, 6.6, "bone", 13, 5, 2.4)
        c.put(c.blob(x, y - 0.6, 7.6, 8, 2.9), tone, 5, "metal")
        c.put(c.poly((x - 1, y - 2), (x + 8.6, y - 2), (x + 8, y + 5), (x + 3.4, y + 8.6), (x - 1, y + 6)), tone, 2.4, "metal", bias=0.4)
        c.flat(c.box(x - 1, y - 2.5, x + 8.4, y - 0.4), "120a18")
        c.glow(x + 1.5, y - 2, eye, 3, 0.2)
        c.glow(x + 6, y - 2, eye, 3, 0.2)
        c.bar(eye, x + 0.6, y - 2, 2, 1)
        c.bar(eye, x + 5.4, y - 2, 2, 1)
        for i in range(3):
            c.dot("120a18", (x + 3 + 2 * i, y + 2), (x + 3 + 2 * i, y + 4))
        c.put(c.box(x + 3, y - 8, x + 4.4, y - 2.6), "gold" if c.elite else "iron", 1)
    return head


def hd_lizard(skin="scale", eye="ffd23c", crest="red"):
    def head(c, s, x, y, k):
        for i in range(4):
            c.put(c.poly((x - 1 - 2.4 * i, y - 6 + 2.6 * i), (x - 7 - 2 * i, y - 10 + 3.4 * i), (x - 5 - 2 * i, y - 2 + 2.6 * i)), crest, 1.4)
        c.put(c.blob(x, y - 1, 7, 5.6, 2.4), skin, 4, "scale")
        c.put(c.poly((x + 1, y - 5), (x + 12, y - 0.6), (x + 12.6, y + 2), (x + 2, y + 2.4)), skin, 2.4, "scale", bias=0.5)
        c.put(c.poly((x, y + 3), (x + 11, y + 3.4), (x + 8, y + 6), (x, y + 6)), skin, 1.6)
        for i in range(5):
            c.dot("f4ecc8", (x + 3 + 2 * i, y + 2))
        c.eye(x + 3, y - 3, eye)
        c.dot("180e1c", (x + 11, y - 1))
        if c.elite:
            horns(c, x - 1, y - 4, 4, "bone", 9, 4, 2)
            c.put(c.poly((x - 4, y - 7), (x + 5, y - 5.6), (x + 9, y - 2.4), (x + 1, y - 3)), "gold", 1.6, "metal")
    return head


def hd_tentacles(skin="purple", eye="ffd23c"):
    def head(c, s, x, y, k):
        c.put(c.blob(x - 1.6, y - 3, 8, 8, 2.2), skin, 6, "rough")
        for i in range(4):
            a = (x - 1 + 2.8 * i, y + 3)
            c.put(c.limb([a, (a[0] + 2, y + 9), (a[0] + 1 + 2.4 * sin(s.p + i * 1.3), y + 14 - (i % 2) * 2)], 1.7, 0.7), skin, 1.4, bias=0.3)
        c.eye(x + 0.6, y - 1, eye)
        c.eye(x + 6, y - 1, eye, w=1)
        c.put(c.poly((x - 3, y - 4), (x + 3, y - 1.6), (x + 8, y - 3.6), (x + 5, y - 6), (x - 2, y - 6)), skin, 1.5)
        if c.elite:
            crownspikes(c, x - 0.6, y - 6, 7, "gold", 5, 6)
    return head


def hd_troll(skin="whitefur", face="frost", eye="ff5a5c"):
    def head(c, s, x, y, k):
        horns(c, x, y - 3, 6, "oldbone", 7, 5, 2.4, True)
        c.put(c.blob(x, y, 8.6, 8, 2.3), skin, 5, "fur")
        c.put(c.blob(x + 3, y + 0.6, 5.4, 4.8, 2.4), face, 3)
        c.flat(c.box(x + 0, y + 3, x + 7, y + 5), "200c18")
        for dx in (0, 6):
            c.put(c.limb([(x + dx, y + 5.4), (x + dx, y + 0.8)], 1.2, 0.5), "bone", 1)
        c.eye(x + 0.6, y - 1, eye)
        c.eye(x + 5.4, y - 1, eye, w=1)
        c.put(c.poly((x - 3, y - 3.4), (x + 3, y - 1.6), (x + 9, y - 3.6), (x + 5, y - 7), (x - 2, y - 7)), skin, 1.6, "fur")
        if c.elite:
            crownspikes(c, x, y - 6, 6.6, "ice", 5, 8)
    return head


# ---------------------------------------------------------------- bodies
def man(c, s, head, skin="goblin", wear="leather", legs="leather", weapon=None, off=None, b=0.0, tex="rough", cloak=None,
        plate=None, belly=False, wings=None, tabard=None, spine=True, tail=None):
    """Two legs, a hunched trunk, a big head thrust forward. b makes it bulkier."""
    lift = s.bob
    hip, chest = -7.5 - b * 0.7 - lift * 0.6, -14 - b * 1.35 - lift
    cloak = cloak or ("red" if c.elite else None)
    if wings:
        for side in (-1, 1):
            up = 5 * s.flap
            r = (side * 3 - 1, chest - 1)
            tip, w = (side * (20 + b), chest - 13 - up), 0
            c.put(c.poly(r, (side * 11, chest - 12 - up * 0.6), tip, (side * (18 + b), chest - 1 - up * 0.4), (side * 14, chest - 3), (side * 11, chest + 5), (side * 7, chest + 1)), wings, 2.5, bias=-0.5)
            c.put(c.limb([r, (side * 10, chest - 14 - up * 0.6), tip], 1.2, 0.6), wings, 1, bias=0.8)
    if tail:
        c.put(c.limb([(-3, hip), (-12 - b, hip + 6), (-17 - b, hip - 3 + 2 * s.sin)], 2.6 + b * 0.2, 0.7), tail, 2, "scale")
    if cloak:
        w, wide = 6 + b * 0.9, 4 if c.elite else 0
        c.put(c.ragged(c.poly((-w * 0.8, chest - 4), (w * 0.4, chest - 4), (w * 0.2 + 2 * wide, -3), (-w - 5 - wide - 1.6 * s.sin, -1.5)), 4, 5), cloak, 4, "cloth", bias=-0.3)
    thin = 0.68 if skin in ("bone", "oldbone") else 1  # Bare bones.
    # The far arm swings opposite to the weapon arm.
    sh = 5.4 + b
    farhand = (-sh - 1.5 - b * 0.3, hip - 1 - s.sin * 1.4)
    act = getattr(c, "act", None)  # Set by draw_subposes.py.
    if act:
        farhand = (farhand[0] + act.far[0], farhand[1] + act.far[1])
    for i, side in enumerate((-1, 1)):  # Legs.
        st = s.cos * (1 if side > 0 else -1)
        up = max(0, -s.sin if side > 0 else s.sin) * 2.6
        foot = (side * (2.8 + b * 0.5) + 3 * st, -1.3 - up)
        c.put(c.limb([(side * (2.2 + b * 0.45), hip), (side * (3.4 + b * 0.6) + st, hip * 0.5), foot], (2.3 + b * 0.32) * (thin if "bone" in legs else 1), (1.7 + b * 0.22) * (thin if "bone" in legs else 1)), legs, 2, tex, bias=-0.4 if side < 0 else 0)
        c.put(c.blob(foot[0] + 1.3, -1 - up, 2.9 + b * 0.25, 1.5 + b * 0.1), "bone" if legs in ("bone", "oldbone") else "black" if plate else legs, 1.2)
    c.put(c.limb([(-sh, chest - 1), (-sh - 3 - b * 0.4, (chest + hip) / 2 - 1), farhand], (1.9 + b * 0.38) * thin, (1.7 + b * 0.34) * thin), skin, 2, tex, bias=-0.5)
    # Trunk.
    trunk = c.poly((-sh - 0.6, chest - 2), (-sh * 0.5, chest - 4.5), (sh * 0.7, chest - 4.5), (sh + 0.4, chest - 1), (sh * 0.72, hip + 1.5), (-sh * 0.72, hip + 1.5)) | c.blob(0, (chest + hip) / 2 + 0.4, sh * (0.95 if not belly else 1.12), (hip - chest) * (0.72 if not belly else 0.92))
    if wear in ("bone", "oldbone"):
        c.flat(trunk & c.blob(0, chest + 2, sh, 7), "1c1220")
        c.put(c.limb([(-0.5, chest - 4), (-0.5, hip + 1)], 1.1), wear, 1)
        for i in range(3):
            y = chest - 2.4 + 2.6 * i
            c.put(c.limb([(-sh * 0.86 + i * 0.6, y + 0.8), (0, y - 1.2), (sh * 0.86 - i * 0.6, y + 0.8)], 0.8), wear, 1, line=False)
        c.put(c.blob(0, hip + 0.6, sh * 0.72, 1.7), wear, 1)
    else:
        c.put(trunk, wear, 4 + b * 0.4, "metal" if wear in ("steel", "iron", "black") else tex if wear == skin else "rough")
        if belly:
            c.put(c.blob(1.6, (chest + hip) / 2 + 1.6, sh * 0.8, (hip - chest) * 0.62), skin, 3, line=False, bias=0.4)
    if tabard:
        c.put(c.ragged(c.box(-1.6 - b * 0.2, chest + 1, 4 + b * 0.3, hip + 6.5), 2.4, 3), tabard, 2, "cloth")
    c.put(c.box(-sh * 0.8, hip - 1, sh * 0.8, hip + 0.8), "leather" if not c.elite else "black", 1)
    c.put(c.box(0, hip - 1.4, 2.4, hip + 1.2), "gold" if c.elite else "bronze", 1)
    c.put(c.ragged(c.box(-sh * 0.75, hip + 1, sh * 0.75, hip + 4.6), 2.6, 1), "wine" if c.elite else "leather", 1.5, "cloth")
    if off:
        off(c, s, farhand)
    else:
        c.put(c.blob(*farhand, 1.9 + b * 0.3), skin, 1.6)
    mount = plate or ("iron" if c.elite else None)
    if mount:
        c.put(c.blob(-sh - 0.4, chest - 2, 3.4 + b * 0.35, 3 + b * 0.3), mount, 2.4, "metal")
    head(c, s, 1.6 + b * 0.35, chest - 9.4 - b * 0.15 + 0.4 * s.sin, b)
    hand = (sh + 4.2 + b * 0.35, hip - 1.6 + s.sin * 1.2)
    if act:
        hand = (hand[0] + act.hand[0], hand[1] + act.hand[1])
    elif getattr(c, "cast", False):  # Weapon raised to call an attack.
        hand = (hand[0] + 4, hand[1] - 12)
    if weapon:
        weapon(c, s, hand)
    c.put(c.limb([(sh * 0.9, chest - 1), (sh + 3.4 + b * 0.4, (chest + hip) / 2), hand], (2 + b * 0.4) * thin, (1.7 + b * 0.36) * thin), skin, 2, tex)
    c.put(c.blob(*hand, 1.9 + b * 0.32), skin, 1.6, bias=0.4)
    if mount:
        c.put(c.blob(sh * 0.96, chest - 2, 3.6 + b * 0.38, 3.2 + b * 0.3), mount, 2.4, "metal", bias=0.3)
        if c.elite:
            for side in (-1, 1):
                for a in (-0.35, 0.35):
                    q = (side * (sh + 0.4), chest - 3.4)
                    c.put(c.limb([q, turn(q, side * 1.05 + a, 7 + b * 0.4)], 1.3, 0.5), "gold", 1, "metal")


def swing(s, base=30, wide=9):
    return radians(base + wide * s.sin)


def robe(c, s, head, cloth="wine", trim="bronze", hand="bone", weapon=None, floats=False, orb=None, b=0.0, tex="cloth"):
    """A caster or a wraith: layered cloth widening to a torn hem."""
    y = s.float - 3 if floats else -s.bob * 0.6
    chest, w = -16 - b * 1.2 + y, 6 + b
    hem = -0.6 if not floats else -2 + y
    if c.elite:
        c.put(c.ragged(c.poly((-w, chest - 4), (w * 0.6, chest - 4), (2, hem), (-w - 8 - 1.6 * s.sin, hem + 0.6)), 5, 8), "red", 4, "cloth", bias=-0.4)
    sway = 1.4 * s.sin
    if not floats:
        for side in (-1, 1):
            c.put(c.blob(side * 3 + 2.4 * s.cos * side + 1, -1.2, 2.8, 1.4), "black", 1)
    skirt = c.poly((-w * 0.8, chest - 3.5), (w * 0.8, chest - 3.5), (w * 0.95, chest + 5), (w * 1.35 - sway * 0.4, hem), (-w * 1.5 - sway, hem), (-w * 0.95, chest + 5))
    c.put(c.ragged(skirt, 5 if floats else 2.4, 2), cloth, 5, tex)
    c.put(c.ragged(c.poly((-1.6, chest), (3.8, chest), (5 - sway * 0.4, hem - 1.6), (-2.6 - sway * 0.5, hem - 1.6)), 3, 4), "black", 2, "cloth")
    for k in (0.35, 0.6):
        c.tint(c.box(-1, chest + (hem - chest) * k, 3.4, chest + (hem - chest) * k + 1), "ffcf5a" if c.elite else "b0884a", 0.8)
    c.put(c.box(-w * 0.95, chest + 4.4, w * 0.95, chest + 6), "gold" if c.elite else trim, 1, "metal")
    # Far sleeve.
    far = (-w - 3.4, chest + 5 - s.sin)
    if orb:
        far = (-w - 3, chest + 1 - s.sin)
    c.put(c.poly((-w * 0.7, chest - 3), (far[0] - 1, far[1] - 2), (far[0] + 0.6, far[1] + 5), (-w * 0.5, chest + 3)), cloth, 2.5, tex, bias=-0.4)
    c.put(c.blob(*far, 1.7), hand, 1.2)
    if orb:
        c.fire(far[0], far[1] - 1.6, 2.6, 7.5, s.p, orb)
    c.put(c.blob(0, chest - 2.6, w * 1.12, 3.4), cloth, 2.4, tex, bias=0.3)
    c.put(c.box(-w * 0.9, chest - 1, w * 0.9, chest + 0.4), "gold" if c.elite else trim, 1)
    head(c, s, 1.2, chest - 10 + 0.4 * s.sin, b)
    h = (w + 3.6, chest + 4 + s.sin)
    if weapon:
        weapon(c, s, h)
    c.put(c.poly((w * 0.6, chest - 3), (h[0] - 0.5, h[1] - 2.4), (h[0] - 1.6, h[1] + 5), (w * 0.4, chest + 4)), cloth, 2.5, tex)
    c.put(c.blob(*h, 1.8), hand, 1.4, bias=0.4)
    if c.elite:
        for side in (-1, 1):
            c.put(c.poly((side * w * 0.5, chest - 4.6), (side * (w + 7), chest - 9), (side * (w + 2), chest + 0.6)), "gold", 2, "metal")


def wolf(c, s, fur="fur", b=0.0, eye="ff5a3c", mane=None, fiery=None, tail="wolf", tex="fur", snout=8.0, back="spikes"):
    """A gaunt running beast: high shoulders, low head, long jaws."""
    y = -11 - b * 0.9 - abs(s.sin) * 1.6
    run = s.p
    if tail == "wolf":
        c.put(c.limb([(-11 - b, y - 1), (-18 - b, y - 3), (-22 - b, y - 1 + 2.4 * s.sin)], 2.4, 0.9), fur, 2, tex)
    elif tail == "rat":
        c.put(c.limb([(-10 - b, y + 2), (-19, y + 6), (-24, y - 2 + 2.6 * s.sin)], 1.3, 0.6), "sinew", 1)
    if fiery:
        c.fire(-19 - b, y + 1, 3, 11, s.p, fiery, lean=-0.4)
    def leg(x, phase, near):
        k = sin(run + phase)
        up = max(0, cos(run + phase)) * 3
        f = (x + 4.2 * k + 0.5, -0.9 - up)
        knee = (x - 1.6 + 1.8 * k, y * 0.42)
        c.put(c.limb([(x, y + 1), knee, f], 2.8 + b * 0.24, 1.2 + b * 0.12), fur, 2, tex, bias=0.1 if near else -0.8)
        c.put(c.blob(f[0] + 1, f[1], 2.1 + b * 0.12, 1.1), fur, 1, bias=0.4 if near else -0.4)
        c.dot("e8dcc0", (f[0] + 3, f[1] - 0.5))
    leg(-7 - b * 0.7, 2.6, False)
    leg(6 + b * 0.6, 0.5, False)
    c.put(c.blob(-5 - b * 0.4, y + 0.4, 7.4 + b * 0.8, 4.9 + b * 0.7, 2.2), fur, 4, tex)
    c.put(c.blob(4 + b * 0.2, y - 1.4, 7.4 + b * 0.6, 6.4 + b * 0.8, 2.2), fur, 5, tex, seed=2)
    for i in range(3):  # Ribs under a starved flank.
        c.tint(c.limb([(-4 + 2.4 * i, y - 1), (-5 + 2.4 * i, y + 3.4)], 0.5), "1c1220", 0.45)
    leg(-6 - b * 0.7, 0, True)
    leg(7 + b * 0.5, 3.3, True)
    if back == "spikes":
        for i in range(5):
            q = (6 - 4 * i, y - 7 - b * 0.7 + abs(i - 0.5) * 0.9)
            if fiery:
                c.fire(q[0], q[1] + 2.6, 2.6, 8 - 0.6 * i, s.p + i, fiery, lean=-0.35)
            else:
                c.put(c.poly((q[0] - 2.4, q[1] + 3), (q[0] - 3.6, q[1] - 2.4), (q[0] + 1.8, q[1] + 2.4)), mane or fur, 1.4, tex, bias=-0.6)
    if c.elite:
        c.put(c.blob(-1, y - 4.4 - b * 0.6, 9 + b, 4.4, 2.6), "black", 3, "metal")
        for i in range(4):
            q = (5 - 4.4 * i, y - 7.6 - b * 0.9)
            c.put(c.limb([q, (q[0] - 3, q[1] - 7)], 1.7, 0.5), "gold", 1, "metal")
        c.put(c.limb([(7, y - 7), (11, y - 1), (9, y + 5)], 1.4), "gold", 1, "metal")
    hx, hy = 12.5 + b * 0.9, y - 5.4 - b * 0.4 + 0.7 * s.sin
    k = 1 + b * 0.05
    for dx in (-4.4, -0.6):
        c.put(c.poly((hx + dx - 2, hy - 2), (hx + dx - 4, hy - 9 * k), (hx + dx + 2.4, hy - 4)), fur, 1.4, bias=-0.5 if dx < -2 else 0.1)
    c.put(c.blob(hx, hy, 6 * k, 5.2 * k, 2.2), fur, 4, tex, seed=5)
    jaw = 1.2 + 0.9 * max(0, s.sin)
    c.put(c.poly((hx + 0.6, hy + 2.6), (hx + snout, hy + 4 + jaw), (hx + snout - 1.6, hy + 5.6 + jaw), (hx, hy + 5.4)), fur, 1.3, bias=-0.3)
    c.flat(c.poly((hx + 2, hy + 2), (hx + snout + 1, hy + 2), (hx + snout - 1, hy + 3.6 + jaw), (hx + 2, hy + 3)), "5a1024" if not fiery else "f0641e")
    c.put(c.poly((hx + 1, hy - 3), (hx + snout + 1.6, hy - 0.4), (hx + snout + 1.4, hy + 2), (hx + 1, hy + 2.4)), fur, 1.8, bias=0.5)
    for i in range(4):
        c.dot("f4ecc8", (hx + 3 + 2 * i, hy + 2))
    c.dot("f4ecc8", (hx + 4, hy + 3 + jaw), (hx + 6, hy + 3 + jaw))
    c.dot("180e1c", (hx + snout + 1, hy - 0.6), (hx + snout, hy - 0.6))
    c.eye(hx + 1, hy - 2, eye)
    if c.elite:
        c.put(c.poly((hx - 3, hy - 5), (hx + 3, hy - 4.6), (hx + 8, hy - 1.4), (hx + 3, hy - 2.2)), "gold", 1.4, "metal")
        horns(c, hx - 1.6, hy - 4, 2, "bone", 8, 3, 1.6)


def bat(c, s, fur="brownfur", skin="wine", eye="ffd23c", b=0.0, demon=False, tail=False):
    y, up = -21 - b + s.float * 1.4, s.flap
    for side in (-1, 1):  # Bony fingers with skin between.
        r = (side * 3, y - 1)
        wrist = (side * (11 + b), y - 9 - 5 * up - b * 0.4)
        ends = [(side * (23 + b * 1.4), y - 5 - 9 * up), (side * (20 + b), y + 5 - 5 * up), (side * (13 + b), y + 9 - 2 * up)]
        web = c.poly(r, wrist, ends[0], (side * (18 + b), y + 0.5 - 5 * up), ends[1], (side * (13.5 + b * 0.8), y + 3.6 - 3 * up), ends[2], (side * 7, y + 5))
        c.put(web, skin, 2.6, bias=-0.3)
        for e in ends:
            c.put(c.limb([wrist, e], 0.8, 0.5) & web, fur, 1, line=False, bias=0.6)
        c.put(c.limb([r, (side * (5 + b), y - 8 - 3 * up), wrist], 1.4, 1), fur, 1.2)
        c.put(c.limb([wrist, (wrist[0] + side * 1.4, wrist[1] - 4)], 0.9, 0.5), "bone", 1)
    if tail:
        c.put(c.limb([(0, y + 6), (-6, y + 14), (-9 + 2 * s.sin, y + 9)], 1.4, 0.6), fur, 1)
    for dx in (-2, 2.4):
        c.put(c.limb([(dx, y + 5), (dx + 0.6, y + 10 + 0.5 * s.sin)], 1, 0.5), "oldbone", 1)
    for side in (-1, 1):
        c.put(c.poly((side * 1.4 + 1, y - 4), (side * 6 + 1, y - 14 - b), (side * 6.4 + 1, y - 2)), fur, 1.6)
        c.put(c.poly((side * 2.6 + 1, y - 5), (side * 5.4 + 1, y - 11 - b), (side * 5.2 + 1, y - 4)), "sinew", 1, line=False)
    c.put(c.blob(0.6, y + 0.4, 6.4 + b * 0.5, 7 + b * 0.5, 2.2), fur, 5, "fur")
    c.put(c.poly((0, y), (7, y), (6, y + 5), (1, y + 5)), fur, 2, bias=0.5)
    c.flat(c.poly((0, y + 2), (7, y + 2), (5.4, y + 6), (1.4, y + 6)), "4a0c20")
    c.dot("f4ecc8", (1, y + 2), (1, y + 3), (5, y + 2), (5, y + 3), (3, y + 5))
    c.eye(-0.6, y - 1.6, eye)
    c.eye(5, y - 1.6, eye, w=1)
    if c.elite:
        horns(c, 1, y - 5, 3.4, "bone", 9, 4, 1.8)
        c.put(c.poly((-6, y + 4), (8, y + 4), (5, y + 9), (1, y + 11), (-3, y + 9)), "gold", 2, "metal")
        c.orb(1, y + 7, 1.6, ("6a0f2c", "ff5a5c", "ffffff"))


def drake(c, s, skin="redscale", web="wine", b=0.0, eye="ffd23c", breath=None, bones=False):
    """A small dragon that hangs in the air."""
    y, up = -19 - b * 0.8 + s.float, s.flap
    tone, tex = ("bone", "rough") if bones else (skin, "scale")
    def wing(side, x):
        wrist = (x - 5 * side - 2, y - 15 - b - 5 * up)
        ends = [(x - 17 - b, y - 13 - b - 10 * up) if side > 0 else (x + 14 + b, y - 17 - b - 8 * up), (x - 16 - b, y - 1 - 5 * up) if side > 0 else (x + 13, y - 7 - 5 * up), (x - 9, y + 4 - 2 * up) if side > 0 else (x + 7, y - 2 - 2 * up)]
        web_ = c.poly((x, y - 2), wrist, ends[0], ((ends[0][0] + ends[1][0]) / 2 + 3 * side, (ends[0][1] + ends[1][1]) / 2 + 1), ends[1], ((ends[1][0] + ends[2][0]) / 2 + 2 * side, (ends[1][1] + ends[2][1]) / 2 - 1), ends[2])
        if bones:
            web_ = c.ragged(web_, 7, 4, 1.6)
        c.put(web_, web, 2.6, bias=0.2 if side > 0 else -0.7)
        for e in ends:
            c.put(c.limb([wrist, e], 0.9, 0.5), tone, 1, line=False)
        c.put(c.limb([(x, y - 2), (x - side * 1, y - 10), wrist], 1.8, 1.1), tone, 1.4)
    wing(-1, 2)
    c.put(c.limb([(-4, y + 3), (-14 - b, y + 10), (-20 - b, y + 1 + 2.4 * s.sin)], 3.2 + b * 0.3, 0.8), tone, 2, tex)
    c.put(c.poly((-19 - b, y + 3 + 2 * s.sin), (-25 - b, y - 1 + 2.4 * s.sin), (-20 - b, y - 3 + 2.4 * s.sin)), web, 1)
    for x in (-3, 4):
        c.put(c.limb([(x, y + 5), (x + 2.6, y + 8), (x + 0.6, y + 12 + 0.6 * s.sin)], 2.2, 1.1), tone, 1.6, tex, bias=-0.3)
        c.dot("f4ecc8", (x + 1, y + 13), (x + 3, y + 12))
    c.put(c.blob(-1, y + 1, 7.4 + b * 0.8, 6.2 + b * 0.7, 2.2), tone if not bones else "oldbone", 5, tex)
    if bones:
        for i in range(4):
            c.tint(c.limb([(-6 + 3.4 * i, y - 3), (-6.6 + 3.4 * i, y + 6)], 0.8), "1c1220", 0.9)
        c.glow(-1, y + 2, "d79aff", 5, 0.55)
    else:
        c.put(c.blob(2.4, y + 3, 4.2 + b * 0.5, 4.4 + b * 0.5), "sand", 2.4, line=False)
        for i in range(3):
            c.tint(c.box(-1, y + 1 + 2 * i, 7, y + 1.7 + 2 * i), "6a3428", 0.5)
    hx, hy = 11 + b * 0.7, y - 9 - b * 0.4 + 0.6 * s.sin
    c.put(c.limb([(3, y - 2), (10, y - 1), (hx - 1, hy + 1)], 3.4 + b * 0.3, 2.6 + b * 0.2), tone, 2.4, tex)
    for i in range(3):
        q = (1 + 3 * i, y - 6.4 - 0.7 * i)
        c.put(c.poly((q[0] - 1.6, q[1] + 2), (q[0] - 3, q[1] - 3.6), (q[0] + 1.8, q[1] + 1)), "bone", 1)
    wing(1, -1)
    for dy in (0, 2.4):
        c.put(c.limb([(hx - 2, hy - 2 + dy), (hx - 6, hy - 4 + dy), (hx - 11, hy - 8 + 2 * dy)], 1.7, 0.5), "oldbone", 1, "rough")
    c.put(c.blob(hx, hy, 5.2 + b * 0.3, 4.4 + b * 0.3, 2.3), tone, 3.4, tex)
    c.put(c.poly((hx, hy + 3), (hx + 8.6, hy + 5.4), (hx + 6, hy + 7), (hx - 1, hy + 5)), tone, 1.2, bias=-0.3)
    c.put(c.poly((hx + 1, hy - 3.4), (hx + 10, hy - 0.6), (hx + 10.4, hy + 2), (hx + 1, hy + 2.6)), tone, 1.8, bias=0.6)
    for i in range(4):
        c.dot("f4ecc8", (hx + 3 + 2 * i, hy + 2.4))
    if breath:
        c.glow(hx + 6, hy + 4, breath[1], 4, 0.7)
        c.fire(hx + 11, hy + 5, 1.8, 5, s.p * 2, breath, lean=0.6)
    c.dot("180e1c", (hx + 9, hy - 0.6))
    c.eye(hx + 2, hy - 2, eye)
    if c.elite:
        c.put(c.poly((hx - 2, hy - 5), (hx + 4, hy - 4.6), (hx + 8, hy - 1.8), (hx + 2, hy - 2.4)), "gold", 1.4, "metal")
        c.put(c.blob(0.6, y + 0.6, 5.4, 4.6), "black", 2.4, "metal")
        c.orb(2, y + 0.6, 1.7, ("6a0f2c", "ff5a5c", "ffffff"))


def spider(c, s, body="chitin", mark="ember", eye="ff5a3c", b=0.0, hair="rough"):
    y = -9 - b * 0.7 + 0.6 * s.sin
    def legs(near):
        for i in range(4):
            x0 = 1 + 2.2 * i - 2
            reach = (-20, -9, 13, 22)[i] * (1 + b * 0.05) + (0 if near else 2)
            q = 2.4 * sin(s.p + i * 1.9 + (0 if near else pi))
            high = y - 11 - b * 0.6 + (2 if near else 0) - 2 * (i in (0, 3))
            foot = (reach + q, -0.8 - max(0, sin(s.p + i * 1.9 + (0 if near else pi) + 1.4)) * 2)
            knee = (reach * 0.66 + q * 0.4, high)
            c.put(c.limb([(x0, y), knee], 1.6 + b * 0.1, 1.3), body, 1.4, bias=0.2 if near else -1)
            c.put(c.limb([knee, foot], 1.35, 0.55), body, 1.2, bias=0.2 if near else -1)
            c.dot("e8b080" if near else "8a5a4a", (knee[0], knee[1]))
    legs(False)
    c.put(c.blob(-8 - b * 0.5, y - 4 - b * 0.3, 8.6 + b, 7.2 + b * 0.8, 2.1), body, 6, hair)
    ax, ay = -8 - b * 0.5, y - 4 - b * 0.3
    c.tint(c.poly((ax - 2.6, ay - 5), (ax + 2.4, ay - 5), (ax + 0.4, ay - 1), (ax + 3, ay + 3), (ax - 3, ay + 3), (ax - 0.6, ay - 1)), {"ember": "ff7a2a", "gore": "f02a48", "ice": "9be4ff"}[mark])
    legs(True)
    c.put(c.blob(5 + b * 0.4, y, 6 + b * 0.5, 5 + b * 0.4, 2.3), body, 4, hair, bias=0.2)
    hx = 7 + b * 0.5
    for dx in (0, 4):
        c.put(c.limb([(hx + dx, y + 3), (hx + dx + 1.6, y + 5.4), (hx + dx - 0.2, y + 8)], 1.4, 0.5), "oldbone", 1)
    for x_, y_ in ((-1, -2), (2, -3), (4, -2)):
        c.dot(eye, (hx + x_, y + y_))
    c.eye(hx + 0, y, eye, w=1)
    c.eye(hx + 3, y, eye, w=1)
    if c.elite:
        for i in range(4):
            q = (ax - 5 + 3.6 * i, ay - 6)
            c.put(c.limb([q, (q[0] - 2, q[1] - 7)], 1.5, 0.5), "gold", 1, "metal")
        skullface(c, ax, ay - 0.4, 4.6, eye)
        c.put(c.poly((hx - 5, y - 5), (hx + 4, y - 5), (hx + 6, y - 2), (hx - 3, y - 2.6)), "gold", 1.2, "metal")


def ooze(c, s, tone="ooze", b=0.0, relic="skull", glow="d8ff7a"):
    """Slime that carries what is left of the last adventurer."""
    sq = s.sin
    w, h = 12 + b + 0.9 * sq, 21 + b - 1.6 * sq
    m = c.blob(0, -h * 0.42, w, h * 0.62, 2.3) & (c.yy < 0) | c.blob(-w * 0.3, -h * 0.8, w * 0.42, h * 0.36) | c.poly((-w - 3, -0.2), (-w * 0.5, -5), (w * 0.6, -5), (w + 4, -0.2))
    c.put(m, tone, 6)
    for i in range(3):  # Drips.
        x = -w * 0.7 + w * 0.65 * i
        c.tint(c.limb([(x, -h * 0.5), (x, -h * 0.5 + 3 + 2 * sin(s.p + i))], 0.9), "0f2a2c", 0.4)
    for x, y, r in ((-w * 0.5, -h * 0.86, 1.6), (w * 0.72, -6, 1.2), (-w * 0.8, -4, 1.1)):
        c.tint(c.blob(x, y + sq, r), "ffffff", 0.5)
    if relic == "skull":
        skullface(c, 2.6, -h * 0.5 + 0.5 * sq, 5.6, glow)
        c.tint(c.blob(2.6, -h * 0.5 + 4, 6.6, 4), rgbof(tone), 0.3)
        c.put(c.limb([(-8, -3), (-3, -5 + sq * 0.3)], 1), "oldbone", 1, line=False)
        blade(c, (-7, -h * 0.6), radians(-38), 12, "steel", 1.5, "bronze")
        c.tint(c.blob(-6, -h * 0.55, 3.4), rgbof(tone), 0.6)
    elif relic == "ice":
        for dx, a, l in ((-7, -0.55, 11), (-2, -0.15, 15), (5, 0.4, 11), (9, 0.8, 7)):
            q = (dx, -h * 0.55)
            c.put(c.poly(turn(q, a - pi / 2, 2.6), turn(q, a, l), turn(q, a + pi / 2, 2.6)), "ice", 1.8, bias=0.4)
        c.put(c.blob(1, -h * 0.44, w * 0.8, h * 0.46), tone, 5, line=False)
        skullface(c, 3, -h * 0.42 + 0.5 * sq, 5.4, glow, "bone")
        c.tint(c.blob(3, -h * 0.42 + 4, 6.4, 4), rgbof(tone), 0.3)
    if c.elite:
        crownspikes(c, 2.6, -h * 0.5 - 5, 5.6, "gold", 5, 6)
        for side in (-1, 1):
            c.put(c.limb([(side * w * 0.8, -5), (side * (w + 6), -7), (side * (w + 5), -14 - sq)], 2.4, 1.1), tone, 2)
            c.put(c.blob(side * (w + 5), -15 - sq, 2.2), "bone", 1.4)


def rgbof(tone):
    from grim import TONES
    return tuple(int(v) for v in TONES[tone][3])


def worm(c, s, skin="sinew", plate="amber", b=0.0):
    """A carrion worm rearing out of the ground, all teeth."""
    for i in range(6):
        x = -15 + 4.4 * i
        c.put(c.blob(x, -4.6 - 1.9 * sin(s.p - i * 0.9) - 0.25 * i, 5 + 0.3 * i, 4.4 + 0.35 * i), plate if i % 2 else skin, 3, "rough")
        c.put(c.limb([(x, -8.4 - 1.9 * sin(s.p - i * 0.9) - 0.4 * i), (x - 2.4, -13 - 1.9 * sin(s.p - i * 0.9) - 0.5 * i)], 1.2, 0.5), "bone", 1)
        c.put(c.limb([(x, -2), (x + 1.4 * sin(s.p + i), -0.6)], 1, 0.5), "oldbone", 1)
    hx, hy = 11, -13 + s.sin
    c.put(c.limb([(7, -6), (6, -10), (hx, hy)], 6, 7), skin, 5, "rough")
    c.put(c.blob(hx + 2, hy, 6.8, 7.4), plate, 3, "rough")
    c.flat(c.blob(hx + 3, hy, 4.9, 5.6), "2a0818")
    c.flat(c.blob(hx + 3.6, hy + 0.4, 2, 2.6), "e0503c")
    for i in range(9):
        a = 2 * pi * i / 9 + 0.2 * s.sin
        q = (hx + 3 + 5 * cos(a), hy + 5.6 * sin(a))
        c.put(c.limb([q, (hx + 3 + 2.4 * cos(a), hy + 2.9 * sin(a))], 1, 0.5), "bone", 1, line=False)
    for dx, dy in ((-4, -5), (-5, -1), (-1, -8)):
        c.dot("ffd23c", (hx + dx, hy + dy))
        c.glow(hx + dx, hy + dy, "ffd23c", 2.4, 0.4)
    if c.elite:
        for i in range(5):
            a = radians(-110 + 38 * i)
            q = (hx + 1 + 6.4 * sin(a), hy - 6.4 * cos(a))
            c.put(c.limb([q, turn(q, a, 7)], 1.7, 0.5), "gold", 1, "metal")


def golem(c, s, rock="stone", tex="stone", glow="9be4ff", b=0.0, moss=None, fiery=False):
    """Boulders held together by a rune: huge arms, tiny head sunk between the shoulders."""
    lift = s.bob * 0.7
    y = -19 - b - lift
    for side in (-1, 1):
        st = s.cos * side * 2
        up = max(0, s.sin * -side) * 2
        c.put(c.poly((side * 5 - 4 + st * 0.3, -11), (side * 5 + 4 + st * 0.3, -11), (side * 6 + 5 + st, -up), (side * 6 - 4.6 + st, -up)), rock, 3, tex, bias=-0.4, seed=side + 3)
    def arm(side, near):
        k = 1.6 * s.sin * side
        sh, fist = (side * (12 + b), y - 3), (side * (17 + b) + (1 if near else 0), -7 + k)
        c.put(c.limb([sh, fist], 3.6 + b * 0.2, 4.4 + b * 0.2), rock, 3.4, tex, seed=5 * side)
        c.put(c.poly((fist[0] - 5, fist[1] - 2.6), (fist[0] + 4, fist[1] - 3.4), (fist[0] + 5.4, fist[1] + 3), (fist[0] + 1, fist[1] + 6), (fist[0] - 5, fist[1] + 5)), rock, 3.4, tex, bias=0.3, seed=7 * side)
        for i in range(3):
            c.tint(c.limb([(fist[0] - 2.6 + 2.6 * i, fist[1] + 2), (fist[0] - 2.6 + 2.6 * i, fist[1] + 5)], 0.5), "1c1420", 0.8)
    arm(-1, False)
    c.put(c.poly((-13 - b, y - 2), (-8, y - 9 - b * 0.4), (7, y - 9 - b * 0.4), (13 + b, y - 3), (9 + b, y + 8), (4, y + 12), (-5, y + 12), (-10 - b, y + 7)), rock, 6, tex, seed=1)
    c.glow(1, y + 2, glow, 6, 0.5)
    for p, q in (((1, y - 2), (1, y + 6)), ((-2, y + 0), (4, y + 4)), ((4, y + 0), (-2, y + 4))):
        c.flat(c.limb([p, q], 0.6), glow)
    c.dot("ffffff", (1, y + 2))
    hx, hy = 4 + b * 0.2, y - 10 - b * 0.4 + 0.4 * s.sin
    c.put(c.poly((hx - 6, hy + 5), (hx - 6, hy - 3), (hx - 2, hy - 6), (hx + 5, hy - 5), (hx + 7, hy), (hx + 6, hy + 5)), rock, 4, "rough", bias=0.3)
    c.flat(c.box(hx - 1, hy + 2.6, hx + 5, hy + 3.6), "1c1420")
    c.eye(hx - 1, hy - 1, glow, "ffffff")
    c.eye(hx + 4, hy - 1, glow, "ffffff")
    c.put(c.poly((hx - 5, hy - 2.6), (hx + 1.6, hy - 1.4), (hx + 7, hy - 2.8), (hx + 5, hy - 5), (hx - 3, hy - 5)), rock, 1.6)
    if moss:
        for x, w in ((-11 - b, 4), (9 + b, 4), (-3, 3)):
            c.put(c.ragged(c.blob(x, y - 6, w, 3), 2.4, int(x) + 40, 1.4), moss, 1.6, "fur")
    arm(1, True)
    if fiery:
        for x in (-10 - b, 11 + b):
            c.fire(x, y - 6, 3.4, 11, s.p + x, FIRE)
        c.fire(hx - 1, hy - 4, 3.6, 10, s.p, FIRE)
    if c.elite:
        for side in (-1, 1):
            for i in range(3):
                q = (side * (8 + 3.4 * i + b * 0.6), y - 8 + 2 * i)
                c.put(c.limb([q, turn(q, side * (0.2 + 0.35 * i), 9)], 2.2, 0.5), "gold", 1.4, "metal")
        crownspikes(c, hx, hy - 4.6, 5, "gold", 3, 6)


def flameskull(c, s, tones=FIRE, eye="ffd23c", b=0.0, tone="bone"):
    y = -17 + s.float
    c.fire(0, y + 7, 11 + b, 32 + b, s.p, tones, lean=-0.12)
    c.fire(-6, y + 5, 4, 15, s.p + 2, tones, lean=-0.4)
    skullface(c, 1, y, 8.4, eye, tone, jaw=1 + 0.9 * s.sin)
    c.tint(c.limb([(-3, y - 7), (-1, y - 4), (-3, y - 2)], 0.5), "3a2430", 0.9)
    for i in range(3):
        c.put(c.blob(-4 - 2.6 * i, y + 10 + 2.4 * i + 0.4 * s.sin, 1.9 - 0.3 * i), "oldbone", 1)
    if c.elite:
        horns(c, 0, y - 4, 7, "black", 12, 6, 2.6)
        c.put(c.poly((-5, y - 7), (8, y - 7), (5, y - 4), (1.6, y - 1.6), (-2, y - 4)), "gold", 1.6, "metal")


def imp(c, s, tones, skin):
    """A burning wretch that runs at you and bursts."""
    man(c, s, hd_demon(skin, "fff6b0" if tones is FIRE else "ffffff", "black"), skin, skin, skin, None, None, -0.6, "lava" if tones is FIRE else "rough")
    y = -16 - s.bob
    for x, k in ((-10, 9), (11, 7)):
        c.fire(x, y, 2.6, k, s.p + x, tones, lean=-0.2)
    c.fire(-8, -8, 2.6, 8, s.p, tones, lean=-0.3)
    c.fire(10, -9, 2.6, 8, s.p + 1, tones)


def corpse(c, s):
    """Swollen with fire that wants out."""
    man(c, s, hd_rotten, "rot", "rot", "leather", None, None, 3, belly=True)
    y = -14 - s.bob
    hot = 0.6 + 0.4 * max(0, sin(2 * s.p))
    for p, q, r in (((-4, y - 4), (0, y), (-1, y + 5)), ((0, y), (5, y - 2), (7, y + 2)), ((-1, y + 5), (3, y + 6), (5, y + 4))):
        c.tint(c.limb([p, q, r], 1.5), "a82a30", 0.8)
        c.tint(c.limb([p, q, r], 0.7), "ffb02a", hot)
    for x, dy, r in ((-6, 1, 1.7), (4, -5, 1.4), (7, 6, 1.4)):
        c.put(c.blob(x, y + dy, r + 0.3 * s.sin), "ember", 1.4)


def hd_rotten(c, s, x, y, k):
    c.put(c.blob(x, y, 7, 6.4, 2.4), "rot", 5, "rough")
    c.put(c.blob(x - 2, y - 4, 5.6, 3), "gore", 2, "rough", line=False)
    c.put(c.poly((x, y + 3), (x + 7, y + 3), (x + 5, y + 10 + s.sin), (x + 1, y + 10 + s.sin)), "rot", 1.6, bias=-0.3)
    c.flat(c.poly((x + 0.6, y + 2.6), (x + 7, y + 2.6), (x + 5, y + 7.6 + s.sin), (x + 1.8, y + 7.6 + s.sin)), "3a0a1a")
    c.dot("f4ecc8", (x + 1, y + 3), (x + 3, y + 3), (x + 6, y + 3), (x + 2, y + 7 + s.sin), (x + 4, y + 7 + s.sin))
    c.eye(x - 0.6, y - 1, "ffb02a")
    c.flat(c.blob(x + 5.6, y - 0.6, 1.7), "140a18")
    c.dot("ff5a3c", (x + 5, y - 1))
    if c.elite:
        horns(c, x, y - 4, 5.6, "oldbone", 9, 5, 2.2)


def beholder(c, s, skin="purple", iris="a02ae0", lids="night", b=0.0):
    y = -19 + s.float
    for i in range(5):
        a = radians(-74 + 34 * i) + 0.1 * sin(s.p + i)
        q = turn((-1, y), a, 9)
        e = turn((-1, y), a * 1.15, 17 + (i % 2) * 2)
        c.put(c.limb([q, turn(q, a + 0.5, 4), e], 1.7, 1.1), skin, 1.4)
        c.put(c.blob(*e, 2.3), "bone", 1.4)
        c.dot("d01c3c", (e[0] + 0.4, e[1]))
    for i in range(4):
        x = -6 + 3.4 * i
        c.put(c.limb([(x, y + 7), (x - 1, y + 12), (x - 2 + 2 * sin(s.p + i), y + 15 - abs(i - 1.5))], 1.4, 0.6), "gore", 1.2)
    c.put(c.blob(0, y, 11 + b, 10 + b), skin, 7, "rough")
    c.flat(c.blob(3.4, y - 1.6, 6.6, 5.4), "1c0c20")
    c.put(c.blob(3.6, y - 1.6, 5.8, 4.7), "bone", 3, line=False)
    c.flat(c.blob(5, y - 1.6, 3), iris)
    c.flat(c.blob(5, y - 1.6, 1.1, 2.6), "120a18")
    c.glow(5, y - 1.6, iris, 5, 0.25)
    c.dot("ffffff", (4, y - 3))
    c.tint(c.limb([(-1.6, y - 2), (1, y - 1)], 0.45), "c02038", 0.8)
    c.put(c.poly((-6, y - 7), (2, y - 9.6), (10, y - 6), (9.6, y - 3.6), (4, y - 5.6), (-3, y - 4.6)), skin, 1.8, bias=-0.3)  # Frowning lid.
    c.flat(c.poly((-2, y + 4.6), (8.6, y + 4), (6, y + 8), (0, y + 8)), "2a0818")
    for i in range(5):
        c.dot("f4ecc8", (-1 + 2 * i, y + 5), *(((0 + 2 * i, y + 7),) if i < 3 else ()))
    if c.elite:
        for a in (-1.9, -1.45, 1.45, 1.9):
            q = turn((0, y), a, 10)
            c.put(c.limb([q, turn(q, a, 8)], 2, 0.5), "gold", 1.2, "metal")
        c.put(c.poly((-8, y - 7), (0, y - 11), (9, y - 7.4), (9, y - 5.6), (0, y - 8.4), (-7, y - 5)), "gold", 1.2, "metal")


def naga(c, s, skin="scale", b=0.0):
    """A cobra-hooded warrior on a coiled tail."""
    c.put(c.limb([(-8, -4), (-20, -2), (-23, -10 + 1.6 * s.sin)], 3, 0.8), skin, 2, "scale")
    c.put(c.blob(-1, -3.8, 12, 3.8, 2.3), skin, 3, "scale")
    c.put(c.blob(0 + s.sin * 0.6, -8.4, 8.4, 3.6, 2.3), skin, 3, "scale")
    x, y = 1 + 0.9 * s.sin, -19
    c.put(c.limb([(0, -9), (-3, -14), (x, y)], 4.6, 5), skin, 4, "scale")
    c.put(c.limb([(1.4, -9), (-1, -14), (x + 1.6, y)], 2, 2.6), "sand", 2, line=False)
    c.put(c.limb([(x - 5, y), (x - 9, y + 4), (x - 8, y + 9 - s.sin)], 1.9, 1.6), skin, 1.6, "scale", bias=-0.4)
    shield(c, x - 9, y + 8 - s.sin, 5, "bronze" if not c.elite else "red", "gold")
    hy = y - 9
    c.put(c.poly((x - 3, hy - 6), (x - 11, hy + 1), (x - 8, hy + 8), (x, hy + 11), (x + 7, hy + 8), (x + 10, hy + 1), (x + 5, hy - 6)), skin, 3, "scale", bias=-0.5)
    c.put(c.poly((x - 3, hy + 1), (x + 5, hy + 1), (x + 3, hy + 9), (x - 1, hy + 9)), "sand", 2, line=False)
    c.put(c.poly((x - 5, hy - 5), (x + 2, hy - 8), (x + 9, hy - 3), (x + 12, hy + 1), (x + 9, hy + 3), (x - 3, hy + 3)), skin, 3, "scale", bias=0.4)
    c.dot("f4ecc8", (x + 6, hy + 3), (x + 6, hy + 4), (x + 9, hy + 3), (x + 9, hy + 4))
    if s.n % 4 < 2:
        c.flat(c.limb([(x + 11, hy + 2), (x + 15, hy + 3)], 0.5), "f02a48")
    c.eye(x + 3, hy - 3, "ffd23c")
    h = (x + 10, y + 6 + s.sin)
    blade(c, h, swing(s, 28), 17, "steel", 2.2, "gold", 2.6)
    c.put(c.limb([(x + 5, y), (x + 9, y + 2), h], 1.9, 1.6), skin, 1.6, "scale")
    c.put(c.blob(x + 4.6, y - 0.4, 3, 2.6), "bronze" if not c.elite else "gold", 1.8, "metal")
    c.put(c.blob(x - 5, y - 0.4, 3, 2.6), "bronze" if not c.elite else "gold", 1.8, "metal")
    if c.elite:
        crownspikes(c, x + 1, hy - 5.6, 5, "gold", 5, 7)


# ---------------------------------------------------------------- who is who
def with_shield(tone, trim, r=5.4, mark=None):
    return lambda c, s, h: shield(c, h[0], h[1] - 1, r, tone if not c.elite else "red", trim if not c.elite else "gold", mark)


FOES = {
    # Meadow: goblins and what follows their camp.
    "enemy0": lambda c, s: man(c, s, hd_goblin("helm"), "goblin", "leather", "goblin", lambda c, s, h: cleaver(c, h, swing(s)), with_shield("wood", "iron", 5.6, "a82a30")),
    "enemy1": lambda c, s: bat(c, s, "fur", "wine", "ffd23c", 0.4),
    "enemy2": lambda c, s: robe(c, s, hd_goblin("bone"), "moss", "bronze", "goblin", lambda c, s, h: staff(c, h, swing(s, 10, 4), s, GREEN, 17, "skull")),
    "slime": lambda c, s: ooze(c, s),
    "racoon": lambda c, s: wolf(c, s, "fur", 0.4, "ffb02a"),
    "shroom": lambda c, s: man(c, s, hd_goblin("hood"), "goblin", "rust", "leather", lambda c, s, h: bow(c, h, s)),
    "bear": lambda c, s: man(c, s, hd_orc(True, "orc", "ffb02a"), "orc", "hide", "orc", lambda c, s, h: club(c, h, swing(s, 26), 19, "wood", "bone", 3.4), None, 4.4, belly=True),
    # Graveyard.
    "enemy3": lambda c, s: man(c, s, hd_skeleton("helm"), "bone", "bone", "oldbone", lambda c, s, h: blade(c, h, swing(s, 34), 17, "steel", 1.9, "bronze"), with_shield("rust", "iron", 5.8), -0.2),
    "enemy4": lambda c, s: robe(c, s, hd_hood("night", "7ce8c8", None, 2), "night", "iron", "pale", lambda c, s, h: scythe(c, h, swing(s, 4, 5)), True),
    "enemy5": lambda c, s: man(c, s, hd_skeleton("hood"), "oldbone", "moss", "oldbone", lambda c, s, h: crossbow(c, (h[0], h[1] - 3), s), None, -0.3, cloak="moss"),
    "ghost": lambda c, s: robe(c, s, hd_hood("frost", "9be4ff", "pale"), "frost", "ice", "pale", None, True, BLUE),
    "mole": lambda c, s: man(c, s, hd_orc(False, "rot", "a8f56a"), "rot", "rot", "rust", lambda c, s, h: axe(c, h, swing(s, 16), 14, "rust"), None, 3.4, belly=True, tabard="gore"),
    "frostskull": lambda c, s: robe(c, s, hd_hood("purple", "d79aff", "bone", 1), "purple", "gold", "bone", lambda c, s, h: staff(c, h, swing(s, 8, 4), s, VIOLET), False, VIOLET),
    "nightowl": lambda c, s: man(c, s, hd_demon("stone", "ff8a2a", "stone"), "stone", "stone", "stone", None, None, 0.6, "stone", wings="iron", tail="stone"),
    # Ashes.
    "enemy6": lambda c, s: man(c, s, hd_orc(True, "demon", "ffd23c", True), "demon", "iron", "leather", lambda c, s, h: axe(c, h, swing(s, 18), 19, "steel", 1.0, c.elite), None, 1.8, plate="iron", tabard="wine"),
    "enemy7": lambda c, s: wolf(c, s, "lavarock", 0.8, "fff6b0", None, FIRE, None, "lava"),
    "enemy8": lambda c, s: robe(c, s, hd_demon("oldbone", "ff8a2a", "black", True), "wine", "gold", "demon", lambda c, s, h: staff(c, h, swing(s, 8, 4), s, FIRE, 17, "fire", "iron")),
    "ember": lambda c, s: imp(c, s, FIRE, "lavarock"),
    "cyclops": lambda c, s: golem(c, s, "lavarock", "lava", "ffc040", 0.6, fiery=True),
    "fireskull": lambda c, s: flameskull(c, s),
    "redeye": lambda c, s: drake(c, s, "redscale", "wine", 0, "ffd23c", FIRE),
    # Sands.
    "viper": lambda c, s: naga(c, s),
    "sandspider": lambda c, s: spider(c, s, "brownfur", "ember", "ffd23c", 0, "fur"),
    "fireowl": lambda c, s: robe(c, s, hd_jackal(), "sand", "gold", "black", lambda c, s, h: staff(c, h, swing(s, 8, 4), s, FIRE, 17, "fire", "gold")),
    "grub": lambda c, s: worm(c, s),
    "sandbat": lambda c, s: bat(c, s, "brownfur", "bronze", "ff5a3c", 0),
    "scarab": lambda c, s: man(c, s, hd_skeleton("hood", "ffb02a", "oldbone", "sand"), "oldbone", "sand", "sand", lambda c, s, h: bow(c, h, s, "bronze", "bone", "ffb02a"), None, 0, cloak="sand"),
    "trex": lambda c, s: man(c, s, hd_bull(), "brownfur", "brownfur", "brownfur", lambda c, s, h: axe(c, h, swing(s, 40), 17, "steel", 1.15, True), None, 4, "fur", plate="bronze", tabard="red"),
    "turtle": lambda c, s: golem(c, s, "sandstone", "stone", "5ee0d0", 1),
    # Ice.
    "iceslime": lambda c, s: ooze(c, s, "bluescale", 0, "ice", "9be4ff"),
    "icebat": lambda c, s: bat(c, s, "frost", "indigo", "9be4ff", 0),
    "axolotl": lambda c, s: robe(c, s, hd_hood("indigo", "9be4ff", "pale", 3), "indigo", "steel", "pale", lambda c, s, h: staff(c, h, swing(s, 8, 4), s, BLUE, 18, "claw", "ice"), False, BLUE),
    "icelizard": lambda c, s: man(c, s, hd_lizard("bluescale", "ffd23c", "ice"), "bluescale", "steel", "bluescale", lambda c, s, h: blade(c, h, swing(s, 30), 18, "ice", 2.2, "steel"), None, 0.6, "scale", tail="bluescale"),
    "iceflame": lambda c, s: imp(c, s, BLUE, "bluescale"),
    "iceshroom": lambda c, s: man(c, s, hd_skeleton("helm", "9be4ff", "pale"), "pale", "frost", "indigo", lambda c, s, h: bow(c, h, s, "ice", "ice", "9be4ff"), None, 0, cloak="indigo"),
    "yak": lambda c, s: man(c, s, hd_troll(), "whitefur", "whitefur", "whitefur", lambda c, s, h: club(c, h, swing(s, 26), 18, "frost", "ice", 3.4), None, 4.4, "fur"),
    # Under the eclipse.
    "rat": lambda c, s: wolf(c, s, "brownfur", -1.4, "ff3c4a", None, None, "rat", "fur", 7),
    "brute": lambda c, s: man(c, s, hd_visor(), "black", "black", "black", lambda c, s, h: blade(c, h, swing(s, 24), 25, "steel", 3, "gold"), with_shield("purple", "iron", 7.6), 2.8, "metal", cloak="purple", plate="black", tabard="purple"),
    "paleeye": beholder,
    "redspider": lambda c, s: spider(c, s, "chitin", "gore", "ff3c4a", 0.4),
    "heart": corpse,
    "octopus": lambda c, s: robe(c, s, hd_tentacles("teal"), "night", "gold", "teal", lambda c, s, h: staff(c, h, swing(s, 8, 4), s, VIOLET), False, VIOLET),
    "greytrex": lambda c, s: drake(c, s, "bone", "purple", 3, "d79aff", VIOLET, True),
}


def frames(key, elite=False):
    out = []
    for n in range(8):
        c = Canvas(ELITE if elite else 1.0, elite)
        FOES[key](c, Step(n))
        out.append(c)
    return out


def book():
    out = {}
    for key in FOES:
        out[key] = strip(frames(key))
        out[key + "x"] = strip(frames(key, True))
    return out


def preview(file, keys, zoom=3, cols=6):
    cell = (92, 80)
    page = Image.new("RGBA", (cols * cell[0], -(-len(keys) // cols) * cell[1]), "#5d7a4c")
    for i, key in enumerate(keys):
        elite = key not in FOES
        c = Canvas(ELITE if elite else 1.0, elite)
        FOES[key[:-1] if elite else key](c, Step(1))
        im = c.image()
        x, y = i % cols * cell[0] + cell[0] // 2 - c.mid, i // cols * cell[1] + cell[1] - 5 - c.ground
        layer = Image.new("RGBA", page.size)
        layer.paste(im, (x, y))
        page.alpha_composite(layer)
    page.resize((page.width * zoom, page.height * zoom), 0).save(file)


if __name__ == "__main__":
    if "--preview" in sys.argv:
        at = sys.argv.index("--preview")
        preview(sys.argv[at + 1], sys.argv[at + 2 :] or list(FOES))
    else:
        sheets = book()
        for key, im in sheets.items():
            im.save(OUT / f"{key}.png", optimize=True)
        index = json.loads((OUT / "frames.json").read_text())
        (OUT / "frames.json").write_text(json.dumps({**index, **{k: 8 for k in sheets}}, indent=1) + "\n")
