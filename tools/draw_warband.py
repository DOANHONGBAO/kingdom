"""Draw the soldiers and the twelve chiefs in the grim style, eight looping frames each.

Run without arguments to write assets_custom/cast, or with --preview FILE [KEY...]. A sheet named
KEY + "c" is the pose of a chief while he calls an attack.
"""

import json
import sys
from math import radians

from PIL import Image

from draw_monsters import BLUE, FIRE, GREEN, OUT, Step, VIOLET, bow, blade, club, golem, horns, man, ooze, rgbof, shield, skullface, staff
from grim import Canvas, cos, pi, sin, strip, turn


# ---------------------------------------------------------------- soldiers
def hd_human(kind, royal):
    metal, trim = ("gold", "red") if royal else ("steel", "bronze")

    def face(c, x, y):
        c.put(c.blob(x + 1, y + 0.6, 5.8, 5.6, 2.4), "flesh", 4, bias=0.8)
        c.flat(c.box(x + 1, y - 1, x + 6.8, y + 0.8), "4a2430")  # The brow keeps the eyes in shade.
        c.dot("f4fafa", (x + 1, y), (x + 5, y))
        c.dot("2c4a9a", (x + 2, y), (x + 6, y))
        c.dot("7a4034", (x + 3, y + 3), (x + 4, y + 3), (x + 5, y + 3))

    def head(c, s, x, y, k):
        if kind == 3:
            face(c, x, y)
            hood = "teal" if not royal else "wine"
            c.put(c.blob(x - 0.8, y - 0.8, 7.6, 7.6, 2.2) & ~c.blob(x + 3.4, y + 1.6, 5.6, 5.4, 2.3), hood, 3, "cloth")
            c.put(c.poly((x - 5, y - 6), (x - 10, y - 5 + s.flap), (x - 5, y + 1)), hood, 1.5, "cloth")
            if royal:
                c.put(c.poly((x - 9, y - 4), (x - 3, y - 6), (x + 5, y - 6), (x + 11, y - 3), (x + 5, y - 3.6), (x - 3, y - 3.6)), "black", 1.6, "cloth")
                c.put(c.blob(x + 0.6, y - 7, 5, 3.4), "black", 2.4, "cloth")
                c.put(c.box(x - 4, y - 6, x + 6, y - 5), "gold", 1)
                c.put(c.limb([(x - 1, y - 7), (x - 7, y - 14), (x - 13, y - 8 + s.sin)], 1.8, 0.6), "red", 1.4, "fur")
            else:
                c.put(c.limb([(x - 2, y - 7), (x - 6, y - 12), (x - 9, y - 9 + s.sin)], 1.1, 0.5), "gold", 1)
        elif kind == 4:
            face(c, x, y)
            c.put(c.poly((x + 0.4, y + 2.2), (x + 7, y + 2.2), (x + 5, y + 8), (x + 1.4, y + 7)), "rust", 2, "fur")  # Beard.
            c.put(c.blob(x, y - 2, 6.6, 6.2, 2.4) & (c.yy < y - 1.4), metal if royal else "iron", 4, "metal")
            c.put(c.poly((x - 9.4, y - 0.6), (x - 6, y - 3), (x + 7, y - 3), (x + 10, y - 0.6)), metal if royal else "iron", 1.4, "metal")
            if royal:
                c.put(c.limb([(x, y - 8), (x - 7, y - 13), (x - 11, y - 5 + s.sin)], 2, 0.7), "red", 1.5, "fur")
            c.put(c.box(x - 1, y - 9.4, x + 1.4, y - 2.6), trim, 1)
        else:
            c.put(c.limb([(x - 0.6, y - 7), (x - 8, y - 13), (x - 12, y - 4 + s.sin)], 2.2, 0.8), "red" if royal else "ice", 1.6, "fur")
            c.put(c.blob(x, y - 0.4, 7, 7.4, 2.8), metal, 5, "metal")
            c.put(c.poly((x - 1, y - 2), (x + 8, y - 2), (x + 7.4, y + 4.6), (x + 3.4, y + 7.6), (x - 1, y + 5)), metal, 2.2, "metal", bias=0.4)
            c.flat(c.box(x, y - 2, x + 7.6, y - 0.4), "120a18")
            c.dot("9be4ff" if not royal else "fff6b0", (x + 1, y - 2), (x + 2, y - 2), (x + 5, y - 2), (x + 6, y - 2))
            c.dot("120a18", (x + 3, y + 2), (x + 5, y + 2), (x + 3, y + 4), (x + 5, y + 4))
            c.put(c.box(x + 2.8, y - 7, x + 4.2, y - 2.4), trim, 1)
            if royal:
                for side in (-1, 1):
                    for i in range(3):
                        c.put(c.limb([(x + side * 6, y - 3 + i), (x + side * (11 - i), y - 10 + 3 * i)], 1.2, 0.5), "bone", 1)
    return head


def cannon(c, h, s, royal):
    x, y = h[0] - 1, h[1] - 2.6
    if not royal:
        c.put(c.limb([(x - 7, y + 1), (x - 2, y)], 1.5), "wood", 1.4)
        c.put(c.poly((x - 3, y - 2.6), (x + 8, y - 3.2), (x + 8, y + 3), (x - 3, y + 2.6)), "iron", 2.4, "metal")
        for k in (-2, 3):
            c.put(c.box(x + k, y - 3.4, x + k + 1.4, y + 3.2), "bronze", 1)
        c.put(c.poly((x + 7, y - 4), (x + 10, y - 4.4), (x + 10, y + 4), (x + 7, y + 3.6)), "bronze", 1.6, "metal")
        c.flat(c.box(x + 9, y - 2.4, x + 10, y + 2), "f0641e")
        return
    c.put(c.poly((x - 5, y - 3.4), (x + 7, y - 3.6), (x + 7, y + 3.4), (x - 5, y + 3)), "gold", 2.8, "scale")  # A bronze dragon with fire in its throat.
    for dy in (-3, -1):
        c.put(c.limb([(x + 6, y + dy - 0.6), (x - 1, y + dy - 5)], 1.4, 0.5), "bone", 1)
    c.put(c.poly((x + 5, y + 2), (x + 13, y + 4), (x + 11, y + 6), (x + 4, y + 5)), "gold", 1.2)
    c.fire(x + 11, y + 4, 2, 5, s.p * 2, FIRE, lean=0.4)
    c.put(c.poly((x + 4, y - 5), (x + 14, y - 2.4), (x + 14, y + 0.6), (x + 4, y + 1.6)), "gold", 2, "metal", bias=0.4)
    c.dot("f4ecc8", (x + 8, y + 1), (x + 10, y + 1), (x + 12, y + 1))
    c.eye(x + 7, y - 3, "ff5a3c", w=1)


def heavybow(c, h, s):
    x, y = h
    c.put(c.limb([(x - 8, y + 0.6), (x + 7, y - 0.6)], 1.8), "wine", 1.6)
    c.put(c.limb([(x + 4, y - 10), (x + 11, y - 0.8), (x + 4, y + 9)], 1.4), "gold", 1, "metal")
    c.flat(c.limb([(x + 4, y - 9), (x - 2, y - 1), (x + 4, y + 8)], 0.5), "f4ecc8")
    for d in (-2.4, 0.4):
        c.put(c.limb([(x - 1, y + d), (x + 13, y + d)], 0.5), "steel", 1)


def tower(c, x, y, royal):
    metal, field = ("gold", "red") if royal else ("steel", "indigo")
    k = 1.15 if royal else 1
    c.put(c.poly((x - 5.4 * k, y - 7 * k), (x + 5 * k, y - 7 * k), (x + 5 * k, y + 3 * k), (x, y + 8.4 * k), (x - 5.4 * k, y + 3 * k)), metal, 2, "metal")
    c.put(c.poly((x - 3.8 * k, y - 5.4 * k), (x + 3.4 * k, y - 5.4 * k), (x + 3.4 * k, y + 2.4 * k), (x, y + 6 * k), (x - 3.8 * k, y + 2.4 * k)), field, 3, line=False)
    c.put(c.box(x - 0.9, y - 4.4, x + 0.6, y + 4), "gold", 1, line=False)
    c.put(c.box(x - 3, y - 2, x + 2.6, y - 0.6), "gold", 1, line=False)


def soldier(kind, royal):
    cape = "red" if royal else {3: "teal", 4: None, 5: "indigo"}[kind]
    if kind == 3:
        w = (lambda c, s, h: heavybow(c, (h[0], h[1] - 3), s)) if royal else (lambda c, s, h: bow(c, h, s, "wood", "bone"))
        return lambda c, s: man(c, s, hd_human(3, royal), "leather", "wine" if royal else "teal", "leather", w, None, -0.7, cloak=cape, plate="gold" if royal else None)
    if kind == 4:
        return lambda c, s: man(c, s, hd_human(4, royal), "leather", "iron" if not royal else "black", "leather", lambda c, s, h: cannon(c, h, s, royal), None, -0.1, cloak=cape, plate="gold" if royal else "iron", tabard="red" if royal else "indigo")
    return lambda c, s: man(c, s, hd_human(5, royal), "steel" if not royal else "gold", "steel" if not royal else "gold", "iron", lambda c, s, h: blade(c, h, radians(32 + 9 * s.sin), 16, "steel", 2, "gold"),
                            lambda c, s, h: tower(c, h[0], h[1] - 2, royal), -0.2, "metal", cloak=cape, plate="steel" if not royal else "gold", tabard="indigo" if not royal else "red")


SOLDIERS = {f"{name}{k}": soldier(k, name == "evo") for name in ("ally", "evo") for k in (3, 4, 5)}


# ---------------------------------------------------------------- chiefs
def toad(c, s):
    """A horned swamp toad that has eaten a village."""
    sq, up = s.sin, 2.4 if c.cast else 0
    for side in (-1, 1):
        c.put(c.blob(side * 15, -6, 7.4, 6.4), "scale", 4, "rough", bias=-0.5)
        c.put(c.poly((side * 12, -4), (side * 24, -2.6), (side * 25, 0), (side * 11, 0)), "scale", 1.6)
        for k in (18, 21, 24):
            c.dot("f4ecc8", (side * k, -1))
    c.put(c.blob(0, -13 - 0.4 * sq, 18, 13 + 0.6 * sq, 2.4), "scale", 7, "rough")
    c.put(c.blob(2, -6, 13, 6.4 + 0.6 * sq, 2.3), "sand", 4, "rough", line=False)
    for x, y, r in ((-13, -17, 1.9), (-9, -21, 1.5), (-15, -11, 1.5), (15, -15, 1.6), (-4, -24, 1.4), (10, -23, 1.4)):
        c.put(c.blob(x, y, r), "goblin", 1.4, bias=0.8)
    for side, x in ((-1, -7), (1, 9)):
        c.put(c.limb([(x + side * 2, -26), (x + side * 9, -29), (x + side * 7, -38)], 2.6, 0.5), "oldbone", 1.8, "rough")
        c.put(c.blob(x, -24, 5.4, 4.8), "scale", 3, "rough", bias=0.3)
        c.eye(x - 1, -25, "ffb02a", w=3, halo=4)
        c.put(c.poly((x - 5, -26.6 if side > 0 else -28.4), (x + 5, -28.4 if side > 0 else -26.6), (x + 4, -30), (x - 4, -30)), "scale", 1.6)
    c.flat(c.poly((-13, -17), (2, -15.4), (17, -17), (14, -9 + up), (2, -7 + up), (-10, -9 + up)), "300816")
    c.put(c.limb([(-3, -9 + up), (4, -11 + up), (9, -9 + up)], 2, 1.4), "gore", 1.6, line=False)
    for i in range(8):
        x = -11 + 3.6 * i
        c.put(c.poly((x, -17.4), (x + 2.8, -17.2), (x + 1.3, -12.6 - (i % 2))), "bone", 1, line=False)
        if 0 < i < 7:
            c.put(c.poly((x, -8.6 + up), (x + 2.4, -8.4 + up), (x + 1.1, -11.6 + up)), "bone", 1, line=False)
    if c.cast:
        c.glow(2, -11, "a8f56a", 9, 0.6)
        c.orb(3, -12, 3.4, GREEN[:1] + GREEN[2:])
    for i in range(5):  # Trophies on a rope.
        x = -11 + 5.6 * i
        skullface(c, x, -2.4 - (0.7 if i % 2 else 0), 2.6, small=True, tone="oldbone")


def treant(c, s):
    """Living bamboo, hollow and hungry, with too many arms."""
    for i in range(9):
        a = radians(-78 + 19 * i) + 0.07 * sin(s.p + i)
        q = (0, -31)
        c.put(c.poly(turn(q, a + 1.5, 1.8), turn(q, a + 0.1, 15 + 3 * (i % 2)), turn(q, a - 1.5, 1.8)), "moss" if i % 2 else "goblin", 1.4)
    for i in range(3):
        for side in (-1, 1):
            up = (7 if c.cast else 0) + 1.8 * sin(s.p + i * 1.7 + side)
            a, e = (side * 5, -24 + 5.4 * i), (side * (18 + 3 * (i == 1)), -28 + 9.4 * i - up)
            c.put(c.limb([a, (side * 13, -29 + 6 * i - up * 0.4), e], 1.9, 1.2), "goblin", 1.4, bias=-0.4 if i == 0 else 0)
            for k in (-0.7, -0.1, 0.5):
                c.put(c.limb([e, turn(e, side * (1.4 + k), 6)], 0.9, 0.5), "bone", 1)
    for x, y0, y1, w in ((-6, -21, 0, 2.8), (6, -23, 0, 2.8), (0, -33, -4, 5.6)):
        c.put(c.poly((x - w, y0), (x + w, y0), (x + w * 1.15, y1), (x - w * 1.15, y1)), "goblin", 3, "cloth", bias=-0.3 if x else 0.2)
        y = y1 - 5
        while y > y0 + 2:
            c.put(c.box(x - w - 0.7, y, x + w + 0.7, y + 1.4), "moss", 1)
            y -= 7
    for i in range(6):
        c.put(c.limb([(-10 + 4 * i, -1), (-13 + 5.2 * i, 0.6)], 1.3, 0.6), "wood", 1)
    c.flat(c.poly((-4.4, -29), (-0.6, -26.6), (-1.4, -24), (-4.4, -25)), "140a18")  # A face cut into the stalk.
    c.flat(c.poly((5.6, -29), (1.8, -26.6), (2.4, -24), (5.4, -25)), "140a18")
    for x in (-3, 3):
        c.glow(x, -27, "ffb02a", 3.4, 0.35)
        c.bar("ffd23c", x, -27, 2, 1)
    c.flat(c.poly((-5, -21), (0.6, -19), (6, -21), (5, -13), (0.6, -11 + (2 if c.cast else 0)), (-4, -13)), "2a0818")
    c.glow(0.6, -15, "ffb02a", 5 if c.cast else 3, 0.6)
    for i in range(4):
        c.put(c.poly((-4 + 2.4 * i, -20.6), (-2 + 2.4 * i, -20), (-3 + 2.4 * i, -16.6)), "bone", 1, line=False)
        c.put(c.poly((-3 + 2 * i, -12.4), (-1.4 + 2 * i, -12.4), (-2.2 + 2 * i, -15)), "bone", 1, line=False)
    c.put(c.limb([(-7, -9), (0, -7), (7, -9)], 1), "wine", 1)


def spirit(c, s):
    """The lantern of the marsh: a crowned skull inside a green blaze, chained hands circling."""
    y = -29 + s.float
    tall = 5 if c.cast else 0
    c.fire(0, y + 17, 15, 40 + tall, s.p, GREEN, (10, 42, 40))
    for x, wide, high in ((-10, 5, 30), (9, 5, 34), (-3, 7, 45)):
        c.fire(x, y + 9, wide, high + tall, s.p + x, GREEN, (10, 42, 40), lean=-0.04 * x)
    for side in (-1, 1):
        c.fire(side * 9, y + 14, 5, 22, s.p + side, GREEN, (10, 42, 40), lean=-0.1 * side)
    c.put(c.ragged(c.poly((-11, y + 5), (12, y + 5), (9, y + 21), (-9, y + 21)), 9, 6), "teal", 4, "cloth", bias=-0.4)
    for i in range(3):
        c.put(c.limb([(-7 + i, y + 9 + 3.4 * i), (0.6, y + 7.4 + 3.4 * i), (8 - i, y + 9 + 3.4 * i)], 1), "bone", 1)
    skullface(c, 0.6, y - 3, 10, "a8f56a", jaw=3 if c.cast else 1 + 0.6 * s.sin)
    horns(c, 0.6, y - 8, 8, "oldbone", 13, 7, 2.8)
    c.put(c.poly((-6, y - 11), (8, y - 11), (4, y - 7), (1, y - 4), (-3, y - 7)), "gold", 1.8, "metal")
    for side in (-1, 1):
        h = (side * 19, y + (-9 if c.cast else 4) + 2 * s.sin * side)
        for k in range(4):
            c.put(c.blob(side * (11 + 2 * k), y + 7 + (h[1] - y - 7) * k / 4, 1.3), "iron", 1)
        c.put(c.blob(*h, 3), "bone", 1.8)
        for k in (-0.9, -0.3, 0.3, 0.9):
            c.put(c.limb([h, turn(h, k + side * 0.4, 7)], 1, 0.5), "bone", 1)
        if c.cast:
            c.fire(h[0], h[1] - 5, 3, 9, s.p, GREEN, (10, 42, 40))


def firelord(c, s):
    """Molten rock from the waist up, a storm of fire below."""
    y = -29 + 0.6 * s.float
    c.fire(0, y + 22, 15, 26, s.p, FIRE)
    for side in (-1, 1):
        c.fire(side * 12, y + 21, 5, 15, s.p + side, FIRE)
        c.fire(side * 11, y - 2, 4.4, 17 + (6 if c.cast else 0), s.p + 2 * side, FIRE, lean=-0.1)
    def arm(side):
        h = (side * 19, y + (-10 if c.cast else 9) + 1.6 * s.sin * side)
        c.put(c.limb([(side * 11, y), (side * 19, y + 2), h], 3.8, 4.6), "lavarock", 3.4, "lava", seed=3 * side)
        for k in (-0.8, -0.1, 0.6):
            c.put(c.limb([h, turn(h, (0 if c.cast else pi) + k, 7)], 1.7, 0.6), "black", 1.4)
        if c.cast:
            c.fire(h[0], h[1] - 4, 4, 13, s.p, FIRE)
    arm(-1)
    c.put(c.poly((-14, y - 3), (-8, y - 8), (8, y - 8), (14, y - 3), (8, y + 10), (3, y + 17), (-3, y + 17), (-8, y + 10)), "lavarock", 6, "lava", seed=4)
    c.glow(0.5, y + 2, "ffc040", 7, 0.7)
    arm(1)
    hx, hy = 2, y - 12
    for x, high in ((-6, 15), (5, 17), (-1, 24)):
        c.fire(hx + x, hy, 5.4, high, s.p + x, FIRE, lean=0.03 * x)
    horns(c, hx, hy - 2, 6.6, "black", 13, 7, 3)
    c.put(c.poly((hx - 7, hy - 5), (hx + 7, hy - 5), (hx + 8, hy + 2), (hx + 4, hy + 8), (hx - 3, hy + 8), (hx - 7, hy + 2)), "lavarock", 4, "rough")
    c.flat(c.poly((hx - 2, hy + 3), (hx + 7, hy + 3), (hx + 4, hy + (8 if c.cast else 6)), (hx, hy + (8 if c.cast else 6))), "ffc040")
    for i in range(4):
        c.dot("4a1420", (hx - 1 + 2 * i, hy + 3), (hx + 2 * i, hy + 5))
    c.eye(hx - 2, hy - 1, "ffe27a", "ffffff", halo=4)
    c.eye(hx + 4, hy - 1, "ffe27a", "ffffff", halo=4)
    c.put(c.poly((hx - 6, hy - 4), (hx + 1.4, hy - 1.4), (hx + 8, hy - 4), (hx + 5, hy - 6), (hx - 4, hy - 6)), "black", 1.6)


def hd_kabuto(lacquer, gold, eye):
    def head(c, s, x, y, k):
        for side in (-1, 1):  # Neck guard of laced plates.
            for i in range(3):
                c.put(c.poly((x + side * 4, y - 2 + 2.6 * i), (x + side * (10 + 1.3 * i), y - 1 + 3 * i), (x + side * (10.6 + 1.3 * i), y + 2 + 3 * i), (x + side * 4, y + 1 + 2.6 * i)), lacquer, 1.4, bias=-0.3)
        c.put(c.blob(x + 0.6, y + 1, 7, 6.8, 2.6), "black", 4)
        c.put(c.poly((x - 3, y + 2), (x + 8, y + 2), (x + 6.4, y + 8), (x + 2.6, y + 9.4), (x - 1, y + 8)), "gore" if lacquer == "red" else "iron", 2, "metal")  # Snarling mask.
        c.flat(c.box(x - 1.4, y + 4.4, x + 6.8, y + 6.4), "140a18")
        for i in range(4):
            c.dot("f4ecc8", (x - 1 + 2 * i, y + 4), (x + 2 * i, y + 6))
        c.put(c.limb([(x - 2, y + 3), (x - 5, y + 5)], 0.8, 0.5), "whitefur", 1)
        c.eye(x - 1.4, y, eye, halo=4)
        c.eye(x + 5, y, eye, halo=4)
        c.put(c.poly((x - 9, y - 1), (x - 7.6, y - 7), (x - 2, y - 11), (x + 3, y - 11), (x + 8, y - 7), (x + 10, y - 1), (x + 5, y - 2.4), (x - 4, y - 2.4)), lacquer, 4, "metal")
        for dx in (-4, 0, 4):
            c.tint(c.limb([(x + 0.6, y - 11), (x + 0.6 + dx * 1.4, y - 3)], 0.4), "140a18", 0.5)
        for side in (-1, 1):
            c.put(c.limb([(x + 1 + side, y - 5), (x + 1 + side * 13, y - 8), (x + 1 + side * 9.6, y - 21)], 2.1, 0.5), gold, 1.4, "metal")
        c.put(c.blob(x + 1, y - 5.4, 2.6), gold, 1.4, "metal")
        c.dot("140a18", (x + 0, y - 6), (x + 2, y - 6))
    return head


def samurai(lacquer, dark, gold, eye, steel):
    def draw(c, s):
        act = getattr(c, "act", None)
        a = act.cut if act else radians(12 if c.cast else 34 + 7 * s.sin)
        c.put(c.limb([(-9, -22), (-13, -44)], 0.9), "wood", 1)  # War banner.
        c.put(c.ragged(c.poly((-24 - s.sin, -44), (-12, -45), (-11, -28), (-23 - 1.6 * s.sin, -26)), 3, 4), dark, 2.4, "cloth")
        c.tint(c.blob(-17.6, -37, 3), rgbof(gold))
        blade(c, (-10, -8), radians(-118), 17, "black", 1.2, gold)

        def armed(c, s, h):
            blade(c, h, a, 30, steel, 1.9, gold, 2)
            if c.cast:
                c.glow(*turn(h, a, 20), eye, 7, 0.4)
        man(c, s, hd_kabuto(lacquer, gold, eye), "black", lacquer, "black", armed, None, 3, "metal", cloak=dark, tabard=dark)
        y = -14 - 4 - s.bob
        for i in range(4):  # Laced breastplate.
            c.put(c.box(-6 + 0.5 * i, y - 1 + 2.6 * i, 5.4 - 0.5 * i, y + 1 + 2.6 * i), lacquer, 1, "metal", bias=0.5 - 0.3 * i)
            c.tint(c.box(-6 + 0.5 * i, y + 0.6 + 2.6 * i, 5.4 - 0.5 * i, y + 1.2 + 2.6 * i), rgbof(gold), 0.8)
        for side in (-1, 1):  # Great shoulder plates.
            for i in range(3):
                c.put(c.poly((side * 7, y - 3 + 3 * i), (side * (15 + i), y - 2 + 3.2 * i), (side * (15.6 + i), y + 1.4 + 3.2 * i), (side * 7.4, y + 0.4 + 3 * i)), lacquer, 1.4, "metal")
                c.tint(c.limb([(side * 8, y + 0.4 + 3 * i), (side * (15 + i), y + 1.2 + 3.2 * i)], 0.5), rgbof(gold), 0.7)
    return draw


def hd_tengu(skin, eye):
    def head(c, s, x, y, k):
        c.put(c.poly((x - 5, y - 7), (x - 13, y - 3 + s.flap), (x - 15, y + 9), (x - 9, y + 7), (x - 7, y + 12), (x - 2, y + 6)), "whitefur", 3, "fur")
        c.put(c.blob(x, y, 7.4, 7.2, 2.6), skin, 5, bias=0.3)
        c.put(c.poly((x - 1, y + 5), (x + 7, y + 5), (x + 4, y + 13 + s.sin), (x + 1, y + 11)), "whitefur", 2, "fur")
        c.flat(c.box(x + 0, y + 3.6, x + 7, y + 5.4), "2a0818")
        c.dot("f4ecc8", (x + 0, y + 3), (x + 2, y + 5), (x + 4, y + 5), (x + 6, y + 3))
        c.eye(x - 1, y - 1, eye, halo=4)
        c.eye(x + 5, y - 1, eye, halo=4)
        c.put(c.limb([(x + 4, y + 1), (x + 17, y - 1.6)], 1.9, 1.2), skin, 1.6, bias=0.8)
        for p, q in (((x - 4, y - 5), (x + 2, y - 2)), ((x + 9, y - 6), (x + 5, y - 2))):
            c.put(c.limb([p, q], 1.5, 0.8), "whitefur", 1.2)
        c.put(c.poly((x - 1, y - 7), (x, y - 12), (x + 6, y - 12), (x + 7, y - 7)), "black", 1.8)
        c.put(c.limb([(x - 6, y - 5), (x + 8, y - 6.4)], 0.7), "gold", 1)
    return head


def tengu(skin, robe, wing, eye, power):
    def draw(c, s):
        act = getattr(c, "act", None)
        up = act.wing if act else (0.24 if c.cast else 0) + 0.15 * s.flap
        rod = act.cut if act else radians(20 + 4 * s.sin)
        for side in (-1, 1):  # Arm of the wing, then long, middle and short feathers.
            r = (side * 4, -21)
            wrist = turn(r, side * (0.75 - up), 17)
            rows = ((23, 4.2, wing, -0.5, 7), (15, 3.8, "black" if wing != "black" else "iron", 0, 6), (8, 3, wing, 0.7, 6))
            for reach, wide, tone, bias, n in rows:
                for i in range(n):
                    k = i / (n - 1)
                    q = (wrist[0] + (r[0] - wrist[0]) * k, wrist[1] + (r[1] + 3 - wrist[1]) * k)
                    a = side * (0.62 + 1.75 * k ** 0.8 - up * (1 - 0.5 * k))
                    long = reach * (1 - 0.3 * k)
                    n1 = a + pi / 2
                    c.put(c.poly(turn(q, n1, wide * 0.4), turn(turn(q, a, long * 0.72), n1, wide * 0.55), turn(q, a, long), turn(turn(q, a, long * 0.8), n1, -wide * 0.55), turn(q, n1, -wide * 0.4)), tone, 1.8, bias=bias)
            c.put(c.limb([r, turn(r, side * (0.4 - up), 11), wrist], 2.4, 1.6), wing, 1.6, bias=0.9)

        def armed(c, s, h):
            h = (h[0] + (0 if c.cast or act else 4), h[1] + 1)
            staff(c, h, rod, s, power, 24, "none", "bronze")
            t = turn(h, rod, 27)
            c.put(c.blob(*t, 4.8) & ~c.blob(*t, 3), "gold", 1, "metal")
            for k in (-1, 1):
                c.put(c.blob(t[0] + 4.6 * k, t[1] + 3.6 + s.sin * k, 1.5), "gold", 1)
            c.orb(*t, 3 if c.cast else 1.5, power[:1] + power[2:])
        man(c, s, hd_tengu(skin, eye), skin, robe, "black", armed, None, 2.2, "cloth", tabard="gold")
        y = -17 - s.bob
        for k in range(5):  # Beads.
            c.put(c.blob(-6 + 3 * k, y + 1.5 + 3.4 * sin(pi * k / 4), 1.3), "gold", 1)
    return draw


def hd_bear(c, s, x, y, k):
    y -= 4
    for side in (-1, 1):
        c.put(c.blob(x + side * 9, y - 8, 4), "black", 2, "fur")
        c.put(c.blob(x + side * 8.8, y - 7.4, 1.8), "wine", 1, line=False)
    c.put(c.blob(x, y, 11.4, 10, 2.3), "gold", 6, "fur")
    c.put(c.poly((x - 7, y - 4), (x + 0.6, y - 1.6), (x + 0.4, y + 3.4), (x - 5, y + 4)), "black", 2, "fur", line=False)
    c.put(c.poly((x + 12, y - 4), (x + 5.4, y - 1.6), (x + 5.6, y + 3), (x + 10, y + 4)), "black", 2, "fur", line=False)
    gape = 4 if c.cast else 1.6
    c.put(c.blob(x + 3.4, y + 5, 6.4, 5), "whitefur", 3, "fur")
    c.flat(c.poly((x - 1.6, y + 5.4), (x + 8.8, y + 5.4), (x + 7, y + 8 + gape), (x + 0.4, y + 8 + gape)), "3a0a1a")
    for x0 in (-1, 6.4):
        c.put(c.poly((x + x0, y + 5.2), (x + x0 + 2, y + 5.2), (x + x0 + 1, y + 9)), "bone", 1, line=False)
    for x0 in (1.6, 4.2):
        c.put(c.poly((x + x0, y + 8 + gape), (x + x0 + 1.6, y + 8 + gape), (x + x0 + 0.8, y + 6.4 + gape * 0.6)), "bone", 1, line=False)
    c.put(c.blob(x + 3.6, y + 2.8, 2.6, 1.7), "black", 1)
    c.eye(x - 3, y, "ff5a3c", halo=4)
    c.eye(x + 6.4, y, "ff5a3c", halo=4)
    c.tint(c.limb([(x - 6, y - 7), (x - 1, y + 1)], 0.6), "7a2a30", 0.9)
    c.put(c.poly((x - 7, y - 5.4), (x + 3, y - 3.4), (x + 11, y - 5.4), (x + 8, y - 8), (x + 3, y - 10), (x - 5, y - 8)), "bronze", 2, "metal")
    c.orb(x + 2.6, y - 7, 1.6, ("6a0f2c", "ff5a5c", "ffffff"))


def goldbear(c, s):
    man(c, s, hd_bear, "black", "gold", "black", lambda c, s, h: club(c, h, radians(14 if c.cast else 28 + 8 * s.sin), 24, "wood", "bone", 4.2), None, 5.4, "fur", cloak="wine", plate="bronze", tabard="wine")
    y = -20 - s.bob
    c.put(c.poly((-7, y), (8, y), (6, y + 6), (0.5, y + 9), (-5, y + 6)), "bronze", 3, "metal")
    c.orb(0.4, y + 4, 2, ("6a0f2c", "ff5a5c", "ffffff"))


def deepcrab(c, s):
    """A fortress of a crab with one eye in its mouth."""
    y = -13 + 0.7 * s.sin
    for side in (-1, 1):
        for i in range(4):
            q = 1.8 * sin(s.p + i * 1.7 + side)
            c.put(c.limb([(side * (6 + 2 * i), y + 3), (side * (17 + 2.6 * i), y - 5 + 3 * i)], 2, 1.6), "redscale", 1.4, "rough", bias=-0.5)
            c.put(c.limb([(side * (17 + 2.6 * i), y - 5 + 3 * i), (side * (19 + 2.6 * i) + q, -0.6 - i * 0.4)], 1.7, 0.6), "redscale", 1.4, bias=-0.3)
    c.put(c.blob(0, y, 17, 10.4, 2.4), "redscale", 6, "rough")
    for i in range(7):
        a = radians(-72 + 24 * i)
        q = (15 * sin(a), y - 8.6 * cos(a))
        c.put(c.limb([q, turn(q, a, 8 if i % 2 else 5.6)], 2.4, 0.5), "bone", 1.6, "rough")
    for x, dy in ((-11, -3), (11, -4), (-7, -6), (6, -7)):
        c.put(c.blob(x, y + dy, 1.7), "sandstone", 1.4)
    wide = 7.4 if c.cast else 6
    c.flat(c.blob(1.5, y + 1.4, 9.4, wide), "2a0818")
    c.put(c.blob(1.5, y + 1.4, 5.6, 5), "bone", 3, line=False)
    c.flat(c.blob(2.8, y + 1.4, 3), "d01c3c")
    c.flat(c.blob(2.8, y + 1.4, 1, 2.6), "120a18")
    c.glow(2.8, y + 1.4, "ff5a3c", 6, 0.4 if c.cast else 0.15)
    c.dot("ffffff", (1, y - 1))
    for i in range(7):
        x = -6 + 2.4 * i
        c.put(c.poly((x, y - 4.6 + 0.3 * abs(i - 3)), (x + 2, y - 4.6 + 0.3 * abs(i - 3)), (x + 1, y - 1.8)), "bone", 1, line=False)
        c.put(c.poly((x, y + 7 - 0.3 * abs(i - 3)), (x + 2, y + 7 - 0.3 * abs(i - 3)), (x + 1, y + 4.4)), "bone", 1, line=False)
    for side in (-1, 1):
        k = 1.25 if side > 0 else 1
        q = (side * 22, y - (14 if c.cast else 7) + 1.6 * s.sin * side)
        c.put(c.limb([(side * 13, y), (side * 21, y + 3), q], 3, 3.2), "redscale", 2.4, "rough")
        gape = 0.5 if c.cast else 0.28 + 0.08 * s.sin
        for a, r in ((-gape, 15), (gape + 0.25, 11)):
            t = side * a
            c.put(c.poly(turn(q, t - 1.5, 4.6 * k), turn(turn(q, t, r * 0.55 * k), t - 1.5 * side, 4.4 * k), turn(q, t + 0.12 * side, r * k), turn(q, t + 1.5, 4.2 * k)), "redscale", 2.8, "metal", bias=0.3)
        c.put(c.blob(q[0], q[1], 4.8 * k), "redscale", 2.8, "rough")
        c.put(c.blob(q[0], q[1], 1.7), "gold", 1.2)


def glacier(c, s):
    """An old ice slime with the dead still inside."""
    for dx, a, l in ((-15, -0.75, 17), (-9, -0.36, 25), (-1, -0.04, 31), (8, 0.32, 24), (15, 0.7, 17)):
        q = (dx * 0.7, -14)
        c.put(c.poly(turn(q, a - pi / 2, 4.4), turn(q, a, l + (4 if c.cast else 0)), turn(q, a + pi / 2, 4.4)), "ice", 3, bias=0.3)
    sq = s.sin
    w, h = 20 + sq, 26 - 1.4 * sq
    c.put(c.blob(0, -h * 0.42, w, h * 0.6, 2.4) & (c.yy < 0) | c.poly((-w - 4, -0.2), (-w * 0.6, -7), (w * 0.6, -7), (w + 5, -0.2)), "bluescale", 8)
    for x, y, r in ((-12, -13, 4.4), (12, -9, 4)):
        skullface(c, x, y + 0.5 * sq, r, "9be4ff", small=True)
        c.tint(c.blob(x, y + 1, r + 1.4, r + 1.6), rgbof("bluescale"), 0.45)
    blade(c, (13, -17), radians(28), 14, "steel", 2, "gold")
    c.tint(c.blob(14, -18, 5), rgbof("bluescale"), 0.6)
    c.put(c.limb([(-10, -4), (-3, -5.4)], 1.1), "oldbone", 1, line=False)
    skullface(c, 1, -h * 0.5, 8.4, "9be4ff", jaw=3 if c.cast else 1.4 + 0.6 * sq)
    c.tint(c.blob(1, -h * 0.5 + 9, 10, 4), rgbof("bluescale"), 0.4)
    for i in range(5):
        x = -5.4 + 3.2 * i
        c.put(c.poly((x - 1.7, -h * 0.5 - 6), (x * 1.1, -h * 0.5 - (13 if i % 2 == 0 else 10)), (x + 1.7, -h * 0.5 - 6)), "gold", 1, "metal")
    c.put(c.box(-7.4, -h * 0.5 - 7, 9.4, -h * 0.5 - 5), "gold", 1, "metal")
    for x, y, r in ((-14, -19, 2.2), (17, -5, 1.4), (-17, -5, 1.6)):
        c.tint(c.blob(x, y, r), "ffffff", 0.6)


def kraken(c, s):
    """Horror of the red sea: a split skull of flesh over writhing arms."""
    y = -27 + 0.8 * s.sin
    for i in range(8):
        t = -1 + 2 * i / 7
        near = i % 2
        q = (t * 9, y + 9)
        lift = (15 if c.cast else 5) * (abs(t) > 0.7) + 2 * sin(s.p + i * 1.3)
        e = (t * 27 + 1.6 * sin(s.p + i), -2 - lift - (0 if near else 2))
        m = c.limb([q, (t * 19, 3 if abs(t) < 0.75 else 0), e], 3.6, 1)
        c.put(m, "gore", 2.4, "rough", bias=0.1 if near else -0.8)
        if near:
            for k in (0.35, 0.5, 0.65, 0.8):
                u = 1 - k
                p = (u * u * q[0] + 2 * u * k * t * 19 + k * k * e[0], u * u * q[1] + 2 * u * k * 3 * (abs(t) < 0.75) + k * k * e[1])
                c.tint(c.blob(p[0], p[1] + 0.8, 0.95), "f0b0a0", 0.9)
    for side in (-1, 1):
        c.put(c.limb([(side * 9, y - 6), (side * 19, y - 8), (side * 16, y - 20)], 3, 0.6), "oldbone", 2, "rough")
    c.put(c.blob(0, y - 5, 14, 13, 2.2) | c.blob(0.6, y + 6, 10, 7), "gore", 7, "rough")
    for i in range(3):  # Folds of the brow.
        c.tint(c.limb([(-8 + 5 * i, y - 16 + abs(i - 1) * 2), (-6 + 4.4 * i, y - 10)], 0.6), "300a20", 0.7)
    for x, dy, w in ((-6, -2, 3), (6, -2, 3), (-3, -7, 2), (4, -7, 2)):
        c.eye(x, y + dy, "ffd23c", w=w, h=2 if w == 3 else 1, halo=4)
        if w == 3:
            c.bar("120a18", x + 1, y + dy, 1, 2)
    c.put(c.poly((-9, y - 5), (0.6, y - 1.4), (11, y - 5), (8, y - 5.6), (0.6, y - 3.4), (-6, y - 5.6)), "gore", 1.6, bias=-0.4)
    gape = 3 if c.cast else 0.6 * s.sin
    c.flat(c.blob(1, y + 7, 6.6, 4.4 + gape), "200812")
    for i in range(10):
        a = 2 * pi * i / 10
        p = (1 + 6.4 * cos(a), y + 7 + (4.4 + gape) * sin(a))
        c.put(c.limb([p, (1 + 3.4 * cos(a), y + 7 + (2.2 + gape * 0.6) * sin(a))], 1, 0.5), "bone", 1, line=False)
    if c.cast:
        c.orb(1, y + 7, 2.4, ("6a0f2c", "ff5a5c", "ffffff"))


# Drawing and scale.
CHIEFS = {
    "frog": (toad, 1.7), "bamboo": (treant, 1.55), "wisp": (spirit, 1.5), "blaze": (firelord, 1.5),
    "bluetengu": (tengu("bluescale", "indigo", "frost", "ffd23c", BLUE), 1.75),
    "redtengu": (tengu("red", "wine", "black", "ffd23c", FIRE), 1.75),
    "redsamurai": (samurai("red", "wine", "gold", "ffd23c", "steel"), 1.75),
    "bluesamurai": (samurai("bluescale", "indigo", "steel", "9be4ff", "ice"), 1.75),
    "goldracoon": (goldbear, 1.55), "crab": (deepcrab, 1.7), "bigslime": (glacier, 1.6), "kraken": (kraken, 1.6),
}


def shot(key, n):
    cast = key not in CHIEFS and key not in SOLDIERS
    draw, scale = (SOLDIERS[key], 1.0) if key in SOLDIERS else CHIEFS[key[:-1] if cast else key]
    c = Canvas(scale)
    c.cast = cast
    draw(c, Step(n))
    return c


def preview(file, keys, zoom=3, cols=6):
    cell = (124, 120) if any(k not in SOLDIERS for k in keys) else (60, 56)
    page = Image.new("RGBA", (cols * cell[0], -(-len(keys) // cols) * cell[1]), "#5d7a4c")
    for i, key in enumerate(keys):
        c = shot(key, 1)
        layer = Image.new("RGBA", page.size)
        layer.paste(c.image(), (i % cols * cell[0] + cell[0] // 2 - c.mid, i // cols * cell[1] + cell[1] - 6 - c.ground))
        page.alpha_composite(layer)
    page.resize((page.width * zoom, page.height * zoom), 0).save(file)


if __name__ == "__main__":
    keys = [*SOLDIERS, *CHIEFS, *(k + "c" for k in CHIEFS)]
    if "--preview" in sys.argv:
        at = sys.argv.index("--preview")
        preview(sys.argv[at + 1], sys.argv[at + 2 :] or keys)
    else:
        for key in keys:
            strip([shot(key, n) for n in range(8)]).save(OUT / f"{key}.png", optimize=True)
        index = json.loads((OUT / "frames.json").read_text())
        (OUT / "frames.json").write_text(json.dumps({**index, **{k: 8 for k in keys}}, indent=1) + "\n")
