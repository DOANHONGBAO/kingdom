"""The Rotting Tree King: a hollow trunk that creaks and groans, roots that break the earth, spores and wet leaves."""

import numpy as np
from PIL import Image

from ember import Pixels, halo, shaken, strip
from kit import RATE, TONES, add, band, curve, decay, drive, grains, modes, noise, osc, space, sweep, value_noise

T = TONES["rot"]
BARK = [(20, 14, 16), (42, 31, 30), (66, 50, 43), (94, 73, 58), (130, 104, 80)]
BONE = [(58, 42, 34), (120, 94, 66), (184, 156, 112), (226, 204, 158)]
EARTH = [(18, 13, 12), (34, 24, 19), (52, 37, 27), (74, 54, 38)]
SPORE = [(26, 32, 14), (44, 52, 20), (68, 80, 28), (98, 114, 40)]


# --- Drawing ---

def mound(c, x, y, wide, tall, seed):
    q = np.hypot((c.x - x) / wide, (c.y - y) / tall) + .7 * (value_noise(c.x * .3, c.y * .4, seed) - .5)
    c.shade(q < 1, .95 - q * .5 - (c.y - y) / tall * .3 + .4 * (value_noise(c.x * .6, c.y * .7, seed + 1) - .5), EARTH)


def root(c, f):
    """A claw of roots breaks out, bends over and withers."""
    up = (.3, .75, 1, .97, .9, .8)[f]
    mound(c, 32, 86, 25, 8, 3)
    for at, tall, lean, hook, wide in ((22, 46, -11, 9, 4.6), (43, 38, 12, -9, 4.2), (32, 78, 3, 17, 7.2)):
        path = []
        for k in np.linspace(0, up, 12):
            bend = max(0., k - .62) / .38
            path.append((at + lean * k + 3 * np.sin(k * 7 + at) * k + hook * bend ** 1.4, 88 - tall * k + (f - 2 if f > 2 else 0) * 3 * k * k + 9 * bend ** 2))
        c.limb(path, wide, .9 if up > .9 else 1.6, BARK[1:5] if f < 5 else BARK[0:4], 4, .65, .3)
        for j in (3, 6, 8):  # Thorns.
            x, y = path[j]
            side = 1 if (j + int(at)) % 2 else -1
            c.put(c.poly([(x, y - 3), (x + side * (wide + 5), y - 5), (x, y + 2)]), BONE[2] if side < 0 else BONE[1])
    c.put((np.hypot((c.x - 32) / 20, (c.y - 89) / 5) < 1) & (value_noise(c.x * .5, c.y * .5, 9) > .45), EARTH[2])
    c.outline(BARK[0])
    if f == 5:
        c.rgba[value_noise(c.x * .3, c.y * .3, 12) < .4] = 0


def web(c, f):
    """Roots that spread over the ground from his foot, seen at a slant."""
    reach = (.35, .7, 1, 1)[f]
    rng = np.random.default_rng(5)
    paths = []
    for i in range(10):
        a, far = 6.283 * i / 10 + .3 + rng.uniform(-.14, .14), rng.uniform(.75, 1.)
        path, b = [(64 + 12 * np.cos(a), 32 + 6 * np.sin(a))], a
        for j in range(1, 8):
            b += rng.uniform(-.2, .2)
            d = far * reach * (.2 + .8 * j / 7)
            path.append((64 + 60 * d * np.cos(b), 32 + 27 * d * np.sin(b)))
        paths.append((path, 2.3))
        x, y = path[4]
        paths.append(([path[4], (x + 9 * np.cos(b + .8) * reach, y + 5 * np.sin(b + .8) * reach), (x + 17 * np.cos(b + .5) * reach, y + 8 * np.sin(b + .5) * reach)], 1.3))
    for path, w in paths:
        c.put(c.line(path, w + 1.3, 1.2) & (value_noise(c.x * .5, c.y * .5, 31) > .25), EARTH[0])
    for path, w in paths:
        c.limb(path, w, .8, BARK[1:4], 6, .7, .3)
    if f == 3:
        c.put((c.rgba[..., 3] > 0) & (value_noise(c.x * .35, c.y * .4, 33) > .7), T[1])


def scar(c, f):
    """Broken earth in a line to the right."""
    n = value_noise(c.x * .16, c.y * .3, 61)
    mid = 16 + 7 * (value_noise(c.x * .11, c.y * 0, 62) - .5) * 2
    taper = np.clip(np.minimum(c.x / 12, (96 - c.x) / 18), 0, 1)
    off = np.abs(c.y - mid)
    c.shade((off < (10 * taper) * (.45 + .9 * n)) & (taper > .1), n + (mid - c.y) / 22, EARTH)
    c.put(off < 3.1 * taper * (.6 + .7 * n), (8, 6, 8))
    for i, x in enumerate((20, 37, 52, 69)):
        side = 1 if i % 2 else -1
        c.put(c.line([(x, 16), (x + 7, 16 + 6 * side), (x + 14, 16 + 9 * side)], 1.4, .5), EARTH[0])


def spores(c, f):
    k = (f + .5) / 5
    rng = np.random.default_rng(17)
    lump = np.full(c.x.shape, 9.)
    for i in range(8):
        a, d = 6.283 * i / 8 + rng.uniform(-.3, .3), rng.uniform(3, 8) + 8 * k
        lump = np.minimum(lump, np.hypot(c.x - 24 - d * np.cos(a), c.y - 24 - d * .8 * np.sin(a)) / rng.uniform(5, 9))
    n = value_noise(c.x * .24, c.y * .24 + f, 18)
    grid = ((c.px + c.py) % 2 == 0) | (lump < .78 - .5 * k)
    c.shade((lump < 1) & (n > k * .85 - .3) & grid, .98 - (c.x + c.y) / 78 + .5 * (n - .5), SPORE)
    for i in range(7):  # Seeds that glimmer in it.
        a, d = rng.uniform(0, 6.283), rng.uniform(3, 12) + 9 * k
        c.put(np.maximum(np.abs(c.x - 24 - d * np.cos(a)), np.abs(c.y - 24 - d * np.sin(a))) < .9, T[3 if i % 2 else 4])


def splinter(c, f):
    rng = np.random.default_rng(90 + f)
    a = [(3, 8 + rng.uniform(-3, 2)), (9, 3 + rng.uniform(-1, 2)), (23, 5 + rng.uniform(-2, 1)), (29, 8 + rng.uniform(-3, 3)), (20, 11), (14, 10 + rng.uniform(0, 3))]
    body = c.poly(a)
    c.shade(body, .8 - (c.y - 3) / 12 + .5 * (value_noise(c.x * .15, c.y * .9, f) - .5), BARK[1:5])
    c.put(body & (c.x > 22) & (value_noise(c.x * .3, c.y * .9, f + 5) > .5), BONE[2])
    c.outline(BARK[0])


def leaf(c, f):
    a = (.2, .9, 1.7, 2.6)[f]
    u, v = (c.x - 8) * np.cos(a) + (c.y - 8) * np.sin(a), (c.y - 8) * np.cos(a) - (c.x - 8) * np.sin(a)
    body = np.abs(v) < (3.4 if f % 2 else 2.2) * np.clip(1 - (u / 6) ** 2, 0, 1)
    c.shade(body, .6 - v / 7, [T[1], (92, 66, 26), (128, 96, 34)])
    c.put(body & (np.abs(v) < .6), T[1])
    c.outline(BARK[0])


def skull(c, f):
    x = c.x - 12
    c.shade((np.hypot(x / 8, (c.y - 10) / 7.4) < 1) | ((np.abs(x) < 5) & (c.y > 10) & (c.y < 20)), .95 - (x + c.y - 4) / 24, BONE)
    for side in (-1, 1):
        c.put(np.hypot((x - side * 3.6) / 2.3, (c.y - 11.5) / 2.5) < 1, BARK[0])
        if f:
            c.put(np.hypot(x - side * 3.6, c.y - 11.5) < 1.1, T[3])
    c.put(c.poly([(12, 13.5), (10.8, 16), (13.2, 16)]), BARK[0])
    c.put((c.y > 17) & (np.mod(c.x, 3) < 1) & (np.abs(x) < 5), BONE[0])
    c.outline(BARK[0])


def bough(c, f):
    """A dead branch, torn off."""
    c.limb([(6, 34), (20, 28), (36, 24), (57, 12)], 4.6, 1, BARK[1:5], 5, .7, .3)
    c.limb([(24, 27), (32, 15), (42, 8)], 2.8, .8, BARK[1:5], 6, .7, .3)
    c.limb([(36, 24), (48, 27), (58, 26)], 2.3, .7, BARK[1:5], 7, .7, .3)
    c.limb([(32, 15), (29, 6)], 1.8, .7, BARK[1:5], 7, .7, .3)
    c.put(np.hypot((c.x - 6) / 2.6, (c.y - 34) / 4) < 1, BONE[2])
    c.outline(BARK[0])


def flies(c, f):
    for i in range(6):
        a = i * 1.7 + f * 1.5708 * (1 if i % 2 else -1)
        x, y = 16 + (5 + 1.6 * i) * np.cos(a), 16 + (3 + 1.4 * i) * np.sin(a)
        c.put(np.maximum(np.abs(c.x - x), np.abs(c.y - y)) < 1, (18, 16, 16))
        c.put((np.abs(c.x - x - (1.5 if (f + i) % 2 else -1.5)) < .6) & (np.abs(c.y - y + 1) < .6), (132, 136, 112))


def toadstools(c, f):
    grow = (.35, .75, 1.1, 1)[f]
    mound(c, 16, 28, 12, 3.4, 70)
    for x, tall, wide in ((9, 9, 5), (23, 11, 5.6), (16, 18, 7.6)):
        h, w = tall * grow, wide * (.5 + .5 * grow)
        c.limb([(x, 28), (x + 1, 28 - h)], 1.8, 1.4, BONE[0:3], 5)
        cap = (np.hypot((c.x - x - 1) / w, (c.y - 29 + h) / (w * .8)) < 1) & (c.y < 29.5 - h)
        c.shade(cap, .9 - (c.x - x + w) / (2.6 * w), [(62, 34, 44), (122, 66, 74), (176, 118, 104)])
        c.put(cap & (value_noise(c.x * .7, c.y * .7, 71) > .74), T[4])
        c.put((np.abs(c.y - 30 + h) < .8) & (np.abs(c.x - x - 1) < w * .8), T[2])
    c.outline(BARK[0])


def stump(c, f):
    """All that is left of him: a split, hollow trunk. The light in it goes out."""
    for a, b, w in (((40, 74), (8, 90), 7), ((88, 74), (120, 89), 7), ((52, 80), (36, 93), 6), ((78, 80), (92, 93), 6)):
        c.limb([a, ((a[0] * .5 + b[0] * .5), a[1] + 2), (b[0], b[1])], w, 1.6, BARK[1:5], 8, .7, .25)
    n = value_noise(c.x * .34, c.y * .05, 23)
    rim = np.interp(c.x, [38, 43, 47, 51, 56, 60, 64, 69, 73, 77, 82, 86, 92], [40, 12, 26, 21, 40, 30, 44, 36, 47, 33, 39, 25, 48])
    wide = 23 + .012 * np.clip(c.y - 40, 0, 60) ** 2
    body = (np.abs(c.x - 64) < wide) & (c.y > rim) & (c.y < 88 - .006 * (c.x - 64) ** 2)
    c.shade(body, .74 - (c.x - 44) / 62 + .55 * (n - .5), BARK[1:5])
    c.put(body & (value_noise(c.x * .5, c.y * .06, 25) > .74), BARK[0])
    split = c.poly([(60, 34), (71, 32), (76, 56), (73, 80), (56, 80), (53, 58)]) & body
    c.put(split, BARK[0])
    glow = [(T[2], T[4]), (T[1], T[3]), (EARTH[0], T[2]), (EARTH[0], EARTH[1])][f]
    q = np.hypot((c.x - 64.5) / 8, (c.y - 64) / 15)
    c.put(split & (q < 1), glow[0])
    c.put(split & (q < .5), glow[1])
    for i in range(4):  # His teeth still stand in the split.
        x = 56 + 5.4 * i
        c.put(c.poly([(x - 2.2, 81), (x, 71 - 2 * (i % 2)), (x + 2.2, 81)]), BONE[3 - i % 2])
    c.put(body & (c.y > 82) & (value_noise(c.x * .3, c.y * .4, 27) > .6), T[1])
    c.outline(BARK[0])


def atlas():
    sheet = Image.new("RGBA", (512, 448))
    strip(sheet, 0, 0, 64, 96, 6, root)
    strip(sheet, 384, 0, 64, 48, 1, bough)
    strip(sheet, 448, 0, 64, 64, 1, lambda c, f: halo(c, (140, 200, 60)))
    strip(sheet, 384, 64, 32, 32, 4, flies)
    strip(sheet, 0, 96, 128, 64, 4, web)
    strip(sheet, 0, 160, 128, 96, 4, stump)
    strip(sheet, 0, 256, 48, 48, 5, spores)
    strip(sheet, 240, 256, 32, 32, 4, toadstools)
    strip(sheet, 368, 256, 24, 24, 2, skull)
    strip(sheet, 416, 256, 96, 32, 1, scar)
    strip(sheet, 240, 288, 32, 16, 4, splinter)
    strip(sheet, 368, 288, 16, 16, 4, leaf)
    return sheet.crop((0, 0, 512, 304))


# --- Sounds ---

def wood(x, size=1.):
    """Rings a hollow trunk with x."""
    return add(*[(sweep(x, [(0, f * size), (len(x) / RATE, f * size * .93)], w), g) for f, w, g in ((118, .5, .5), (236, .35, .8), (415, .3, 1.), (690, .28, 1.), (1130, .3, .8), (1900, .5, .5))])


def creak(rate, seed, size=1., grit=.12):
    """Fibres that stick and slip: a click for every slip, so that a slow rate cracks and a fast one groans."""
    rng = np.random.default_rng(seed)
    out, phase, due = np.zeros(len(rate)), 0., 1.
    clicks = band(noise(.004, seed), 300, 7000) * decay(.004, .001, .0002)
    for i, r in enumerate(rate):
        phase += r / RATE
        if phase >= due:
            due = phase + 1 + rng.uniform(-grit, grit) * 2.4
            g = rng.uniform(.5, 1)
            out[i:i + len(clicks)] += g * clicks[:len(out) - i]
    return wood(out, size)


def snap(seconds, seed, size=1.):
    """A branch that breaks: some fibres, then the rest at once."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int(seconds * RATE))
    for at, g in [(0, 1.)] + [(rng.uniform(.012, .11), rng.uniform(.25, .75)) for _ in range(6)]:
        x = band(noise(.02, int(rng.integers(1e6))), 350, 5500) * decay(.02, .0035, .0003) * g
        i = int(at * RATE)
        out[i:i + len(x)] += x[:len(out) - i]
    knock = modes(seconds, [(168 * size, .5, .03), (293 * size, .6, .028), (521 * size, .7, .022), (946 * size, .6, .015), (1630 * size, .4, .009)], .0008)
    return add((out, 2.4), (knock, .8), (wood(out, size), 1.2))


def soil(seconds, half, seed, top=95):
    """Wet earth is thrown up and falls back in clods."""
    rng = np.random.default_rng(seed)
    thud = drive(add((osc(shaken(curve(seconds, (0, top), (.1, 50), (seconds, 42)), .12, 12, seed)) * decay(seconds, half * .5, .003), .6), (sweep(noise(seconds, seed), [(0, 700), (seconds, 220)], 2.2) * decay(seconds, half, .003), 2.8)), 2)

    def clod(r):
        return band(noise(.03, int(r.integers(1e6))), 140, r.uniform(700, 1900)) * decay(.03, .007, .002) * r.uniform(.3, 1)
    return add((thud, 1.), (grains(seconds, clod, .05 + (seconds - .08) * rng.uniform(0, 1, int(30 * seconds)) ** 1.5, seed), 1.1))


def hiss(seconds, points, shape, seed):
    """Spores leave through many small holes."""
    x = noise(seconds, seed)
    return sweep(x, points, 1.1) * shape * (.7 + .5 * np.abs(band(noise(seconds, seed + 1), 0, 45)) / .05).clip(0, 1.6)


def gulp(seconds, low, high, seed):
    """A bubble in slime."""
    wet = sweep(noise(seconds, seed), [(0, low * 1.6), (seconds, high * 1.6)], .6)
    return .35 * osc(shaken(curve(seconds, (0, low), (seconds, high)), .15, 60, seed), shape="tri") * decay(seconds, seconds * .22, .005) + 2.2 * wet * decay(seconds, seconds * .25, .004)


def groan(freq, seed, wide=.55):
    """A voice in a hollow trunk: more wood than throat, and air moves in it."""
    n = len(freq)
    seconds = n / RATE
    f = shaken(freq, .16, 13, seed)
    reed = osc(f, shape="square") + .5 * osc(f * 1.007, shape="saw")
    wind = noise(seconds + .001, seed + 1)[:n]
    end = seconds
    body = add((sweep(reed, [(0, 210), (end * .35, 330), (end, 180)], wide), 1.), (sweep(reed, [(0, 480), (end * .4, 840), (end, 420)], wide), 1.7),
               (sweep(reed, [(0, 1100), (end * .4, 1650), (end, 900)], .5), 1.5), (band(reed, 50, 180), .22))
    return add((body, 1.), (sweep(wind, [(0, 300), (end * .35, 900), (end, 260)], .8), 1.7), (creak(f * .5, seed + 2, .8, .3), 2.6))


def sounds():
    tell = add((snap(.3, 3, .8), .55), (creak(curve(.88, (0, 16), (.5, 34), (.88, 92)), 4, 1., .2) * curve(.88, (0, .7), (.7, 1), (.88, .1)), 2.2),
               (groan(curve(.86, (0, 62), (.86, 88)), 5) * curve(.86, (0, .1), (.6, 1), (.86, 0)), .22),
               (hiss(.86, [(0, 700), (.8, 2600)], curve(.86, (0, .1), (.75, 1), (.86, 0)), 6), .28))
    blow = space(add((snap(.5, 11, .75), 1.1), (soil(.75, .1, 12, 120), .9), (snap(.4, 13, 1.1), .6, .085), (snap(.35, 14, 1.3), .4, .17),
                     (creak(curve(.4, (0, 120), (.4, 30)), 15) * decay(.4, .12), .8, .06)), .3, .14, 2200)
    wave = add((soil(1.25, .25, 21, 80), 1.),
               (sweep(noise(1.25, 22), [(0, 160), (.5, 520), (1.25, 170)], 1.6) * curve(1.25, (0, .2), (.3, 1), (.7, .8), (1.25, 0)) * (1 + .5 * osc(shaken(np.full(int(1.25 * RATE), 11.), .5, 6, 23))), 2.),
               *[(snap(.3, 24 + i, .7 + .1 * i), g, at) for i, (at, g) in enumerate(((.0, .7), (.14, .55), (.27, .5), (.43, .42), (.6, .3), (.82, .2)))])
    shot = add((gulp(.16, 170, 300, 31), 1.), (modes(.14, [(171, .7, .022), (415, .6, .015), (690, .5, .011)], .004), .7),
               (hiss(.32, [(0, 1500), (.32, 600)], decay(.32, .06, .008), 32), 1.6))
    ray = add((snap(.3, 41, 1.), .6), (soil(.4, .06, 42), .5),
              (hiss(.88, [(0, 600), (.15, 1900), (.88, 1100)], curve(.88, (0, .2), (.07, 1), (.6, .8), (.88, 0)), 43), 1.),
              (grains(.88, lambda r: gulp(r.uniform(.04, .09), r.uniform(130, 240), r.uniform(320, 620), int(r.integers(1e6))) * r.uniform(.3, 1), np.sort(np.random.default_rng(45).uniform(.03, .78, 26)), 44), .9))
    blast = add((soil(.7, .08, 51, 130), .8), (gulp(.2, 420, 105, 52), .7), (snap(.35, 53, 1.2), .75, .008), (gulp(.12, 190, 460, 54), .4, .11), (gulp(.1, 240, 520, 55), .25, .2),
                (hiss(.7, [(0, 1700), (.7, 700)], decay(.7, .13, .03), 56), .5))
    roar = space(add((drive(groan(curve(1.7, (0, 46), (.35, 82), (.9, 70), (1.7, 40)), 61), 1.8) * curve(1.7, (0, 0), (.14, .8), (.4, 1), (1.1, .8), (1.7, 0)), 1.),
                     (creak(curve(1.7, (0, 20), (.4, 60), (1.7, 9)), 64, .7, .3), 2.4), (snap(.3, 65, .7), .5, .02), (snap(.3, 66, .9), .3, .62), (snap(.3, 67, .8), .25, 1.05)), .45, .25, 1400)
    fall = space(add((creak(curve(1.12, (0, 7), (.6, 24), (1.12, 130)), 71, .75, .3) * curve(1.12, (0, .5), (1.05, 1), (1.12, .4)), 2.),
                     (groan(curve(1.15, (0, 84), (.4, 72), (1.15, 38)), 72) * curve(1.15, (0, 0), (.1, 1), (.7, .8), (1.15, 0)), .55),
                     (snap(.3, 73, .9), .5), (snap(.3, 74, 1.2), .4, .36), (snap(.3, 75, 1.), .55, .68), (snap(.3, 76, .8), .7, .9),
                     (soil(1.5, .2, 77, 125), 1.6, 1.1), (snap(.5, 78, .55), 1.6, 1.1), (snap(.4, 79, .8), 1., 1.19), (snap(.4, 80, .65), .8, 1.31), (snap(.3, 81, 1.2), .35, 1.62), (snap(.3, 82, 1.4), .2, 1.94),
                     (hiss(1.6, [(0, 2100), (1.6, 700)], curve(1.6, (0, .2), (.2, 1), (1.6, 0)), 83), .4, 1.15)), .35, .2, 1600)
    voices = {"tell": tell, "blow": blow, "wave": wave, "shot": shot, "ray": ray, "blast": blast, "roar": roar, "fall": fall}
    top = {"blow": 4600, "wave": 2500, "roar": 2600, "fall": 3000}  # The rest of the treble is only weight in the file.
    return {voice: band(x, 0, top.get(voice, 3200)) for voice, x in voices.items()}
