"""The Eternal Ice Dragon: old glacier ice that cracks, claws, a freezing breath, wings, and a skull that outlasts it."""

from math import cos, pi, sin, tau

import numpy as np
from PIL import Image

from kit import RATE, Cell, TONES, add, band, curve, decay, drive, grains, modes, noise, osc, space, sweep, t, value_noise

T = TONES["frost"]
# Ice that has to stand out on snow, its scales, and old bone. Dark to light.
ICE = [(9, 18, 44), (22, 52, 102), (42, 92, 164), (84, 148, 212), (158, 210, 242), (232, 248, 255)]
HIDE = [(9, 14, 38), (22, 36, 80), (32, 56, 118), (52, 92, 160), (92, 142, 200)]
BONE = [(12, 20, 44), (54, 74, 106), (102, 130, 160), (156, 184, 204), (212, 230, 238), (246, 252, 255)]


# --- Drawing. Everything here counts in pixels of its cell. ---

def poly(c, points):
    return c.poly([(x / c.w * 2 - 1, y / c.h * 2 - 1) for x, y in points])


def prism(c, base, tip, wide, tones, seed=0, rough=True):
    """A crystal from base to tip: a light, a middle and a dark face, and an oblique point."""
    dx, dy = tip[0] - base[0], tip[1] - base[1]
    long = max(1., np.hypot(dx, dy))
    ux, uy = dx / long, dy / long
    u = ((c.px - base[0]) * ux + (c.py - base[1]) * uy) / long
    v = (-(c.px - base[0]) * uy + (c.py - base[1]) * ux) / wide
    if uy > .2 or (abs(uy) <= .2 and ux < 0):
        v = -v  # The light always comes from the upper left.
    slim = np.where(u < .62, .82 + .18 * u / .62, np.clip((1 - u) / .38, 0, 1))
    body = (u > 0) & (u < 1) & (np.abs(v) < slim)
    ridge = -.25 + .3 * np.clip((u - .62) / .38, 0, 1)
    face = np.where(v < ridge, .74, np.where(v < .45, .5, .24)) + np.where((u > .62) & (v < ridge), .16, 0)
    if rough:
        face = face + .22 * (value_noise(u * long * .22 + seed, v * 2.2, 60 + seed) - .5)
        face = face - .16 * (u < .25)
    halo = (u > -1.4 / long) & (u < 1 + 1.6 / long) & (np.abs(v) < slim + 1.5 / wide)
    c.put(halo, tones[0])
    c.shade(body, face, tones[1:])
    c.put(body & (np.abs(v - ridge) < .55 / wide) & (u > .3) & (u < .9), tones[-1])


def branches(seed, arms, long, squash=.6, forks=3):
    """Cracks that run from the middle: (x0, y0, x1, y1, wide, how far along)."""
    rng, out = np.random.default_rng(seed), []

    def run(x, y, a, left, wide, far, depth):
        total = left
        while left > 0:
            step = rng.uniform(4, 8)
            a2 = a + rng.uniform(-.75, .75)
            nx, ny = x + step * cos(a2), y + step * sin(a2) * squash
            w = wide * (.25 + .75 * left / total)
            out.append((x, y, nx, ny, w, far))
            if depth < forks and far > 9 and rng.random() < .24:
                run(nx, ny, a + rng.choice((-1, 1)) * rng.uniform(.5, 1), left * .55, w * .7, far + step, depth + 1)
            x, y, left, far = nx, ny, left - step, far + step

    for i in range(arms):
        run(0, 0, tau * i / arms + rng.uniform(-.25, .25), long * rng.uniform(.75, 1.05), 2.1, 0, 1)
    return out


def segment(c, s, wide, mid):
    x0, y0, x1, y1 = s[0] + mid[0], s[1] + mid[1], s[2] + mid[0], s[3] + mid[1]
    dx, dy = x1 - x0, y1 - y0
    k = np.clip(((c.px - x0) * dx + (c.py - y0) * dy) / max(1e-6, dx * dx + dy * dy), 0, 1)
    return np.hypot(c.px - x0 - k * dx, (c.py - y0 - k * dy)) < wide


def cracks(c, seed, share, arms=6, glow=False):
    mid, segs = (c.w / 2, c.h / 2), branches(seed, arms, c.w * .47)
    far = max(s[5] for s in segs) * share
    segs = [s for s in segs if s[5] <= far]
    if glow:
        for grow, tone, alpha in ((3.4, T[2], 70), (1.6, T[3], 150), (.2, T[4], 255)):
            for s in segs:
                c.put(segment(c, s, s[4] * .5 + grow, mid), tone, alpha)
        return c
    for s in segs:  # The broken lip catches the light below, the gap is deep.
        c.put(segment(c, (s[0] + 1, s[1] + 2, s[2] + 1, s[3] + 2), s[4] * .75 + .7, mid), ICE[3])
    for s in segs:
        c.put(segment(c, s, s[4] + .45, mid), ICE[1])
    for s in segs:
        if s[4] > 1:
            c.put(segment(c, s, s[4] - .5, mid), ICE[0])
    rng = np.random.default_rng(seed + 1)
    for _ in range(int(9 * share)):  # Slabs that tilted up beside the gap.
        s = segs[rng.integers(len(segs))]
        x, y, w = s[2] + mid[0] + rng.uniform(-6, 6), s[3] + mid[1] + rng.uniform(-4, 4), rng.uniform(3, 6)
        c.put(poly(c, [(x - w - 1, y + 2), (x - w * .3, y - w * .8 - 1), (x + w + 1, y), (x + w * .3, y + 3)]), ICE[0])
        c.put(poly(c, [(x - w, y + 1), (x - w * .3, y - w * .8), (x + w, y), (x + w * .3, y + 2)]), ICE[2])
        c.put(poly(c, [(x - w, y + 1), (x - w * .3, y - w * .8), (x + w * .2, y - w * .3), (x - w * .1, y + 1)]), ICE[4])
    return c


def gouge(c, f):
    """Three claws went through the ice, to the right."""
    k = (.45, .8, 1)[f]
    for i, (y0, bend, start, end) in enumerate(((14, -5, 12, 82), (31, -2, 4, 93), (48, 3, 14, 80))):
        u = np.clip((c.px - start) / (end - start), 0, 1)
        y = y0 + bend * np.sin(u * pi) + 1.2 * (value_noise(c.px * .3, i * 7., 11) - .5)
        w = 3.9 * np.sin(np.minimum(1, u * 1.02) ** .6 * pi) ** .8 + .4
        inside = (c.px > start) & (c.px < start + (end - start) * k)
        d = c.py - y
        c.put(inside & (d > -w - 1) & (d < w + 2.4), ICE[3])
        c.put(inside & (np.abs(d) < w + .6), ICE[0])
        c.put(inside & (d > -w * .2) & (d < w - .4), ICE[1])
        c.put(inside & (d > w * .45) & (d < w - .4), ICE[2])
    rng = np.random.default_rng(5)
    for _ in range(int(13 * k)):
        x, y = rng.uniform(16, 90) * k, rng.uniform(5, 58)
        prism(c, (x, y), (x + rng.uniform(5, 10), y + rng.uniform(-6, 3)), 1.8, ICE, rough=False)
    return c


def pillar(c, f):
    """Ice bursts out of the ground, stands, and breaks off."""
    rise = (.3, .78, 1, 1, .52, .28)[f]
    foot = c.h - 9
    for x, lean, tall, wide in ((13, -7, 36, 5), (37, 9, 41, 5.4), (25, 2, 66, 7.4), (18, -3, 25, 4.4), (32, 5, 21, 4.2)):
        prism(c, (x, foot + (3 if tall < 30 else 0)), (x + lean * rise, foot - tall * rise), wide, ICE, int(x))
    if f >= 3:
        n = value_noise(c.px * .22, c.py * .22, 31)
        c.put((np.abs(n - .5) < .035 + .02 * (f - 3)) & (c.rgba[..., 3] > 0), ICE[0])
    rubble = np.hypot((c.px - 24) / 23, (c.py - foot - 2) / 6) + .4 * (value_noise(c.px * .4, c.py * .5, 33) - .5)
    c.put(rubble < 1, ICE[0])
    c.shade(rubble < .84, .85 - (c.py - foot + 4) / 11 + .4 * (value_noise(c.px * .5, c.py * .6, 35) - .5), ICE[1:5])
    return c


def shard(c, i):
    m, r = c.w / 2, c.w / 2 - 3
    a = (-.9, -.5, -1.3, -.2)[i]
    prism(c, (m - r * cos(a), m - r * sin(a)), (m + r * cos(a), m + r * sin(a)), c.w * (.19, .24, .16, .27)[i], ICE, 9 + i)
    if i in (1, 3):
        prism(c, (m + 2, m + 3), (m + r * .7, m + r * .8), c.w * .11, ICE, 20 + i)
    return c


def scale(c, i):
    """A plate of its hide, bent and torn off."""
    a = i * .8
    x, y = (c.x * cos(a) + c.y * sin(a)) * 1.15, (-c.x * sin(a) + c.y * cos(a)) * 1.15
    leaf = np.maximum(np.hypot(x * 1.25, y + .15), np.abs(x) * 1.1 + np.maximum(0, y) * .85)
    c.put(leaf < 1, HIDE[0])
    c.shade(leaf < .76, .62 - .4 * y - .35 * x, HIDE[1:])
    c.put((np.abs(x) < .1) & (leaf < .7), HIDE[1])
    return c


def mist(c, f):
    """Freezing breath: a ragged roll that thins out."""
    k = f / 3
    out = np.full(c.x.shape, 9.)
    for x, y, r in ((-.42, .22, .4), (.02, .3, .46), (.44, .2, .38), (-.18, -.12, .42), (.26, -.18, .4), (.02, -.42, .3)):
        spread = 1 + .25 * k
        out = np.minimum(out, np.hypot(c.x - x * spread, (c.y - y * spread + .1 * k) * 1.1) / r)
    torn = value_noise(c.x * 3.2 + 9, c.y * 3.6 - k, 41) * .6 + value_noise(c.x * 7, c.y * 7 + k, 43) * .4
    body = out + (torn - .5) * .9
    c.put((body < 1) & (torn > .62 * k), ICE[2])
    c.shade((body < .84 - .2 * k) & (torn > .62 * k), .95 - .45 * (c.y + .8) + .5 * (torn - .5), [(66, 116, 184), (104, 150, 208), (146, 188, 228), (192, 222, 244)])
    return c


def skull(c):
    """The dragon's skull, half on its side, looking right."""
    def horn(points, wide):
        n = 26
        path = [((1 - u) ** 2 * points[0][0] + 2 * u * (1 - u) * points[1][0] + u * u * points[2][0],
                 (1 - u) ** 2 * points[0][1] + 2 * u * (1 - u) * points[1][1] + u * u * points[2][1], wide * (1 - u) + .7) for u in np.linspace(0, 1, n)]
        for x, y, w in path:
            c.put(np.hypot(c.px - x, c.py - y) < w + 1.5, BONE[0])
        for i, (x, y, w) in enumerate(path):
            d = np.hypot(c.px - x, c.py - y) < w
            c.shade(d, .62 - .42 * (c.py - y + (c.px - x) * .3) / w - (.2 if i % 4 == 0 else 0), BONE[1:5])

    horn([(44, 40), (26, 34), (5, 40)], 5)
    horn([(48, 30), (30, 12), (6, 13)], 6.2)
    horn([(56, 25), (46, 8), (28, 2)], 4.4)
    jaw = [(40, 58), (50, 66), (74, 74), (106, 74), (117, 68), (104, 69), (78, 65), (58, 54)]
    head = [(40, 34), (50, 25), (66, 22), (76, 29), (94, 35), (112, 41), (120, 48), (119, 57), (108, 60), (86, 58), (72, 60), (62, 64), (48, 62), (38, 50)]
    c.put(poly(c, jaw), BONE[2])
    n = value_noise(c.px * .18, c.py * .24, 51)
    c.shade(poly(c, jaw), .8 - (c.py - 56) / 26 + .3 * (n - .5), BONE[1:5])
    for i, x in enumerate(range(80, 116, 7)):
        c.put(poly(c, [(x, 71 - (i == 4)), (x + 2.5, 62 - (i == 4)), (x + 5, 71)]), BONE[4])
    c.shade(poly(c, head), .98 - (c.py - 24) / 44 + .32 * (n - .5) - .18 * (c.px < 50), BONE[1:])
    for i, x in enumerate((74, 82, 90, 98, 106, 113)):
        tall = (8, 11, 8, 12, 9, 7)[i]
        c.put(poly(c, [(x - 1, 57), (x + 2.6, 59 + tall), (x + 6, 57)]), BONE[0])
        c.put(poly(c, [(x, 57), (x + 2.4, 57 + tall), (x + 5, 57)]), BONE[4])
    c.put(poly(c, [(58, 33), (72, 36), (79, 43), (70, 47), (60, 44)]), BONE[0])
    c.put(poly(c, [(54, 30), (70, 31), (82, 41), (80, 43), (69, 36), (56, 34)]), BONE[5])
    c.put(poly(c, [(104, 44), (112, 46), (110, 50), (103, 48)]), BONE[0])
    c.put(poly(c, [(46, 48), (56, 50), (58, 58), (48, 57)]), BONE[1])
    for s in ((62, 24, 57, 31), (86, 39, 90, 45), (90, 45, 88, 52), (90, 45, 96, 48)):
        c.put(segment(c, s, .8, (0, 0)), BONE[1])
    c.outline(BONE[0])
    # Ice still holds it.
    for x, lean, tall in ((44, -5, 25), (62, 4, 20), (84, -3, 17), (53, 5, 15), (103, 4, 19), (94, 1, 10)):
        prism(c, (x, 83), (x + lean, 83 - tall), 4.4, ICE, x)
    return c


def wing(c):
    """A torn wing: fingers of bone from one joint, the skin between them in rags."""
    joint, tips = (26, 24), [(54, 4), (88, 12), (108, 34), (100, 62), (68, 82), (36, 86)]
    n = value_noise(c.px * .16, c.py * .16, 61)
    skin = np.zeros(c.x.shape, bool)
    for a, b in zip(tips, tips[1:]):
        mid = ((a[0] + b[0]) / 2 * .78 + joint[0] * .22, (a[1] + b[1]) / 2 * .78 + joint[1] * .22)
        skin |= poly(c, [joint, a, mid, b])
    skin &= n < .7
    c.shade(skin, .75 - .5 * (c.py / c.h) + .7 * (value_noise(c.px * .5, c.py * .5, 63) - .5) - .2 * (n > .6), HIDE[1:4])
    c.outline(HIDE[0])
    for x, y in tips:
        for grow, tone in ((2.5, HIDE[0]), (1.4, HIDE[3])):
            c.put(segment(c, (*joint, x, y), grow, (0, 0)), tone)
        c.put(segment(c, (joint[0], joint[1] - 1, x, y - 1), .6, (0, 0)), HIDE[4])
    for grow, tone in ((5, HIDE[0]), (3.8, HIDE[3]), (1.6, HIDE[4])):
        c.put(segment(c, (*joint, 8, 62), grow, (0, 0)), tone)
        c.put(np.hypot(c.px - joint[0], c.py - joint[1]) < grow + 1.4, tone)
    prism(c, joint, (22, 4), 3, BONE, rough=False)
    return c


def glint(c):
    """Cold light behind the eyes. Added as light."""
    v = np.clip(1 - c.r, 0, 1) ** 2 + .8 * np.exp(-np.abs(c.y) * 22) * np.clip(1 - np.abs(c.x), 0, 1)
    v = np.floor(np.clip(v, 0, 1) * 7) / 7
    c.rgba[..., :3] = np.stack([60 + 170 * v, 150 + 105 * v, np.full(v.shape, 255.)], -1).astype(np.uint8)
    c.rgba[..., 3] = (v * 255).astype(np.uint8)
    return c


def atlas():
    sheet = Image.new("RGBA", (512, 432))

    def lay(c, x, y):
        sheet.paste(Image.fromarray(c.rgba, "RGBA"), (x, y))

    for f in range(4):
        lay(cracks(Cell(128, 96), 73, (.3, .6, .85, 1)[f]), 128 * f, 0)
        lay(mist(Cell(48), f), 288 + 48 * f, 96)
        lay(shard(Cell(32), f), 288 + 32 * f, 160)
        lay(scale(Cell(16), f), 288 + 16 * f, 192)
        lay(shard(Cell(16), f), 352 + 16 * f, 192)
    for f in range(3):
        lay(gouge(Cell(96, 64), f), 96 * f, 96)
    for f in range(6):
        lay(pillar(Cell(48, 80), f), 48 * f, 160)
    lay(skull(Cell(128, 96)), 0, 240)
    lay(wing(Cell(112, 96)), 128, 240)
    lay(cracks(Cell(128, 96), 73, 1, glow=True), 240, 240)
    lay(glint(Cell(64)), 416, 160)
    for i in range(2):
        lay(cracks(Cell(64, 48), 90 + i, 1, 5), 368 + 64 * i, 240)
    return sheet.crop((0, 0, 512, 336))


# --- Sound ---

def snap(rng, low=900, high=3800):
    """One dry crack of ice, with a short ring."""
    n = rng.uniform(.012, .05)
    f = rng.uniform(low, high)
    x = band(noise(n + .05, int(rng.integers(1e6))), f * .6, f * 1.7) * decay(n + .05, n * .3, .0006)
    return x * rng.uniform(.3, 1) * 1.6 + .22 * rng.uniform(.2, 1) * modes(n + .05, [(f * .83, 1, .012), (f * 1.31, .6, .008)])


def ring(seconds, base, seed, half=.12, n=6):
    """Icicles: thin bodies whose tones do not fit together."""
    rng = np.random.default_rng(seed)
    return modes(seconds, [(base * r * rng.uniform(.98, 1.02), 1 / (1 + .6 * i), half * rng.uniform(.6, 1.2) / (1 + .3 * i))
                           for i, r in enumerate((1, 1.47, 2.09, 2.56, 3.39, 4.08)[:n])], .001)


def boom(seconds, top, low, half):
    """Weight that falls. Its growl keeps it alive on small speakers and hides the one frequency."""
    f = curve(seconds, (0, top), (.07, low * 1.35), (seconds, low)) * (1 + .05 * band(noise(seconds, 91), 0, 40) * 7)
    earth = band(noise(seconds, 92), 60, 330) * decay(seconds, half * .8, .001)
    return drive(.42 * osc(f) * decay(seconds, half * .7, .002) + .16 * osc(f * 2.03, shape="saw") * decay(seconds, half * .6, .002) + 1.1 * earth, 2.4)


def shiver(seconds, rate, seed, low, high, fall=0.):
    """Many snaps, thinning out. fall is how quickly, 0 for evenly."""
    rng = np.random.default_rng(seed)
    n = int(rate * seconds)
    at = rng.uniform(0, 1, n) ** (1 + fall) * seconds
    return grains(seconds, lambda q: snap(q, low, high), at, seed + 1)


def throat(seconds, pitch, open_, seed, rasp=27.):
    """A long neck: folds that flutter, a mouth that opens and shuts, and breath through teeth."""
    x = t(seconds)
    jitter = 1 + .035 * band(noise(seconds, seed), 0, 14) * 12 + .012 * np.sin(tau * 5.3 * x)
    f = np.interp(x, [p[0] for p in pitch], [p[1] for p in pitch]) * np.clip(jitter, .85, 1.18)
    folds = osc(f, shape="saw") + .8 * osc(f * .502, shape="saw") + .35 * osc(f * 1.493, shape="tri")
    flutter = .62 + .38 * np.sign(np.sin(tau * np.cumsum(rasp * (1 + .25 * band(noise(seconds, seed + 1), 0, 9) * 10)) / RATE))
    folds = folds * band(flutter, 0, 160)
    air = noise(seconds, seed + 2) * (.55 + .45 * band(flutter, 0, 90))
    source = drive(folds, 1.6) + .5 * air
    out = add((band(source, 50, 210), .85),
              (sweep(source, [(a, v[0]) for a, v in open_], .8), 1.5), (sweep(source, [(a, v[1]) for a, v in open_], .55), 1.15),
              (sweep(source, [(a, v[2]) for a, v in open_], .45), .6), (sweep(air, [(a, v[2] * 1.5) for a, v in open_], .9), .3))
    return drive(out / np.abs(out).max(), 3.2)


def sounds():
    # The glacier tightens: a groan that climbs, snaps that come faster, a drawn breath.
    s = .8
    groan = osc(curve(s, (0, 74), (.5, 104), (s, 132)) * (1 + .05 * band(noise(s, 3), 0, 25) * 8), shape="saw")
    tell = add((sweep(groan, [(0, 260), (.6, 900)], .9) * curve(s, (0, .5), (.55, 1), (.72, .8), (s, 0)), 1.1), (band(groan, 50, 200) * curve(s, (0, .8), (s, .1)), .3),
               (sweep(noise(s, 4), [(0, 500), (.62, 2600)], .8) * curve(s, (0, .05), (.62, .8), (.74, 0), (s, 0)), .7),
               (grains(s, lambda q: snap(q, 700, 2600), .72 * (1 - np.linspace(1, 0, 24) ** 2.1), 7), .8), (snap(np.random.default_rng(2), 500, 900), 1.4), (ring(.4, 1180, 5), .16, .5))

    # Claws through ice: weight, three rips close together, chips.
    s = .75
    rip = sum(np.roll(band(noise(s, 11 + i), 350, 2600) * decay(s, .035, .004), int(.028 * i * RATE)) * (1 if i == 1 else .75) for i in range(3))
    blow = add((boom(s, 170, 58, .1), .75), (drive(rip, 2.2), 1.25), (band(noise(s, 15), 90, 420) * decay(s, .07, .001), .8),
               (shiver(s, 34, 17, 900, 3200, 1.4) * decay(s, .2), .7), (ring(s, 760, 18, .07), .12, .02))

    # The ice sheet splits outwards: a crack like a whip, then a long rolling boom that sinks.
    s = 1.25
    run_ = sweep(noise(s, 21), [(0, 1900), (.25, 900), (s, 190)], 1.1) * curve(s, (0, 1), (.12, .55), (.4, .75), (s, 0))
    wave = add((boom(s, 120, 46, .36), .8), (snap(np.random.default_rng(4), 600, 900), 2.2), (drive(run_, 1.8), 1.1),
               (osc(curve(s, (0, 640), (.16, 210), (s, 88)), shape="tri") * decay(s, .16, .002), .4), (shiver(s, 40, 23, 500, 2300, .5) * curve(s, (0, 1), (s, .15)), .75))

    # A dart of ice leaves: a short puff and a small dull chink.
    s = .2
    shot = add((sweep(noise(s, 31), [(0, 1700), (.1, 700), (s, 420)], .9) * decay(s, .03, .006), 1), (boom(s, 230, 120, .025), .3),
               (modes(s, [(1330, 1, .022), (1985, .5, .015), (2790, .25, .01)], .003), .2))

    # Its breath: a gasp, then a roar of freezing air with ice in it.
    s = .9
    gust = drive(sweep(noise(s, 41), [(0, 300), (.1, 1300), (.4, 850), (s, 600)], 1.5) * (1 + .35 * band(noise(s, 42), 0, 28) * 9), 2) * curve(s, (0, 0), (.012, .9), (.12, 1), (.6, .7), (s, 0))
    low = drive(osc(curve(s, (0, 62), (.1, 96), (s, 70)) * (1 + .04 * band(noise(s, 43), 0, 30) * 8), shape="saw"), 3)
    ray = add((gust, 1), (band(low, 70, 700) * curve(s, (0, .9), (.6, .7), (s, 0)), .4), (shiver(s, 46, 45, 1200, 3600) * curve(s, (0, .3), (.3, 1), (s, .2)), .45), (boom(s, 150, 60, .09), .7))

    # An icicle hits the ground and flies apart.
    s = .55
    blast = add((boom(s, 185, 72, .06), .6), (snap(np.random.default_rng(8), 800, 1100), 1.5), (band(noise(s, 51), 250, 1900) * decay(s, .04, .001), 1.1),
                (shiver(s, 46, 53, 1100, 3400, 1.8) * decay(s, .16), .7), (ring(s, 940, 55, .06), .16, .012))

    # The cry: the jaws open slowly, the voice breaks upwards, then sinks into the chest.
    s = 1.9
    voice = throat(s, [(0, 62), (.22, 96), (.55, 128), (.95, 112), (1.4, 74), (s, 50)],
                   [(0, (300, 760, 1900)), (.25, (560, 1050, 2300)), (.6, (760, 1350, 2700)), (1.1, (620, 1080, 2450)), (s, (320, 700, 1800))], 61)
    shriek = sweep(osc(curve(s, (0, 420), (.35, 690), (.8, 610), (s, 330)) * (1 + .05 * band(noise(s, 64), 0, 40) * 7), shape="saw") + .5 * noise(s, 65), [(0, 900), (.4, 1700), (s, 900)], .7)
    env = curve(s, (0, .0), (.05, .7), (.3, 1), (1.0, .95), (1.5, .45), (s, 0))
    roar = space(add((voice * env, 1), (shriek * curve(s, (0, 0), (.2, .7), (.7, 1), (1.2, 0), (s, 0)), .42), (boom(s, 95, 38, .3), .5), (shiver(s, 14, 67, 700, 2400), .28)), .7, .22, 2200)

    # Its death: a cry that fails while the ice around it tears, then the whole glacier comes down, and icicles go on falling.
    s = 2.95
    last = throat(1.2, [(0, 118), (.3, 104), (.8, 66), (1.2, 38)], [(0, (720, 1250, 2600)), (.5, (520, 980, 2300)), (1.2, (260, 620, 1500))], 71, 21) * curve(1.2, (0, .2), (.04, 1), (.5, .75), (1.05, .25), (1.2, 0))
    strain = grains(1.12, lambda q: snap(q, 500, 2400), 1.1 * (1 - np.linspace(1, 0, 34) ** 1.8), 73)
    crash = add((boom(1.8, 130, 42, .5), 1.0), (drive(band(noise(1.8, 75), 120, 2100) * decay(1.8, .13, .001), 2.4), 1.5), (snap(np.random.default_rng(12), 500, 800), 2.6),
                (sweep(noise(1.8, 76), [(0, 1500), (.5, 420), (1.8, 150)], 1.4) * decay(1.8, .38), 1.4), (shiver(1.8, 62, 77, 700, 3200, 1.1) * decay(1.8, .55), 1.1))
    bells = grains(1.8, lambda q: ring(.35, q.uniform(620, 1500), int(q.integers(1e6)), .06, 5) * q.uniform(.1, .3), np.random.default_rng(79).uniform(.15, 1.5, 11), 80)
    fall = space(add((last, .75), (strain, .55), (crash, 1, 1.1), (bells, .75, 1.1)), .5, .2, 2600)[:int(s * RATE)]

    voices = {"tell": tell, "blow": space(blow, .3, .12), "wave": wave, "shot": shot, "ray": ray, "blast": blast, "roar": roar, "fall": fall}
    longest = {"tell": .8, "blow": .55, "wave": 1.05, "ray": .7, "blast": .4, "roar": 1.65, "fall": 2.5}
    out = {}
    for voice, x in voices.items():  # Nothing above 5 kHz, and no tail that nobody hears: that halves the files.
        x = band(x, 0, 5000, .12)[:int(longest.get(voice, 1) * RATE)]
        end = min(len(x), int((.45 if voice in ("wave", "roar", "fall") else .12) * RATE))
        x[-end:] *= np.linspace(1, 0, end)
        out[voice] = x
    return out
