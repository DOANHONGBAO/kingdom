"""Original attacks of the bosses for Kingdom. Run with Python, NumPy and Pillow.

One row for each manner of fighting (enum Style in src/arena/Run.hpp, without None). A row holds what a boss throws,
its blast, its shock wave, its ray and its sign on the ground. Everything is computed from shapes and noise, nothing
is traced. The layout is mirrored in src/arena/BossFx.cpp.
"""

from math import cos, pi, sin, tau
from pathlib import Path
import sys

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[1] / "assets_custom/fx/bossfx.png"
# Where each part of a row begins, its cell and its frames.
SMALL, LARGE, BLAST, WAVE, RAY, SIGN = 0, 128, 320, 768, 864, 960
ROW = 64
# Dark to light.
TONES = {
    "ember": "2a0f14 6b1a1a c23418 f4701e ffb63c fff2b0",
    "abyss": "071a22 0c4048 12797a 2cc2a4 86f2cc f0fff2",
    "scythe": "160a26 3c1866 7a2cc0 b85af4 e6a8ff fff2ff",
    "sand": "2c1a0c 6e4218 b0742a e2ab4c ffdc8c fff8dc",
    "frost": "0c1c3c 1e4c8c 3c8edc 7cccf8 c4f0ff ffffff",
    "sun": "08060e 2a0c1c 8c1c24 f0641c ffc440 fffbd8",
    "rot": "141a0c 3a3a16 6a7c1e a0c832 dcf27c fcffe0",
    "silk": "1a0c1e 4a1c4c 982c80 e05cb0 f6c0e6 ffffff",
    "blade": "24060c 6c0c1c c41c2c ff5444 ffb49c ffffff",
    "rune": "1a1a22 40424e 70747e a0a4a4 48e8f0 e8ffff",
    "crystal": "20103c 5c2490 b03cd0 f47cdc a8f4ff ffffff",
    "feather": "28080c 74141a c8301e f47034 ffc47c fff6dc",
    "gale": "08142c 14387c 2468cc 4ca8f8 a8e4ff ffffff",
}
STYLES = list(TONES)
TONES = {k: [tuple(int(c[i : i + 2], 16) for i in (0, 2, 4)) for c in v.split()] for k, v in TONES.items()}


def noise(x, y, seed, wrap=0):
    """Smooth value noise. With wrap it repeats along x."""
    x, y = np.asarray(x, float), np.asarray(y, float)
    ix, iy = np.floor(x).astype(int), np.floor(y).astype(int)
    fx, fy = x - ix, y - iy
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)

    def cell(a, b):
        a = a % wrap if wrap else a
        h = (a * 374761393 + b * 668265263 + seed * 982451653) & 0xFFFFFFFF
        h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
        return ((h ^ (h >> 16)) & 0xFFFF) / 65535

    top = cell(ix, iy) * (1 - fx) + cell(ix + 1, iy) * fx
    low = cell(ix, iy + 1) * (1 - fx) + cell(ix + 1, iy + 1) * fx
    return top * (1 - fy) + low * fy


class Cell:
    def __init__(self, w, h=None):
        h = h or w
        self.w, self.h = w, h
        y, x = np.mgrid[0:h, 0:w]
        self.x, self.y = (x + .5) / w * 2 - 1, (y + .5) / h * 2 - 1
        self.px, self.py = x, y
        self.r, self.a = np.hypot(self.x, self.y), np.arctan2(self.y, self.x)
        self.rgba = np.zeros((h, w, 4), np.uint8)

    def put(self, mask, color, alpha=255):
        self.rgba[mask] = (*color, alpha)

    def shade(self, mask, value, tones, alpha=255):
        """Flat bands of color. Value runs from 0, dark, to 1, light."""
        idx = np.clip((np.asarray(value) * len(tones)).astype(int), 0, len(tones) - 1)
        table = np.array(tones, np.uint8)
        full = np.broadcast_to(idx, mask.shape)
        self.rgba[mask, :3] = table[full[mask]]
        self.rgba[mask, 3] = alpha

    def poly(self, points):
        """Inside of a polygon in cell coordinates."""
        inside = np.zeros(self.x.shape, bool)
        n = len(points)
        for i in range(n):
            (x0, y0), (x1, y1) = points[i], points[(i + 1) % n]
            if y0 == y1:
                continue
            cross = (self.y < y0) != (self.y < y1)
            inside ^= cross & (self.x < (x1 - x0) * (self.y - y0) / (y1 - y0) + x0)
        return inside

    def line(self, points, wide, thin=None):
        """Distance to a path, as a mask that tapers from wide to thin."""
        thin = wide if thin is None else thin
        mask = np.zeros(self.x.shape, bool)
        n = len(points) - 1
        for i in range(n):
            (x0, y0), (x1, y1) = points[i], points[i + 1]
            dx, dy = x1 - x0, y1 - y0
            t = np.clip(((self.x - x0) * dx + (self.y - y0) * dy) / max(1e-6, dx * dx + dy * dy), 0, 1)
            k = (i + t) / n
            mask |= np.hypot(self.x - x0 - t * dx, self.y - y0 - t * dy) < wide + (thin - wide) * k
        return mask

    def outline(self, color, alpha=255, times=1):
        for _ in range(times):
            solid = self.rgba[..., 3] > 90
            near = solid.copy()
            near[1:] |= solid[:-1]
            near[:-1] |= solid[1:]
            near[:, 1:] |= solid[:, :-1]
            near[:, :-1] |= solid[:, 1:]
            self.put(near & ~solid & (self.rgba[..., 3] < 200), color, alpha)
        return self


# --- What they throw. Everything flies to the right. ---

def shot_ember(c, f, t):
    tail = noise(c.x * 3 + f * 1.5, c.y * 4, 3)
    flame = (np.abs(c.y) < (.5 + .42 * c.x + .42 * (tail - .5)) * (c.x < .2)) & (c.x > -.95)
    c.shade(flame, .35 + .5 * (c.x + 1) / 2 + .35 * tail - np.abs(c.y) * .5, t[2:6])
    rock = np.hypot(c.x - .22, c.y) < .5 + .07 * np.sin(5 * np.arctan2(c.y, c.x - .22) + 1)
    crack = np.abs(noise(c.x * 3.4 + 7, c.y * 3.4, 5) - .5)
    c.shade(rock, .75 - .9 * np.hypot(c.x - .32, c.y + .16), t[0:3])
    c.put(rock & (crack < .11), t[4])
    c.put(rock & (crack < .045), t[5])
    c.outline(t[4]).outline(t[0])


def shot_abyss(c, f, t):
    for k, s in enumerate((-1, 0, 1)):
        path = [(-.1 - .8 * u, s * .3 * (1 - u * .3) + .17 * sin(u * 7 - f * pi / 2 + k)) for u in np.linspace(0, 1, 9)]
        c.put(c.line(path, .15, .04), t[2 if s else 3])
    d = np.hypot(c.x - .25, c.y)
    c.shade(d < .56, .95 - 1.25 * np.hypot(c.x - .36, c.y + .16), t[1:5])
    lids = (d < .47) & (np.abs(c.y + .08 * (c.x - .3)) < .3 * np.sqrt(np.clip(1 - ((c.x - .3) / .44) ** 2, 0, 1)))
    c.put(lids, t[0])
    c.put(lids & (np.abs(c.y + .08 * (c.x - .3)) < .22 * np.sqrt(np.clip(1 - ((c.x - .3) / .4) ** 2, 0, 1))), (255, 226, 92))
    c.put(lids & (np.abs(c.x - .32) < .075), t[0])
    c.outline(t[4]).outline(t[0])


def shot_scythe(c, f, t):
    turn = f * pi / 2
    x, y = c.x * cos(turn) + c.y * sin(turn), -c.x * sin(turn) + c.y * cos(turn)
    for flip in (1, -1):
        u, v = x * flip, y * flip
        moon = (np.hypot(u, v) < .92) & (np.hypot(u + .46, v - .22) > .86) & (np.abs(np.remainder(np.arctan2(v, u) + .35 + pi, tau) - pi) < 1.02)
        c.shade(moon, 1.6 - np.hypot(u + .42, v - .26) * .95, t[2:6][::-1])
    c.shade(c.r < .2, 1 - c.r * 3, t[2:5])
    c.put(c.r < .09, t[5])
    c.outline(t[0])


def shot_sand(c, f, t):
    # Blood red and black, for gold would drown in the desert.
    t = [tuple(int(h[i : i + 2], 16) for i in (0, 2, 4)) for h in "1c0610 5c0c24 a81c34 f04838 ffd460 fffbe0".split()]
    for k in range(7):
        a = k * 1.9 + f * 1.6
        x, y = -.28 - .1 * k, (.08 + .06 * k) * sin(a) * 1.6
        c.put(np.maximum(abs(c.x - x), abs(c.y - y)) < .085, t[3 + k % 2])
    bulb = np.hypot((c.x + .12) * .85, c.y) < .42
    c.shade(bulb, .95 - 1.2 * np.hypot(c.x + .05, c.y + .18), t[1:5])
    hook = c.poly([(.08, -.38), (.45, -.32), (.95, .06), (.5, .0), (.32, .12), (.1, .36)])
    c.shade(hook, .5 - c.y * 1.1, t[3:6])
    c.put(bulb & (np.abs(c.x + .22) < .05), t[1])
    c.outline(t[5]).outline(t[0])


def shot_frost(c, f, t):
    body = c.poly([(-.92, 0), (-.5, -.34), (.4, -.36), (.96, 0), (.4, .36), (-.5, .34)])
    c.shade(body, np.where(c.y < -.1, .95, np.where(c.y < .13, .7, .3)) + .1 * (c.x > .4), t[2:6])
    c.put(body & (np.abs(c.x + .9 - .45 * f - c.y * .6) < .07), t[5])
    for s in (-1, 1):
        c.shade(c.poly([(-.35, s * .28), (-.8, s * .74), (.12, s * .34)]), .7 if s < 0 else .3, t[2:5])
    c.outline(t[5] if c.w > 40 else t[4]).outline(t[0])


def shot_sun(c, f, t):
    rays = .68 + .24 * np.maximum(0, np.cos(c.a * 8 + f * pi / 2 + 1.3 * np.sin(c.r * 5))) ** 2
    c.shade(c.r < rays, 1.5 - c.r * 1.35, t[2:6])
    c.put(c.r < .6, t[5])
    c.put(c.r < .5, t[0])
    c.put((c.r < .42) & (c.r > .3) & (np.abs(np.remainder(c.a - f * pi / 2, tau) - pi) < .7), t[2])
    c.outline(t[1])


def shot_rot(c, f, t):
    turn = f * .2
    for k in range(7):
        a = turn + tau * k / 7
        q = a + pi / 2
        c.put(c.poly([(.42 * cos(a) + .16 * cos(q), .42 * sin(a) + .16 * sin(q)), (.95 * cos(a), .95 * sin(a)),
                      (.42 * cos(a) - .16 * cos(q), .42 * sin(a) - .16 * sin(q))]), t[4 if k % 2 else 3])
    c.shade(c.r < .56, .9 - 1.1 * np.hypot(c.x + .12, c.y + .18) + .15 * (noise(c.x * 4, c.y * 4, 9) - .5), t[1:4])
    mouth = np.abs(c.y + .1 * np.sin(c.x * 14)) < .09
    c.put((c.r < .42) & mouth, t[5])
    c.outline(t[0])


def shot_silk(c, f, t):
    for k, s in enumerate((-1, 1)):  # Hooked legs that clutch the air.
        for q in range(3):
            x = .42 - .34 * q
            kick = .08 * sin(f * pi / 2 + q * 2 + k)
            c.put(c.line([(x, s * .2), (x + .1 + kick, s * .66), (x - .18 + kick, s * .9)], .085, .05), t[4])
    c.shade(np.hypot((c.x + .2) * .86, c.y) < .5, .85 - 1.1 * np.hypot(c.x + .12, c.y + .2), t[0:4])
    c.shade(np.hypot(c.x - .45, c.y * 1.1) < .3, .9 - 1.4 * np.hypot(c.x - .5, c.y + .1), t[1:4])
    c.put((np.abs(c.x + .22) + np.abs(c.y) * .8 < .3) & (np.abs(c.y) > .1 * np.abs(np.sin(c.x * 9))), t[5])
    c.put((np.abs(c.x + .22) + np.abs(c.y) * .8 < .15), t[2])
    c.put((np.hypot(c.x - .58, np.abs(c.y) - .13) < .075), t[5])
    c.outline(t[5]).outline(t[0])


def shot_blade(c, f, t):
    grow = 1 + .04 * (f % 2)
    moon = (np.hypot((c.x + .35) * .9, c.y) < 1.0 * .97) & (np.hypot((c.x + .82) * .8, c.y * .93) > .98 / grow) & (c.x > -.7)
    edge = np.hypot((c.x + .35) * .9, c.y)
    c.shade(moon, (edge - .52) * 2.1, t[2:6])
    for k in range(3):
        y = (-.42, .06, .4)[k] + .06 * ((f + k) % 3 - 1)
        c.put((np.abs(c.y - y) < .045) & (c.x < .12) & (c.x > -.85 + .15 * k), t[3])
    c.outline(t[0])


def shot_rune(c, f, t):
    x, y = c.x, c.y
    cube = np.maximum(abs(x), abs(y)) < .66
    c.shade(cube, .3 + .5 * (y < -.4) + .25 * (x > .4) + .25 * noise(x * 4, y * 4, 21), t[1:4])
    c.put(cube & ((np.maximum(abs(x), abs(y)) > .54) & ((x + y) > .55)), t[1])
    glyph = (abs(abs(x) + abs(y) - .34) < .075) | ((abs(x) < .06) & (abs(y) < .46)) | ((abs(y) < .06) & (abs(x) < (.12, .3, .46, .3)[f]))
    c.put(cube & glyph, t[4])
    c.put(cube & (abs(x) + abs(y) < .13), t[5])
    c.outline(t[4]).outline(t[0])


def shot_crystal(c, f, t):
    wide, tall = ((.66, .66), (.8, .54), (.66, .66), (.54, .78))[f]
    d = np.hypot(c.x / wide, c.y / tall)
    c.shade(d < 1, .9 - .75 * np.hypot(c.x / wide - .1, c.y / tall + .3), t[1:4])
    gem = np.abs(c.x) / .3 + np.abs(c.y) / .44
    c.shade(gem < 1, .35 + .5 * (c.x < 0) - c.y * .5, t[3:6])
    c.put((np.hypot(c.x + wide * .45, c.y + tall * .5) < .12), t[5])
    c.outline(t[4]).outline(t[0])


def shot_feather(c, f, t):
    bend = .16 * sin(f * pi / 2)
    mid = bend * (c.x * c.x * 2 - .6)
    half = .4 * np.sqrt(np.clip(1 - ((c.x - .08) / .9) ** 2, 0, 1)) * (1 - .25 * c.x)
    v = np.abs(c.y - mid)
    split = np.sin(c.x * 15 + v * 14) > .93
    body = (v < half) & ~((v > .16) & split)
    c.shade(body, .85 - 1.3 * v + .28 * (c.x > .35) - .25 * (c.y > mid), t[1:6])
    c.put((v < .055) & (np.abs(c.x) < .95), t[5])
    c.outline(t[5] if c.w > 40 else t[4]).outline(t[0])


def keg(c, f):
    """A powder barrel with a burning fuse and a skull."""
    wood, iron = [(52, 26, 20), (92, 44, 28), (140, 70, 38), (188, 104, 54)], [(34, 34, 48), (84, 86, 104), (150, 154, 170)]
    y = c.y - .14
    half = .56 + .1 * np.sqrt(np.clip(1 - (y / .75) ** 2, 0, 1))
    body = (np.abs(c.x) < half) & (np.abs(y) < .7)
    c.shade(body, .72 - np.abs(c.x + .2) * .75 - .2 * (np.abs(np.sin(c.x * 11)) < .2), wood)
    for q in (-.5, .5):
        c.shade(body & (np.abs(y - q) < .1), .85 - np.abs(c.x + .2), iron)
    lid = np.hypot(c.x / .56, (y + .68) / .2) < 1
    c.shade(lid, .65 - (y + .68) * 2, wood[1:])
    skull = (np.hypot(c.x, y + .06) < .25) | ((np.abs(c.x) < .14) & (y > 0) & (y < .3))
    c.put(skull, (255, 236, 200))
    c.put((np.hypot(np.abs(c.x) - .11, y + .04) < .075) | ((np.abs(c.x) < .03) & (y > .1) & (y < .3)), (60, 14, 16))
    c.put(c.line([(0, -.6), (.1, -.78), (.02, -.88)], .05), (216, 190, 140))
    c.outline((20, 10, 16))
    spark = np.abs(c.x - .02) + np.abs(c.y + .88) + .05 * f % .1
    c.put(spark < .2, (255, 122, 42))
    c.put(spark < .1, (255, 250, 200))


# --- Blasts. Seven frames, seen from above and in front. The ground lies a little below the middle. ---

def life(f):
    return (f + .5) / 7


def drops(c, f, t, seed, n, reach, size, squash=.8, lift=.5, tones=(3, 4, 5)):
    k = life(f)
    rng = np.random.default_rng(seed)
    for i in range(n):
        a, far, big = rng.uniform(0, tau), rng.uniform(.45, 1), rng.uniform(.6, 1.2)
        d = reach * far * (1 - (1 - k) ** 2)
        x, y = d * cos(a), d * sin(a) * squash - lift * far * sin(pi * k) + .1
        s = size * big * (1 - k * .75)
        if s > .025:
            c.put(np.maximum(abs(c.x - x), abs(c.y - y)) < s, t[tones[i % len(tones)]])


def blast_fire(c, f, t):
    k = life(f)
    n = noise(c.x * 3 + 9, c.y * 3 + 2 + k * 3, 31) * .6 + noise(c.x * 6, c.y * 6 + k * 5, 32) * .4
    reach = .95 * (1 - (1 - k) ** 2.4)
    edge = reach * (.72 + .5 * n)
    hole = max(0, k - .35) * 1.5
    body = (c.r < edge) & (n > hole * 1.0)
    c.shade(body, 1.25 - c.r / max(.1, reach) * .75 - k * .85 + .35 * n, t[1:6])
    rng = np.random.default_rng(4)
    for i in range(7):  # Lumps of slag.
        a = tau * i / 7 + rng.uniform(-.3, .3)
        d = 1.0 * rng.uniform(.6, .95) * (1 - (1 - k) ** 2)
        x, y, s = d * cos(a), d * sin(a) * .85 - .3 * sin(pi * k), .1 * (1 - .6 * k)
        q = abs(c.x - x) + abs(c.y - y)
        c.put(q < s * 1.5, t[0])
        c.put(q < s * .7, t[4])


def blast_spikes(c, f, t, seed, n, thorn=False):
    """Ice, crystals or roots shoot out of the ground, then break."""
    k = life(f)
    grow = min(1, k * 2.6) if k < .62 else 1 - (k - .62) * .8
    rng = np.random.default_rng(seed)
    order = sorted(((tau * i / n + rng.uniform(-.2, .2), rng.uniform(.75, 1.05), i % 2) for i in range(n)), key=lambda q: sin(q[0]))
    for a, tall, inner in order:
        base = .2 if inner else .42
        x0, y0 = base * cos(a), .22 + base * .65 * sin(a)
        reach = tall * grow * (.62 if inner else .56)
        lean = cos(a) * .52
        tip = (x0 + lean * reach * 1.2, y0 - reach * (1.15 if inner else .9) + max(0, sin(a)) * reach * .55)
        w = .15 * (.6 + .4 * grow)
        if thorn:
            mid = ((x0 + tip[0]) / 2 - .22 * cos(a) + .08, (y0 + tip[1]) / 2)
            path = [(x0 * (1 - u) ** 2 + 2 * mid[0] * u * (1 - u) + tip[0] * u * u, y0 * (1 - u) ** 2 + 2 * mid[1] * u * (1 - u) + tip[1] * u * u) for u in np.linspace(0, 1, 8)]
            c.put(c.line(path, w * .95 + .035, .05), t[0])
            c.put(c.line(path, w * .8, .015), t[2])
            c.put(c.line([(x - .035, y) for x, y in path], w * .35, .005), t[3])
        else:
            c.put(c.poly([(x0 - w - .05, y0 + .05), (tip[0], tip[1] - .07), (x0 + w + .05, y0 + .05)]), t[0])
            c.put(c.poly([(x0 - w, y0), tip, (x0 + w, y0)]), t[2])
            c.put(c.poly([(x0 - w, y0), tip, (x0 + w * .1, y0)]), t[4])
            c.put(c.poly([(x0 - w * .75, y0), tip, (x0 - w * .4, y0)]), t[5])
    if k > .62:  # It breaks: holes grow.
        c.rgba[noise(c.x * 5 + 3, c.y * 5, seed) < (k - .55) * 1.55] = 0
    drops(c, f, t, seed + 1, 16, .95, .07)


def blast_dust(c, f, t):
    """A geyser of sand with a rolling collar."""
    k = life(f)
    n = noise(c.x * 4 + 5, c.y * 4 + k * 4, 51) * .65 + noise(c.x * 9, c.y * 9 + k * 6, 52) * .35
    d = np.hypot(c.x, (c.y - .28) / .62)
    reach = .95 * (1 - (1 - k) ** 2)
    collar = (np.abs(d - reach * .82) < .24 * (1.1 - k * .6) * (.55 + n)) & (n > k * .62)
    c.shade(collar, .25 + .75 * n - k * .15 - (c.y - .28) * .3, t[1:5])
    rise = 1.2 * sin(pi * min(1, k * 1.15) ** .7) if k < .87 else .15
    wide = .16 + .3 * k + .22 * np.clip((.28 - c.y), 0, 1) ** 1.5
    col = (np.abs(c.x + .08 * np.sin(c.y * 7 + f)) < wide * (.65 + .6 * n)) & (c.y < .34) & (c.y > .28 - rise * (.8 + .3 * n)) & (n > k * .55)
    c.shade(col, .3 + .85 * n - np.abs(c.x) * .7 - k * .1, t[1:6])
    drops(c, f, t, 53, 22, 1, .06, .7, .6)


def blast_splash(c, f, t):
    """A crown of dark water, and arms that reach out of it."""
    k = life(f)
    d = np.hypot(c.x, (c.y - .24) / .6)
    reach = .9 * (1 - (1 - k) ** 2)
    c.shade((d < reach) & (d > reach * k * 1.05), .75 - d * .6 + .3 * noise(c.x * 6, c.y * 8 - k * 5, 61), t[0:4], 230)
    c.put((np.abs(d - reach) < .055) & (k < .8), t[4])
    tall = sin(pi * min(1, k * 1.05))
    for i in range(6):
        a = tau * i / 6 + .4
        x0, y0 = reach * .62 * cos(a), .24 + reach * .36 * sin(a)
        path = [(x0 + (.3 * cos(a) + .13 * sin(u * 5 + i + k * 6)) * u, y0 - .82 * tall * u) for u in np.linspace(0, 1, 9)]
        if tall > .15:
            c.put(c.line(path, .15, .055), t[0])
            c.put(c.line(path, .105, .02), t[2])
            c.put(c.line([(x - .025, y) for x, y in path], .04, .01), t[4])
    drops(c, f, t, 62, 18, 1, .07, .7, .7)


def blast_slashes(c, f, t, cuts, soul):
    k = life(f)
    for i, (turn, off) in enumerate(cuts):
        u = (k - .09 * i) / (1 - .09 * i)
        if u <= 0:
            continue
        x, y = c.x * cos(turn) + c.y * sin(turn), -c.x * sin(turn) + c.y * cos(turn) - off
        y = y - .22 * (x * x - .3)
        head = min(1, u * 3.2)
        fat = .2 * np.clip(1 - (x / .98) ** 2, 0, 1) * (1 - max(0, u - .3) / .7) ** 1.2
        shown = (np.abs(x) < .98) & (x < -1 + 2 * head) & (np.abs(y) < fat)
        c.put((np.abs(x) < 1) & (x < -1 + 2 * head) & (np.abs(y) < fat + .045) & (fat > .01), t[0])
        c.shade(shown, 1.05 - np.abs(y) / np.maximum(fat, .01) * .8, t[2:6])
    if soul:  # Wisps leave the wound.
        for i in range(5):
            a = tau * i / 5 + .7
            path = [(d * cos(a + .8 * d), d * sin(a + .8 * d) * .85 - .2 * k) for d in np.linspace(.2 + .4 * k, .35 + .65 * k, 6)]
            if k < .85:
                c.put(c.line(path, .02, .085 * (1.1 - k)), t[3 if i % 2 else 4])
    drops(c, f, t, 71, 16, 1, .06, .9, .15)


def blast_sun(c, f, t):
    k = life(f)
    reach = .95 * (1 - (1 - k) ** 2.2)
    flare = reach * (.72 + .28 * np.abs(np.cos(c.a * 6 + k * 2)) ** 3 + .12 * noise(c.a * 3, c.r * 3, 81))
    core = reach * (.42 + .5 * k)
    c.shade((c.r < flare) & (c.r > core * .9), 1.35 - (c.r - core) * 1.4 - k * .75, t[1:6])
    c.put((c.r < core) & (c.r > core * .86) & (k < .8), t[5])
    if k < .75:
        c.put(c.r < core * .86, t[0])
    drops(c, f, t, 82, 14, 1, .07, 1, 0)


def blast_web(c, f, t):
    k = life(f)
    reach = .95 * min(1, (1 - (1 - k) ** 3) * 1.15)
    spokes = 9
    sector = np.remainder(c.a, tau / spokes) - pi / spokes
    fade = k > .6
    strands = (np.abs(np.sin(c.a * spokes / 2)) * c.r * 2 / spokes < .024) & (c.r < reach)
    bow = c.r * (1 + .2 * (1 - (sector * spokes / pi) ** 2))  # The threads sag between the spokes.
    rings = np.zeros(c.r.shape, bool)
    for q in (.24, .46, .68, .9):
        rings |= np.abs(bow - q) < .028
    web = strands | (rings & (c.r < reach))
    c.put(web, t[5 if k < .45 else 4], 255)
    c.outline(t[1], 150)
    burst = max(0, .55 - k) * 1.2
    c.shade(c.r < burst, 1 - c.r / max(burst, .01) * .8, t[2:6])
    if fade:
        c.rgba[noise(c.x * 6, c.y * 6, 91) < (k - .5) * 1.7] = 0
    drops(c, f, t, 92, 14, 1, .055, .9, .2, (2, 3, 4))


def blast_slabs(c, f, t):
    """Blocks of the floor jump up around a glowing seal."""
    k = life(f)
    d = np.maximum(abs(c.x), abs((c.y - .12) / .8))
    seal = (np.abs(d - .8 * min(1, k * 2.2)) < .05) | (np.abs(d - .45 * min(1, k * 2.2)) < .04)
    if k < .85:
        c.put(seal, t[4])
    hop = sin(pi * min(1, k * 1.08))
    rng = np.random.default_rng(101)
    spots = sorted(((i, j) for i in (-1, 0, 1) for j in (-1, 0, 1)), key=lambda q: q[1])
    for i, j in spots:
        far = .46 + .14 * k
        tall = hop * rng.uniform(.4, .8) * (1.15 if (i, j) == (0, 0) else .8)
        x, y, s = i * far + rng.uniform(-.05, .05), .2 + j * far * .72 - tall, .19 * (1 - .35 * max(0, k - .5) * 2)
        if k > .9:
            continue
        side = (np.abs(c.x - x) < s) & (c.y > y) & (c.y < y + s * 1.25)
        top = (np.abs(c.x - x) < s) & (np.abs(c.y - y) < s * .62)
        c.put((np.abs(c.x - x) < s + .04) & (c.y > y - s * .62 - .04) & (c.y < y + s * 1.25 + .04), t[0])
        c.put(side, t[1])
        c.put(top, t[3])
        c.put(top & (np.abs(c.x - x) + np.abs(c.y - y) * 1.6 < s * .62), t[4])
        c.put(side & (np.abs(c.x - x) < s * .2), t[4])
    drops(c, f, t, 102, 16, 1, .06, .8, .5, (2, 3, 4))


def blast_whirl(c, f, t):
    """A small whirlwind that throws feathers."""
    k = life(f)
    reach = .95 * (1 - (1 - k) ** 1.8)
    d = np.hypot(c.x, (c.y - .1) / .82)
    swirl = np.sin(c.a * 3 - d * 9 + k * 13)
    c.shade((d < reach) & (d > reach * .25 * k) & (swirl > .25 + k * .6), .45 + .5 * swirl - d * .3, t[2:6])
    rng = np.random.default_rng(111)
    for i in range(8):
        a = tau * i / 8 + k * 2.6 + rng.uniform(-.2, .2)
        q = .95 * rng.uniform(.62, 1) * (1 - (1 - k) ** 2)
        x, y, s = q * cos(a), .05 + q * .85 * sin(a), .24 * (1 - .6 * k)
        b = a + 1.9
        u, v = (c.x - x) * cos(b) + (c.y - y) * sin(b), -(c.x - x) * sin(b) + (c.y - y) * cos(b)
        leaf = np.hypot(u / s, v / (s * .4))
        c.put(leaf < 1.35, t[0])
        c.put(leaf < 1, t[3 if i % 2 else 4])
        c.put((leaf < 1) & (np.abs(v) < .025), t[5])


# --- Shock waves: a piece of the ring that runs to the right. The blow itself is the bright crest. ---

def crest(c, f, t, style):
    x, y = c.px + .5, c.py + .5  # 32 pixels each way. The crest lies on x = 19, and is as thick as the blow.
    y0 = y / 32
    n = noise(x / 4 - f * 1.3, y0 * 8, 121, 0) * .5 + noise(x / 7 - f, np.remainder(y0 * 4, 4), 122) * .5
    beat = np.sin(y0 * tau + f * tau / 3)
    if style in ("ember", "sand", "abyss", "sun"):
        front = 25 + 1.6 * beat + 2.2 * (n - .5)
        tail = {"ember": 15, "sand": 22, "abyss": 15, "sun": 13}[style]
        depth = front - x
        body = (depth > 0) & (depth < tail * (.55 + .75 * n)) & ~((depth > 10) & (n < .42))
        value = 1.1 - depth / tail * (.75 if style == "sand" else 1.0) + .3 * (n - .5)
        c.shade(body, value, t[1:6])
        if style == "sand":  # Grains fly ahead and a dark furrow stays.
            c.put((depth < 0) & (depth > -5) & (noise(x * 1.1 + f * 5, y * 1.1, 123) > .78), t[4])
            c.put(body & (depth > 5) & (np.sin(y * .8 + depth * .6 + f) > .86), t[1])
        elif style == "abyss":
            c.put((np.abs(depth - 2) < 1.2), t[5])
            c.put(body & (np.abs(depth - 8 - 2 * np.sin(y0 * tau * 2)) < 1), t[4])
        elif style == "sun":
            c.put((depth > 4.5) & (depth < 9.5), t[0])
            c.put((np.abs(depth - 4) < 1) | (np.abs(depth - 10) < 1), t[4])
        else:
            for q in (6, 22):
                c.put(np.hypot(x - 14 - f, y - q) < 2.6, t[0])
        return
    if style in ("frost", "crystal", "rot"):
        c.shade((np.abs(x - 17) < 4) & (n > .3), .5 + .5 * n, t[1:4])
        for i, (at, tall, w) in enumerate(((3, 11, 4), (9, 15, 4.6), (16, 12, 4), (22, 16, 4.8), (29, 12, 4))):
            tall += (f + i) % 3 - 1
            for shift in (0,):
                k = (x - 12) / tall
                near = np.abs(np.remainder(y - at + 16, 32) - 16)
                spike = (k > 0) & (k < 1) & (near < w * (1 - k))
                side = np.remainder(y - at + 16, 32) - 16
                c.put((k > -.1) & (k < 1.1) & (near < w * (1 - k) + 1) & ~spike, t[0])
                c.put(spike, t[2])
                c.put(spike & (side < 0), t[4 if style != "rot" else 3])
                c.put(spike & (np.abs(side + .8) < .8) & (k > .1), t[5 if style != "rot" else 4])
        return
    if style in ("scythe", "blade"):
        arc = 25 - 5.5 * np.abs(np.sin((y0 + f / 3) * pi)) ** 1.0
        depth = arc - x + 3
        c.put((depth > -1) & (depth < 11), t[0])
        c.shade((depth > 0) & (depth < 10), 1.05 - depth / 10, t[2:6])
        streak = (depth > 9) & (depth < 20) & (np.sin(y * 1.4 + f * 2) > .75) & (x > 3)
        c.put(streak, t[3])
        return
    if style == "silk":
        for q in (0, 16):
            near = np.abs(np.remainder(y - q + 16, 32) - 16)
            c.put((near < 1.2) & (x > 5) & (x < 25), t[4])
        for q in (24, 18, 12):
            sag = q - 3 * np.abs(np.cos(y0 * tau))
            c.put(np.abs(x - sag) < (1.9 if q == 24 else 1.1), t[5 if q == 24 else 3])
        c.outline(t[1], 220)
        c.put((np.abs(x - 24.5 + 3 * np.abs(np.cos(y0 * tau))) < 1.5), t[5])
        return
    if style == "rune":
        for i, q in enumerate((0, 16)):
            rise = (f + i) % 3
            box = (y > q + 1) & (y < q + 15) & (x > 11 + rise) & (x < 24 + rise)
            c.put((y > q) & (y < q + 16) & (x > 10 + rise) & (x < 25 + rise), t[0])
            c.shade(box, .2 + .8 * (x > 20 + rise) + .2 * n, t[1:4])
            u, v = x - 17 - rise, y - q - 8
            c.put(box & (np.abs(np.abs(u) + np.abs(v) - 3.5) < 1), t[4])
        c.put((np.abs(x - 7) < 1) & (np.remainder(y, 8) < 5), t[4])
        return
    # Feathers in the wind.
    for i in range(3):
        a = np.sin(y0 * tau + i * 2.1 + f * 2.1)
        c.put(np.abs(x - (22 - 6 * i) - 2 * a) < (2.2 - .5 * i), t[5 - i])
    for q in (5, 21):
        u, v = x - 17 - f, np.remainder(y - q + 16, 32) - 16
        leaf = np.hypot((u + v * .6) / 8, (v - u * .5) / 3.4)
        c.put(leaf < 1.35, t[0])
        c.put(leaf < 1, t[3])
        c.put((leaf < 1) & (np.abs(v - u * .5) < .8), t[5])


# --- Rays: tiles that repeat every 32 pixels. Two thirds of the height is what burns. ---

def ray(c, f, t, style):
    x, y = c.px + .5, c.py + .5
    u, v = x / 32, (y - 16) / 16
    n = noise(u * 8 - f * 2.67, v * 4 + 4, 131, 8)
    wave = np.sin(u * tau - f * tau / 3)
    d = np.abs(v)
    if style in ("ember", "sun", "sand", "abyss"):
        rough = {"ember": .3, "sun": .16, "sand": .42, "abyss": .22}[style]
        mid = .12 * wave if style == "abyss" else 0
        d = np.abs(v - mid)
        body = d < .8 + rough * (n - .5)
        c.shade(body, 1.12 - d * 1.05 + rough * (n - .5), t[1:6])
        if style == "sun":
            c.put(d < .3 + .06 * wave, t[0])
        if style == "sand":
            c.put(body & (noise(u * 16 - f * 5.33, v * 9, 132, 16) > .74), t[2])
        if style == "abyss":
            c.put(np.abs(v + .42 * wave) < .08, t[2])
            c.put(np.abs(v - .42 * wave) < .08, t[1])
    elif style in ("frost", "crystal"):
        c.shade(d < .74, 1.1 - d, t[1:6])
        zig = np.abs(np.remainder(u * 4 + f / 3, 1) - .5) * 2
        c.put((d > .5) & (d < .55 + .4 * zig), t[3])
        c.put((d > .5 + .4 * zig) & (d < .62 + .4 * zig), t[5])
        c.put(d < .2, t[5])
    elif style in ("scythe", "blade", "silk"):
        c.shade(d < .68 + .06 * wave, 1.1 - d * 1.1, t[1:6])
        if style == "silk":
            c.put(np.abs(v - .5 * wave) < .13, t[5])
            c.put(np.abs(v + .5 * wave) < .13, t[4])
        else:
            c.put((np.remainder(u * 2 + v * 1.2 - f / 3, 1) < .16) & (d < .66), t[5])
    elif style == "rune":
        c.put(d < .78, t[0])
        c.put(d < .66, t[1])
        c.put((d < .62) & (d > .48), t[4])
        q = np.remainder(u * 2 - f / 3, 1) - .5
        c.put(np.abs(np.abs(q) * 2.2 + d * 1.6 - .5) < .16, t[4])
        c.put(d < .14, t[5])
    elif style == "rot":
        twist = .3 * wave
        for s in (1, -1):
            e = np.abs(v - s * twist)
            c.put(e < .4, t[0])
            c.shade(e < .3, 1 - e * 2.4, t[1:5])
        thorn = np.abs(np.remainder(u * 4, 1) - .5)
        c.put((d > .45) & (d < .95 - thorn * 1.7), t[4])
        c.put(d < .1, t[5])
    else:
        for i in range(4):
            q = -.6 + .4 * i + .1 * np.sin(u * tau + i * 2 - f * 2.1)
            c.put(np.abs(v - q) < .17, t[2 + i % 2])
            c.put(np.abs(v - q) < .08, t[4 + i % 2])
        c.shade(d < .2, 1 - d * 3, t[4:6])
    c.rgba[..., 3][(c.rgba[..., 3] > 0) & (np.abs(v) > .84)] = 150


# --- The sign inside a marked circle, in light tones. The game turns and tints it. ---

def sign(c, t, style):
    r, a, x, y = c.r, c.a, c.x, c.y
    light, mid = t[4], t[3]
    if style in ("ember", "sand"):
        n = noise(x * 3.2 + 5, y * 3.2, 141 if style == "ember" else 143)
        if style == "ember":
            c.put((np.abs(n - .5) < .05) & (r < .9), light)
        else:
            c.put((np.abs(np.sin(r * 12 - a * 2)) < .2) & (r < .92) & (r > .1), light)
    elif style in ("scythe", "blade"):
        for q in ((.5, -.5) if style == "scythe" else (.25, .25 + pi / 3, .25 - pi / 3)):
            u, v = x * cos(q) + y * sin(q), -x * sin(q) + y * cos(q)
            c.put((np.abs(v - .25 * u * u + .06) < .07 * (1 - u * u)) & (np.abs(u) < .92), light)
    elif style in ("frost", "crystal"):
        k = 6 if style == "frost" else 4
        q = np.remainder(a + pi / k, tau / k) - pi / k
        u, v = r * np.cos(q), np.abs(r * np.sin(q))
        c.put((v < .035) & (u < .9), light)
        for at in (.36, .6):
            c.put((np.abs(v - (u - at) * 1.1) < .045) & (u > at) & (u < at + .22), light)
    elif style == "sun":
        c.put((r < .5) & (r > .42), light)
        c.put((np.abs(np.sin(a * 6)) < .25 * (1.0 - r) * 2) & (r > .56) & (r < .92), light)
    elif style == "rot":
        for i in range(5):
            b = tau * i / 5
            c.put(c.line([(d * cos(b + .9 * d * d), d * sin(b + .9 * d * d)) for d in np.linspace(.08, .9, 9)], .075, .02), light)
    elif style == "silk":
        c.put((np.abs(np.sin(a * 4)) * r < .035) & (r < .92), light)
        for q in (.3, .55, .8):
            c.put(np.abs(r * (1 + .1 * np.cos(a * 8)) - q) < .03, light)
    elif style == "rune":
        d = np.maximum(abs(x), abs(y))
        c.put((np.abs(d - .6) < .035) | (np.abs(abs(x) + abs(y) - .6) < .045) | (np.abs(abs(x) + abs(y) - .22) < .05), light)
    elif style == "abyss":
        c.put(np.abs(np.hypot(x, y * 1.7) - .72) < .05, light)
        c.put(np.hypot(x * 2.2, y) < .3, light)
        c.put((np.abs(r - .9) < .03) & (np.sin(a * 9) > 0), mid)
    else:
        c.put((np.abs(np.remainder(a * 3 / tau - r * .9, 1) - .5) < .07) & (r < .92) & (r > .12), light)


SHOTS = dict(ember=shot_ember, abyss=shot_abyss, scythe=shot_scythe, sand=shot_sand, frost=shot_frost, sun=shot_sun, rot=shot_rot,
             silk=shot_silk, blade=shot_blade, rune=shot_rune, crystal=shot_crystal, feather=shot_feather, gale=shot_feather)
BLASTS = dict(
    ember=blast_fire, abyss=blast_splash, sand=blast_dust, sun=blast_sun, silk=blast_web, rune=blast_slabs, feather=blast_whirl, gale=blast_whirl,
    scythe=lambda c, f, t: blast_slashes(c, f, t, ((.75, 0), (-.75, 0)), True),
    blade=lambda c, f, t: blast_slashes(c, f, t, ((-.55, -.32), (-.55, .02), (-.55, .36)), False),
    frost=lambda c, f, t: blast_spikes(c, f, t, 41, 9),
    crystal=lambda c, f, t: blast_spikes(c, f, t, 43, 7),
    rot=lambda c, f, t: blast_spikes(c, f, t, 45, 8, True))


def main():
    atlas = Image.new("RGBA", (1024, ROW * len(STYLES)))

    def paste(cell, x, y):
        atlas.paste(Image.fromarray(cell.rgba), (x, y))

    for row, style in enumerate(STYLES):
        t, top = TONES[style], row * ROW
        for f in range(4):
            for size, left in ((32, SMALL), (48, LARGE)):
                c = Cell(size)
                # Room for the rim at the edge of the cell.
                room = size / (size - 5)
                c.x, c.y = c.x * room, c.y * room
                c.r = np.hypot(c.x, c.y)
                SHOTS[style](c, f, t)
                paste(c, left + size * f, top)
        for f in range(7):
            c = Cell(64)
            BLASTS[style](c, f, t)
            paste(c, BLAST + 64 * f, top)
        for f in range(3):
            c = Cell(32)
            crest(c, f, t, style)
            paste(c, WAVE + 32 * f, top)
            c = Cell(32)
            ray(c, f, t, style)
            paste(c, RAY + 32 * f, top)
        c = Cell(64)
        sign(c, t, style)
        paste(c, SIGN, top)
    for f in range(4):  # In the free corner under the first shots.
        c = Cell(32)
        keg(c, f)
        paste(c, 32 * f, 32)
    if len(sys.argv) > 2 and sys.argv[1] == "--preview":
        big = Image.new("RGBA", atlas.size, "#4a5040")
        big.alpha_composite(atlas)
        big.resize((atlas.width * 2, atlas.height * 2), Image.NEAREST).save(sys.argv[2])
        return
    atlas.save(OUT, optimize=True)
    print(OUT, OUT.stat().st_size)


if __name__ == "__main__":
    main()
