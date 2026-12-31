"""Original combat effects for Kingdom. Run with Python and Pillow.

Everything is generated from noise and simple shapes, so the atlas may be committed and
shipped. One texture holds every frame, which keeps a busy fight to a few draw calls.
The layout is mirrored by the sheet table in src/arena/Fx.cpp.
"""

import math
import random
from pathlib import Path

from PIL import Image

OUT = Path(__file__).resolve().parents[1] / "assets_custom/fx/fx.png"
# Dark to light. Smoke tones first, then the burning core.
FIRE = "2a1b26 4a2430 7d2a2c c23a22 f0681f ffa030 ffd65a fff7c4".split()
ABYSS = "14202e 173a4c 1b5a68 1f8a88 35bfa4 74e8bd b8ffd8 f4fff4".split()
VOID = "1a1230 331a52 552a86 8238c4 b254f0 dc86ff f6c0ff fff4ff".split()
HOLY = "1c2440 28407a 2f66b8 3b98ea 66c8ff a4ecff dcfbff ffffff".split()
PALETTES = [FIRE, ABYSS, VOID, HOLY]
STEEL = "2f66b8 66c8ff dcfbff ffffff".split()
GILT = "b9562a ffa030 ffe07a ffffff".split()
SMOKE = "2b2733 413b48 5d5560 7d747c".split()

atlas = Image.new("RGBA", (1024, 1520))


def rgba(text):
    return tuple(int(text[i : i + 2], 16) for i in (0, 2, 4)) + (255,)


class Noise:
    """Smooth value noise. `wrap` makes the first axis periodic, for angles."""

    def __init__(self, seed, wrap=0):
        self.rng, self.wrap, self.grid = random.Random(seed), wrap, {}

    def cell(self, x, y):
        key = (x % self.wrap if self.wrap else x, y)
        if key not in self.grid:
            self.grid[key] = self.rng.random()
        return self.grid[key]

    def __call__(self, x, y):
        i, j = math.floor(x), math.floor(y)
        a, b = x - i, y - j
        a, b = a * a * (3 - 2 * a), b * b * (3 - 2 * b)
        top = self.cell(i, j) * (1 - a) + self.cell(i + 1, j) * a
        low = self.cell(i, j + 1) * (1 - a) + self.cell(i + 1, j + 1) * a
        return top * (1 - b) + low * b


def shade(colors, value):
    return rgba(colors[max(0, min(len(colors) - 1, int(value * len(colors))))])


def paint(left, top, width, height, pixel):
    for y in range(height):
        for x in range(width):
            color = pixel(x + 0.5 - width / 2, y + 0.5 - height / 2)
            if color:
                atlas.putpixel((left + x, top + y), color)


def explosion(left, top, colors):
    lobes, grain = Noise(4, 9), Noise(8)
    for f in range(9):
        t = f / 8
        reach = 30 * (1 - (1 - t) ** 3) + 7

        def pixel(x, y):
            r, angle = math.hypot(x, y), (math.atan2(y, x) / math.tau + 1) * 9
            edge = reach * (0.72 + 0.4 * lobes(angle, t * 1.6))
            if r > min(edge, 31):
                return None
            n = 0.65 * grain(x / 7 + 40, y / 7 + t * 3) + 0.35 * grain(x / 3 + 90, y / 3 + t * 5)
            if f == 0:
                return shade(colors, 1)
            # Holes open from the centre outwards while the rim cools to smoke.
            if n < (t - 0.42) * 1.25 + 0.18 * (1 - r / edge) * (t > 0.4):
                return None
            heat = 1.12 - t * 0.95 - 0.42 * (r / edge) ** 2 + 0.55 * (n - 0.5)
            return shade(colors, heat)

        paint(left + 64 * f, top, 64, 64, pixel)


def smoke(left, top):
    lobes, grain = Noise(31, 6), Noise(32)
    for f in range(6):
        t = f / 5

        def pixel(x, y):
            r, angle = math.hypot(x, y), (math.atan2(y, x) / math.tau + 1) * 6
            edge = (13 + 14 * t) * (0.75 + 0.4 * lobes(angle, t))
            n = grain(x / 6 + 20, y / 6 + t * 2)
            if r > edge or n < t * 0.95 - 0.12:
                return None
            return shade(SMOKE, 0.62 - 0.35 * t - 0.022 * y + 0.3 * (n - 0.5))

        paint(left + 64 * f, top, 64, 64, pixel)


def spark(left, top, colors):
    rng = random.Random(6)
    rays = [(i * math.tau / 8 + rng.uniform(-0.25, 0.25), rng.uniform(17, 30)) for i in range(8)]
    for f in range(5):
        t = f / 4

        def pixel(x, y):
            r = math.hypot(x, y)
            if r < 11 * (1 - t) ** 1.4:
                return shade(colors, 1)
            for angle, length in rays:
                along = x * math.cos(angle) + y * math.sin(angle)
                side = abs(-x * math.sin(angle) + y * math.cos(angle))
                start, end = length * t * 0.8, length * (0.55 + 0.45 * t)
                if start < along < end and side < 3.4 * (1 - t * 0.55) * (end - along) / (end - start) + 0.3:
                    return shade(colors, 0.98 - 0.35 * t - 0.25 * along / length)
            return None

        paint(left + 64 * f, top, 64, 64, pixel)


def muzzle(left, top, colors):
    """A forward burst. The muzzle sits at the cell centre and the blast points right."""
    grain = Noise(14)
    for f in range(5):
        t = f / 4

        def pixel(x, y):
            if x < -5:
                return None
            best = 0
            for angle, length in ((0, 31), (0.5, 20), (-0.5, 20), (1.05, 12), (-1.05, 12)):
                along = x * math.cos(angle) + y * math.sin(angle)
                side = abs(-x * math.sin(angle) + y * math.cos(angle))
                start, end = length * (t - 0.25) * 0.9, length * (0.6 + 0.4 * t)
                width = 6.5 * (1 - 0.65 * t) * (length / 31) ** 0.5
                if start < along < end:
                    best = max(best, 1 - side / (width * (1 - max(0, along) / end) ** 0.7 + 0.2))
            if best <= 0 or grain(x / 3 + 50, y / 3 + 50) < t * 0.6 - 0.1:
                return None
            return shade(colors, 0.55 + 0.6 * best - 0.3 * t)

        paint(left + 64 * f, top, 64, 64, pixel)


def pillar(left, top, colors):
    """Flames erupting from the ground. The base sits 10 pixels above the cell's edge."""
    lick, grain = Noise(51), Noise(52)
    for f in range(8):
        t = f / 7
        height = 82 * min(1, 0.35 + t * 2.4) if t < 0.5 else 82
        fade = max(0, (t - 0.45) / 0.55)

        def pixel(x, y):
            up = 38 - y  # Height above the base.
            if up < -7:
                return None
            k = max(0, up) / height
            sway = 9 * (lick(up / 15 - t * 5, 3) - 0.5) * k
            width = (19 * (1 - k) ** 0.62 + 5 * (lick(up / 8 - t * 9, 9) - 0.5)) * (1 - 0.35 * fade)
            if up < 0:
                width = 21 * math.sqrt(max(0, 1 - (up / 7) ** 2)) * (1 - 0.3 * fade)
            if k >= 1 or abs(x - sway) > width:
                return None
            n = 0.6 * grain(x / 5 + 30, y / 8 + t * 8) + 0.4 * grain(x / 2.6 + 70, y / 4 + t * 12)
            if n < fade * 1.05 - 0.25 * (1 - k):
                return None
            heat = 1.18 - 0.75 * abs(x - sway) / (width + 0.1) - 0.38 * k - 0.5 * fade + 0.5 * (n - 0.5)
            return shade(colors, max(0.26, heat))

        paint(left + 64 * f, top, 64, 96, pixel)


def comet(left, top, colors):
    """A flying ball of fire. It points right and the head sits 16 pixels from the right."""
    flick = Noise(61)
    for f in range(4):

        def pixel(x, y):
            x -= 16
            head = math.hypot(x, y) / 11
            if head < 1:
                return shade(colors, 1.12 - 0.62 * math.hypot(x - 2, y) / 11)
            if x > 0:
                return None
            k = -x / 44
            width = 11 * (1 - k) ** 1.1 * (0.6 + 0.8 * flick(x / 5 + f * 4 + 90, y / 4 + 40))
            if k >= 1 or abs(y) > width:
                return None
            return shade(colors, 0.9 - 0.72 * k - 0.3 * abs(y) / (width + 0.1))

        paint(left + 64 * f, top, 64, 32, pixel)


def scorch(left, top, colors):
    lobes, grain = Noise(71, 11), Noise(72)

    def pixel(x, y):
        y *= 1.35
        r, angle = math.hypot(x, y), (math.atan2(y, x) / math.tau + 1) * 11
        edge = 29 * (0.62 + 0.45 * lobes(angle, 0))
        n = grain(x / 4 + 30, y / 4 + 30)
        if r > edge or n < (r / edge) ** 3 * 0.8:
            return None
        if abs(n - 0.5) < 0.035 and r < edge * 0.8:
            return shade(colors, 0.62)  # Glowing cracks.
        red, green, blue, _ = rgba(colors[0])
        return red, green, blue, 170 if r < edge * 0.7 else 105

    paint(left, top, 64, 64, pixel)


def spin(left, top, colors):
    """A blade sweeping one full turn. Each frame keeps a trail that thins toward the tail."""
    grain = Noise(81, 40)
    for f in range(8):
        t = (f + 1) / 8
        lead = -math.pi / 2 + math.tau * 1.12 * min(1, t * 1.35)
        trail = math.tau * (0.75 if f < 6 else 0.75 - 0.22 * (f - 5))
        fade = max(0, (t - 0.7) / 0.3)

        def pixel(x, y):
            r = math.hypot(x, y)
            behind = (lead - math.atan2(y, x)) % math.tau
            if behind > trail or behind > lead + math.pi / 2:
                return None
            k = 1 - behind / trail
            outer = 58 + 2 * k
            tip = min(1, behind / 0.7) ** 0.6  # The blade closes to a point.
            thick = (3 + 26 * k**1.4) * (1 - 0.6 * fade) * tip + 0.01
            depth = (outer - 7 * (1 - tip) - r) / thick
            if not 0 <= depth <= 1:
                return None
            streak = grain((behind / math.tau + 1) * 40, r / 2.4)
            if streak < (1 - k) * 0.55 + fade * 0.5 + 0.25 * depth - 0.15:
                return None
            return shade(colors, 1.08 - 0.85 * depth - 0.3 * (1 - k))

        paint(left + 128 * f, top, 128, 128, pixel)


# The blades of the knight, one row per look: base, four forms, dragon.
# Dark rim, deep, body, light, white-hot core. Echoes are the smaller blades that follow the first.
BLADES = [
    ("0e1626 2b4a74 6fa3cf cfe6f5 ffffff".split(), dict(thick=20, echoes=0)),
    ("0b1633 1f4f9e 3f9bea b4e4ff ffffff".split(), dict(thick=21, echoes=1)),
    ("2a1008 8f3d12 e58a1f ffd873 fffbe6".split(), dict(thick=22, echoes=1)),
    ("33200a a8701a f2bf3e fff0a8 ffffff".split(), dict(thick=23, echoes=2)),
    ("12060f 5c0c1c d42a30 ffb45a fff6dc".split(), dict(thick=25, echoes=2, void=True)),
    ("220806 8a1a0c ee5a18 ffc046 fff8d0".split(), dict(thick=24, echoes=1, flames=True)),
]
HALF = math.pi / 8  # Half the angle of the blow. The tips thin out a little beyond it.
TIP, TAIL = 0.16, 0.5


def ink(left, top, width, height, dark, alpha=235):
    """A dark rim around everything bright in a cell, so that it reads on every floor."""
    box = atlas.crop((left, top, left + width, top + height))
    solid = box.getchannel("A").point(lambda a: 255 if a > 200 else 0).load()
    for y in range(height):
        for x in range(width):
            if solid[x, y]:
                continue
            around = ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))
            if any(0 <= i < width and 0 <= j < height and solid[i, j] for i, j in around):
                box.putpixel((x, y), rgba(dark)[:3] + (alpha,))
    atlas.paste(box, (left, top))


def edge_tone(colors, depth, void=False):
    """Across a blade: a colored edge, the white-hot core, then darker towards the back."""
    if void:  # A black heart between burning edges.
        steps = ((0.1, 2), (0.34, 4), (0.46, 3), (0.56, 2), (0.84, 0), (0.93, 1), (9, 2))
    else:
        steps = ((0.08, 3), (0.42, 4), (0.62, 3), (0.84, 2), (9, 1))
    return rgba(colors[next(tone for limit, tone in steps if depth < limit)])


def rim_gap(r, reach):
    return (reach - r) / 20


def cleave(left, top, colors, thick, echoes, void=False, flames=False):
    """The blow itself. The hero stands at (8, 56) and strikes to the right, sweeping downwards."""
    streaks, lick = Noise(91), Noise(92)
    # How much of the sweep is done, how thick the blade is and how far it has fallen apart.
    frames = ((0.62, 0.75, 0), (1, 1.1, 0), (1, 1, 0.1), (1, 0.9, 0.3), (1, 0.8, 0.43), (1, 0.7, 0.53), (1, 0.6, 0.64))
    for f, (sweep, weight, decay) in enumerate(frames):
        blades = [(62, thick, 0)] + [(62 - 21 * (i + 1), thick * (0.5 - 0.1 * i), i + 1) for i in range(echoes)]

        def pixel(x, y):
            x += 40  # paint() measures from the middle of the cell.
            r, angle = math.hypot(x, y), math.atan2(y, x)
            for reach, full, late in blades:
                if f < late:
                    continue
                # 0 at the start of the sweep, 1 at the point. Strands trail back unevenly, like a brush.
                s = (angle + HALF + TAIL) / (2 * HALF + TAIL + TIP) / sweep
                s -= 0.3 * max(0, streaks(r / 1.5 + 300, late) - 0.35) * (rim_gap(r, reach) > 0.12)
                if not 0 < s < 1:
                    continue
                body = full * weight * (((1 - s) / 0.28) ** 0.6 if s > 0.72 else (s / 0.72) ** 1.5)
                rim = reach + (5 * (lick(angle * 9 + 40, f * 0.8) - 0.6) + 2 if flames else 0)
                depth = (rim - r) / max(body, 0.6)
                if not 0 <= depth <= 1:
                    continue
                # It breaks into strands along the sweep, first at the back.
                strand = 0.75 * streaks(r / 2.1 + 60 * late, angle * 5 + 40) + 0.25 * streaks(r / 2 + 9, angle * 16 + 80)
                if strand < decay * (0.75 + 0.5 * depth + 0.4 * (1 - s)):
                    continue
                return edge_tone(colors, min(1, depth + decay * 0.45), void and late == 0)
            # Air torn along behind the blade.
            if 1 <= f <= 3 and 24 < r < 58 and abs(angle) < HALF * 1.05:
                if streaks(r / 1.6 + 200, angle * 2.5 + 40) > 0.7 + 0.05 * f:
                    return rgba(colors[3])[:3] + (150 - 30 * f,)
            return None

        paint(left + 96 * f, top, 96, 112, pixel)
        if f < 5:
            ink(left + 96 * f, top, 96, 112, colors[0])


def gash(left, top, colors):
    """A foe is cut open. The blow comes from the left, and splinters fly to the right."""
    rng = random.Random(17)
    shards = [(-1.05 + 0.3 * i + rng.uniform(-0.1, 0.1), rng.uniform(17, 31), rng.uniform(1.3, 2.6)) for i in range(8)]
    lean = 1.22  # The cut runs steeply across the body.
    for f in range(5):
        t = f / 4

        def pixel(x, y):
            along = x * math.cos(lean) + y * math.sin(lean)
            side = abs(-x * math.sin(lean) + y * math.cos(lean))
            length = (29, 31, 31, 29, 0)[f]
            width = (7, 5.6, 3.6, 1.7, 0)[f]
            if abs(along) < length:
                w = width * (1 - abs(along) / length) ** 0.8
                if side < w:
                    return rgba(colors[4 if side < w * 0.55 or f == 0 else 3 if f < 3 else 2])
            if f == 0 and math.hypot(x, y) < 6:
                return rgba(colors[4])
            for angle, far, w in shards:
                a = x * math.cos(angle) + y * math.sin(angle)
                b = abs(-x * math.sin(angle) + y * math.cos(angle))
                start, end = 7 + far * t * 0.75, 7 + far * (0.3 + 0.5 * min(1, t * 1.6))
                if f and start < a < end and b < w * (1 - 0.6 * t) * (1 - (a - start) / (end - start)) ** 0.7 + 0.3:
                    return rgba(colors[4 if f == 1 else 3 if f == 2 else 2])
            return None

        paint(left + 64 * f, top, 64, 64, pixel)
        if f < 4:
            ink(left + 64 * f, top, 64, 64, colors[0])


def wave(left, top, colors, void=False):
    """The flying blade of the first form. It points right, with strands of light behind it."""
    flick = Noise(95)
    for f in range(3):

        def pixel(x, y):
            r, angle = math.hypot(x + 6, y), math.atan2(y, x + 6)
            k = abs(angle) / 1.2
            if k < 1:
                depth = (24 - r) / (13 * (1 - k**1.6) + 0.4)
                if 0 <= depth <= 1:
                    return edge_tone(colors, depth, void)
            if abs(y) < 17 and x < 6 - abs(y) * 0.4:
                if flick(y / 1.7 + 50, x / 26 + 9 + f * 1.3) > 0.6 + 0.012 * (6 - x):
                    return rgba(colors[3 if x > -8 else 2])[:3] + (170 if x > -14 else 110,)  # Too faint for a rim.
            return None

        paint(left + 48 * f, top, 48, 48, pixel)
        ink(left + 48 * f, top, 48, 48, colors[0])


def greatsword(left, top, colors):
    """The sword of the last form. It points right and falls from the sky."""

    def pixel(x, y):
        y = abs(y)
        if -26 <= x < 46:  # Blade with a groove and a tapering point.
            w = 7 if x < 32 else 7 * (46 - x) / 14
            if y < w:
                return rgba(colors[1 if y < 1 and x < 24 else 4 if y < 3.5 else 3 if y < 5.2 else 2])
        if -31 <= x < -26 and y < 16 - abs(x + 28.5):
            return rgba(colors[3 if x > -29 else 2])
        if -42 <= x < -31 and y < 2.5:
            return rgba(colors[1 if int(x) % 3 else 2])
        if math.hypot(x + 43, y) < 4:
            return rgba(colors[3])
        return None

    paint(left, top, 96, 40, pixel)
    ink(left, top, 96, 40, colors[0])


for row, palette in enumerate(PALETTES):
    explosion(0, 64 * row, palette)
    comet(256 * row, 448, palette)
    scorch(64 * row, 480, palette)
smoke(576, 0)
spark(576, 64, FIRE)
spark(576, 128, HOLY)
muzzle(576, 192, FIRE)
pillar(0, 256, FIRE)
pillar(512, 256, ABYSS)
pillar(0, 352, VOID)
muzzle(512, 352, HOLY)
spark(256, 480, VOID)
spark(576, 480, ABYSS)
spin(0, 544, STEEL)
spin(0, 672, GILT)
for row, (palette, shape) in enumerate(BLADES):
    cleave(0, 800 + 112 * row, palette, **shape)
    gash(672, 800 + 112 * row, palette)
    wave(144 * row, 1472, palette, shape.get("void", False))
greatsword(672, 868, BLADES[4][0])
OUT.parent.mkdir(parents=True, exist_ok=True)
atlas.save(OUT, optimize=True)
print(OUT, atlas.size, OUT.stat().st_size)
