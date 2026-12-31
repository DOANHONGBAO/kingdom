"""The Lord of Ash: black iron, molten seams, a furnace for a throat, and a greatsword that rings like a bell."""

import numpy as np
from PIL import Image

from kit import TONES, Cell, add, band, curve, decay, drive, grains, modes, noise, osc, space, sweep, value_noise

T = TONES["ember"]
IRON = [(12, 12, 20), (30, 34, 51), (51, 59, 82), (78, 90, 120), (122, 138, 168)]
GOLD = [(46, 26, 20), (110, 66, 30), (176, 116, 44), (226, 172, 78), (255, 226, 146)]
BONE = [(58, 40, 38), (122, 98, 80), (186, 164, 130), (232, 218, 182)]
CHAR = [(16, 10, 14), (30, 18, 20), (48, 28, 26)]


# --- Drawing. rot.py uses these helpers too. ---

class Pixels(Cell):
    """A cell measured in pixels."""

    def __init__(self, w, h=None):
        super().__init__(w, h)
        self.x, self.y = self.px + .5, self.py + .5

    def limb(self, points, wide, thin, tones, seed=1, grain=.35, stretch=.12):
        """A round tapering body along a path, lit from the upper left."""
        best, light, along = np.full(self.x.shape, 9.), np.zeros(self.x.shape), np.zeros(self.x.shape)
        n, far = len(points) - 1, 0.
        for i in range(n):
            (x0, y0), (x1, y1) = points[i], points[i + 1]
            dx, dy = x1 - x0, y1 - y0
            length = max(1e-6, float(np.hypot(dx, dy)))
            k = np.clip(((self.x - x0) * dx + (self.y - y0) * dy) / length ** 2, 0, 1)
            w = wide + (thin - wide) * (i + k) / n
            nx, ny = (self.x - x0 - k * dx) / w, (self.y - y0 - k * dy) / w
            q = np.hypot(nx, ny)
            closer = q < best
            best = np.where(closer, q, best)
            light = np.where(closer, .56 - .5 * (.62 * nx + .78 * ny), light)
            along = np.where(closer, far + k * length, along)
            far += length
        mask = best < 1
        self.shade(mask, light + grain * (value_noise(along * stretch, light * 7, seed) - .5), tones)
        return mask

    def image(self):
        return Image.fromarray(self.rgba, "RGBA")


def strip(sheet, x, y, w, h, frames, draw):
    for f in range(frames):
        c = Pixels(w, h)
        draw(c, f)
        sheet.paste(c.image(), (x + f * w, y))


def halo(c, color):
    """Light without an edge, for a glow scrap."""
    q = np.hypot(c.x / c.w * 2 - 1, c.y / c.h * 2 - 1)
    c.rgba[...] = (*color, 0)
    c.rgba[..., 3] = (np.clip(1 - q, 0, 1) ** 1.8 * 230).astype(np.uint8)


def bent(a, b, sag, n=9):
    """A path from a to b that bows sideways by sag."""
    u = np.linspace(0, 1, n)
    dx, dy = b[0] - a[0], b[1] - a[1]
    far = max(1e-6, float(np.hypot(dx, dy)))
    return [(a[0] + dx * k - dy / far * sag * 4 * k * (1 - k), a[1] + dy * k + dx / far * sag * 4 * k * (1 - k)) for k in u]


def sword(c, f):
    """Frame 0 falls, white hot. In 1 to 4 it stands in the ground and cools."""
    hot = [(T[5], T[4]), (T[5], T[4]), (T[4], T[3]), (T[3], T[2]), (T[2], T[1])][f]
    foot = 124 if f == 0 else 108
    if f:
        q = np.hypot((c.x - 32) / 25, (c.y - 110) / 9) + .35 * (value_noise(c.x * .3, c.y * .3, 5) - .5)
        c.shade(q < 1, 1.1 - q + .3 * (c.y < 108), CHAR + [IRON[2]])
        c.put((q < .62) & (q > .4) & (value_noise(c.x * .35, c.y * .5, 8) > .45), hot[1])
    jag = 1.6 * (value_noise(c.y * .23, c.y * 0, 3) - .5) * 2
    k = np.clip((c.y - 42) / (foot - 42), 0, 1)
    wide = np.where(k < .82, 10.5 - 1.5 * k, 9.3 * (1 - k) / .18 + 1) + jag
    off = c.x - 32
    blade = (c.y > 40) & (c.y < foot) & (np.abs(off) < wide)
    c.shade(blade, .62 - off / 24 + .25 * (value_noise(c.x * .4, c.y * .16, 11) - .5), IRON[1:4])
    c.put(blade & (off < -wide + 1.6), IRON[4])
    c.put(blade & (off > wide - 1.6), IRON[1])
    seam = off - 3.4 * np.sin(c.y * .21) - 1.6 * np.sin(c.y * .53 + 1)
    c.put(blade & (np.abs(seam) < 2.3) & (c.y > 46), hot[1])
    c.put(blade & (np.abs(seam) < .95) & (c.y > 46), hot[0])
    if f == 0:
        c.put(blade & (np.abs(off) > wide - 1.5), T[4])
        c.put(blade & (c.y > foot - 22) & (np.abs(off) < wide - 2), T[5])
    c.limb([(32, 38), (32, 14)], 3.2, 2.8, IRON[1:4], 4, .9, .5)
    for side in (-1, 1):
        c.limb([(32, 40), (32 + side * 12, 41), (32 + side * 19, 36), (32 + side * 22, 28)], 4.4, 1.4, GOLD[1:5], 6)
    c.limb([(32, 41), (32, 39)], 5, 5, GOLD[1:5], 6)
    c.put(np.hypot(c.x - 32, c.y - 40) < 2.2, hot[1])
    c.limb([(32, 11), (32, 9)], 4.4, 4.4, GOLD[1:5], 7)
    c.outline(IRON[0])


def crown(c, f):
    """As it lies: cracked and with a tooth gone."""
    x = c.x - 32
    band_ = (np.abs(x) < 21) & (np.abs(c.y - 34 - .012 * x * x) < 5.5)
    c.put((np.abs(x) < 19) & (np.abs(c.y - 28 + .010 * x * x) < 4), CHAR[1])  # The far rim.
    for i, (at, tall) in enumerate(((-19, 21), (-10, 26), (0, 31), (9, 13), (18, 23))):
        low = 36 + .012 * at * at
        tooth = c.poly([(32 + at - 5.6, low), (32 + at * 1.16 - .5, low - tall), (32 + at + 5.6, low)])
        c.shade(tooth, .75 - (x - at) / 9, GOLD[1:5])
        if i == 3:
            c.put(tooth & (c.y < low - 8), CHAR[1])
    c.shade(band_, .8 - np.abs(x + 6) / 34 - (c.y - 34) / 26 + .2 * (value_noise(c.x * .4, c.y * .4, 3) - .5), GOLD[1:5])
    c.put(band_ & (np.abs(x - 9 - 2 * np.sin(c.y)) < 1), CHAR[0])
    gem = np.hypot(x + 1, c.y - 34)
    c.put(gem < 4, GOLD[0])
    c.put(gem < 3, T[2])
    c.put(np.hypot(x + 2, c.y - 33) < 1.3, T[4])
    c.outline(IRON[0])


def spirit(c, f):
    """His face in the smoke: horned, crowned and burning out."""
    x, y = np.abs(c.x - 32), c.y
    skull = (np.hypot(x / 14, (y - 34) / 13) < 1) | ((x < 9.5) & (y > 34) & (y < 54))
    for i in range(3):
        c.put(c.poly([(24 + i * 8 - 4, 25), (24 + i * 8, 8 + 5 * abs(i - 1)), (24 + i * 8 + 4, 25)]), T[3])
    for side in (-1, 1):
        c.limb(bent((32 + side * 12, 30), (32 + side * 23, 5), -side * 7), 4.6, .8, [T[1], T[2], T[3], T[4]], 4)
    c.shade(skull, 1.02 - np.hypot(c.x - 27, y - 27) / 30 + .3 * (value_noise(c.x * .3, y * .22, 6) - .5), T[2:6])
    eye = c.poly([(18, 31), (29, 36), (28, 41), (20, 40)]) | c.poly([(46, 31), (35, 36), (36, 41), (44, 40)])
    c.put(eye, T[0])
    c.put(np.hypot(x - 7, y - 38) < 1.5, T[5])
    c.put(c.poly([(32, 41), (29.5, 46), (34.5, 46)]), T[0])
    c.put(skull & (np.abs(y - 50) < 1), T[0])
    c.put(skull & (y > 46) & (np.mod(c.x, 4) < 1), T[1])
    c.outline(T[1])
    n = value_noise(c.x * .16, c.y * .12 + f, 21) * .6 + value_noise(c.x * .34, c.y * .26, 22) * .4
    c.rgba[n + (.30 - c.y / 210) < (.15, .47, .62)[f]] = 0


def smoke(c, f):
    k = (f + .5) / 4
    lump = np.full(c.x.shape, 9.)
    rng = np.random.default_rng(12)
    for i in range(7):
        a = 6.283 * i / 7
        far = rng.uniform(5, 9) + 7 * k
        lump = np.minimum(lump, np.hypot(c.x - 24 - far * np.cos(a), c.y - 24 - far * .85 * np.sin(a)) / (rng.uniform(4.5, 9.5) * (.75 + .3 * np.sin(3.1 * k))))
    n = value_noise(c.x * .22, c.y * .22 + f, 14)
    c.shade((lump < 1) & (n > k * .9 - .32), 1.0 - (c.x + c.y) / 74 + .5 * (n - .5), [(20, 16, 22), (34, 28, 34), (52, 43, 48), (72, 60, 62)])
    if f < 2:
        c.put((lump < .8) & (np.abs(value_noise(c.x * .16, c.y * .3, 15) - .5) < .035 - .015 * f), T[2 - f])


def crater(c, f):
    """Ground that burst from below, seen from above at a slant. It cools."""
    hot, rim = [(T[5], T[3]), (T[4], T[3]), (T[3], T[2]), (T[2], T[1])][f]
    q = np.hypot((c.x - 64) / 60, (c.y - 32) / 28)
    n = value_noise(c.x * .13, c.y * .24, 41)
    c.shade((q < .34 + .75 * (n - .25)) & (value_noise(c.x * .5, c.y * .7, 42) > (q - .45) * 1.2), .9 - q, CHAR)
    rng = np.random.default_rng(8)
    paths = []
    for i in range(9):
        a, reach = 6.283 * i / 9 + rng.uniform(-.25, .25), rng.uniform(.62, .98)
        path, b = [], a
        for j in range(6):
            d = reach * (j + .4) / 5.4
            b += rng.uniform(-.24, .24)
            path.append((64 + 60 * d * np.cos(b), 32 + 28 * d * np.sin(b)))
        paths.append((path, 3.0))
        x, y = path[3]
        paths.append(([path[3], (x + rng.uniform(-13, 13), y + rng.uniform(-7, 7))], 1.8))
    for path, w in paths:
        c.put(c.line(path, w + 1.4, .9), CHAR[0])
    for path, w in paths:
        c.put(c.line(path, w, .5), rim)
    for path, w in paths:
        c.put(c.line(path[:4], w * .45, .3), hot)
    core = np.hypot((c.x - 64) / 17, (c.y - 32) / 7.5) + .4 * (value_noise(c.x * .25, c.y * .4, 44) - .5)
    c.put(core < 1.15, CHAR[0])
    c.put(core < .95, rim)
    c.put(core < .62, hot)


def gash(c, f):
    """What the blade leaves in the ground. It bows outwards, to the right."""
    hot, rim = [(T[5], T[4]), (T[4], T[3]), (T[3], T[2]), (T[1], CHAR[2])][f]
    v = (c.y - 32) / 32
    mid = 30 - 7.5 * v * v
    n = value_noise(c.x * .3, c.y * .3, 17)
    wide = 5.6 * np.sqrt(np.clip(1 - v * v, 0, 1))
    off = np.abs(c.x - mid + 2.4 * (value_noise(c.y * .25, c.y * 0, 18) - .5))
    c.shade((off < wide * 1.7 + 6 * (n - .5)) & (np.abs(v) < .97), n, CHAR)
    c.put(off < wide * .72, rim)
    c.put(off < wide * .3, hot)
    for i, y in enumerate((12, 25, 39, 52)):  # Splits run off to both sides.
        side = 1 if i % 2 else -1
        c.put(c.line([(28, y), (28 + side * 9, y + 4 * side), (28 + side * 15, y + 1)], 1.5, .5), rim)


def flame(c, f):
    k = (f + .5) / 7
    tall = 58 * min(1, .35 + 1.5 * k)
    up = (62 - c.y) / tall
    n = value_noise(c.x * .2 + 3, c.y * .11 + f * 1.05, 51) * .65 + value_noise(c.x * .42, c.y * .22 + f * 1.8, 52) * .35
    wide = 13 * np.clip(1 - up, 0, 1) ** .62 * np.clip(up * 7 + .35, 0, 1)
    off = np.abs(c.x - 16 - 9 * np.sin(up * 5.5 - f * 1.1) * np.clip(up - .15, 0, 1) * .55 - 6 * (n - .5))
    body = (off < wide * (.55 + .75 * n)) & (up > 0) & (n > (k - .5) * 1.25 + .1 * up)
    c.shade(body, 1.12 - up * .62 - off / 22 + .4 * (n - .5) - .35 * k, T[1:6])


def shard(c, f):
    """Plates of his armour, torn off and still hot at the break."""
    rng = np.random.default_rng(60 + f)
    n = 6
    points = [(16 + rng.uniform(6.5, 14) * np.cos(6.283 * i / n + .3) * (1 if f % 2 else .72), 16 + rng.uniform(6.5, 14) * np.sin(6.283 * i / n + .3)) for i in range(n)]
    plate = c.poly(points)
    c.shade(plate, .6 - (c.x + c.y - 32) / 34 + .25 * (value_noise(c.x * .3, c.y * .3, f) - .5), IRON[0:5])
    if f in (1, 4):
        c.shade(plate & c.line(points[:3], 2.6), .9 - c.y / 40, GOLD[1:4])
        c.put(np.hypot(c.x - 17, c.y - 17) < 1.7, GOLD[3])
    c.put(plate & c.line(points[3:5], 2.4), T[3])
    c.put(plate & c.line(points[3:5], 1.1), T[5])
    c.outline(IRON[0])


def slag(c, f):
    q = np.hypot(c.x - 8, (c.y - 8) * (1 + .15 * f)) + 2.6 * (value_noise(c.x * .45, c.y * .45, 70 + f) - .5)
    c.shade(q < 5.6, .9 - q / 7, [T[1], T[2], T[3], T[4]])
    c.put((q < 4.6) & (value_noise(c.x * .5, c.y * .5, 80 + f) > .58), CHAR[0])
    c.put(np.hypot(c.x - 7, c.y - 7) < 1.4, T[5])
    c.outline(CHAR[0])


def step(c, f):
    q = np.minimum(np.hypot((c.x - 15) / 10, (c.y - 13) / 6), np.hypot((c.x - 25) / 5, (c.y - 13) / 7)) + .4 * (value_noise(c.x * .4, c.y * .4, 90) - .5)
    c.shade(q < 1.1, .8 - q * .5, CHAR)
    c.put((q < .85) & (np.abs(value_noise(c.x * .33, c.y * .33, 91) - .5) < .10 - .03 * f), T[3 - f])


def atlas():
    sheet = Image.new("RGBA", (512, 320))
    strip(sheet, 0, 0, 64, 128, 5, sword)
    strip(sheet, 320, 0, 64, 64, 3, spirit)
    strip(sheet, 320, 64, 48, 48, 4, smoke)
    strip(sheet, 0, 128, 128, 64, 4, crater)
    strip(sheet, 0, 192, 48, 64, 4, gash)
    strip(sheet, 192, 192, 32, 64, 7, flame)
    strip(sheet, 0, 256, 32, 32, 6, shard)
    strip(sheet, 192, 256, 16, 16, 4, slag)
    strip(sheet, 192, 272, 32, 24, 3, step)
    strip(sheet, 288, 256, 64, 48, 1, crown)
    strip(sheet, 352, 256, 64, 64, 1, lambda c, f: halo(c, (255, 150, 60)))
    return sheet


# --- Sounds ---

def shaken(freq, amount, rate=24, seed=3):
    """A pitch that never holds still, as from a throat or a rubbing beam."""
    wander = band(noise(len(freq) / 32000 + .001, seed)[:len(freq)], 0, rate)
    return freq * (1 + amount * wander / np.abs(wander).max())


def throat(freq, vowels, rough=.05, breath=.25, seed=3):
    """A great voice: freq is its pitch at each sample, vowels are the paths of its formants with their loudness."""
    seconds = len(freq) / 32000
    f = shaken(freq, rough, 28, seed)
    cords = osc(f, shape="saw") + .6 * osc(f * .503, shape="saw") + .35 * osc(f * 1.51, shape="tri")
    air = band(noise(seconds + .001, seed + 1)[:len(freq)], 200, 5000)
    flutter = 1 + .45 * osc(shaken(np.full(len(freq), 27.), .4, 9, seed + 2))
    source = cords * flutter + breath * air * 2
    return add((band(source, 45, 260), .5), *[(sweep(source, path, wide), gain) for path, gain, wide in vowels])


def crackle(seconds, n, seed, low=500, high=2600, start=0., power=1.6):
    """Slag that spits, thinner and thinner."""
    rng = np.random.default_rng(seed)

    def spit(r):
        length = r.uniform(.006, .022)
        return band(noise(length, int(r.integers(1e6))), low, r.uniform(low * 1.5, high)) * decay(length, length / 4, .0006) * r.uniform(.25, 1)
    return grains(seconds, spit, start + (seconds - start) * rng.uniform(0, 1, n) ** power, seed)


def ring(seconds, size=1., long=1., strike=.002):
    """The greatsword. Its tones lie apart as those of a long flat bar, and each beats a little."""
    partials = [(146, .5, .2), (149.5, .35, .2), (322, .7, .2), (327, .5, .2), (571, .8, .18), (893, .7, .14), (901, .45, .13), (1312, .5, .1), (1790, .32, .07), (2420, .18, .04)]
    return modes(seconds, [(f * size, a, h * long) for f, a, h in partials], strike)


def boom(seconds, top, low, half, seed, bright=2200):
    """An explosion with weight: a sinking drum, and a burning cloud that darkens."""
    fire = sweep(noise(seconds, seed), [(0, bright), (seconds * .25, bright * .35), (seconds, 130)], 2.6) * decay(seconds, half, .002)
    drum = osc(shaken(curve(seconds, (0, top), (.09, (top + low) / 2), (seconds, low)), .12, 14, seed)) * decay(seconds, half * .6, .002)
    return drive(add((fire, 2.6), (drum, .7)), 2.2)


def sounds():
    tell = add(
        (ring(.85, .74, .8) * decay(.85, .25), .5),
        (boom(.3, 120, 60, .05, 2, 900), .5),
        (sweep(noise(.88, 4), [(0, 260), (.35, 520), (.8, 1900)], 1.3) * curve(.88, (0, .25), (.12, .5), (.78, 1), (.88, 0)) * (1 + .5 * osc(17, .88)), 1.5),
        (drive(throat(curve(.86, (0, 58), (.7, 96), (.86, 88)), [([(0, 240), (.8, 620)], 1.2, .9), ([(0, 900), (.8, 1500)], .6, .7)], .07, .5, 6), 2.5)
         * curve(.86, (0, .2), (.1, .55), (.75, 1), (.86, 0)), .75))
    blow = space(add(
        (band(noise(.03, 7), 700, 6000) * decay(.03, .006, .0005), .8),
        (ring(.78, 1, .7), .6),
        (boom(.6, 170, 48, .09, 8, 2600), 1.1),
        (sweep(noise(.6, 9), [(0, 1700), (.5, 350)], 1.4) * decay(.6, .1, .03), .7),
        (crackle(.75, 26, 10, start=.05), .5)), .35, .16)
    t = np.arange(int(1.25 * 32000)) / 32000
    wave = add(
        (boom(1.25, 115, 40, .2, 12, 1500), 1.),
        (sweep(noise(1.25, 13), [(0, 300), (.4, 1100), (.8, 800), (1.25, 240)], 1.5) * curve(1.25, (0, .1), (.3, 1), (.75, .7), (1.25, 0)) * (1 + .4 * np.sin(6.283 * (13 * t - 3 * t * t))), 2.4),
        (osc(shaken(np.full(len(t), 63.), .25, 18, 14), shape="tri") * curve(1.25, (0, 0), (.15, 1), (1.25, 0)), .3),
        (crackle(1.25, 60, 15, 250, 1700, .04, 1.1), .8))
    shot = add(
        (sweep(noise(.34, 21), [(0, 1050), (.08, 640), (.34, 210)], 1.5) * decay(.34, .055, .007), 2.4),
        (osc(curve(.34, (0, 175), (.1, 92), (.34, 66)), shape="tri") * decay(.34, .035, .006), .4),
        (crackle(.34, 6, 22, 400, 1500, .04), .3))
    burn = np.full(int(.88 * 32000), 82.)
    ray = add(
        (boom(.35, 150, 55, .06, 31, 1900), .9),
        (drive(add((sweep(noise(.88, 32), [(0, 420), (.15, 1500), (.88, 950)], 1.7), 1.6),
                   (sweep(osc(shaken(burn, .06, 40, 33), shape="saw"), [(0, 300), (.2, 900), (.88, 500)], 1.6), .8)), 2.4)
         * curve(.88, (0, .3), (.06, 1), (.55, .8), (.88, 0)) * (1 + .3 * osc(shaken(burn * .37, .3, 20, 34))), .8))
    blast = add(
        (boom(.75, 140, 44, .1, 41, 2000), 1.1),
        (sweep(noise(.7, 42), [(0, 900), (.7, 260)], 1.2) * decay(.7, .13, .02), .5),
        (crackle(.75, 30, 43, 450, 2300, .06), .6),
        (ring(.3, 1.9, .3), .06))
    pitch = curve(1.75, (0, 62), (.22, 104), (.7, 92), (1.3, 70), (1.75, 46))
    cry = drive(throat(pitch, [([(0, 260), (.25, 760), (1.1, 620), (1.75, 280)], 1.7, .8), ([(0, 700), (.3, 1380), (1.1, 1080), (1.75, 640)], 1.1, .6),
                               ([(0, 2100), (.4, 2700), (1.75, 1900)], .55, .5)], .08, .7, 51), 3.5) * curve(1.75, (0, 0), (.09, .85), (.3, 1), (1.05, .85), (1.75, 0))
    roar = space(add((cry, 1.), (boom(.5, 100, 45, .1, 53, 900), .4), (sweep(noise(1.75, 54), [(0, 400), (.4, 1700), (1.75, 300)], 1.4) * curve(1.75, (0, 0), (.3, .8), (1.75, 0)), .5)), .4, .2, 1600)
    last = drive(throat(curve(1.2, (0, 98), (.35, 84), (1.2, 40)), [([(0, 700), (.5, 520), (1.2, 240)], 1.6, .8), ([(0, 1300), (1.2, 620)], 1., .6)], .13, .7, 61), 3.5)
    fall = space(add(
        (last * curve(1.2, (0, 0), (.05, 1), (.6, .8), (1.12, .3), (1.2, 0)), .75),
        (crackle(1.1, 36, 62, 300, 2400, 0, .8), .5),
        *[(ring(.5, s, .35), .22, at) for at, s in ((.02, 1.3), (.42, 1.7), (.74, 1.5))],
        (sweep(noise(.35, 63), [(0, 200), (.33, 2100)], 1.5) * curve(.35, (0, 0), (.33, 1), (.35, 0)), .7, .75),
        (boom(1.6, 160, 36, .2, 64, 2600), 1.5, 1.1),
        (sweep(noise(1.4, 65), [(0, 1300), (1.4, 220)], 1.2) * decay(1.4, .25, .04), .9, 1.12),
        (ring(1.25, .8, 1.4), .6, 1.42), (boom(.4, 130, 50, .06, 66, 1200), .5, 1.42),
        (ring(.5, 2.7, .5), .16, 1.8), (ring(.4, 2.9, .4), .09, 1.97),
        (crackle(1.5, 40, 67, 400, 2200, .1), .5, 1.12)), .3, .2, 1800)
    voices = {"tell": tell, "blow": blow, "wave": wave, "shot": shot, "ray": ray, "blast": blast, "roar": roar, "fall": fall}
    top = {"blow": 4600, "wave": 2500, "roar": 2600, "fall": 3000}  # The rest of the treble is only weight in the file.
    return {voice: band(x, 0, top.get(voice, 3000)) for voice, x in voices.items()}
