"""Scenery for the desert, ice and eclipse maps. Written out by draw_maps.py."""

import math

from draw_maps import BARK, FIRE, GOLD, Sprite, ramp

CACTUS = ramp("1f3b34 2d5a41 43804a 6ba655 a4cf6c")
SAND = ramp("6e4a3c 99694a c48e58 e3b974 f6dda0")
ICE = ramp("2f5f96 4d8fc9 7fc4ea b9ecfa ffffff")
SNOW = ramp("8fa9cf b4cbe6 d8e8f6 f3faff ffffff")
FROSTPINE = ramp("1f3f4e 2f5f66 47837f 6fa89a")
SLATE = ramp("161327 221d3a 322a54 473c73 65569c")
GLOW = ramp("6a2a9c a84ad8 e58aff ffe0ff")


def desert_cactus():
    s = Sprite(38, 54, 21)
    s.limb([(18, 52), (18, 8)], 11, 9, CACTUS, 0.06)
    for side, y in ((-1, 34), (1, 27)):
        s.limb([(18 + side * 4, y), (18 + side * 13, y - 1), (18 + side * 13, y - 15)], 6, 5, CACTUS, 0.06)
    for y in range(8, 50, 5):
        s.put(16, y, CACTUS[4])
        s.put(21, y + 2, CACTUS[0])
    s.blob(18, 6, 4, 3, ramp("b03a5a e86a7a ffb0a0"), 0.05)
    return s.image()


def desert_rock():
    s = Sprite(54, 34, 22)
    s.blob(20, 21, 17, 12, SAND, 0.06)
    s.blob(37, 24, 13, 9, SAND, 0.06)
    for y in (17, 23):
        s.limb([(8, y), (28, y + 2), (46, y + 5)], 1, 1, SAND[:2], 0.05)
    return s.image()


def desert_palm():
    s = Sprite(66, 72, 23)
    s.limb([(29, 70), (32, 48), (38, 26)], 7, 4, BARK, 0.08)
    for y in range(30, 68, 5):
        s.put(33, y, BARK[0])
    for dx, dy in ((-29, 4), (-24, 18), (-14, -13), (6, -16), (24, -4), (24, 14)):
        s.limb([(38, 24), (38 + dx * 0.6, 20 + dy * 0.35), (38 + dx, 26 + dy)], 7, 1.5, CACTUS, 0.1)
    for x in (34, 41):
        s.blob(x, 28, 3, 3, BARK[1:], 0.05)
    return s.image()


def desert_grass():
    s = Sprite(22, 16, 24)
    for i in range(6):
        s.limb([(11, 15), (4 + 3 * i, 4 + abs(i - 2.5) * 2)], 1.5, 1, SAND[1:], 0.1)
    return s.image()


def desert_pyramid():
    s = Sprite(108, 74, 25)
    s.fill([(50, 3), (104, 71), (4, 71)], lambda x, y: SAND[4 if x < 50 - (y - 3) * 0.12 and (y + x // 9 * 3) % 7 else
                                                          3 if x < 50 + (y - 3) * 0.05 else 1 if y % 7 else 0])
    s.fill([(50, 3), (60, 16), (41, 16)], lambda x, y: GOLD[4 if x < 50 else 2])
    s.box(46, 57, 13, 15, BARK[:2])
    return s.image()


def desert_obelisk():
    s = Sprite(28, 74, 26)
    s.box(4, 62, 20, 10, SAND)
    s.fill([(9, 14), (19, 14), (22, 62), (6, 62)], lambda x, y: SAND[3 if x < 13 else 2 if x < 17 else 1])
    s.fill([(14, 2), (20, 14), (8, 14)], lambda x, y: GOLD[3 if x < 14 else 1])
    for y in range(21, 58, 8):
        s.limb([(12, y), (16, y)], 2, 2, SAND[:1])
        s.put(14, y + 3, SAND[0])
    return s.image()


def ice_pine():
    s = Sprite(50, 72, 31)
    s.limb([(25, 70), (25, 50)], 6, 5, BARK)
    for n, (y, r) in enumerate(((58, 22), (43, 18), (29, 13))):
        s.fill([(25, y - 24), (25 + r, y), (25 - r, y)],
               lambda x, y1, y=y, r=r: SNOW[3 if x < 25 else 1] if y1 < y - 13 or (y1 + x * 3) % 7 < 2 and y1 < y - 5
               else FROSTPINE[max(0, min(3, int(2.6 - (x - 25) / r * 1.6)))])
    return s.image()


def crystals(colors, seed):
    s = Sprite(50, 50, seed)
    for x, base, top, w in ((14, 47, 20, 6), (36, 47, 15, 6), (25, 48, 3, 8)):
        lean = (x - 25) * 0.4
        s.fill([(x + lean, top), (x + w, top + 13), (x + w - 2, base), (x - w + 2, base), (x - w, top + 13)],
               lambda px, py, x=x: colors[4 if px < x - 3 else 3 if px < x else 1 if px < x + 4 else 0])
    return s.image()


def ice_igloo():
    s = Sprite(84, 52, 33)
    s.blob(38, 46, 34, 41, SNOW, 0.03)
    for y in range(10, 50, 9):
        s.limb([(38 - 33 * math.sqrt(max(0, 1 - ((46 - y) / 41) ** 2)), y),
                (38 + 33 * math.sqrt(max(0, 1 - ((46 - y) / 41) ** 2)), y)], 1, 1, SNOW[:1])
        for x in range(10 + y % 2 * 8, 72, 16):
            if ((x - 38) / 34) ** 2 + ((y + 4 - 46) / 41) ** 2 < 0.9:
                s.limb([(x, y), (x, y + 8)], 1, 1, SNOW[:1])
    s.blob(64, 48, 15, 19, SNOW, 0.03)
    s.blob(67, 50, 9, 13, ramp("16243f 1f3557"), 0.03)
    for y in range(50, 52):  # A flat floor.
        for x in range(84):
            s.ink.pop((x, y), None)
    return s.image()


def ice_drift():
    s = Sprite(40, 18, 34)
    s.blob(15, 13, 13, 7, SNOW, 0.03)
    s.blob(28, 14, 10, 5, SNOW, 0.03)
    return s.image("7d99c4")


def ice_snowman():
    s = Sprite(36, 48, 35)
    s.blob(18, 36, 12, 11, SNOW, 0.02)
    s.blob(18, 19, 9, 9, SNOW, 0.02)
    s.box(11, 3, 14, 9, BARK)
    s.limb([(8, 12), (28, 12)], 2, 2, BARK[:2])
    for x in (15, 21):
        s.blob(x, 18, 1, 1, ["1b1b2b"], 0)
    s.limb([(18, 21), (25, 22)], 2, 1, FIRE[1:3])
    s.limb([(11, 27), (25, 27), (27, 35)], 3, 3, ramp("8a2338 d8423f f0705a"))
    for side in (-1, 1):
        s.limb([(18 + side * 11, 33), (18 + side * 16, 26)], 2, 1, BARK)
    return s.image()


def void_obelisk():
    s = Sprite(30, 76, 41)
    s.fill([(15, 2), (24, 16), (22, 72), (7, 72), (5, 16)], lambda x, y: SLATE[4 if x < 10 else 3 if x < 14 else 1])
    for y in (22, 33, 44, 55):
        s.limb([(12, y), (17, y + 4), (12, y + 7)], 1.5, 1.5, GLOW[1:], 0.1)
    return s.image()


def void_shard():
    s = Sprite(34, 46, 42)
    for x, y, r in ((17, 15, 9), (8, 33, 5), (26, 34, 5)):
        s.fill([(x, y - r * 1.4), (x + r, y), (x, y + r * 1.4), (x - r, y)],
               lambda px, py, x=x: SLATE[4 if px < x else 2])
        s.limb([(x, y - r * 0.6), (x, y + r * 0.6)], 1.5, 1.5, GLOW[1:], 0.1)
    return s.image()


def void_flower():
    s = Sprite(22, 18, 43)
    for x, y in ((6, 7), (15, 5), (11, 11)):
        s.limb([(x, y), (11, 17)], 1, 1, SLATE[2:4])
        for dx, dy in ((-2, 0), (2, 0), (0, -2), (0, 2)):
            s.put(x + dx // 2, y + dy // 2, GLOW[1])
            s.put(x + dx, y + dy, GLOW[2])
        s.put(x, y, GLOW[3])
    return s.image()


def void_tree():
    s = Sprite(66, 72, 44)
    s.limb([(31, 70), (30, 50), (34, 34)], 9, 6, SLATE, 0.08)
    for points in ([(33, 38), (20, 26), (8, 24)], [(33, 36), (26, 18), (28, 6)], [(34, 36), (47, 24), (58, 25)],
                   [(34, 40), (45, 12), (42, 5)]):
        s.limb(points, 4, 1.5, SLATE, 0.08)
        x, y = points[-1]
        s.blob(x, y, 5, 4, GLOW[:3], 0.12)
        s.put(x - 1, y - 1, GLOW[3])
    return s.image()


def void_gate():
    """A broken ring around a small dark sun."""
    s = Sprite(86, 88, 45)
    for n in range(230):
        t = 2 * math.pi * n / 230
        if 5.3 < t < 5.75:
            continue
        s.blob(43 + 34 * math.cos(t), 40 + 34 * math.sin(t), 4.5, 4.5, SLATE, 0.05)
        if n % 23 == 0:
            s.blob(43 + 34 * math.cos(t), 40 + 34 * math.sin(t), 1.7, 1.7, GLOW[1:], 0.05)
    s.blob(43, 40, 17, 17, ramp("a84ad8 e58aff ffe0ff"), 0.05)
    s.blob(43, 40, 13, 13, SLATE[:2], 0.05)
    s.box(20, 76, 46, 9, SLATE)
    return s.image()


SPRITES = {
    "desertcactus": desert_cactus, "desertrock": desert_rock, "desertpalm": desert_palm, "desertgrass": desert_grass,
    "desertpyramid": desert_pyramid, "desertobelisk": desert_obelisk,
    "icepine": ice_pine, "icecrystal": lambda: crystals(ICE, 32), "iceigloo": ice_igloo, "icedrift": ice_drift,
    "icesnowman": ice_snowman,
    "voidobelisk": void_obelisk, "voidshard": void_shard, "voidflower": void_flower, "voidtree": void_tree,
    "voidgate": void_gate,
}
