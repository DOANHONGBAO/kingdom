"""Original scenery for every map. The later and the opening maps have their own files. Run with Python and Pillow.

Every sprite is drawn from scratch here, so the PNG files may be committed and shipped.
Light falls from the upper left and each silhouette gets the dark outline of the cast.
"""

import json
import math
import random
from pathlib import Path

from PIL import Image

OUT = Path(__file__).resolve().parents[1] / "assets_custom/maps"
INK = "1b1b2b"


def ramp(text):
    return text.split()


# Dark to light.
BARK = ramp("2c2a33 3f3a3d 554b45 6d5f50")
MOSS = ramp("26382f 34503a 486843 63804a 88a05a")
THATCH = ramp("3b3231 574638 75603f 96804c")
PLANK = ramp("33292f 4c3a38 674d41 856650")
MARBLE = ramp("77809f 9da8c4 c6cfe0 e9edf4 ffffff")
GOLD = ramp("8a5a34 bd8238 e6b04a ffdc78 fff6c0")
BLOSSOM = ramp("a8708c d093a0 eeb8b0 ffdcc4 fff4e0")
CLOUD = ramp("9fb0d4 bfcde8 dde6f5 f6f9ff ffffff")
CHAR = ramp("241c26 35262f 4a333a 624448")
ROCK = ramp("231c2b 35283a 4c384b 6c5162 957286")
BONE = ramp("6b5656 96806f c4b092 eadcb8")
FIRE = ramp("a82a22 e2521f ff9130 ffd35a fff6b8")


class Sprite:
    def __init__(self, width, height, seed=1):
        self.w, self.h, self.ink = width, height, {}
        self.rng = random.Random(seed)

    def put(self, x, y, color):
        x, y = round(x), round(y)
        if 0 < x < self.w - 1 and 0 < y < self.h - 1:
            self.ink[x, y] = color

    def tone(self, x, y, colors, value, grain=0.12):
        value += self.rng.uniform(-grain, grain)
        self.put(x, y, colors[max(0, min(len(colors) - 1, int(value * len(colors))))])

    def blob(self, cx, cy, rx, ry, colors, grain=0.12):
        for y in range(math.floor(cy - ry), math.ceil(cy + ry) + 1):
            for x in range(math.floor(cx - rx), math.ceil(cx + rx) + 1):
                a, b = (x - cx) / rx, (y - cy) / ry
                if a * a + b * b <= 1:
                    self.tone(x, y, colors, 0.52 - 0.22 * a - 0.42 * b, grain)

    def limb(self, points, start, end, colors, grain=0.1):
        """A tapering stroke, lit on its left side."""
        steps = 40
        for n in range(len(points) - 1):
            (x0, y0), (x1, y1) = points[n : n + 2]
            for i in range(steps + 1):
                k = i / steps
                size = start + (end - start) * (n + k) / (len(points) - 1)
                x, y = x0 + (x1 - x0) * k, y0 + (y1 - y0) * k
                left = round(x - size / 2)
                for j in range(max(1, round(size))):
                    self.tone(left + j, y, colors, 0.8 - 0.65 * j / max(1, size), grain)

    def box(self, x, y, w, h, colors, grain=0.05):
        for j in range(h):
            for i in range(w):
                self.tone(x + i, y + j, colors, 0.86 - 0.7 * i / max(1, w - 1), grain)

    def fill(self, points, color):
        """Polygon. The color may be a function of the pixel."""
        ys = [p[1] for p in points]
        for y in range(math.floor(min(ys)), math.ceil(max(ys)) + 1):
            cuts = []
            for (x0, y0), (x1, y1) in zip(points, points[1:] + points[:1]):
                if (y0 <= y < y1) or (y1 <= y < y0):
                    cuts.append(x0 + (y - y0) * (x1 - x0) / (y1 - y0))
            cuts.sort()
            for a, b in zip(cuts[::2], cuts[1::2]):
                for x in range(round(a), round(b) + 1):
                    self.put(x, y, color(x, y) if callable(color) else color)

    def rows(self, x, y, lines, colors):
        for j, line in enumerate(lines):
            for i, ch in enumerate(line):
                if ch != ".":
                    self.put(x + i, y + j, colors[ch])

    def image(self, outline=INK):
        out = Image.new("RGBA", (self.w, self.h))
        paint = lambda c: tuple(bytes.fromhex(c)) + (255,)
        if outline:
            for x, y in self.ink:
                for p in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                    if 0 <= p[0] < self.w and 0 <= p[1] < self.h:
                        out.putpixel(p, paint(outline))
        for p, color in self.ink.items():
            out.putpixel(p, paint(color))
        return out


# ---------------------------------------------------------------- swamp


def swamp_tree():
    s = Sprite(50, 58, 4)
    for x, y, bend in ((5, 55, 12), (14, 56, 18), (33, 56, 31), (44, 54, 37), (24, 56, 24)):
        s.limb([(24, 40), (bend, 46), (x, y)], 5, 2, BARK)
    s.limb([(24, 44), (21, 34), (26, 24), (24, 16)], 9, 5, BARK)
    s.limb([(24, 30), (13, 23), (9, 17)], 4, 2, BARK)
    s.limb([(25, 27), (36, 22), (41, 15)], 4, 2, BARK)
    canopy = ((38, 17, 10, 6), (10, 18, 9, 6), (25, 9, 13, 7), (15, 12, 9, 5), (35, 11, 9, 5))
    for x, y, rx, ry in canopy:
        s.blob(x, y, rx, ry, MOSS, 0.16)
    # Hanging moss keeps the trunk visible between the strands.
    for x in range(3, 48, 2):
        if 20 < x < 29:
            continue
        bottom = max((y for i, y in s.ink if i == x and y < 26), default=0)
        for j in range(s.rng.randint(3, 13)):
            if bottom:
                s.put(x, bottom + j, MOSS[3 if j < 3 else 2 if j < 8 else 1])
    s.put(23, 35, INK), s.put(24, 35, INK), s.put(23, 36, INK), s.put(24, 36, "17171f")
    return s.image()


def swamp_snag():
    s = Sprite(28, 44, 8)
    s.limb([(6, 42), (12, 37), (14, 28)], 3, 5, BARK)
    s.limb([(22, 42), (16, 37), (14, 28)], 2, 5, BARK)
    s.limb([(14, 40), (13, 24), (17, 12), (15, 3)], 6, 2, BARK)
    s.limb([(14, 24), (6, 18), (4, 10)], 3, 1, BARK)
    s.limb([(16, 18), (23, 13), (24, 6)], 3, 1, BARK)
    for x, y, n in ((5, 18, 8), (9, 21, 5), (21, 15, 9), (24, 11, 4), (18, 17, 5)):
        for j in range(n):
            s.put(x, y + j, MOSS[3 if j < 3 else 2])
    s.blob(14, 34, 3, 2, MOSS)
    return s.image()


def swamp_log():
    s = Sprite(32, 17, 2)
    for x in range(4, 27):
        for y in range(7, 15):
            s.tone(x, y, BARK, 0.95 - (y - 7) / 9)
    s.blob(26, 10.5, 3.4, 4.2, THATCH[1:], 0)
    s.rows(25, 9, ("ab.", "a.b", ".b."), {"a": THATCH[1], "b": THATCH[3]})
    for x in range(4, 23):
        for y in range(6, 8 + int(2.4 * (1 + math.sin(x * 1.1)))):
            s.tone(x, y, MOSS, 0.85 - (y - 6) * 0.16)
    s.limb([(10, 7), (8, 3)], 2, 1, BARK)
    s.rows(15, 2, (".rr.", "rwrr", ".ss.", ".ss."), {"r": "b0503f", "w": "f1d8a8", "s": "d8c69c"})
    return s.image()


def swamp_shroom():
    s = Sprite(19, 18, 3)
    caps = {"d": "57355f", "p": "86508a", "l": "b780ac", "w": "f1dfca", "s": "cbbba0", "g": "9c8b7c"}
    s.rows(1, 8, ("..ll..", ".lwpp.", "ldppwd", "..sg..", "..sg..", "..sg..", "..sg.."), caps)
    s.rows(5, 1, ("...lll...", ".llwppp..", ".lpppwpp.", "lwpppppdd", "ldpwppddd", "...sgg...",
                  "...swg...", "...swg...", "...swg...", "...swg...", "...ssg...", "...ssg...",
                  "...ssg...", "..sssgg.."), caps)
    s.rows(12, 10, ("..ll.", ".lwpd", "..sg.", "..sg.", "..sg."), caps)
    return s.image()


def swamp_reeds():
    s = Sprite(17, 19, 7)
    for x, tip, lean in ((4, 7, -2), (6, 2, -1), (8, 5, 0), (10, 1, 1), (12, 6, 2), (9, 9, 3)):
        for y in range(tip, 18):
            k = (17 - y) / 16
            s.put(x + lean * k, y, MOSS[4 if y < tip + 3 else 3 if y < 13 else 2])
    for x, y in ((5, 3), (11, 2), (14, 7)):
        for j in range(4):
            s.put(x, y + j, THATCH[2 if j < 2 else 1])
            s.put(x + 1, y + j, THATCH[1])
    return s.image(None)


def swamp_lily():
    s = Sprite(24, 13, 5)
    for x, y, rx, ry in ((7, 5, 5, 3), (16, 8, 6, 3), (5, 10, 3, 1.5)):
        s.blob(x, y, rx, ry, MOSS[1:], 0.05)
        for j in range(3):
            s.ink.pop((round(x + 1 + j), round(y + 1 + j * 0.4)), None)
    s.rows(14, 4, ("..w..", "pwwwp", "ppypp", ".ppp."), {"w": "ffe5e8", "p": "e492ac", "y": "ffd95f"})
    return s.image("22413f")


def swamp_hut():
    s = Sprite(56, 58, 6)
    for x, y in ((12, 56), (23, 57), (36, 57), (46, 55)):
        s.limb([(x + (1 if x < 28 else -1), 38), (x, y)], 3, 3, PLANK)
    s.limb([(13, 53), (24, 43)], 2, 2, PLANK)
    s.limb([(46, 52), (36, 43)], 2, 2, PLANK)
    s.box(14, 22, 30, 18, PLANK)
    for x in range(14, 44, 4):
        for y in range(22, 40):
            s.put(x, y, PLANK[0])
    for x in range(7, 51):
        for y in (40, 41, 42):
            s.put(x, y, PLANK[3 if y == 40 else 2 if y == 41 else 0])
    s.fill([(18, 28), (26, 28), (26, 40), (18, 40)], "221c28")
    s.rows(18, 28, ("oooooooo", "o......o"), {"o": PLANK[3]})
    s.rows(31, 27, ("dddddddd", "dyyydyyd", "dywydyyd", "dddddddd", "dyyydoyd", "dyoydood", "dddddddd"),
           {"d": PLANK[0], "y": "ffc95c", "w": "fff3b4", "o": "e88e3c"})
    # The thatch sags to one side and drips moss.
    roof = [(31, 2), (36, 4), (43, 14), (53, 25), (47, 27), (28, 24), (11, 28), (3, 26), (13, 15), (24, 5)]
    s.fill(roof, lambda x, y: THATCH[max(0, min(3, int(
        3.6 - (x + y * 0.3) / 24 + ((x * 3 + y * 7) % 5 == 0) - ((x - y // 3) % 6 == 0) + s.rng.random() * 0.7)))])
    for x in range(5, 52, 2):
        bottom = max(y for i, y in s.ink if i == x and y < 30 and s.ink[i, y] in THATCH)
        for j in range(s.rng.randint(1, 4)):
            s.put(x, bottom + j, THATCH[1])
    s.blob(15, 17, 6, 3, MOSS)
    s.blob(38, 11, 4, 3, MOSS)
    s.blob(45, 21, 4, 2, MOSS)
    for y in range(28, 32):
        s.put(49, y, PLANK[0])
    s.rows(47, 32, ("ddddd", "dywyd", "dyyyd", "ddddd"), {"d": PLANK[1], "y": "ffc95c", "w": "fff3b4"})
    for y in range(43, 57):
        s.put(19, y, PLANK[3]), s.put(25, y, PLANK[1])
        if y % 3 == 0:
            for x in range(20, 25):
                s.put(x, y, PLANK[2])
    return s.image()


# ---------------------------------------------------------------- heaven


def heaven_tree():
    s = Sprite(48, 54, 3)
    s.limb([(17, 52), (22, 47), (24, 40)], 3, 5, MARBLE[:4])
    s.limb([(32, 52), (27, 47), (24, 40)], 2, 5, MARBLE[:4])
    s.limb([(24, 50), (23, 38), (26, 28), (24, 18)], 7, 4, MARBLE[:4])
    s.limb([(24, 34), (14, 27)], 3, 2, MARBLE[:4])
    s.limb([(26, 31), (36, 25)], 3, 2, MARBLE[:4])
    canopy = ((36, 24, 10, 7), (11, 25, 9, 7), (24, 27, 8, 4), (33, 13, 10, 8), (15, 14, 11, 8), (24, 9, 11, 7),
              (23, 18, 10, 6))
    for x, y, rx, ry in canopy:
        s.blob(x, y, rx, ry, BLOSSOM, 0.13)
    for _ in range(17):
        x, y = s.rng.randint(5, 43), s.rng.randint(5, 30)
        if s.ink.get((x, y)) in BLOSSOM:
            s.put(x, y, GOLD[3]), s.put(x + 1, y, GOLD[2]), s.put(x, y + 1, GOLD[2])
    return s.image("4a3f5c")


def column(s, x, top, bottom):
    s.box(x - 1, bottom - 5, 14, 2, MARBLE), s.box(x - 2, bottom - 3, 16, 3, MARBLE)
    s.box(x, top, 12, bottom - top - 5, MARBLE)
    for i in (3, 6, 9):
        for y in range(top, bottom - 5):
            s.put(x + i, y, MARBLE[1 if i < 9 else 0])


def heaven_column():
    s = Sprite(20, 52, 2)
    column(s, 4, 9, 51)
    s.box(3, 8, 14, 2, GOLD), s.box(1, 4, 18, 4, MARBLE), s.box(2, 2, 16, 2, MARBLE)
    s.box(3, 43, 14, 2, GOLD)
    s.rows(2, 5, ("gg", "g."), {"g": GOLD[3]}), s.rows(16, 5, ("gg", ".g"), {"g": GOLD[2]})
    s.limb([(16, 12), (5, 20), (15, 28), (6, 36)], 1, 1, MOSS[2:])
    return s.image("4a4a6a")


def heaven_ruin():
    s = Sprite(38, 32, 2)
    column(s, 4, 6, 31)
    for x in range(4, 16):
        for y in range(5, 7 + int(abs(math.sin(x * 1.7)) * 6)):
            s.ink.pop((x, y), None)
    s.box(3, 23, 14, 2, GOLD)
    for x in range(20, 36):
        for y in range(21, 31):
            s.tone(x, y, MARBLE, 0.95 - (y - 21) / 11 - (0.35 if y in (24, 27) else 0), 0.04)
    s.blob(34, 26, 2.6, 4.6, MARBLE[1:4], 0)
    s.blob(12, 29, 4, 2, MOSS[2:])
    return s.image("4a4a6a")


def heaven_cloud():
    s = Sprite(38, 19, 9)
    for x, y, rx, ry in ((8, 13, 7, 4), (29, 13, 8, 4.4), (19, 13, 11, 5), (13, 8, 7, 5), (23, 7, 7, 5.5)):
        s.blob(x, y, rx, ry, CLOUD, 0.03)
    return s.image("8fa2cc")


def heaven_flowers():
    s = Sprite(16, 12, 4)
    for x, y in ((3, 5), (8, 3), (12, 6), (6, 8)):
        for j in range(1, 4):
            s.put(x, y + j, "6f9a80")
        s.rows(x - 1, y - 1, (".w.", "wgw", ".w."), {"w": "ffffff" if x % 2 else BLOSSOM[2], "g": GOLD[2]})
    return s.image(None)


def heaven_angel():
    s = Sprite(60, 62, 5)
    s.box(17, 54, 26, 6, MARBLE), s.box(19, 49, 22, 5, MARBLE), s.box(18, 48, 24, 2, GOLD)
    for side in (-1, 1):
        for n, (length, angle) in enumerate(((25, 62), (25, 44), (22, 26), (18, 8), (14, -14))):
            a = math.radians(angle)
            x0, y0 = 30 + side * 5, 25 + n * 1.5
            x1, y1 = x0 + side * length * math.cos(a), y0 - length * math.sin(a)
            shade = MARBLE[1:] if side < 0 else MARBLE[:4]
            s.limb([(x0, y0), ((x0 + x1) / 2 + side * 3, (y0 + y1) / 2), (x1, y1)], 5, 3, shade, 0.05)
            for i in range(3, 10):
                k = i / 10
                s.put(x0 + (x1 - x0) * k + side * 2, y0 + (y1 - y0) * k + 2, MARBLE[0])
    robe = [(26, 22), (34, 22), (37, 34), (40, 49), (20, 49), (23, 34)]
    s.fill(robe, lambda x, y: MARBLE[max(0, min(4, int(4.6 - (x - 20) / 5.2 - ((x + y // 7) % 4 == 0) * 1.1)))])
    for x in range(24, 37):
        s.put(x, 33 + (x % 5 == 0), GOLD[2 if x < 31 else 1])
    s.blob(30, 16, 4.4, 5, MARBLE, 0.03)
    s.rows(26, 11, (".aaaaaa.", "aabbbbaa", "ab....ba", "a......b", "a......b"), {"a": GOLD[2], "b": GOLD[1]})
    s.rows(28, 16, ("d..d",), {"d": MARBLE[0]})
    # Clasped hands hold a small star.
    s.limb([(24, 25), (29, 30)], 3, 3, MARBLE[1:]), s.limb([(36, 25), (31, 30)], 3, 3, MARBLE[:4])
    s.rows(28, 26, ("..w..", ".wyw.", "wyyyw", ".wyw.", "..w.."), {"w": "fff6c0", "y": "ffdc78"})
    for i in range(24):
        a = i * math.tau / 24
        s.put(30 + 7 * math.cos(a), 6 + 2.4 * math.sin(a), GOLD[3 if math.cos(a) < 0.4 else 2])
    return s.image("4a4a6a")


def heaven_gate():
    s = Sprite(68, 64, 5)
    for left in (4, 50):
        column(s, left + 1, 26, 62)
        s.box(left, 24, 14, 2, GOLD), s.box(left - 2, 20, 18, 4, MARBLE)
    for y in range(3, 26):
        for x in range(4, 64):
            d = math.hypot((x - 34) / 1.2, y - 26)
            if 14.5 < d < 23 and y < 24:
                s.tone(x, y, GOLD if d > 21 or d < 16 else MARBLE, 0.8 - (x - 6) / 100 - (int(
                    math.atan2(26 - y, x - 34) * 7) % 2) * 0.2, 0.04)
    for x in range(20, 49, 4):
        top = 25 - math.sqrt(max(0, 1 - ((x - 34) / 17) ** 2)) * 12
        for y in range(int(top), 60):
            s.put(x, y, GOLD[3 if x < 34 else 2]), s.put(x + 1, y, GOLD[1])
        s.rows(x - 1, 40, (".gg.", "g..g", "g..g", ".gg."), {"g": GOLD[2]})
    for y in (34, 50):
        for x in range(19, 50):
            s.put(x, y, GOLD[3 if x < 34 else 2]), s.put(x, y + 1, GOLD[0])
    s.blob(34, 6.5, 5, 5, GOLD, 0.02)
    s.rows(31, 5, ("d...d", ".....", ".ddd."), {"d": GOLD[0]})
    return s.image("4a4a6a")


# ---------------------------------------------------------------- hell


def hell_tree():
    s = Sprite(46, 56, 11)

    def grow(x, y, angle, length, width):
        x1, y1 = x + math.cos(angle) * length, y - math.sin(angle) * length
        bend = (x + x1) / 2 + s.rng.uniform(-2, 2), (y + y1) / 2
        s.limb([(x, y), bend, (x1, y1)], width, max(1, width * 0.62), CHAR)
        if length > 5:
            for side in (-1, 1):
                grow(x1, y1, angle + side * s.rng.uniform(0.35, 0.75), length * s.rng.uniform(0.62, 0.76), width * 0.62)

    s.limb([(12, 54), (18, 49), (22, 42)], 3, 6, CHAR), s.limb([(34, 54), (27, 49), (23, 42)], 3, 6, CHAR)
    grow(23, 50, math.pi / 2 + 0.05, 20, 8)
    crack = [(22, 50), (23, 46), (22, 42), (24, 38), (23, 34), (24, 31)]
    s.limb(crack, 2, 1, FIRE[1:4], 0.3)
    for x, y in list(s.ink):
        if y < 26 and (x, y - 1) not in s.ink and s.rng.random() < 0.16:
            s.put(x, y, FIRE[s.rng.randint(1, 3)])
    return s.image("17121d")


def hell_spikes():
    s = Sprite(36, 40, 6)
    for x, tip, w, lean in ((24, 11, 6, 4), (8, 17, 5, -3), (15, 2, 7, -1), (29, 24, 4, 3), (20, 25, 5, 1)):
        point = (x + lean, tip)
        s.fill([(x - w, 38), point, (x, 38)], lambda i, j: ROCK[3 if (i + j) % 7 else 4])
        s.fill([(x, 38), point, (x + w, 38)], lambda i, j: ROCK[1 if (i * 2 + j) % 9 else 2])
        s.limb([(x - w * 0.6, 37), point], 1, 1, ROCK[4:])
    for points in ([(14, 37), (16, 31), (13, 26), (15, 20)], [(26, 37), (24, 32), (27, 26)]):
        s.limb(points, 2, 1, FIRE[1:4], 0.2)
    return s.image("17121d")


def skull(s, x, y):
    s.rows(x, y, (".wwwb.", "wwwbbb", "wddbdd", "wddbda", ".wbdb.", ".babb.", ".d.d.."),
           {"w": BONE[3], "b": BONE[2], "a": BONE[1], "d": "2a1720"})


def hell_skulls():
    s = Sprite(28, 20, 1)
    s.limb([(2, 17), (13, 14)], 2, 2, BONE), s.limb([(25, 17), (14, 13)], 2, 2, BONE)
    skull(s, 3, 10), skull(s, 17, 11), skull(s, 10, 12), skull(s, 7, 4), skull(s, 14, 5)
    return s.image("17121d")


def hell_bones():
    s = Sprite(16, 9, 1)
    s.limb([(3, 6), (12, 2)], 1, 1, BONE[2:]), s.limb([(3, 2), (11, 6)], 1, 1, BONE[1:3])
    for x, y in ((2, 6), (3, 7), (12, 1), (13, 2), (2, 2), (12, 6), (11, 7)):
        s.put(x, y, BONE[3])
    return s.image("2a1a24")


def hell_ember():
    s = Sprite(20, 10, 1)
    s.limb([(2, 6), (6, 4), (10, 6), (14, 3), (17, 4)], 1, 2, FIRE[:2], 0.3)
    s.limb([(10, 6), (12, 8)], 1, 1, FIRE[:1], 0.2), s.limb([(6, 4), (7, 2)], 1, 1, FIRE[:1], 0.2)
    return s.image("3b1c26")


def hell_brazier(frame):
    s = Sprite(24, 44, 1)
    s.limb([(6, 42), (11, 32)], 2, 3, CHAR), s.limb([(18, 42), (13, 32)], 2, 3, CHAR)
    s.box(10, 24, 5, 16, ROCK)
    s.fill([(3, 18), (21, 18), (17, 26), (7, 26)], lambda x, y: ROCK[max(0, min(4, 4 - (x - 3) // 4))])
    for x in range(2, 22):
        s.put(x, 18, ROCK[4 if x < 12 else 3])
    for x in range(4, 21):
        k = (x - 12) / 8.5
        tall = 14 * (1 - k * k) ** 0.8 * (0.8 + 0.3 * math.sin(x * 1.25 + frame * math.tau / 4))
        for j in range(round(tall)):
            heat = 1 - j / 15 - abs(k) * 0.35
            s.put(x, 17 - j, FIRE[max(0, min(4, int(heat * 5.2)))])
    return s.image("17121d")


def hell_gate():
    s = Sprite(74, 66, 3)
    for side in (-1, 1):
        c = 37 + side * 16
        s.limb([(c, 24), (37 + side * 27, 21), (37 + side * 33, 11), (37 + side * 29, 2)], 9, 2, BONE, 0.08)
    s.blob(37, 28, 25, 23, ROCK, 0.1)
    s.fill([(15, 34), (59, 34), (55, 64), (19, 64)], lambda x, y: ROCK[max(0, min(4, int(
        3.6 - (x - 15) / 14 + s.rng.uniform(-0.4, 0.4))))])
    for side in (-1, 1):
        # Slanted sockets, brow and cheek.
        e = 37 + side * 11
        s.fill([(e - side * 7, 31), (e + side * 8, 24), (e + side * 7, 33), (e - side * 3, 36)], "1d1119")
        s.blob(e, 31.5, 3.2, 2.6, FIRE, 0.04)
        s.limb([(37 + side * 3, 29), (37 + side * 21, 20)], 3, 3, ROCK[2:] if side < 0 else ROCK[1:4])
    s.fill([(37, 33), (41, 41), (33, 41)], "1d1119")
    mouth = [(23, 45), (51, 45), (49, 65), (25, 65)]
    s.fill(mouth, lambda x, y: FIRE[max(0, min(4, int(
        (y - 45) / 5.2 + 1.3 - abs(x - 37) / 9 + 0.6 * math.sin(x * 0.9 + y * 0.5))))])
    for x in range(23, 51, 4):
        n = 7 if x in (23, 47) else 4
        s.fill([(x, 44), (x + 3, 44), (x + 1.5, 45 + n)], BONE[3 if x < 37 else 2])
    for x, y in ((29, 13), (45, 17), (20, 48), (54, 42)):
        s.limb([(x, y), (x + 2, y + 4), (x, y + 8)], 1, 1, FIRE[:3], 0.2)
    return s.image("17121d")


SPRITES = {
    "swamptree": swamp_tree, "swampsnag": swamp_snag, "swamplog": swamp_log, "swampshroom": swamp_shroom,
    "swampreeds": swamp_reeds, "swamplily": swamp_lily, "swamphut": swamp_hut,
    "heaventree": heaven_tree, "heavencolumn": heaven_column, "heavenruin": heaven_ruin,
    "heavencloud": heaven_cloud, "heavenflowers": heaven_flowers, "heavenangel": heaven_angel,
    "heavengate": heaven_gate,
    "helltree": hell_tree, "hellspikes": hell_spikes, "hellskulls": hell_skulls, "hellbones": hell_bones,
    "hellember": hell_ember, "hellgate": hell_gate,
}

if __name__ == "__main__":
    from draw_frontier import SPRITES as FRONTIER
    from draw_opening import ANIMATED, SPRITES as OPENING

    OUT.mkdir(parents=True, exist_ok=True)
    SPRITES |= FRONTIER | OPENING
    frames = {}
    for name, draw in SPRITES.items():
        draw().save(OUT / f"{name}.png")
        frames[name] = 1
    for name, draw in {"hellbrazier": hell_brazier, **ANIMATED}.items():
        cells = [draw(i) for i in range(4)]
        w, h = cells[0].size
        strip = Image.new("RGBA", (w * 4, h))
        for i, cell in enumerate(cells):
            strip.paste(cell, (w * i, 0))
        strip.save(OUT / f"{name}.png")
        frames[name] = 4
    (OUT / "frames.json").write_text(json.dumps(frames, indent=2) + "\n", encoding="utf-8", newline="\n")
    print(f"Drew {len(frames)} sprites in {OUT}")
