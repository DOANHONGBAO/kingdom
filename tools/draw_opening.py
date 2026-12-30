"""Original scenery for the opening maps: meadow, graveyard and ash. draw_maps.py writes the files."""

import math

from draw_maps import BARK, FIRE, INK, PLANK, Sprite, ramp

LEAF = ramp("1f4a3a 2c6440 3f8048 5f9f4e 8cc05a b8dc72")
PINE = ramp("17403c 205546 2c6c4e 3f8656 62a45e")
TRUNK = ramp("35262a 543a34 78523c 9c7048")
WALL = ramp("8a7a6c b8a68c dccba6 f2e6c6")
TILE = ramp("6a2a32 943a38 bc5240 da7450")
STONE = ramp("3a4256 566076 7a869a a2aebc c8d2d8")
SLATE = ramp("2a3044 3c4660 54607c 6e7c98")
DEAD = ramp("2b2c3c 44445a 625f74 868092")
GHOST = ramp("2f8f8a 56c8b0 a4f0d0 eafff4")
SOOT = ramp("1f1922 33282f 4a3a40 655056")
BASALT = ramp("261f2c 3a303f 524556 6e5f70 8e7e8c")


def leafy(s, clumps, colors):
    """Overlapping clumps, the back ones first, each with a few bright leaves on its lit side."""
    for x, y, rx, ry in clumps:
        s.blob(x, y + 1.5, rx + 0.5, ry + 0.5, colors[:3], 0.08)
        s.blob(x, y, rx, ry, colors, 0.16)
        for _ in range(int(rx)):
            a = s.rng.uniform(math.pi * 0.95, math.pi * 1.6)
            d = s.rng.uniform(0.3, 0.85)
            px, py = x + rx * d * math.cos(a), y + ry * d * math.sin(a)
            s.put(px, py, colors[-1]), s.put(px + 1, py, colors[-2])


def meadow_oak():
    s = Sprite(56, 62, 3)
    for x, bend in ((18, 23), (38, 33), (28, 28)):
        s.limb([(28, 48), (bend, 56), (x, 59)], 5, 2, TRUNK)
    s.limb([(28, 56), (27, 44), (28, 32)], 9, 7, TRUNK)
    s.limb([(27, 42), (17, 33)], 4, 3, TRUNK), s.limb([(29, 40), (40, 32)], 4, 3, TRUNK)
    leafy(s, ((28, 14, 15, 11), (13, 24, 11, 9), (43, 24, 11, 9), (21, 30, 11, 7), (36, 30, 11, 7), (28, 22, 14, 10)), LEAF)
    s.rows(26, 46, (".dd.", "dood", "dood", ".dd."), {"d": TRUNK[0], "o": "241a20"})
    return s.image()


def meadow_pine():
    s = Sprite(44, 70, 5)
    s.box(19, 56, 6, 12, TRUNK)
    for top, bottom, half in ((36, 60, 19), (24, 46, 16), (12, 32, 12), (2, 18, 8)):
        for y in range(top, bottom):
            k = (y - top) / (bottom - top)
            for x in range(round(22 - half * k), round(22 + half * k) + 1):
                ragged = (x * 5 + y) % 4 == 0 and y > bottom - 3
                if not ragged:
                    s.tone(x, y, PINE, 0.95 - 0.45 * k - 0.4 * (x - 22 + half) / (2 * half), 0.13)
        for x in range(22 - half + 2, 22 + half - 1):
            if (x + top) % 3:
                s.put(x, bottom - 1, PINE[0])
    return s.image()


def meadow_bush():
    s = Sprite(32, 22, 4)
    leafy(s, ((9, 13, 7, 6), (23, 14, 7, 5), (16, 10, 9, 7)), LEAF)
    for x, y in ((9, 11), (14, 15), (19, 9), (24, 13), (17, 12)):
        s.put(x, y, "f06a5a"), s.put(x + 1, y, "c23a48"), s.put(x, y + 1, "c23a48")
    return s.image()


def meadow_flowers():
    s = Sprite(24, 15, 2)
    for x, y, petal in ((5, 6, "fff2f0"), (12, 3, "ffd95f"), (18, 7, "f49ab8"), (9, 9, "ffd95f")):
        for j in range(3, 14 - y):
            s.put(x, y + j, LEAF[2])
        s.put(x + 1, y + 5, LEAF[4])
        s.rows(x - 1, y - 1, (".p.", "pcp", ".p."), {"p": petal, "c": "e8883c"})
    return s.image("2f6a48")


def meadow_grass():
    s = Sprite(18, 12, 2)
    for x, tip, lean in ((4, 4, -2), (7, 1, -1), (10, 2, 1), (13, 5, 2)):
        s.limb([(x, 10), (x + lean, tip)], 2, 1, LEAF[3:], 0.1)
    return s.image("37774a")


def meadow_rock():
    s = Sprite(34, 24, 3)
    s.blob(22, 15, 10, 7, STONE, 0.07), s.blob(12, 13, 10, 9, STONE, 0.07)
    s.limb([(9, 8), (12, 12), (10, 16)], 1, 1, STONE[:2])
    s.blob(20, 9, 6, 2.5, LEAF[1:5], 0.12), s.blob(7, 19, 5, 2, LEAF[1:5], 0.12)
    return s.image()


def meadow_house():
    s = Sprite(66, 60, 6)
    s.box(12, 30, 42, 27, WALL)
    for x in (12, 13, 32, 33, 52, 53):
        for y in range(30, 57):
            s.put(x, y, PLANK[2 if x % 2 == 0 else 1])
    for x in range(12, 54):
        s.put(x, 43, PLANK[2]), s.put(x, 44, PLANK[0])
        s.put(x, 55, STONE[2]), s.put(x, 56, STONE[1])
    s.box(18, 40, 10, 17, PLANK)
    for y in range(40, 57):
        s.put(21, y, PLANK[0]), s.put(24, y, PLANK[0])
    s.put(26, 49, "ffd95f")
    s.rows(38, 33, ("dddddddddd", "dyyydyyyyd", "dywydywyyd", "dddddddddd", "dyyydyyyyd", "dyyydyyyyd", "dddddddddd"),
           {"d": PLANK[0], "y": "ffcf6a", "w": "fff6c0"})
    s.box(44, 5, 7, 14, STONE)
    for x in range(43, 52):
        s.put(x, 5, STONE[4])

    def tile(x, y):
        row = (y - 8) // 4
        edge = (y - 8) % 4 == 3 or (x + row * 3) % 6 == 0
        return TILE[max(0, min(3, int(3.4 - (x - 8) / 22 + s.rng.random() * 0.5) - edge))]

    s.fill([(19, 8), (47, 8), (61, 32), (5, 32)], tile)
    for x in range(19, 48):
        s.put(x, 8, TILE[3])
    return s.image()


def meadow_mill(frame):
    s = Sprite(76, 84, 7)
    s.fill([(29, 30), (47, 30), (53, 80), (23, 80)], lambda x, y: WALL[max(0, min(3, int(
        3.7 - (x - 23) / 8.5 + s.rng.uniform(-0.25, 0.25))))])
    for x in range(23, 54):
        for y in (76, 77, 78, 79):
            s.put(x, y, STONE[(x // 4 + y // 2) % 2 + 1])
    s.box(33, 62, 10, 18, PLANK)
    for y in range(62, 80):
        s.put(36, y, PLANK[0]), s.put(39, y, PLANK[0])
    s.rows(35, 46, ("ddddddd", "dyydyyd", "dywdyyd", "ddddddd", "dyydyyd", "ddddddd"),
           {"d": PLANK[0], "y": "ffcf6a", "w": "fff6c0"})
    s.fill([(38, 12), (50, 31), (26, 31)], lambda x, y: TILE[max(0, min(3, int(3.5 - (x - 26) / 8) - (y % 4 == 0)))])
    # Four sails a quarter turn apart, so four small steps close the loop.
    for n in range(4):
        a = frame * math.pi / 8 + n * math.pi / 2 + 0.2
        dx, dy = math.cos(a), math.sin(a)
        for i in range(8, 33):
            for j in range(0, 8):
                x, y = 38 + dx * i - dy * j, 34 + dy * i + dx * j
                wood = j == 0 or j == 7 or i % 6 == 2 or i == 32
                s.put(x, y, PLANK[1] if wood else "f4ead0" if j < 5 else "d8c8a4")
        for i in range(0, 33):
            s.put(38 + dx * i, 34 + dy * i, PLANK[2])
    s.blob(38, 34, 3, 3, PLANK, 0.04)
    return s.image()


def grave_tree():
    s = Sprite(56, 62, 9)

    def grow(x, y, angle, length, width):
        x1, y1 = x + math.cos(angle) * length, y - math.sin(angle) * length
        s.limb([(x, y), ((x + x1) / 2 + s.rng.uniform(-3, 3), (y + y1) / 2), (x1, y1)], width, max(1, width * 0.6), DEAD)
        if length > 6:
            for side in (-1, 1):
                grow(x1, y1, angle + side * s.rng.uniform(0.4, 0.95), length * s.rng.uniform(0.6, 0.78), width * 0.6)

    for x, bend in ((14, 20), (42, 35), (28, 28)):
        s.limb([(28, 48), (bend, 55), (x, 59)], 4, 1, DEAD)
    grow(28, 56, math.pi / 2 + 0.12, 22, 8)
    s.rows(25, 42, (".dd.", "d..d", "dddd"), {"d": DEAD[0]})
    # One raven keeps watch.
    s.rows(33, 26, ("..kk..", ".kkeo.", "kkkk..", "kkk...", "k....."), {"k": "1c1c2c", "e": "f0584a", "o": "e8a83c"})
    return s.image()


def grave_stone():
    s = Sprite(24, 28, 3)
    s.box(4, 9, 16, 16, STONE), s.blob(12, 10, 8, 7.5, STONE, 0.05)
    s.rows(9, 9, (".dd...", "..d...", "dddddd", "..d...", "..d...", "..d..."), {"d": STONE[0]})
    s.limb([(17, 13), (15, 17), (18, 21)], 1, 1, STONE[:1])
    s.blob(12, 25, 10, 2, LEAF[:3], 0.15), s.blob(6, 20, 2.5, 3, LEAF[:3], 0.15)
    return s.image()


def grave_cross():
    s = Sprite(24, 32, 5)
    s.box(10, 3, 5, 26, STONE), s.box(4, 9, 17, 5, STONE)
    s.rows(11, 10, ("dd", "dd"), {"d": STONE[1]})
    s.box(6, 25, 13, 4, STONE)
    for y in range(4, 24):
        x = 12 + round(2.6 * math.sin(y * 0.7))
        s.put(x, y, LEAF[2]), s.put(x + 1, y, LEAF[1])
    return s.image()


def grave_fence():
    s = Sprite(46, 28, 5)
    for x in range(4, 44, 6):
        top = 6 if x != 22 else 13  # One bar is broken.
        for y in range(top, 26):
            s.put(x, y, SLATE[3]), s.put(x + 1, y, SLATE[1])
        if x != 22:
            s.rows(x - 1, top - 3, (".l..", "llds", ".ds."), {"l": SLATE[3], "d": SLATE[2], "s": SLATE[0]})
    for x in range(2, 44):
        for y in (11, 21):
            s.put(x, y, SLATE[3 if x < 24 else 2]), s.put(x, y + 1, SLATE[0])
    return s.image()


def grave_lamp(frame):
    s = Sprite(24, 50, 5)
    s.box(10, 18, 4, 28, SLATE), s.box(7, 44, 10, 4, STONE)
    s.fill([(12, 1), (20, 7), (4, 7)], lambda x, y: SLATE[3 if x < 12 else 1])
    glow = 0.5 + 0.12 * math.sin(frame * math.pi / 2)
    for y in range(8, 18):
        for x in range(6, 19):
            d = math.hypot((x - 12) / 6, (y - 13) / 6)
            s.put(x, y, GHOST[max(0, min(3, int((1 - d) * 4 + glow * 2)))])
    s.rows(11, 10 - frame % 2, (".w.", "www", "wdw", "www", ".w."), {"w": GHOST[3], "d": GHOST[1]})
    for y in range(7, 19):
        s.put(5, y, SLATE[2]), s.put(19, y, SLATE[0])
    for x in range(5, 20):
        s.put(x, 18, SLATE[1])
    return s.image()


def grave_tuft():
    s = Sprite(20, 13, 6)
    for x, tip, lean in ((4, 6, -2), (7, 2, -1), (11, 1, 1), (15, 5, 2)):
        s.limb([(x, 11), (x + lean, tip)], 2, 1, ramp("6a8a86 86a698 a6c4ac"), 0.1)
    return s.image("35565c")


def grave_crypt():
    s = Sprite(76, 70, 8)
    s.box(8, 60, 60, 7, STONE), s.box(13, 27, 50, 34, STONE)
    for y in range(27, 60, 6):
        for x in range(13, 63):
            s.put(x, y, STONE[1])
            if (x + y // 6 * 6) % 12 == 0:
                for j in range(1, 6):
                    s.put(x, y + j, STONE[1])
    for x in (14, 54):
        s.box(x, 27, 8, 33, STONE[1:]), s.box(x - 1, 27, 10, 3, STONE[2:]), s.box(x - 1, 57, 10, 3, STONE[2:])
    s.fill([(38, 4), (68, 25), (8, 25)], lambda x, y: SLATE[max(0, min(3, int(3.8 - (x - 8) / 17) - (y % 5 == 0)))])
    s.box(8, 24, 60, 4, STONE[1:])
    s.blob(38, 17, 4.5, 4.5, STONE[2:], 0.04)
    s.rows(35, 15, ("dd.dd", "dd.dd", ".....", ".d.d."), {"d": STONE[0]})
    for y in range(35, 61):
        half = 9 if y > 42 else 9 * math.sqrt(max(0, 1 - ((43 - y) / 9) ** 2))
        for x in range(round(38 - half), round(38 + half) + 1):
            deep = (y - 35) / 26
            s.put(x, y, "141626" if deep < 0.45 else "173a48" if deep < 0.75 else GHOST[0])
    for x in range(31, 47, 4):
        for y in range(37, 60):
            s.put(x, y, SLATE[2])
    s.blob(14, 60, 7, 3, LEAF[:3], 0.15), s.blob(60, 28, 6, 3, LEAF[:3], 0.15)
    for x, n in ((56, 9), (59, 15), (62, 7)):
        for j in range(n):
            s.put(x + (j // 3) % 2, 29 + j, LEAF[1 + j % 2])
    return s.image()


def ash_tree():
    s = Sprite(50, 62, 13)

    def grow(x, y, angle, length, width):
        x1, y1 = x + math.cos(angle) * length, y - math.sin(angle) * length
        s.limb([(x, y), (x1, y1)], width, max(1, width * 0.65), SOOT)
        if length > 7:
            for side in (-1, 1):
                grow(x1, y1, angle + side * s.rng.uniform(0.3, 0.6), length * s.rng.uniform(0.6, 0.72), width * 0.6)

    s.limb([(14, 59), (20, 54), (24, 46)], 3, 6, SOOT), s.limb([(38, 59), (30, 54), (26, 46)], 3, 6, SOOT)
    grow(25, 56, math.pi / 2 - 0.1, 20, 9)
    # The last leaves glow like coals.
    tips = sorted(p for p in s.ink if p[1] < 30 and (p[0], p[1] - 1) not in s.ink)
    for x, y in tips[::3]:
        s.rows(x - 1, y - 2, (".o.", "oyr", ".r."), {"o": "e8823c", "y": "ffc860", "r": "b0402c"})
    s.limb([(25, 54), (26, 48), (24, 42)], 1, 1, FIRE[:3], 0.3)
    return s.image()


def ash_stump():
    s = Sprite(30, 24, 4)
    s.limb([(4, 21), (9, 17)], 3, 4, SOOT), s.limb([(26, 21), (20, 17)], 3, 4, SOOT)
    s.box(8, 8, 14, 13, SOOT)
    for x, tip in ((8, 4), (12, 6), (16, 2), (20, 5)):
        s.fill([(x, 10), (x + 1.5, tip), (x + 3, 10)], SOOT[3 if x < 15 else 2])
    s.limb([(13, 19), (15, 14), (13, 10)], 1, 1, FIRE[1:3], 0.2)
    return s.image()


def ash_rock():
    s = Sprite(46, 44, 6)
    for x, top, w in ((25, 6, 9), (10, 14, 8), (34, 18, 8), (17, 21, 9), (4, 27, 7), (28, 29, 8)):
        s.box(x, top + 2, w, 41 - top - 2, BASALT)
        for i in range(w):
            s.put(x + i, top + 1, BASALT[4]), s.put(x + i, top + 2, BASALT[4] if 0 < i < w - 1 else BASALT[3])
        for y in range(top + 3, 41):
            s.put(x + w - 1, y, BASALT[0])
        s.put(x + 2, top + 9, BASALT[1]), s.put(x + 3, top + 10, BASALT[1])
    return s.image()


def ash_grass():
    s = Sprite(20, 13, 3)
    for x, tip, lean in ((4, 5, -2), (8, 1, -1), (12, 3, 2), (15, 6, 2)):
        s.limb([(x, 11), (x + lean, tip)], 1, 1, ramp("8a7478 a68c8a c0a89c"), 0.1)
    s.put(7, 2, "ff9a4a"), s.put(14, 4, "ff9a4a")
    return s.image("3f3340")


def ash_idol():
    s = Sprite(58, 72, 5)
    s.box(7, 62, 44, 7, BASALT)
    s.fill([(15, 8), (43, 8), (48, 34), (45, 63), (13, 63), (10, 34)], lambda x, y: BASALT[max(0, min(4, int(
        4.4 - (x - 10) / 10 + s.rng.uniform(-0.35, 0.35))))])
    s.fill([(11, 21), (47, 21), (46, 28), (12, 28)], lambda x, y: BASALT[4 if y < 23 else 3 if x < 30 else 2])
    for side in (-1, 1):
        e = 29 + side * 9
        s.box(e - 5, 28, 11, 7, BASALT[:2])
        s.blob(e, 31.5, 3, 2.2, FIRE[1:], 0.04)
    s.fill([(27, 28), (31, 28), (35, 45), (24, 45)], lambda x, y: BASALT[4 if x < 28 else 3 if x < 31 else 1])
    s.box(18, 51, 23, 5, BASALT[:2])
    for x in range(20, 40, 4):
        s.put(x, 51, BASALT[3]), s.put(x, 52, BASALT[2])
    s.rows(24, 11, ("....o....", "..o.o.o..", "o..ooo..o", "..ooooo..", "o..ooo..o", "..o.o.o.."), {"o": FIRE[1]})
    s.limb([(43, 10), (39, 17), (43, 24)], 1, 1, BASALT[:1]), s.limb([(15, 44), (19, 50), (16, 58)], 1, 1, BASALT[:1])
    return s.image()


SPRITES = {
    "meadowoak": meadow_oak, "meadowpine": meadow_pine, "meadowbush": meadow_bush, "meadowflowers": meadow_flowers,
    "meadowgrass": meadow_grass, "meadowrock": meadow_rock, "meadowhouse": meadow_house,
    "gravetree": grave_tree, "gravestone": grave_stone, "gravecross": grave_cross, "gravefence": grave_fence,
    "gravetuft": grave_tuft, "gravecrypt": grave_crypt,
    "ashtree": ash_tree, "ashstump": ash_stump, "ashrock": ash_rock, "ashgrass": ash_grass, "ashidol": ash_idol,
}
ANIMATED = {"meadowmill": meadow_mill, "gravelamp": grave_lamp}  # Four frames each.
