"""The Rune Machine: slabs that grind on slabs, copper gears that lock, and light that hums in old glyphs."""
import numpy as np
from kit import *
from PIL import Image

INK, SLATE, STONE, CHALK, CYAN, WHITE = TONES["rune"]
COAL = (44, 46, 60)
TEAL, DEEP = (28, 138, 152), (18, 72, 88)
COPPER = [(52, 26, 24), (104, 54, 38), (164, 88, 56), (214, 138, 92)]
ROCK = [COAL, SLATE, (88, 90, 102), STONE, CHALK]
SAND = [(84, 48, 20), (110, 66, 24), (142, 90, 34), (176, 116, 42), (204, 146, 62)]


def cell(w, h=None):
    """A Cell measured in pixels from its middle."""
    c = Cell(w, h)
    c.x, c.y = c.px + .5 - c.w / 2, c.py + .5 - c.h / 2
    c.r, c.a = np.hypot(c.x, c.y), np.arctan2(c.y, c.x)
    return c


def grain(c, size, seed):
    return value_noise(c.x / size + 60, c.y / size + 60, seed)


GLYPHS = [[[(-6, -8), (-6, 8)], [(-6, -8), (6, -2), (-6, 3)]], [[(0, -9), (0, 9)], [(-7, -3), (0, -9), (7, -3)], [(-5, 5), (5, 5)]],
          [[(-7, -8), (7, 8)], [(7, -8), (-7, 8)], [(-7, -8), (-7, 8)]], [[(0, -9), (7, 0), (0, 9), (-7, 0), (0, -9)], [(0, -3), (0, 3)]],
          [[(-6, 9), (-6, -8), (6, -8), (6, 9)], [(-6, 0), (6, 0)]], [[(-7, 0), (7, 0)], [(-3, -8), (3, 0), (-3, 8)]],
          [[(-6, -8), (6, -8), (-6, 8), (6, 8)]], [[(0, 9), (0, 0), (-7, -8)], [(0, 0), (7, -8)]]]


def carve(c, i, x, y, k, core, rim=None, wide=1.):
    """Glyph i around (x, y), k times its size."""
    lines = [[(x + a * k, y + b * k) for a, b in part] for part in GLYPHS[i]]
    if rim:
        for part in lines:
            c.put(c.line(part, wide + 1.3), rim)
    for part in lines:
        c.put(c.line(part, wide), core)


def puff(f):
    """Stone dust and sand: grey above, brown below."""
    c, k = cell(64), f / 5
    rng = np.random.default_rng(22)
    n = grain(c, 5, 21) * .55 + value_noise(c.x / 2.2 + 30, c.y / 2.2 + 30 + k * 5, 22) * .45
    lobes = sorted(((rng.uniform(0, 6.28), rng.uniform(.25, 1), rng.uniform(7, 12)) for _ in range(12)), key=lambda q: np.sin(q[0]) * q[1])
    for i, (a, far, r) in enumerate(lobes):
        d = far * (6 + 15 * k ** .6)
        x, y, r = c.x - d * np.cos(a) * 1.15, c.y - d * np.sin(a) * .7 + 5 * k, r * (.6 + .5 * k ** .5)
        ball = (np.hypot(x, y) < r * (.8 + .4 * n)) & (n > .05 + .62 * k ** 1.5)
        c.shade(ball, .5 - (x + 1.6 * y) / r * .24 + .5 * (n - .5) - .15 * k, SAND if i % 3 == 2 else [COAL, SLATE, (88, 84, 92), (118, 114, 118), (150, 144, 140)])
    return c


def loose(i):
    """Six splinters of stone, a copper band and a horn."""
    c = cell(32)
    x, y = c.x, c.y
    if i < 6:
        shapes = [[(-11, 2), (-6, -9), (5, -11), (12, -2), (7, 9), (-5, 10)], [(-9, 8), (-10, -5), (0, -11), (9, -7), (10, 5), (2, 11)],
                  [(-12, -3), (-1, -9), (11, -5), (8, 6), (-6, 8)], [(-6, 9), (-9, -3), (-1, -8), (7, -3), (6, 7)], [(-7, 4), (-4, -6), (5, -7), (8, 3), (1, 8)], [(-6, 2), (0, -6), (7, -1), (3, 6)]]
        m = c.poly(shapes[i])
        facet = .22 * (y < -2 - .3 * x) - .2 * (x > 4)
        c.shade(m, .5 + facet - .018 * (x + y) + .4 * (grain(c, 3, 40 + i) - .5), ROCK)
        c.put(m & (np.abs(y + 2 + .3 * x) < .7), SLATE)
        if i < 3:
            carve(c, (0, 5, 7)[i], 0, 0, .55, CYAN, DEEP, .9)
    elif i == 6:
        band_ = c.line([(-12, 5), (-4, -2), (6, -4), (12, 2)], 4)
        c.shade(band_, .6 - .07 * (y + .4 * x), COPPER)
        c.put(np.hypot(x + 4, y + 2) < 1.4, COPPER[0])
        c.put(np.hypot(x - 6, y + 3) < 1.4, COPPER[0])
    else:
        c.shade(c.line([(-10, 8), (-2, 6), (6, -1), (9, -12)], 5.4, .8), .55 - .05 * (x + y) + .3 * (grain(c, 3, 47) - .5), COPPER)
    return c.outline(INK)


def slab(f):
    """A block of the old floor is pushed up, tilts and drops back."""
    c = cell(64)
    up, lean = ((.18, -.02), (.7, -.12), (1, -.2), (.95, -.24), (.55, -.3), (.12, -.34))[f]
    tall, old = 38 * up, (c.x, c.y)
    c.x, c.y = c.x + lean * (c.y - 20), c.y - lean * c.x * .5
    y0 = 18 - tall
    front = (np.abs(c.x) < 17) & (c.y > y0) & (c.y < 22)
    top = c.poly([(-17, y0), (17, y0), (21, y0 - 10), (-12, y0 - 10)])
    side = c.poly([(17, y0), (21, y0 - 10), (21, 16), (17, 22)])
    n = grain(c, 4, 50) * .6 + grain(c, 2, 51) * .4
    c.shade(front, .36 - .01 * c.x + .6 * (n - .5), ROCK[:4])
    c.shade(top, .72 + .5 * (n - .5), ROCK[1:])
    c.shade(side, .18 + .5 * (n - .5), ROCK[:3])
    c.put(front & (np.abs(c.y - y0) < 1), CHALK)
    c.put(front & ((np.abs(c.x + 9 + 2 * np.sin(c.y * .5)) < .8) & (c.y > y0 + 12)), INK)
    if up > .5:
        carve(c, 3, 0, y0 + 14, .85, CYAN, DEEP)
    c.outline(INK)
    c.x, c.y = old
    heap = np.hypot(c.x / 27, (c.y - 22) / 7) < 1 + .4 * (value_noise(c.x / 3 + 20, c.y / 3 + 20, 60 + f) - .5)
    c.put(heap & (c.y > 20) & (c.rgba[..., 3] > 0), INK, 0)
    c.shade(heap & (c.y > 18 + 2 * np.sin(c.x * .6)), .85 - (c.y - 17) / 15 + .3 * (n - .5), SAND)
    return c


def gear(size, teeth, seed):
    """Copper teeth on a wheel of stone, seen from above."""
    c = cell(size)
    s = size / 2 - 2
    wave = np.cos(c.a * teeth)
    rim = s * (.83 + .15 * np.clip(wave * 2.6, -1, 1))
    n = grain(c, 3, seed) * .6 + grain(c, 6, seed + 1) * .4
    lit = -.3 * (c.x + c.y) / s
    c.shade((c.r < rim), .5 + lit + .4 * (n - .5), COPPER)
    c.put((c.r < s * .72) & (c.r > s * .67), INK)
    c.shade(c.r < s * .67, .5 + lit * .8 + .5 * (n - .5), ROCK)
    spoke = np.abs(np.remainder(c.a * 4 / 6.2832 + .5, 1) - .5) * c.r * 1.57
    hollow = (c.r > s * .3) & (c.r < s * .56) & (spoke > s * .1)
    c.put(hollow, (0, 0, 0), 0)
    c.outline(INK)
    c.put(c.r < s * .25, INK)
    c.put((c.r < s * .2), TEAL)
    c.put(c.r < s * .12, CYAN)
    for i in range(teeth):
        a = 6.2832 * i / teeth
        c.put(np.hypot(c.x - s * .78 * np.cos(a), c.y - s * .78 * np.sin(a)) < s * .035 + .4, COPPER[0])
    return c


def seal():
    """The plate that turns under it: eight sides of stone, a ring of glyphs, a square lock."""
    c = cell(160)
    side = np.maximum(np.maximum(abs(c.x), abs(c.y)), (abs(c.x) + abs(c.y)) * .7071)
    n = grain(c, 5, 70) * .6 + grain(c, 2, 71) * .4
    c.shade((side < 76) & (side > 46), .36 + .5 * (n - .5) - .0015 * (c.x + c.y), ROCK[:4])
    c.put((side < 76) & (side > 74), INK)
    c.put((side < 48) & (side > 46), INK)
    c.put((np.abs(side - 71.5) < 1) | (np.abs(side - 50.5) < 1), TEAL)
    joint = np.abs(np.remainder((c.a + .3927) * 8 / 6.2832 + .5, 1) - .5) * c.r * .785
    c.put((side < 74) & (side > 48) & (joint < 1.2), INK)
    for i in range(8):
        a = 6.2832 * i / 8
        carve(c, i, 61 * np.cos(a), 61 * np.sin(a), .75, CYAN, DEEP, 1.1)
    lock = np.abs(np.maximum(abs(c.x), abs(c.y)) - 26) < 2.4
    c.put(lock & (np.minimum(abs(c.x), abs(c.y)) > 7), SLATE)
    c.put((np.abs(np.maximum(abs(c.x), abs(c.y)) - 26) < .8) & (np.minimum(abs(c.x), abs(c.y)) > 8), TEAL)
    c.put((side < 74) & (n < .2), INK, 0)
    return c


def split(c, seed, arms, reach, start=0.):
    """Cracks that branch from the middle: a list of (path, width)."""
    rng, out = np.random.default_rng(seed), []
    for i in range(arms):
        a, x, y, path = 6.2832 * (i + rng.uniform(-.25, .25)) / arms, 0., 0., []
        x, y = start * np.cos(a), start * np.sin(a) * .8
        for k in range(6):
            path.append((x, y))
            a += rng.uniform(-.5, .5)
            far = reach / 5 * rng.uniform(.75, 1.1)
            x, y = x + far * np.cos(a), y + far * np.sin(a) * .8
            if k == 2:
                b = a + rng.choice([-.9, .9])
                out.append(([(x, y), (x + far * np.cos(b), y + far * np.sin(b)), (x + 1.8 * far * np.cos(b + .4), y + 1.8 * far * np.sin(b + .4))], .55))
        out.append((path, 1.))
    return out


def crack(c, paths, wide, shine):
    """Black fissures with a lit lower edge, or only the light inside of them."""
    if shine:
        for path, k in paths:
            c.put(c.line(path, wide * k * 1.5, .7), CYAN, 90)
        for path, k in paths:
            c.put(c.line(path, wide * k * .7, .5), CYAN)
        for path, k in paths:
            c.put(c.line(path[:3], wide * k * .4, .2), WHITE)
        return c
    for path, k in paths:
        c.put(c.line([(x, y + 1.6) for x, y in path], wide * k * 1.35, .8), (222, 172, 98))
    for path, k in paths:
        c.put(c.line(path, wide * k * 1.25, .7), (66, 44, 36))
    for path, k in paths:
        c.put(c.line(path, wide * k * .9, .3), INK)
    return c


def crater(shine):
    """What a fist of stone leaves: a print of four knuckles and the floor broken around it."""
    c = cell(128, 96)
    paths = split(c, 83, 9, 52, 18)
    if shine:
        return crack(c, paths, 2.2, True)
    crack(c, paths, 2.4, False)
    n = grain(c, 4, 84)
    d = np.hypot(c.x / 30, c.y / 23) * (1.12 - .25 * n)
    c.put(d < 1.12, (222, 172, 98))
    c.put((d < 1.06) & ~((d > .95) & (c.y > 6)), SLATE)
    c.shade(d < .95, .95 - d * .5 + .02 * c.y + .4 * (n - .5), [INK, COAL, SLATE, (88, 84, 92)])
    for i in range(4):
        x, y = -15 + 10 * i, 2 + 2 * abs(i - 1.5)
        c.put(np.hypot(c.x - x, (c.y - y) / 1.7) < 5, INK)
        c.put((np.hypot(c.x - x, (c.y - y) / 1.7) < 5) & (np.hypot(c.x - x, (c.y - y + 1.5) / 1.7) > 4.8), STONE)
    return c


def flash():
    """Light bursts from a core, in hard steps."""
    c = cell(96)
    ray_ = .5 + .5 * np.cos(c.a * 8) ** 6 + .25 * np.cos(c.a * 5 + 1) ** 8
    for far, tone, alpha in ((46, TEAL, 70), (34, CYAN, 120), (21, CYAN, 220), (11, WHITE, 255)):
        c.put(c.r < far * ray_ + (far < 30) * far * .3, tone, alpha)
    return c


def shaft():
    """A blade of light that stands on a crack."""
    c = cell(32, 128)
    k = (c.y + 64) / 128
    n = value_noise(c.x / 2.5 + 20, c.y / 30 + 20, 90)
    c.put((np.abs(c.x) < 13 * k ** .5) & (n > .75 - k * .6), TEAL, 80)
    c.put((np.abs(c.x) < 7 * k ** .6) & (n > .6 - k * .6), CYAN, 130)
    c.put(np.abs(c.x) < 2.4 * k, WHITE, 230)
    return c


def glow(i):
    c = cell(32)
    carve(c, i, 0, 0, 1.1, CYAN, (20, 104, 118), 1.3)
    carve(c, i, 0, 0, 1.1, WHITE, None, .55)
    return c


def boulder(c, x, y, r, seed):
    n = value_noise(c.x / 4 + 70, c.y / 4 + 70, seed)
    corners = [(x + r * (1 + .22 * np.sin(i * 2.4 + seed)) * np.cos(i * 6.2832 / 7), y + r * .82 * (1 + .22 * np.cos(i * 3.1 + seed)) * np.sin(i * 6.2832 / 7)) for i in range(7)]
    grown = [(x + (a - x) * (1 + 1.6 / r), y + (b - y) * (1 + 1.6 / r)) for a, b in corners]
    c.put(c.poly(grown), INK)
    u, v = (c.x - x) / r, (c.y - y) / r
    c.shade(c.poly(corners), .5 + .2 * (v < -.25 - .2 * u) - .18 * (u > .4) - .16 * (u + v) + .4 * (n - .5), ROCK)
    c.put(c.poly(corners) & (np.abs(v + .25 + .2 * u) < .5 / r), SLATE)


def ruin(shine):
    """The heap that is left. Its helmet lies on top and the core goes out below."""
    c = cell(160, 96)
    c.y += 3
    if shine:
        c.put(np.hypot(c.x + 3, c.y - 16) < 21, TEAL, 70)
        c.put(np.hypot(c.x + 3, c.y - 16) < 14, CYAN, 110)
        c.put(np.hypot(c.x + 3, c.y - 16) < 7, WHITE)
        for path in ([(-12, 14), (-30, 22), (-46, 21)], [(6, 25), (14, 38), (32, 42)], [(9, 12), (24, 8), (36, 16)]):
            c.put(c.line(path, 1.4, .5), CYAN)
        for s in (-1, 1):
            c.put(c.poly([(-6 + s * 3, -22), (-6 + s * 13, -27), (-6 + s * 11, -20)]), CYAN)
        return c
    shade_ = np.hypot(c.x / 76, (c.y - 30) / 22) < 1
    c.put(shade_ & (grain(c, 4, 101) > .2), (92, 60, 40))
    for x, y, r in ((-54, 28, 13), (52, 30, 14), (-34, 14, 15), (34, 12, 16), (-20, 34, 13), (22, 36, 14), (-66, 38, 6), (66, 42, 6), (2, 2, 19)):
        boulder(c, x, y, r, int(100 + x))
    c.put(np.hypot(c.x + 3, c.y - 16) < 9.5, INK)
    c.put(np.hypot(c.x + 3, c.y - 16) < 6.5, DEEP)
    for s in (-1, 1): # The helmet with its horns.
        horn = [(-6 + s * 14, -26), (-6 + s * 27, -29), (-6 + s * 30, -41)] if s < 0 else [(8, -26), (20, -31), (21, -38)]
        c.put(c.line(horn, 6.2, 2.4), INK)
        c.shade(c.line(horn, 4.8, 1.2), .55 - .04 * (c.x - horn[1][0] + c.y + 32), COPPER)
    helm = c.poly([(-22, -36), (10, -38), (13, -16), (4, -8), (-15, -7), (-23, -15)])
    c.put(c.poly([(-24, -38), (12, -40), (15, -15), (5, -6), (-16, -5), (-25, -14)]), INK)
    c.shade(helm, .55 - .014 * (c.x + 6 + c.y + 22) + .4 * (grain(c, 3, 103) - .5), ROCK)
    c.shade(helm & (np.abs(c.x + 6) < 3.4), .5 - .02 * (c.y + 20), COPPER)
    for s in (-1, 1):
        c.put(c.poly([(-6 + s * 2, -21), (-6 + s * 14, -28), (-6 + s * 12, -18)]), INK)
    c.put(helm & (c.y > -14) & (np.remainder(c.x, 5) < 2), INK)
    n = grain(c, 5, 104)
    low = (c.y > 42 + 5 * (n - .5) + (c.x / 80) ** 2 * -10) & (np.hypot(c.x / 78, (c.y - 38) / 15) < 1)
    c.shade(low, .85 - (c.y - 38) / 18 + .3 * (n - .5), SAND)
    return c


def atlas():
    out = Image.new("RGBA", (512, 512))

    def put(c, x, y):
        out.paste(Image.fromarray(c.rgba), (x, y))

    for f in range(6):
        put(puff(f), 64 * f, 0)
        put(slab(f), 64 * f, 64)
    for i in range(8):
        put(loose(i), 384 + 32 * (i % 4), 32 * (i // 4))
        put(glow(i), 384 + 32 * (i % 4), 64 + 32 * (i // 4))
    put(seal(), 0, 128)
    put(gear(96, 12, 30), 160, 128)
    put(gear(64, 8, 33), 256, 128)
    put(shaft(), 320, 128)
    put(flash(), 352, 128)
    big = split(None, 80, 8, 62)
    put(crack(cell(128), big, 2.8, False), 0, 288)
    put(crack(cell(128), big, 2.8, True), 128, 288)
    put(crater(False), 256, 288)
    put(crater(True), 384, 288)
    put(ruin(False), 0, 416)
    put(ruin(True), 160, 416)
    return out


# --- Voices ---

def stone(rng, size=1.):
    """A block knocks on a block: short, dull, with grit."""
    p = rng.uniform(.88, 1.14) / size
    grit = band(noise(.12, int(rng.integers(9999))), 350, 2400) * decay(.12, .009, .001)
    return add((modes(.12, [(175 * p, 1, .022), (410 * p, .9, .015), (735 * p, .7, .011), (1290 * p, .45, .007)], .0008), .8), (grit, .9)) * rng.uniform(.6, 1)


def tooth(rng, size=1.):
    """A copper tooth drops into its gap."""
    p = rng.uniform(.96, 1.05) / size
    return modes(.16, [(236 * p, .7, .03), (613 * p, 1, .026), (1077 * p, .7, .02), (1711 * p, .45, .013), (2540 * p, .2, .008)], .0008) * rng.uniform(.75, 1)


def grind(seconds, rate, path, seed):
    """Stone drags on stone: it sticks and slips. rate: (time, slips each second)."""
    f = np.interp(t(seconds), *zip(*rate)) * (1 + .25 * band(noise(seconds, seed), 0, 12) * 20)
    slip = np.cumsum(np.maximum(f, 4)) / RATE % 1
    raw = noise(seconds, seed + 1) + .8 * osc(np.interp(t(seconds), *zip(*[(a, q * .31) for a, q in path])), shape="saw") * (.6 + .4 * noise(seconds, seed + 2))
    return 2 * sweep(raw * (1 - slip) ** 2.2, path, 1.7)


def hum(seconds, pitch, open_, seed):
    """Light in the glyphs: reeds that beat against each other behind an opening filter."""
    low = np.interp(t(seconds), *zip(*pitch))
    wander = 1 + .012 * osc(5.3, seconds) + .008 * osc(8.9, seconds)
    voice = sum(g * osc(low * k * (wander if i % 2 else 2 - wander), shape="saw") for i, (k, g) in enumerate(((1, 1), (1.507, .7), (2.02, .6), (2.99, .5), (4.53, .35))))
    return 1.6 * sweep(drive(voice, 1.6), open_, 1.5)


def thud(seconds, high, low, half, seed, amount=3):
    drop = osc(low + (high - low) * .5 ** (t(seconds) / .04), shape="tri")
    return drive((drop + 1.3 * band(noise(seconds, seed), low, high * 2.5)) * decay(seconds, half, .002), amount)


def breakup(seconds, half, seed, high=2200):
    """Rock tears: noise in jolts."""
    jolts = np.random.default_rng(seed).uniform(0, 1, int(seconds * 90) + 3) ** 2.5
    return 2 * band(noise(seconds, seed + 1), 230, high) * jolts[(t(seconds) * 90).astype(int)] * decay(seconds, half, .001)


def rubble(seconds, n, start, end, seed, small=.5, large=1.6):
    times = start + (end - start) * np.sort(np.random.default_rng(seed).uniform(0, 1, n)) ** 1.5
    return grains(seconds, lambda q: stone(q, q.uniform(small, large)), times, seed) * curve(seconds, (0, 1), (end, .25))


def sounds():
    one = lambda i: np.random.default_rng(i)
    tell = add((tooth(one(1), 1.2), .75), (tooth(one(2), 1.05), .6, .27), (tooth(one(3), .9), .6, .47), (tooth(one(4), .8), .6, .61),
               (grind(.75, [(0, 19), (.7, 42)], [(0, 380), (.7, 820)], 11) * curve(.75, (0, .7), (.1, 1), (.75, .1)), 1),
               (hum(.75, [(0, 82), (.7, 164)], [(0, 240), (.68, 1900), (.75, 900)], 12) * curve(.75, (0, .1), (.66, 1), (.75, 0)), .75),
               (drive(osc(curve(.75, (0, 82), (.7, 164)), shape="tri"), 2) * curve(.75, (0, .3), (.66, 1), (.75, 0)), .3))
    blow = add((thud(.7, 170, 50, .05, 21, 4), .62), (stone(one(5), 1.5), 1.2), (stone(one(6), .9), .7, .045), (breakup(.45, .06, 22), 1.3), (rubble(.65, 13, .1, .55, 23, .4, 1.1), .5))
    steps = [.0, .13, .25, .38, .52, .67, .84]
    wave = add(*[(add((thud(.3, 150 - 9 * i, 52, .035, 30 + i), .45), (stone(one(31 + i), 1.35 - .08 * i), 1.2), (breakup(.2, .03, 40 + i, 1800), .7)), .95 ** i * (1 - .095 * i), at) for i, at in enumerate(steps)],
               (band(noise(1.2, 38), 55, 210) * curve(1.2, (0, .4), (.3, 1), (1.2, 0)), .9), (grind(1.2, [(0, 44), (1.2, 16)], [(0, 900), (1.2, 300)], 39) * curve(1.2, (0, .4), (.3, 1), (1.2, 0)), .8))
    shot = add((stone(one(7), 1.05), 1), (thud(.16, 210, 95, .02, 51, 2), .35), (hum(.24, [(0, 330), (.24, 190)], [(0, 1500), (.24, 500)], 52) * decay(.24, .04, .006), .3))
    burn = curve(.9, (0, .4), (.07, 1), (.55, .75), (.9, 0))
    ray = add((stone(one(8), 1.2), .9), (breakup(.3, .05, 61, 2600), .6), (hum(.9, [(0, 74), (.08, 148), (.6, 139), (.9, 92)], [(0, 320), (.09, 1700), (.6, 1150), (.9, 330)], 62) * burn * (.75 + .25 * osc(23, .9, "tri")), 1.2),
              (drive(osc(curve(.9, (0, 74), (.08, 148), (.6, 139), (.9, 92)), shape="saw"), 2) * burn * (.6 + .4 * osc(11.5, .9, "tri")), .28), (band(noise(.9, 63), 900, 2600) * burn * (.5 + .5 * osc(47, .9, "tri")), .25))
    blast = add((thud(.55, 160, 55, .045, 71), .5), (breakup(.4, .045, 72), 1.1), *[(stone(one(73 + i), 1.25 - .17 * i), .85 - .13 * i, at) for i, at in enumerate((.0, .11, .19, .3, .37))])
    n = 1.85
    throat = drive(osc(curve(n, (0, 44), (.3, 71), (1.1, 63), (n, 39)) * (1 + .05 * band(noise(n, 81), 0, 30) * 12), shape="saw") + .6 * osc(curve(n, (0, 89), (.3, 145), (1.1, 124), (n, 76)), shape="saw"), 4)
    mouth = curve(n, (0, .2), (.16, 1), (1.15, .85), (n, 0)) * (.7 + .3 * osc(curve(n, (0, 17), (n, 11)), shape="tri"))
    roar = add((band(throat, 60, 260) * mouth, .75), (sweep(throat, [(0, 230), (.35, 560), (1.1, 430), (n, 190)], .9) * mouth, 1.6), (sweep(throat, [(0, 600), (.35, 1350), (1.1, 1020), (n, 480)], .7) * mouth, 1.7),
               (sweep(throat, [(0, 1700), (.35, 2500), (n, 1500)], .5) * mouth, .8), (grind(n, [(0, 20), (.5, 33), (n, 13)], [(0, 300), (.4, 760), (n, 260)], 82) * mouth, .9),
               (stone(one(9), 1.7), 1.1), *[(tooth(one(83 + i), 1.35), .35, .1 + .17 * i) for i in range(7)])
    dying = add((hum(1.12, [(0, 205), (.3, 190), (1.12, 38)], [(0, 1900), (.5, 1100), (1.12, 260)], 91) * curve(1.12, (0, .8), (.8, .8), (1.12, .1)) * (.65 + .35 * osc(curve(1.12, (0, 31), (1.12, 7)), shape="square")), .8),
                (rubble(1.12, 11, 0, 1.05, 92, 1, 1.8) * curve(1.12, (0, .8), (1.12, 2.6)), .6), *[(breakup(.25, .04, 93 + i), .5 + .13 * i, at) for i, at in enumerate((0, .34, .6, .8, .95))])
    fall = add((dying, .8), (thud(1.3, 170, 41, .13, 101, 5), 1.05, 1.1), (stone(one(10), 2.2), 1.5, 1.1), (breakup(1.1, .13, 102, 2600), 1.8, 1.1), (band(noise(1.4, 103), 55, 260) * decay(1.4, .28, .01), .9, 1.12),
               (rubble(1.5, 30, .08, 1.35, 104, .4, 1.8), .85, 1.15), *[(tooth(one(105 + i), 1.1 + .08 * i), .5 - .05 * i, at) for i, at in enumerate((1.52, 1.68, 1.88, 2.13, 2.45))],
               (hum(1, [(0, 98), (1, 47)], [(0, 700), (1, 200)], 106) * curve(1, (0, .8), (1, 0)), .3, 1.6))
    voices = {"tell": tell, "blow": blow, "wave": wave, "shot": shot, "ray": ray, "blast": blast, "roar": space(roar, .4, .2, 1800), "fall": space(fall, .3, .16, 1800)[:int(2.4 * RATE)]}
    return {k: band(x, 0, 3600, .12) for k, x in voices.items()}  # Dark, and small files.
