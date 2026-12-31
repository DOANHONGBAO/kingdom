"""The Queen of the Abyss: black water, wet arms, the drowned that hold on to her, and a cry between a whale and a woman."""

from math import cos, pi, sin, tau

import numpy as np
from PIL import Image

from kit import TONES, Cell, add, band, curve, decay, drive, grains, noise, osc, space, sweep, value_noise

T = TONES["abyss"]
SUCKER, SHADE = (222, 150, 160), (140, 70, 92)
SKIN = [(38, 58, 74), (74, 104, 118), (122, 156, 164), (176, 206, 204)]
GOLD = [(58, 34, 18), (124, 78, 28), (196, 142, 46), (246, 212, 112)]


# --- Pieces. The layout is mirrored in src/arena/manners/Abyss.cpp. ---

def scale(c):
    """Cell coordinates in pixels, with the origin at the middle of the lower edge."""
    return c.px + .5 - c.w / 2, c.py + .5 - c.h


def limb(c, points, wide, thin, x, y):
    """A tentacle through pixel points: lit back, dark belly with suckers."""
    n = len(points) - 1
    best, side, along = np.full(x.shape, 1e9), np.zeros(x.shape), np.zeros(x.shape)
    for i in range(n):
        (x0, y0), (x1, y1) = points[i], points[i + 1]
        dx, dy = x1 - x0, y1 - y0
        q = np.clip(((x - x0) * dx + (y - y0) * dy) / max(1e-6, dx * dx + dy * dy), 0, 1)
        u = (i + q) / n
        r = wide + (thin - wide) * u
        d = np.hypot(x - x0 - q * dx, y - y0 - q * dy) / r
        s = ((x - x0) * dy - (y - y0) * dx) / max(1e-6, np.hypot(dx, dy)) / r
        near = d < best
        best, side, along = np.where(near, d, best), np.where(near, s, side), np.where(near, u, along)
    body = best < 1
    skin = value_noise(c.px * .33, c.py * .33, 17)
    c.put(best < 1 + 1.3 / np.maximum(1.3, wide + (thin - wide) * along), T[0])
    c.shade(body, .52 + .42 * side + .28 * (skin - .5), T[1:4])
    c.put(body & (side > .45) & (side < .75) & (skin > .5), T[4])
    c.put(body & (side < -.35), SHADE)
    c.put(body & (side < -.4) & ((along * n * .9) % 1 < .55), SUCKER)


def pool(c, wide, tall, y, seed, foam=1.):
    """Dark water that lies on the ground around y, in pixels above the lower edge."""
    px, py = scale(c)
    d = np.hypot(px / wide, (py + y) / tall) + .3 * (value_noise(c.px * .13, c.py * .2, seed) - .5)
    c.put(d < 1, T[0])
    c.put(d < .84, T[1])
    c.put((np.abs(d - .74) < .05) & (value_noise(c.px * .2, c.py * .2, seed + 1) < .3 + .5 * foam), T[3])
    c.put((np.abs(d - .45) < .05) & (value_noise(c.px * .25, c.py * .25, seed + 2) < .5 * foam), T[2])


def riser(f):
    """An arm breaks out of a pool, curls and sinks. 48x64, 8 frames."""
    c = Cell(48, 64)
    up = (.18, .55, .9, 1, 1, .92, .6, .2)[f]
    pool(c, 20, 7, 8, 5, up)
    x, y = scale(c)
    path = []
    for u in np.linspace(0, 1, 16):
        bend = 9 * sin(u * 4.2 + f * .75) * u + 9 * u ** 3 * sin(f * .8)
        path.append((bend, -8 - 47 * up * u))
    limb(c, path, 6.5, 1.6, x, y)
    c.put((np.hypot(x / 10, (y + 6) / 3) < 1) & (y > -7), T[1])
    c.put((np.abs(np.hypot(x / 11, (y + 7) / 3.4) - 1) < .16) & (y > -7.5), T[4])
    return c


def lash(f):
    """An arm that whips out to the right, lies there and slides back. 96x32, 5 frames."""
    c = Cell(96, 32)
    x, y = c.px + .5, c.py - 15.5
    far, wave = (50, 90, 92, 84, 56)[f], (8, 4, 2, 4, 7)[f]
    path = [(far * u, wave * sin(u * 6.5 + f * 1.3) * (.3 + u)) for u in np.linspace(0, 1, 22)]
    if 0 < f < 4:  # The water it beats out of the ground.
        d = np.abs(y - 1) / (9 + 4 * value_noise(c.px * .3, np.zeros_like(c.px) + f, 31))
        wet = (d < 1) & (x > 22) & (x < far + 3) & (value_noise(c.px * .35, c.py * .5, 32 + f) > .3 + .1 * f)
        c.put(wet, T[1])
        c.put(wet & (d > .7), T[3])
    limb(c, path, 6.8, 1.8, x, y)
    return c


def splat(v):
    """Wet trace on the floor. 64x40, 2 kinds."""
    c = Cell(64, 40)
    pool(c, 25, 13, 20, 40 + 7 * v, .7)
    x, y = scale(c)
    rng = np.random.default_rng(50 + v)
    for _ in range(9):
        a, d, s = rng.uniform(0, tau), rng.uniform(.95, 1.2), rng.uniform(1, 2.6)
        c.put(np.hypot(x - 26 * d * cos(a), (y + 20 - 14 * d * sin(a)) * 1.4) < s, T[1])
    return c


def bubble(f):
    """16x16, 4 frames. The last is where it bursts."""
    c = Cell(16)
    x, y = c.px - 7.5, c.py - 7.5
    d = np.hypot(x, y)
    if f == 3:
        for i in range(7):
            a = tau * i / 7
            c.put(np.hypot(x - 6 * cos(a), y - 6 * sin(a)) < 1.1, T[2 + i % 2])
        return c
    r = 4.6 + .7 * f
    c.put(d < r + 1, T[0])
    c.put(d < r, T[2])
    c.put((d < r - .5) & (np.hypot(x - 1.4, y - 1.4) < r - 1), T[1])
    c.put(np.hypot(x + 2, y + 2) < 1.2, T[5])
    c.put((np.abs(d - r + 1.2) < .6) & (x > 1) & (y > 1), T[4])
    return c


def whirl(f):
    """The sea opens. 128x80, 4 frames in a loop."""
    c = Cell(128, 80)
    x, y = c.px - 63.5, (c.py - 39.5) * 1.62
    d, a = np.hypot(x, y) / 62, np.arctan2(y, x)
    rough = value_noise(c.px * .12, c.py * .16, 71)
    edge = d + .16 * (rough - .5)
    arms = np.sin(2 * a + 11 * np.log(d + .12) - f * pi / 2)
    fine = np.sin(5 * a + 16 * np.log(d + .12) - f * pi / 2 + 1)
    inside = edge < .92
    c.shade(inside, .15 + .62 * d + .2 * arms, T[0:3])
    c.put(inside & (arms > .78) & (d > .25), T[3])
    c.put(inside & (arms > .93) & (d > .35) & (rough > .42), T[4])
    c.put(inside & (fine > .93) & (d > .5), T[2])
    c.put(d < .2, (3, 12, 18))
    c.rgba[(edge > .8) & (((c.px + c.py) & 1) == 0) & (edge > .86)] = 0
    return c


def hand(f):
    """One of the drowned reaches up and is taken back. 32x48, 6 frames."""
    c = Cell(32, 48)
    up = (.25, .7, 1, 1, .8, .3)[f]
    grip = (0, .1, .25, .8, 1, 1)[f]
    pool(c, 13, 5, 6, 81, up)
    x, y = scale(c)
    lean = 2.5 * sin(f * 1.2)
    base, wrist = (0, -4), (lean, -4 - 19 * up)
    marks = np.zeros(x.shape, bool)

    def bar(p, q, wide, thin):
        dx, dy = q[0] - p[0], q[1] - p[1]
        u = np.clip(((x - p[0]) * dx + (y - p[1]) * dy) / max(1e-6, dx * dx + dy * dy), 0, 1)
        return np.hypot(x - p[0] - u * dx, y - p[1] - u * dy) < wide + (thin - wide) * u

    parts = [bar(base, wrist, 3.6, 2.4), bar(wrist, (lean, wrist[1] - 5 * up), 3.4, 3.8)]
    for i, (spread, tall) in enumerate(((-1.15, 6), (-.45, 9.5), (-.08, 10.5), (.3, 9.8), (.68, 8))):
        root = (lean + spread * 4, wrist[1] - (5 if i else 2) * up)
        a = spread * (1 - .4 * grip)
        mid = (root[0] + tall * .55 * sin(a), root[1] - tall * .55 * cos(a) * up)
        bent = a - (1.9 * grip + .2) * (1 if spread > 0 else -1)
        tip = (mid[0] + tall * .5 * sin(bent), mid[1] - tall * .5 * cos(bent) * up)
        parts += [bar(root, mid, 1.5, 1.3), bar(mid, tip, 1.3, .8)]
    for p in parts:
        marks |= p
    lit = value_noise(c.px * .3, c.py * .3, 83)
    c.shade(marks, .72 - (x - lean) * .07 + .35 * (lit - .5) + (y + 24) * -.006, SKIN)
    c.put(marks & (lit > .7) & (y > wrist[1]), T[2])
    solid = marks.copy()
    c.outline(T[0])
    c.put((np.hypot(x / 7, (y + 4) / 2.4) < 1) & ~(solid & (y < -5)), T[1])
    c.put((np.abs(np.hypot(x / 8, (y + 5) / 2.8) - 1) < .17) & (y > -5.5), T[4])
    return c


def spout(f):
    """The last of her: a wall of black water that rises and falls apart. 80x96, 6 frames."""
    c = Cell(80, 96)
    x, y = scale(c)
    k = f / 5
    tall = (36, 74, 88, 82, 62, 34)[f]
    pool(c, 26 + 10 * k, 9 + 2 * k, 11, 91, 1)
    h = np.clip(-(y + 10) / tall, 0, 1.2)
    ragged = value_noise(c.px * .2, c.py * .11 + f * 1.7, 92)
    half = (12 + 5 * k) * (1 - .45 * h + .9 * np.maximum(0, h - .62)) + 10 * (ragged - .5)
    d = np.abs(x) / half
    holes = value_noise(c.px * .24, c.py * .17 + f * 1.7, 93) < (k - .25) * .9 * (.4 + h)
    water = (d < 1) & (y < -8) & (-(y + 10) < tall * (.88 + .3 * (ragged - .5))) & ~holes
    streak = value_noise(c.px * .5, c.py * .07 + f * 1.3, 94)
    c.shade(water, .55 - .28 * x / half + .75 * (streak - .5), T[0:4])
    c.put(water & (streak > .73) & (x < half * .4), T[4])
    c.put(water & (streak > .82) & (h > .6), T[5])
    rng = np.random.default_rng(95)
    for _ in range(22):
        a, v, s = rng.uniform(-1.1, 1.1), rng.uniform(.6, 1.1), rng.uniform(.9, 2.3)
        u = min(1, k * 1.15 + .08)
        c.put(np.hypot(x - 42 * v * sin(a) * u, y + 14 + 78 * v * cos(a) * sin(pi * u * .8)) < s * (1.2 - .5 * k), T[2 + int(s > 1.6)])
    return c.outline(T[0])


def crown():
    """What the sea does not want. 48x32."""
    c = Cell(48, 32)
    x, y = c.px - 23.5, c.py - 15.5
    u, v = x * cos(.2) + y * sin(.2), y * cos(.2) - x * sin(.2)
    c.put(np.hypot(u / 17, (v - 4) / 4.5) < 1, GOLD[0])  # The far side, from within.
    rim = 7.5 - (u / 17) ** 2 * 4
    for m, tall in ((-16, 11), (-10.5, 15), (-4, 13), (2, 5), (8, 16), (14.5, 12)):  # One point is broken.
        low = 7.5 - (m / 17) ** 2 * 4
        up = np.clip((low - v) / tall, 0, 1)
        spike = (np.abs(u - m * (1 + .12 * up)) < 2.7 * (1 - up) + .3) & (v < low + 2) & (v > low - tall)
        c.shade(spike, .95 - (u - m + 2.5) * .17, GOLD)
    ring = (np.abs(u) < 17.5) & (np.abs(v - rim - 1) < 2.7)
    c.shade(ring, .9 - (u + 17) / 60 - (v - rim) * .08, GOLD)
    for m in (-11, 0, 11):
        d = np.hypot(u - m, v - 8.5 + (m / 17) ** 2 * 4)
        c.put(d < 2.3, T[0])
        c.put(d < 1.5, T[4])
    c.put((value_noise(c.px * .3, c.py * .3, 98) > .72) & (c.rgba[..., 3] > 0), T[2])  # Weed.
    return c.outline(T[0])


def atlas():
    out = Image.new("RGBA", (512, 320))

    def lay(cells, x, y):
        for c in cells:
            out.paste(Image.fromarray(c.rgba), (x, y))
            x += c.w

    lay([riser(f) for f in range(8)], 0, 0)
    lay([bubble(f) for f in range(4)], 384, 0)
    lay([crown()], 384, 24)
    lay([lash(f) for f in range(5)], 0, 64)
    lay([whirl(f) for f in range(4)], 0, 96)
    lay([hand(f) for f in range(6)], 0, 176)
    lay([splat(v) for v in range(2)], 192, 176)
    lay([spout(f) for f in range(6)], 0, 224)
    return out


# --- Voices ---

def bubbles(seconds, times, low, high, seed, gain=1.):
    """Air that rises through water: a short tone that climbs, muffled at its start."""
    def one(rng):
        f, long = np.exp(rng.uniform(np.log(low), np.log(high))), rng.uniform(.03, .09)
        x = osc(curve(long, (0, f), (long, f * rng.uniform(1.3, 2.1)))) * decay(long, long / 3, .006)
        return x * rng.uniform(.3, 1) * (300 / f) ** .3
    return gain * grains(seconds, one, times, seed)


def spread(n, start, stop, seed, lean=1.):
    return start + (stop - start) * np.sort(np.random.default_rng(seed).uniform(0, 1, n) ** lean)


def jitter(seconds, depth, speed, seed):
    """A pitch that no throat holds still."""
    rng = np.random.default_rng(seed)
    n = max(3, int(seconds * speed))
    return 1 + depth * np.interp(np.linspace(0, n - 1, int(seconds * 32000)), np.arange(n), rng.uniform(-1, 1, n))


def cry(seconds, pitch, seed, mouth=1.):
    """pitch: points of the woman's voice. The whale sings far below it."""
    f = curve(seconds, *pitch) * jitter(seconds, .02, 24, seed) * (1 + .022 * np.sin(2 * np.pi * 5.6 * np.arange(int(seconds * 32000)) / 32000))
    high = osc(f, shape="saw") + .7 * osc(f * 1.013, shape="saw") + .35 * band(noise(seconds, seed + 1), 500, 5000)
    e = seconds
    woman = add(sweep(high, [(0, 480 * mouth), (e * .35, 900 * mouth), (e, 420 * mouth)], .7), (sweep(high, [(0, 1000), (e * .35, 1500), (e, 850)], .5), .7),
                (sweep(high, [(0, 2500), (e * .4, 2900), (e, 2300)], .4), .3))
    g = curve(seconds, *[(a, b * .25) for a, b in pitch]) * jitter(seconds, .05, 40, seed + 2)
    low = osc(g, shape="saw") + .5 * osc(g * .5, shape="tri")
    whale = drive(add(sweep(low, [(0, 160), (e * .4, 330), (e, 130)], 1.4), (band(low, 0, 190), .9)), 2.5)
    return woman, whale


def sounds():
    out = {}
    pull = sweep(noise(.8, 2), [(0, 160), (.7, 900)], 1.2) * curve(.8, (0, .2), (.7, 1), (.8, 0))
    woman, whale = cry(.8, [(0, 210), (.5, 400), (.8, 430)], 3)
    out["tell"] = add((drive(osc(curve(.3, (0, 130), (.3, 55))) * decay(.3, .07), 3), .9), (pull, .8), (bubbles(.85, spread(26, .02, .78, 4, .6), 170, 900, 5), .55),
                      (woman * curve(.8, (0, .1), (.6, 1), (.8, 0)), .5), (whale * curve(.8, (0, .5), (.6, 1), (.8, 0)), .5))

    crack = sweep(noise(.12, 6), [(0, 3200), (.05, 900), (.12, 400)], 1.6) * decay(.12, .016, .001)
    flesh = drive(osc(curve(.4, (0, 210), (.05, 105), (.4, 52)), shape="tri") * decay(.4, .06, .001), 3)
    wet = sweep(noise(.5, 7), [(0, 1500), (.12, 700), (.5, 1100)], 1.5) * decay(.5, .07, .004) * (.6 + .4 * np.sin(np.cumsum(curve(.5, (0, 60), (.5, 24))) / 32000 * tau))
    out["blow"] = space(add((crack, 1.5), flesh, (wet, 1.1), (bubbles(.6, spread(12, .1, .5, 8), 380, 1300, 9), .3)), .35, .16, 1800)

    n = noise(1.25, 10)
    surf = sweep(n, [(0, 260), (.25, 1100), (.7, 620), (1.25, 260)], 1.7) * curve(1.25, (0, .5), (.02, 1), (.12, .75), (.35, 1), (1.25, 0))
    surf *= .75 + .5 * np.interp(np.arange(len(surf)), np.linspace(0, len(surf), 28), np.random.default_rng(11).uniform(0, 1, 28))
    swell = drive(osc(curve(1.1, (0, 125), (.15, 72), (1.1, 44)) * jitter(1.1, .05, 20, 12), shape="tri") * decay(1.1, .22, .004), 2.5)
    out["wave"] = add(surf, (swell, .85), (sweep(noise(1.2, 13), [(0, 2600), (1.2, 900)], .9) * curve(1.2, (0, 0), (.3, .5), (1.2, 0)), .4), (bubbles(1.2, spread(18, .4, 1.1, 14), 200, 700, 15), .35))

    plop = drive(osc(curve(.2, (0, 210), (.03, 170), (.2, 390)), shape="tri") * decay(.2, .035, .003), 2)
    out["shot"] = add(plop, (sweep(noise(.2, 16), [(0, 1500), (.2, 500)], 1.3) * decay(.2, .025, .002), .9), (osc(curve(.12, (0, 420), (.12, 760))) * decay(.12, .022, .004), .3, .05))

    jet = sweep(noise(.85, 17), [(0, 700), (.12, 2300), (.85, 1300)], 1.7) * curve(.85, (0, 1), (.04, .7), (.5, .8), (.85, 0))
    jet *= 1 + .5 * osc(47 * jitter(.85, .3, 30, 18))
    woman, whale = cry(.85, [(0, 300), (.15, 620), (.85, 480)], 19)
    out["ray"] = add((drive(osc(curve(.4, (0, 180), (.4, 60)), shape="tri") * decay(.4, .06, .002), 3), .9), (jet, .9), (woman * decay(.85, .35, .02), .5), (whale * decay(.85, .4, .01), .6))

    deep = drive(osc(curve(.7, (0, 190), (.05, 95), (.7, 40)), shape="tri") * decay(.7, .1, .001), 3.5)
    out["blast"] = add(deep, (sweep(noise(.6, 21), [(0, 1300), (.1, 500), (.6, 220)], 1.8) * decay(.6, .07, .002), 1.2), (bubbles(.75, spread(20, .06, .6, 22, 1.4), 260, 1100, 23), .42),
                       (band(noise(.03, 24), 500, 3500) * decay(.03, .006, .001), .8))

    woman, whale = cry(1.75, [(0, 240), (.35, 560), (.8, 520), (1.2, 610), (1.75, 260)], 25)
    held = curve(1.75, (0, .3), (.08, .8), (.4, 1), (1.2, .9), (1.75, 0))
    out["roar"] = space(add((woman * held, .85), (whale * held, 1.1), (sweep(noise(1.75, 26), [(0, 400), (.5, 1700), (1.75, 500)], 1.4) * held, .35),
                            (bubbles(1.7, spread(26, .5, 1.6, 27), 130, 500, 28), .4)), .9, .3, 2000)

    woman, whale = cry(1.3, [(0, 640), (.3, 700), (1.3, 170)], 29, 1.1)
    held = curve(1.3, (0, .7), (.05, 1), (.8, .8), (1.25, 0))
    boom = drive(osc(curve(1.4, (0, 170), (.06, 80), (1.4, 34)), shape="tri") * decay(1.4, .22, .001), 4)
    wall = sweep(noise(1.8, 30), [(0, 2200), (.15, 900), (1.8, 240)], 1.9) * decay(1.8, .26, .002)
    sigh, _ = cry(1.3, [(0, 380), (1.3, 210)], 31, .8)
    out["fall"] = space(add((woman * held, .55), (whale * held, .7), (bubbles(1.2, spread(30, .1, 1.1, 32, .7), 150, 900, 33), .4), (boom, 1.6, 1.1), (wall, 1.7, 1.1),
                            (bubbles(1.6, spread(34, 0, 1.4, 34, 1.5), 140, 1000, 35), .5, 1.3), (sigh * curve(1.3, (0, 0), (.3, 1), (1.3, 0)), .22, 1.6)), .8, .22, 1800)
    # Small speakers lose the depths, so the middle carries the voice as well.
    lift = {"tell": 1, "blow": 1.6, "wave": 2, "shot": 1.4, "ray": .5, "blast": 2.2, "roar": 1, "fall": 1.7}
    return {k: band(add(x, (band(x, 330, 3000), lift[k])), 0, 4600, .12) for k, x in out.items()}
