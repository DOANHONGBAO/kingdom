"""The Crystal Slime King: thick dark slime that slaps and stretches, crystals that grow and crack, bones and a crown."""

from math import cos, pi, sin, tau

import numpy as np
from PIL import Image

from kit import RATE, Cell, add, band, curve, decay, drive, grains, modes, noise, osc, space, sweep, t, value_noise

# Dark to light.
SLIME = [(15, 7, 32), (36, 17, 74), (58, 28, 112), (88, 44, 156), (132, 82, 206), (214, 186, 250)]
GEM = [(22, 10, 48), (70, 34, 138), (108, 62, 192), (150, 100, 226), (196, 156, 248), (240, 226, 255)]
BONE = [(22, 14, 28), (82, 62, 58), (134, 108, 86), (184, 158, 124), (226, 208, 172)]
GOLD = [(26, 12, 14), (104, 54, 20), (164, 96, 28), (218, 152, 44), (250, 210, 104)]


# --- Drawing. Everything here counts in pixels of its cell. ---

def poly(c, points):
    return c.poly([(x / c.w * 2 - 1, y / c.h * 2 - 1) for x, y in points])


def near(c, points, wide):
    """Inside of a thick path of (x, y, share of wide)."""
    mask = np.zeros(c.x.shape, bool)
    for (x0, y0, w0), (x1, y1, w1) in zip(points, points[1:]):
        dx, dy = x1 - x0, y1 - y0
        k = np.clip(((c.px - x0) * dx + (c.py - y0) * dy) / max(1e-6, dx * dx + dy * dy), 0, 1)
        mask |= np.hypot(c.px - x0 - k * dx, c.py - y0 - k * dy) < wide * (w0 + (w1 - w0) * k)
    return mask


def lit(c, mask, tones, gloss=True, seed=1):
    """Shades any shape like a wet body: light on its upper left edge, dark below, sparks of light."""
    depth, inner = np.zeros(mask.shape), mask.copy()
    for _ in range(7):
        depth += inner
        small = inner.copy()
        small[1:] &= inner[:-1]
        small[:-1] &= inner[1:]
        small[:, 1:] &= inner[:, :-1]
        small[:, :-1] &= inner[:, 1:]
        inner = small
    pad = np.pad(depth, 2, mode="edge")
    slope = (pad[4:, 2:-2] - pad[:-4, 2:-2]) + .7 * (pad[2:-2, 4:] - pad[2:-2, :-4])  # Above 0 where it faces the light.
    v = .4 + .085 * slope + .16 * (value_noise(c.px * .16, c.py * .2, seed) - .5)
    c.shade(mask, np.clip(v, 0, .8), tones[1:])
    c.put(mask & (depth <= 1), tones[0])
    if gloss:
        c.put(mask & (depth >= 2) & (depth <= 3) & (slope > 2.6) & (value_noise(c.px * .22, c.py * .22, seed + 5) > .5), tones[-1])


def prism(c, base, tip, wide, seed=0):
    """A crystal from base to tip, with three faces and a dark edge."""
    dx, dy = tip[0] - base[0], tip[1] - base[1]
    long = max(1., np.hypot(dx, dy))
    ux, uy = dx / long, dy / long
    u = ((c.px - base[0]) * ux + (c.py - base[1]) * uy) / long
    v = (-(c.px - base[0]) * uy + (c.py - base[1]) * ux) / wide
    if uy > .2 or (abs(uy) <= .2 and ux < 0):
        v = -v
    slim = np.where(u < .7, .7 + .3 * u / .7, np.clip((1 - u) / .3, 0, 1))  # Wider towards its head, as on the king's back.
    ridge = -.1 + .2 * np.clip((u - .7) / .3, 0, 1)
    face = np.where(v < ridge, .62, .3) + np.where((u > .7) & (v < ridge), .22, 0) + .12 * (value_noise(u * long * .2 + seed, v * 2, 70 + seed) - .5) - .16 * (u < .3)
    c.put((u > -1.4 / long) & (u < 1 + 1.6 / long) & (np.abs(v) < slim + 1.5 / wide), GEM[0])
    c.shade((u > 0) & (u < 1) & (np.abs(v) < slim), face, GEM[1:])
    c.put((np.abs(v - ridge) < .6 / wide) & (u > .15) & (u < .93), GEM[4])


def splat(c, f, seed=4):
    """Slime slapped on the ground. It spreads, lies, and sinks in."""
    k = (.55, .92, 1, 1, .9)[f]
    x, y = (c.px - c.w / 2) / (c.w * .5), (c.py - c.h / 2) / (c.h * .5)
    rng = np.random.default_rng(seed)
    field = .11 * k * k / (x ** 2 * .8 + y ** 2 + .01)
    for i in range(11):  # Arms that flow out of the middle and end in a drop.
        b = tau * (i + rng.uniform(-.32, .32)) / 11
        far, w = rng.uniform(.55, .88) * k, rng.uniform(.036, .07)
        for u in np.linspace(.3, 1, 6):
            wide = w * (1.15 - .6 * u + .75 * (u == 1))
            field = field + (wide / np.maximum(np.hypot(x - far * u * cos(b), y - far * u * sin(b)), .01)) ** 2 * .85
    mask = (field + .35 * (value_noise(c.px * .15, c.py * .2, seed) - .5) > 1.25) & (np.hypot(x, y) < .97)
    for i in range(9):  # Drops that flew ahead of it.
        b, d = tau * (i + rng.uniform(-.3, .3)) / 9, rng.uniform(.8, .92) * k
        mask |= np.hypot(c.px - c.w / 2 * (1 + d * cos(b)), (c.py - c.h / 2 * (1 + d * sin(b))) * 1.35) < rng.uniform(1.4, 2.8)
    if f >= 3:
        mask &= value_noise(c.px * .13, c.py * .17, seed + 9) > (.3 if f == 3 else .52)
    lit(c, mask, SLIME, f < 4, seed)
    return c


def rope(c, f):
    """Slime pulled off the ground: it swells, stretches, thins, and tears."""
    m, foot = c.w / 2, c.h - 8
    tall = (20, 46, 60, 60, 26)[f]
    sway = (0, 2, 5, 6, 3)[f]
    waist = (.8, .5, .3, .12, .3)[f]
    path = [(m + sway * sin(u * 2.6), foot - tall * u, 1 - (1 - waist) * sin(min(1, u * 1.15) * pi) ** .7) for u in np.linspace(0, 1, 12)]
    body = near(c, path, 8.5) | (np.hypot((c.px - m) / 18, (c.py - foot) / 6.4) < 1) | (np.hypot((c.px - m) / 12, (c.py - foot + 5) / 8) < 1)
    top = path[-1]
    body |= np.hypot(c.px - top[0], (c.py - top[1] - 2) * (.62 if f in (2, 3) else 1)) < (9, 7, 5.4, 4.6, 4)[f]
    for q, low, w in ((-9, 26, 2.6), (8, 17, 2.2)):  # Side strands that already sag.
        if f in (1, 2, 3):
            body |= near(c, [(m + q * .5, foot - 4, 1.6), (m + q, foot - low * .6, .8), (m + q * .7 + sway, foot - low * (1.5 if f > 1 else 1), .7)], w)
    if f == 4:
        body |= np.hypot(c.px - m - 7, (c.py - 22) * .7) < 4.4
        body |= np.hypot(c.px - m + 6, (c.py - 34) * .8) < 2.8
    lit(c, body, SLIME, True, 21)
    return c


def glob(c, i):
    long, a = (1, 1.25, 1.5, 1.15)[i], (0, .5, -.4, 1.3)[i]
    x, y = c.x * cos(a) + c.y * sin(a), -c.x * sin(a) + c.y * cos(a)
    body = np.hypot(x / long + .1, y * (1 + .5 * x)) < .58
    lit(c, body, SLIME, True, 30 + i)
    return c


def bubble(c, f):
    r = (.4, .66, .84, .9)[f]
    d = np.hypot(c.x, c.y * 1.08 + (1 - r) * -.5)
    if f < 3:
        c.shade(d < r, .55 - .35 * c.y - .3 * c.x, SLIME[1:5])
        c.put((d < r) & (d > r - .17), SLIME[0])
        c.put(np.hypot(c.x + r * .4, c.y - (1 - r) * .5 + r * .4) < .17, SLIME[5])
    else:
        c.put((np.abs(d - r) < .13) & (np.sin(c.a * 5 + 1) > .1), SLIME[0])
        c.put((np.abs(d - r * .8) < .1) & (np.sin(c.a * 5 + 1) > .45), SLIME[4])
    return c


def cluster(c, f):
    """Crystals push out of the slime, crack, and fall to pieces."""
    rise = (.3, .85, 1, 1, .5)[f]
    foot = c.h - 10
    for i, (x, lean, tall, wide) in enumerate(((21, -12, 29, 6), (43, 12, 27, 6), (26, -5, 45, 7), (38, 6, 39, 6.4), (32, -1, 24, 6))):
        prism(c, (x, foot + (3 if i == 4 else 0)), (x + lean * rise, foot - tall * rise), wide, i)
    if f >= 3:
        n = value_noise(c.px * .2, c.py * .2, 81)
        c.put((np.abs(n - .5) < .03 + .025 * (f - 3)) & (c.rgba[..., 3] > 0), GEM[0])
    x, y = (c.px - 32) / 26, (c.py - foot - 2) / 7
    lit(c, np.hypot(x, y) + .3 * (value_noise(c.px * .25, 0 * c.py, 83) - .5) < 1, SLIME, True, 84)
    return c


def gem(c, i):
    m, r, a = c.w / 2, c.w / 2 - 2.5, (-.9, -.3, -1.4, 2.4)[i]
    prism(c, (m - r * cos(a), m - r * sin(a)), (m + r * cos(a), m + r * sin(a)), c.w * (.2, .24, .17, .27)[i], 11 + i)
    return c


def hand(c, f):
    """The dead inside the slime reach out of it."""
    rise, grip = (.35, .85, 1, 1, .5)[f], (.2, .1, .3, 1, 1)[f]
    foot = c.h - 8
    wrist = (24, foot - 27 * rise)
    bones = [((20, foot, 1.), (wrist[0] - 1.5, wrist[1], .8)), ((27, foot, 1.), (wrist[0] + 2.5, wrist[1], .8))]
    joints = []
    for i, (a, long) in enumerate(((-2.75, 8), (-2.1, 13), (-1.7, 15), (-1.3, 14), (-.75, 11))):
        a += (-1.57 - a) * .15 * grip
        x, y = wrist[0] + 3.5 * cos(a), wrist[1] - 3 + 4 * sin(a)
        for k, share in enumerate((.42, .33, .3)):
            b = a + (1 if a > -1.6 else -1) * grip * k * .75
            nx, ny = x + long * share * cos(b), y + long * share * sin(b)
            bones.append(((x, y, .85 - .15 * k), (nx, ny, .7 - .2 * k)))
            joints.append((x, y))
            x, y = nx, ny
    for grow, tone in ((3.6, BONE[0]), (2.2, BONE[2])):
        for b in bones:
            c.put(near(c, b, grow), tone)
        c.put(np.hypot((c.px - wrist[0]) / 1.4, c.py - wrist[1] + 2) < grow + 1.2, tone)
    for b in bones:
        c.put(near(c, [(x - .8, y - .6, w) for x, y, w in b], 1.1), BONE[4])
    for x, y in joints:
        c.put(np.hypot(c.px - x, c.py - y) < 1.3, BONE[3])
    x, y = (c.px - 24) / 20, (c.py - foot) / 7
    sleeve = (np.hypot(x, y) < 1) | (np.hypot((c.px - 23) / 8.5, (c.py - foot + 6) / (9 * rise)) < 1)
    lit(c, sleeve, SLIME, True, 91)
    return c


def crown(c):
    spikes = [(7, 34), (5, 12), (14, 22), (18, 6), (25, 19), (32, 3), (39, 19), (46, 6), (50, 22), (58, 12), (57, 34)]
    band_ = [(6, 32), (58, 32), (57, 43), (45, 47), (32, 48), (19, 47), (7, 43)]
    c.shade(poly(c, spikes), .95 - .5 * (c.px / 64) - .28 * np.sin(c.px * .9) * (c.py < 30) - .012 * c.py, GOLD[1:])
    c.shade(poly(c, band_), .9 - .55 * (c.px / 64) - .2 * ((c.py > 42) | (c.py == 34)), GOLD[1:])
    for x, y in ((5, 12), (18, 6), (32, 4), (46, 6), (58, 12)):
        c.put(np.hypot(c.px - x, c.py - y) < 1.8, GOLD[4])
    for x in (16, 32, 48):
        c.put(np.hypot((c.px - x) / 4.6, (c.py - 40) / 4) < 1, GOLD[0])
        c.put(np.hypot((c.px - x) / 3.4, (c.py - 40) / 2.9) < 1, GEM[3])
        c.put(np.hypot(c.px - x + 1, c.py - 39) < 1.3, GEM[5])
    c.put((np.abs(c.px - 27 - (c.py - 20) * .3 - 2 * np.sin(c.py * .8)) < .7) & (c.py > 22) & (c.py < 37) & (c.rgba[..., 3] > 0), GOLD[0])
    return c.outline(GOLD[0])


def skull(c):
    head = [(9, 22), (11, 10), (20, 4), (34, 3), (45, 9), (49, 21), (46, 32), (40, 35), (39, 42), (17, 42), (16, 35), (10, 31)]
    n = value_noise(c.px * .2, c.py * .2, 95)
    c.shade(poly(c, head), .98 - .011 * c.py - .007 * c.px + .25 * (n - .5), BONE[1:])
    jaw = [(17, 45), (39, 45), (40, 51), (35, 55), (21, 55), (16, 51)]
    c.shade(poly(c, jaw), .6 - .006 * c.px + .2 * (n - .5), BONE[1:])
    c.put((c.py >= 42) & (c.py < 45) & (c.px > 17) & (c.px < 39), BONE[0])
    for x in range(19, 39, 4):
        c.put((np.abs(c.px - x - 1) < 1.6) & (c.py > 38) & (c.py < 43), BONE[4])
        c.put((np.abs(c.px - x - 1) < 1.6) & (c.py > 44) & (c.py < 48), BONE[3])
        c.put((c.px == x + 3) & (c.py > 37) & (c.py < 49), BONE[0])
    for x, s in ((20, 1), (37, -1)):
        c.put(poly(c, [(x - 6, 21 - s), (x + 6, 21 + s), (x + 5, 30), (x - 4, 31)]), BONE[0])
        c.put(np.hypot(c.px - x, c.py - 26) < 2.6, GEM[3])
        c.put(np.hypot(c.px - x + .5, c.py - 25.5) < 1.2, GEM[5])
    c.put(poly(c, [(28, 30), (32, 37), (25, 37)]), BONE[0])
    c.put(near(c, [(38, 5, 1), (34, 11, 1), (38, 15, 1), (35, 20, .6)], 1), BONE[0])
    c.outline(BONE[0])
    lit(c, (np.abs(c.x) < .92) & (c.py > 53 - 5 * value_noise(c.px * .2, 0 * c.py, 97)) & (c.py < 62 - 5 * np.abs(c.x) ** 3), SLIME, True, 98)
    return c


def glint(c):
    """The violet light in the crystals. Added as light."""
    star = np.exp(-np.abs(c.x) * 20) * np.clip(1 - np.abs(c.y), 0, 1) + np.exp(-np.abs(c.y) * 20) * np.clip(1 - np.abs(c.x), 0, 1)
    v = np.floor(np.clip(np.clip(1 - c.r, 0, 1) ** 2 * .8 + .7 * star, 0, 1) * 7) / 7
    c.rgba[..., :3] = np.stack([140 + 100 * v, 60 + 150 * v, np.full(v.shape, 255.)], -1).astype(np.uint8)
    c.rgba[..., 3] = (v * 235).astype(np.uint8)
    return c


def atlas():
    sheet = Image.new("RGBA", (512, 384))

    def lay(c, x, y):
        sheet.paste(Image.fromarray(c.rgba, "RGBA"), (x, y))

    for f in range(5):
        lay(splat(Cell(96, 64), f), 96 * f, 0)
        lay(rope(Cell(40, 80), f), 40 * f, 64)
        lay(cluster(Cell(64), f), 192 + 64 * f, 144)
        lay(hand(Cell(48, 64), f), 200 + 48 * f, 64)
    for f in range(4):
        lay(glob(Cell(24), f), 24 * f, 144)
        lay(bubble(Cell(24), f), 24 * f, 168)
        lay(gem(Cell(24), f), 96 + 24 * f, 144)
    lay(crown(Cell(64, 56)), 0, 208)
    lay(skull(Cell(56, 64)), 64, 208)
    lay(glint(Cell(64)), 128, 208)
    return sheet.crop((0, 0, 512, 272))


# --- Sound ---

def slap(seconds, seed, low=95, wet=1.):
    """A heavy wet slap: air squeezed out, a thud with a soft skin, and drops."""
    rng = np.random.default_rng(seed)
    f = curve(seconds, (0, low * 2.6), (.05, low * 1.15), (.16, low * .8), (seconds, low * .62)) * (1 + .06 * band(noise(seconds, seed), 0, 35) * 7)
    thud = drive(.32 * osc(f) * decay(seconds, .06, .003) + 1.1 * band(noise(seconds, seed + 1), 70, 420) * decay(seconds, .05, .002), 2.6)
    skin = sweep(noise(seconds, seed + 2), [(0, 2100), (.04, 950), (.12, 480), (seconds, 300)], 1.3) * decay(seconds, .035, .001)
    suck = sweep(noise(seconds, seed + 3), [(0, 380), (.1, 420), (.24, 1300), (seconds, 700)], .6) * curve(seconds, (0, 0), (.08, .3), (.2, 1), (.27, .1), (seconds, 0))
    drops = grains(seconds, blob, .1 + rng.uniform(0, max(.1, seconds - .2), int(9 * wet)), seed + 4)
    return add((thud, 1), (skin, 2.3), (suck, .5 * wet), (drops, .3 * wet))


def blob(rng, low=170, high=620):
    """A bubble that closes: its tone jumps up. Noise in it keeps it thick."""
    n = rng.uniform(.03, .075)
    f = rng.uniform(low, high)
    x = osc(curve(n, (0, f * .7), (n, f * 1.6)), shape="tri") + 1.3 * sweep(noise(n, int(rng.integers(1e6))), [(0, f), (n, f * 2.2)], .8)
    return x * decay(n, n * .28, .003) * rng.uniform(.4, 1)


def gurgle(seconds, rate, seed, low=120, high=460):
    at = np.random.default_rng(seed).uniform(0, seconds - .05, int(rate * seconds))
    return grains(seconds, lambda q: blob(q, low, high), at, seed + 1)


def chime(base, seed, half=.16, crackle=1.):
    """A crystal is struck and cracks: beating tones, choked, with grit."""
    rng = np.random.default_rng(seed)
    n = half * 4
    tones = [(base * r * rng.uniform(.985, 1.015), a, half * h) for r, a, h in ((1, 1, 1), (1.013, .8, .9), (1.58, .6, .6), (2.24, .5, .45), (2.27, .35, .4), (3.1, .22, .25))]
    grit = grains(n, lambda q: band(noise(.02, int(q.integers(1e6))), 700, 3200) * decay(.02, .004, .0004), rng.exponential(.045, 9), seed + 1)
    return modes(n, tones, .001) * .4 + grit * crackle


def growl(seconds, pitch, mouth, seed, wet=1.):
    """A hollow skull speaks through slime: a low throat, the ring of the bone, bubbles that cut the voice."""
    x = t(seconds)
    f = np.interp(x, [p[0] for p in pitch], [p[1] for p in pitch]) * np.clip(1 + .05 * band(noise(seconds, seed), 0, 11) * 12, .8, 1.2)
    folds = osc(f, shape="saw") + .7 * osc(f * .497, shape="square") + .5 * osc(f * 1.007, shape="saw")
    lump = band(np.sign(band(noise(seconds, seed + 1), 5, 19)), 0, 45)
    source = drive(folds, 1.7) * (1 - .6 * wet * np.clip(lump, 0, 1)) + .45 * noise(seconds, seed + 2) * (.5 + .5 * np.clip(-lump, 0, 1))
    out = add((band(source, 45, 190), .5), (sweep(source, [(a, v[0]) for a, v in mouth], .55), 1.7), (sweep(source, [(a, v[1]) for a, v in mouth], .4), 1.7),
              (sweep(source, [(a, v[2]) for a, v in mouth], .4), .5))
    out += .3 * np.interp(np.arange(len(out)) - .011 * RATE, np.arange(len(out)), out)  # The hollow of the skull.
    return drive(out / np.abs(out).max(), 3)


def sounds():
    # Slime is pulled long: a creak that climbs in jerks, bubbles, and a crystal that begins to sing and cracks.
    s = .8
    jerk = band(np.sign(band(noise(s, 3), 6, 24)), 0, 60)
    pull = drive(osc(curve(s, (0, 88), (.3, 118), (.68, 215), (s, 230)) * (1 + .12 * jerk), shape="saw") * (.65 + .35 * jerk), 2)
    tell = add((sweep(pull, [(0, 340), (.4, 620), (.7, 1500), (s, 1500)], .7) * curve(s, (0, .8), (.6, 1), (.72, 0), (s, 0)), 1.2), (gurgle(s, 17, 5) * curve(s, (0, 1), (s, .2)), .6),
               (sweep(noise(s, 6), [(0, 300), (.68, 1500)], .7) * curve(s, (0, .15), (.66, .8), (.71, 0), (s, 0)), .5), (chime(690, 7, .07), .75, .52), (slap(.3, 8, 120, .3), .5))

    # The whole belly comes down, bones and crystals inside.
    blow = add((slap(.75, 11, 74), 1.3), (chime(520, 14, .06), .32, .015), (grains(.75, lambda q: modes(.06, [(q.uniform(420, 900), 1, .008), (q.uniform(1000, 1700), .5, .005)]), (.03, .07, .13, .19), 15), .25))

    # A wall of slime rolls out and crystals tear up through it.
    s = 1.25
    roll = sweep(noise(s, 21), [(0, 300), (.2, 760), (.6, 420), (s, 180)], 1.3) * (1 + .5 * band(noise(s, 22), 0, 16) * 11) * curve(s, (0, 1), (.2, .85), (.7, .5), (s, 0))
    bass = drive(osc(curve(s, (0, 140), (.1, 58), (s, 46)) * (1 + .07 * band(noise(s, 23), 0, 24) * 8), shape="tri"), 2.4) * decay(s, .3)
    wave = add((slap(.7, 24, 80), 1), (drive(roll, 2.2), 1.05), (bass, .5), (gurgle(s, 24, 25, 100, 380) * curve(s, (0, .4), (.3, 1), (s, .3)), .7),
               (chime(610, 26, .12), .35, .12), (chime(455, 27, .14), .35, .3), (chime(770, 28, .08), .25, .47))

    # Spits a lump with a stone in it.
    s = .19
    shot = add((sweep(noise(s, 31), [(0, 520), (.05, 1150), (s, 420)], .9) * decay(s, .028, .005), 1.7), (osc(curve(s, (0, 130), (.05, 290), (s, 150)), shape="tri") * decay(s, .03, .005), .35), (blob(np.random.default_rng(33), 300, 420), .5, .012))

    # Light presses through the crystals: a choir of cracked glass over a thick throb.
    s = .9
    f = curve(s, (0, 250), (.09, 128), (.35, 172), (s, 104)) * (1 + .09 * band(noise(s, 41), 0, 22) * 8)
    glass = sum(osc(f * r, shape="tri") * a for r, a in ((2.13, .4), (2.99, .5), (4.77, .45), (6.31, .3))) * (.6 + .4 * np.sin(tau * 23 * t(s)))
    ray = add((drive(glass, 1.6) * curve(s, (0, .1), (.03, 1), (.6, .6), (s, 0)), .5), (sweep(noise(s, 42), [(0, 700), (.1, 1900), (s, 700)], 1.1) * curve(s, (0, .8), (.05, 1), (.5, .7), (s, 0)), 1.5),
              (drive(band(osc(f * .5, shape="saw"), 60, 600), 2) * curve(s, (0, 1), (.6, .6), (s, 0)), .25), (chime(830, 43, .09), .6), (gurgle(s, 12, 44), .3))

    # A lump bursts on the ground and leaves broken crystal.
    blast = add((slap(.45, 51, 112, .5), 1), (chime(880, 52, .045, 1.5), .5, .008), (chime(1240, 54, .03, 1.2), .25, .05))

    # The dead king raises his voice, and it drowns.
    s = 1.95
    voice = growl(s, [(0, 58), (.3, 84), (.75, 92), (1.2, 70), (s, 46)], [(0, (240, 620, 1500)), (.3, (420, 820, 1900)), (.8, (520, 940, 2200)), (1.25, (330, 760, 1800)), (s, (220, 540, 1300))], 61)
    env = curve(s, (0, 0), (.04, .6), (.3, 1), (.95, 1), (1.4, .5), (s, 0))
    roar = space(add((voice * env, 1), (gurgle(s, 20, 62, 90, 330) * curve(s, (0, .6), (1, .8), (s, 1)), .55), (slap(.5, 63, 70, .4), .45), (chime(540, 64, .16), .16, .3), (chime(405, 65, .2), .16, .75)), .8, .3, 1700)

    # He sinks and boils over. Then the slime bursts, the crystals go, and the crown rings out on the stones.
    s = 2.95
    drown = growl(1.2, [(0, 96), (.4, 82), (1.2, 38)], [(0, (500, 900, 2100)), (.6, (340, 700, 1700)), (1.2, (210, 480, 1200))], 71, 1.3) * curve(1.2, (0, .2), (.04, 1), (.6, .7), (1.2, 0))
    boil = grains(1.15, lambda q: blob(q, 110, 560), 1.12 * np.linspace(0, 1, 46) ** .6, 73)
    burst = add((slap(1.6, 74, 62, 2), 1.7), (drive(band(noise(1.6, 75), 90, 1500) * decay(1.6, .12, .001), 2.2), 1.1), (chime(470, 76, .22, 1.6), .6), (chime(655, 77, .16, 1.6), .5, .03), (chime(910, 78, .1, 1.6), .35, .07),
                (gurgle(1.6, 16, 79, 100, 420) * curve(1.6, (0, .2), (.4, 1), (1.6, .2)), .5))
    metal = lambda base, half: modes(half * 4, [(base * r, a, half * h) for r, a, h in ((1, 1, 1), (1.51, .7, .8), (2.66, .55, .5), (3.94, .3, .3))], .001)  # noqa: E731
    clank = add((metal(610, .13), .5, .62), (metal(640, .08), .3, .84), (metal(655, .05), .2, .97), (metal(660, .04), .13, 1.05))
    fall = space(add((drown, .8), (boil, .55), (burst, 1, 1.1), (clank, .55, 1.1)), .5, .2, 2300)[:int(s * RATE)]

    voices = {"tell": tell, "blow": blow, "wave": wave, "shot": shot, "ray": ray, "blast": blast, "roar": roar, "fall": fall}
    longest = {"tell": .8, "blow": .55, "wave": 1.05, "ray": .7, "blast": .4, "roar": 1.65, "fall": 2.5}
    out = {}
    for voice, x in voices.items():  # Nothing above 5 kHz, and no tail that nobody hears: that halves the files.
        x = band(x, 0, 5000, .12)[:int(longest.get(voice, 1) * RATE)]
        end = min(len(x), int((.45 if voice in ("wave", "roar", "fall") else .12) * RATE))
        x[-end:] *= np.linspace(1, 0, end)
        out[voice] = x
    return out
