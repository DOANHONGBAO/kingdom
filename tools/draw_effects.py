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

atlas = Image.new("RGBA", (1024, 800))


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
OUT.parent.mkdir(parents=True, exist_ok=True)
atlas.save(OUT, optimize=True)
print(OUT, atlas.size, OUT.stat().st_size)
