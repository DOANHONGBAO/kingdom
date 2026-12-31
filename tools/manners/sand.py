"""The Golden Scorpion: sliding dunes, snapping claws, chitin that rattles, and the dead that lie under the sand."""
import numpy as np
from kit import *
from PIL import Image

SAND = TONES["sand"]
DARK, UMBER, OCHRE, GOLD, PALE, WHITE = SAND
BONE = [(52, 38, 26), (112, 92, 66), (168, 146, 106), (214, 196, 152), (244, 234, 206)]
HORN = [(34, 20, 18), (66, 42, 36), (104, 70, 54), (142, 102, 76)]
LAPIS = [(20, 28, 66), (36, 62, 140), (74, 128, 224)]


def cell(w, h=None):
    """A Cell measured in pixels from its middle."""
    c = Cell(w, h)
    c.x, c.y = c.px + .5 - c.w / 2, c.py + .5 - c.h / 2
    c.r, c.a = np.hypot(c.x, c.y), np.arctan2(c.y, c.x)
    return c


def puff(f):
    """Sand that rolls up in lobes, tears and settles."""
    c, k = cell(64), f / 5
    rng = np.random.default_rng(12)
    n = value_noise(c.x / 5 + 20, c.y / 5 + 20 + k * 3, 11) * .55 + value_noise(c.x / 2.2 + 30, c.y / 2.2 + 30 + k * 5, 12) * .45
    lobes = sorted(((rng.uniform(0, 6.28), rng.uniform(.25, 1), rng.uniform(7, 12)) for _ in range(12)), key=lambda q: np.sin(q[0]) * q[1])
    for a, far, r in lobes:
        d = far * (6 + 15 * k ** .6)
        x, y, r = c.x - d * np.cos(a) * 1.15, c.y - d * np.sin(a) * .7 + 5 * k, r * (.6 + .5 * k ** .5)
        ball = (np.hypot(x, y) < r * (.8 + .4 * n)) & (n > .05 + .62 * k ** 1.5)
        c.shade(ball, .56 - (x + 1.6 * y) / r * .24 + .55 * (n - .5) - .2 * k, [(84, 48, 20), UMBER, (142, 90, 34), OCHRE, (204, 146, 62)])
    return c


def loose(i):
    """Skull, long bone, broken rib, vertebra, and four pieces of the gilded shell."""
    c = cell(32)
    x, y = c.x, c.y
    if i == 0:
        head = (np.hypot(x, (y + 3) * 1.1) < 10) | ((np.abs(x) < 6) & (y > 0) & (y < 11))
        c.shade(head, .72 - .035 * (x + y) + .2 * (value_noise(x / 3 + 9, y / 3 + 9, 3) - .5), BONE)
        c.put((np.hypot(np.abs(x) - 4.5, y + 1) < 2.8) | ((np.abs(x) < 1.6 - y * .1 + .5) & (y > 3) & (y < 6)), BONE[0])
        c.put(head & (y > 8) & (c.px % 3 == 0), BONE[1])
    elif i == 1:
        shaft = c.line([(-10, 3), (10, -3)], 2.6)
        for q in ((-11, 1), (-10, 6), (11, -1), (10, -6)):
            shaft |= np.hypot(x - q[0], y - q[1]) < 3.4
        c.shade(shaft, .7 - .09 * (y + .3 * x), BONE)
    elif i == 2:
        c.shade(c.line([(-11, 8), (-9, -2), (-1, -9), (9, -8), (12, -3)], 3, 1.2), .75 - .04 * (x + y), BONE)
    elif i == 3:
        c.shade((np.hypot(x, y) < 6) | ((np.abs(y - .3 * x) < 2.2) & (np.abs(x) < 12)) | ((np.abs(x) < 2.3) & (y < 0) & (y > -11)), .65 - .05 * (x + y), BONE)
        c.put(np.hypot(x, y) < 2.2, BONE[0])
    else:
        shapes = [[(-12, 4), (-7, -8), (4, -11), (12, -3), (6, 3), (3, 10), (-6, 9)], [(-9, 10), (-11, -3), (-2, -12), (3, -4), (11, -6), (8, 8)],
                  [(-13, 0), (-3, -7), (12, -6), (9, 2), (-1, 7)], [(-6, 12), (-8, -4), (0, -13), (8, -2), (4, 11)]]
        m = c.poly(shapes[i - 4])
        c.shade(m, .62 - .05 * (x + y) + .3 * (value_noise(x / 4 + 9, y / 4 + 9, 30 + i) - .5), [DARK, UMBER, OCHRE, GOLD, PALE])
        c.put(m & (np.abs(y - .4 * x - 3) < 1.2), DARK)
        if i in (4, 7):
            c.put(np.hypot(x + 1, y + 3) < 3.6, LAPIS[1])
            c.put(np.hypot(x + 2, y + 4) < 1.7, LAPIS[2])
    return c.outline(DARK)


def mound(c, x, y, wide, tall, seed):
    """Loose sand that was pushed up around something. y is its foot, which breaks up into the ground."""
    n = value_noise(c.x / 3 + 40, c.y / 2.4 + 40, seed)
    u, v = (c.x - x) / wide, (y - c.y) / tall
    dome = 1.05 - np.abs(u) ** 1.8
    m = (v < dome * (.75 + .4 * n)) & (v > -.25 * (1 - u * u) * (.4 + n)) & (np.abs(u) < 1)
    c.shade(m, .5 + .3 * v - .3 * u + .7 * (n - .5), [(110, 68, 28), (142, 90, 34), OCHRE, (204, 146, 62), (222, 172, 98)])
    c.put(m & (v < .1) & (n < .45), DARK, 0)


def rib(f):
    """A huge rib breaks out of the ground, stands and sinks."""
    c = cell(48, 64)
    up = (.35, .8, 1, .97, .7, .3)[f]
    down = 54 * (1 - up)
    y = c.y - down
    path = [(-8, 34), (-13, 14), (-10, -6), (2, -21), (17, -26)]
    old, c.y = c.y, y
    bone = c.line(path, 5.4, 1.4)
    rim = c.line([(a - 1.8, b - 1.2) for a, b in path], 2.2, .6)
    c.y = old
    seen = old < 24 + 2 * np.sin(c.x * .7)
    c.shade(bone & seen, .5 - .015 * y + .35 * (value_noise(c.x / 3 + 9, y / 6 + 20, 8) - .5), BONE[:4])
    c.put(rim & bone & seen, BONE[4])
    c.put(bone & seen & (np.abs(np.sin(y * .33 + c.x * .1)) < .13), BONE[1])
    c.outline(DARK)
    mound(c, -8, 29, 13 + 2 * (f in (1, 2)), 9, 14 + f)
    return c


def jaws(f):
    """The two fingers of a claw close. It bites to the right."""
    c = cell(64)
    gape = (.5, .2, .0)[f]
    for side in (-1, 1):
        a = side * gape
        x0, y0 = c.x + 24, c.y
        x, y = x0 * np.cos(a) + y0 * np.sin(a), (-x0 * np.sin(a) + y0 * np.cos(a)) * side
        t = np.clip(x / 50, 0, 1)
        outer, inner = 3 + 14 * np.sin(np.pi * (t * .86 + .14)) ** .8, 1 + 5 * np.sin(np.pi * t)
        finger = (x > 0) & (x < 50) & (y < outer) & (y > inner)
        teeth = (x > 10) & (x < 47) & (y > inner - 4 * (1 - np.abs((x % 7) - 3.5) / 3.5)) & (y <= inner)
        c.put(teeth, BONE[3])
        c.shade(finger, .72 - .03 * (y - inner) * (1 if side > 0 else -1) - .1 * (side > 0) - .008 * x, [DARK, UMBER, OCHRE, GOLD, PALE])
        c.put(finger & (y > outer - 2.4), HORN[1])
        c.put(finger & (np.abs(x - 13) < 1), DARK)
    knob = np.hypot(c.x + 24, c.y) < 7.5
    c.shade(knob, .6 - .05 * (c.x + 24 + c.y), [UMBER, OCHRE, GOLD, PALE])
    c.put(np.hypot(c.x + 24, c.y) < 4, LAPIS[1])
    c.put(np.hypot(c.x + 25, c.y + 1) < 1.8, LAPIS[2])
    return c.outline(DARK)


def groove(c, path, wide, thin, seed):
    """A trench with a lit rim, on the ground."""
    n = value_noise(c.x / 3 + 40, c.y / 3 + 40, seed)
    c.put(c.line([(a, b + 1.6) for a, b in path], wide + 2.2, thin + .5) & (n > .3), (222, 172, 98))
    c.put(c.line([(a, b - 1) for a, b in path], wide + 1, thin) & (n > .15), (142, 94, 46))
    c.put(c.line(path, wide, max(.1, thin - .6)), UMBER)
    c.put(c.line([(a, b - .8) for a, b in path], wide * .55, 0), (52, 30, 16))


def gouge():
    """Three cuts of a claw, from the body outwards to the right."""
    c = cell(128, 64)
    for i, q in enumerate((-19, 0, 18)):
        groove(c, [(-54 + 6 * abs(i - 1), q * .5), (-20, q * 1.02 - 3), (20, q * 1.15 - 2), (57 - 9 * abs(i - 1), q * .8 + 4)], 4.6 - abs(i - 1), .8, 50 + i)
    return c


def lance():
    """The long scar of the sting and the hole at its end."""
    c = cell(192, 48)
    groove(c, [(-92, 0), (-30, 2), (20, -2), (66, 0)], 1.4, 3.2, 60)
    n = value_noise(c.a * 3 + 20, c.r / 6, 61)
    hole = np.hypot((c.x - 72) / 1.2, c.y)
    c.put((hole < 14 + 5 * n), (222, 172, 98))
    c.put((hole < 12 + 4 * n) & (c.y < 5), (142, 94, 46))
    c.put(hole < 9 + 2 * n, UMBER)
    c.put(np.hypot((c.x - 72) / 1.2, c.y + 1) < 6, (38, 16, 22))
    return c


def pocks():
    """Where its legs stood."""
    c = cell(32)
    for x, y in ((-8, -7), (6, -3), (-3, 8)):
        c.put(np.hypot((c.x - x) / 1.4, c.y - y - 1) < 3.4, (214, 166, 96))
        c.put(np.hypot((c.x - x) / 1.4, c.y - y) < 2.8, (128, 82, 40))
        c.put(np.hypot((c.x - x) / 1.4, c.y - y + .6) < 1.6, (74, 44, 24))
    return c


def streak():
    """A tongue of blown sand that points to the right."""
    c = cell(48, 16)
    for q, a, b in ((-4, -14, 20), (0, -22, 23), (4, -9, 14)):
        n = value_noise(c.x / 4 + 30, c.y + 30 + q, 70)
        c.put((np.abs(c.y - q - 1.5 * np.sin(c.x * .15 + q)) < 1.7 * (c.x - a) / (b - a)) & (c.x < b) & (n > .25), UMBER if q else (98, 56, 22))
    return c


def dune(f):
    """The back of a wave of sand that travels to the right: a steep dark front, ripples behind it."""
    c = cell(64, 96)
    n = value_noise(c.x / 6 + 20 - f * .7, c.y / 6 + 20, 80) * .6 + value_noise(c.x / 3 + 20 - f * 1.3, c.y / 3 + 20, 81) * .4
    front = 27 - (c.y / 48) ** 2 * 25 + 3 * (n - .5)
    deep = front - c.x
    thick = 56 * np.clip(1 - (np.abs(c.y) / 47) ** 3, 0, 1) * (.6 + .7 * n)
    body = (deep > 0) & (deep < thick)
    ripple = np.sin(deep * .85 + 3 * value_noise(c.y / 9 + 9, c.x / 20 + 9, 82) + f * 1.57)
    c.shade(body, .78 - deep / 58 + .16 * ripple, [(84, 48, 20), UMBER, (142, 90, 34), OCHRE, (204, 146, 62)])
    c.put(body & (deep < 5), (62, 34, 16))
    c.put(body & (deep < 8) & (deep >= 5), GOLD)
    c.put(body & (deep > thick * .8) & (n < .45), DARK, 0)
    return c


def stinger(f):
    """The sting stabs up through the ground and draws back."""
    c = cell(48, 96)
    down = (52, 10, 0, 6, 46)[f]
    old, c.y = c.y, c.y - down
    seen = old < 34
    for i, (x, y, r) in enumerate(((-8, 42, 10), (-9, 27, 9.5), (-7, 13, 9))):
        ring = np.hypot((c.x - x) / 1.1, c.y - y) < r
        c.put((np.hypot((c.x - x) / 1.1, c.y - y) < r + 1.4) & seen, DARK)
        c.shade(ring & seen, .62 - .05 * (c.x - x + c.y - y), [UMBER, OCHRE, GOLD, PALE])
    bulb = np.hypot(c.x + 4, (c.y + 3) / 1.1) < 12
    c.put((np.hypot(c.x + 4, (c.y + 3) / 1.1) < 13.4) & seen, DARK)
    c.shade(bulb & seen, .66 - .04 * (c.x + 4 + c.y + 3), [UMBER, OCHRE, OCHRE, GOLD, PALE])
    c.put((np.hypot(c.x + 3, c.y + 1) < 4.5) & seen, (92, 12, 36))
    c.put((np.hypot(c.x + 4, c.y) < 2.2) & seen, (240, 72, 56))
    hook = [(0, -10), (5, -22), (15, -32), (19, -44)]
    c.put(c.line(hook, 7.2, 1.6) & seen, DARK)
    c.shade(c.line(hook, 5.8, .7) & seen, .7 - .06 * (c.x - 8), HORN[1:])
    c.y = old
    mound(c, -5, 42, 19, 13, 90 + f)
    return c


def funnel(f):
    """Sand runs down a hole in rings that turn. Four frames make a loop."""
    c = cell(128, 96)
    d = np.hypot(c.x / 62, c.y / 46)
    n = value_noise(c.x / 5 + 40, c.y / 5 + 40, 95)
    edge = d < .9 + .16 * (n - .5)
    arm = np.sin(np.arctan2(c.y / 46, c.x / 62) * 3 + 13 * d ** .6 + f * np.pi / 2 + 1.2 * n)
    c.shade(edge, d * .92 + .13 * arm - .06, [(26, 14, 10), (52, 30, 16), UMBER, (142, 90, 34), (176, 120, 56)])
    c.put((d > .8) & edge & (c.y > 0) & (arm > .2), (222, 172, 98))
    c.put((d > .84) & edge & (n < .42), DARK, 0)
    return c


def bury(c, line, seed):
    """Everything below a wavy line is under a heap of sand."""
    n = value_noise(c.x / 5 + 40, c.y / 5 + 40, seed)
    top = line + 6 * (c.x / c.w * 2) ** 2 + 5 * (value_noise(c.x / 9 + 30, 0 * c.x + 3, seed) - .5)
    c.put(c.y > top, DARK, 0)
    heap = (c.y > top) & (np.hypot(c.x / (c.w * .48), (c.y - line + 2) / 20) < 1 + .15 * (n - .5))
    ripple = np.sin(c.y * 1.1 + 3 * n + c.x * .05)
    c.shade(heap, .85 - (c.y - top) / 24 + .15 * ripple, [(98, 58, 24), (142, 90, 34), OCHRE, (204, 146, 62)])
    return c


def mask():
    """Its face looks out of the sand, dark now."""
    c = cell(128)
    a = -.24
    x, y = c.x, c.y
    c.x, c.y = x * np.cos(a) - y * np.sin(a), x * np.sin(a) + y * np.cos(a)
    n = value_noise(c.x / 4 + 40, c.y / 4 + 40, 97)
    for s in (-1, 1):
        horn = [(s * 20, -14), (s * 40, -20), (s * 47, -38), (s * 41, -56)] if s < 0 else [(20, -14), (40, -20), (45, -31)]
        thin = 1 if s < 0 else 5
        c.put(c.line(horn, 9.4, thin + 1.4), DARK)
        c.shade(c.line(horn, 8, thin), .55 - .03 * (c.x - s * 34 + c.y + 24) + .3 * (n - .5), HORN)
        cloth = c.poly([(s * 16, -20), (s * 27, -10), (s * 35, 26), (s * 14, 34)])
        c.put(cloth, DARK)
        c.put(cloth & (np.remainder(c.y - s * c.x * .5, 8) < 4.6), LAPIS[1 if s < 0 else 0])
        c.put(cloth & (np.remainder(c.y - s * c.x * .5, 8) > 6), (120, 78, 30))
    face = c.poly([(-19, -22), (19, -22), (22, -2), (14, 12), (12, 34), (-12, 34), (-14, 12), (-22, -2)])
    c.shade(face, .5 - .016 * (c.x + c.y) + .3 * (n - .5), [UMBER, OCHRE, GOLD, PALE])
    for s in (-1, 1):
        c.put(c.poly([(s * 4, 2), (s * 17, -7), (s * 15, 4), (s * 7, 7)]), LAPIS[0])
        c.put(c.poly([(s * 6, 2), (s * 15, -4), (s * 13, 3), (s * 8, 5)]), (12, 8, 12))
    c.put((np.abs(c.x) < 10) & (c.y > 14) & (c.y < 26), DARK)
    c.put((np.abs(c.x) < 10) & (c.y > 14) & (c.y < 24 - np.abs(np.sin(c.x)) * 3) & (np.remainder(c.x, 4) > 1), BONE[3])
    c.put(np.hypot(c.x, c.y + 25) < 8, DARK)
    c.shade(np.hypot(c.x, c.y + 25) < 6.6, .7 - .06 * (c.x + c.y + 25), [OCHRE, GOLD, PALE])
    c.put(np.hypot(c.x, c.y + 25) < 3, DARK)
    crack = c.line([(3, -22), (7, -13), (2, -6), (9, 3), (6, 14)], 1.5, .7)
    c.put(crack & face, DARK)
    c.outline(DARK)
    c.x, c.y = x, y
    return bury(c, 24, 98)


def claw():
    """A torn claw stands in the sand."""
    c = cell(128)
    src = jaws(1).rgba
    img = Image.fromarray(src).resize((112, 112), 0).rotate(76, resample=0, expand=False)
    c.rgba[8:120, 8:120] = np.asarray(img)
    return bury(c, 26, 99)


def atlas():
    out = Image.new("RGBA", (512, 512))

    def put(c, x, y):
        img = Image.fromarray(c.rgba)
        out.paste(img, (x, y))

    for f in range(6):
        put(puff(f), 64 * f, 0)
        put(rib(f), 48 * f, 64)
    for i in range(8):
        put(loose(i), 384 + 32 * (i % 4), 32 * (i // 4))
    for f in range(3):
        put(jaws(f), 288 + 64 * f, 64)
    put(gouge(), 0, 128)
    put(lance(), 128, 128)
    put(pocks(), 320, 128)
    put(streak(), 352, 128)
    for f in range(4):
        put(dune(f), 64 * f, 192)
        put(funnel(f), 128 * f, 288)
    for f in range(5):
        put(stinger(f), 256 + 48 * f, 192)
    put(mask(), 0, 384)
    put(claw(), 128, 384)
    return out


# --- Voices ---

def flutter(seconds, rate, seed, deep=.7):
    """Gusts: a slow random gain between 1 - deep and 1."""
    n = np.random.default_rng(seed).uniform(1 - deep, 1, int(seconds * rate) + 3)
    return np.interp(t(seconds) * rate, np.arange(len(n)), n)


def hiss(seconds, path, seed, wide=1.4):
    """Sand on stone: noise made of countless grains, in gusts."""
    raw = noise(seconds, seed) * np.random.default_rng(seed + 1).uniform(0, 1, int(seconds * RATE)) ** 3
    return 3 * sweep(raw, path, wide) * flutter(seconds, 55, seed + 2)


def thump(seconds, high, low, half, amount=2.5):
    """A blow on deep ground: a tone that drops, inside a dull burst of noise."""
    drop = osc(low + (high - low) * .5 ** (t(seconds) / .04), shape="tri")
    return drive((drop + 1.1 * band(noise(seconds, int(high)), low, high * 2.2)) * decay(seconds, half, .002), amount)


def chitin(rng, size=1.):
    """One plate knocks on another."""
    p = rng.uniform(.88, 1.14) / size
    return modes(.09, [(330 * p, .8, .012), (790 * p, 1, .009), (1370 * p, .6, .006), (2130 * p, .3, .004)], .0008) * rng.uniform(.6, 1)


def rattle(seconds, start, end, seed, size=1.):
    """Plates that chatter faster and faster, or slower."""
    times, at = [], .002
    while at < seconds - .02:
        times.append(at)
        at += 1 / np.interp(at / seconds, [0, 1], [start, end])
    return grains(seconds, lambda rng: chitin(rng, size), times, seed)


def screech(seconds, pitch, open_, seed):
    """A throat of horn: a rough low reed, a torn voice over it, and air."""
    n = len(t(seconds))
    shake = np.interp(np.arange(n), np.arange(0, n + 700, 700), np.random.default_rng(seed).normal(0, .05, n // 700 + 2)[:len(np.arange(0, n + 700, 700))])
    low = np.interp(t(seconds), *zip(*pitch)) * (1 + shake)
    rasp = .55 + .45 * osc(np.interp(t(seconds), [0, seconds], [46, 27]), shape="tri")
    body = drive(osc(low, shape="saw") + .5 * osc(low * .503, shape="saw"), 3)
    high = drive(osc(low * 4.03 * (1 + shake), shape="saw") * rasp + .5 * osc(low * 5.97, shape="tri") * rasp, 2.5)
    air = noise(seconds, seed + 1) * rasp
    first, second = [(a, f) for a, f, _ in open_], [(a, f) for a, _, f in open_]
    return add((band(body, 60, 420), .5), (sweep(body, first, .9), 1.5), (sweep(high, second, .8), 1.15), (sweep(high, first, .9), .6), (sweep(air, second, 1.1), .7))


def sounds():
    rng = np.random.default_rng(4)
    tell = add((rattle(.75, 13, 44, 21) * curve(.75, (0, .8), (.6, 1), (.75, .5)), .8),
               (drive(osc(curve(.75, (0, 62), (.65, 118), (.75, 104)), shape="saw") * curve(.75, (0, .35), (.6, 1), (.75, 0)), 2) * flutter(.75, 34, 5, .5), .3),
               (hiss(.75, [(0, 500), (.65, 1900), (.75, 1200)], 22) * curve(.75, (0, .3), (.62, 1), (.75, 0)), 1.1))
    blow = add((thump(.6, 200, 58, .05), .7), (modes(.3, [(215, 1, .03), (540, .9, .022), (1130, .8, .015), (1890, .5, .01), (2650, .25, .007)], .0006), .75),
               (modes(.2, [(260, .8, .02), (690, .8, .016), (1480, .6, .01)], .0006), .5, .055),
               (hiss(.6, [(0, 1700), (.6, 480)], 24) * decay(.6, .1, .012), 1.6), (rattle(.4, 34, 14, 25, 1.2) * decay(.4, .1), .22, .1))
    swell = curve(1.3, (0, .55), (.05, .4), (.38, 1), (.7, .62), (1.3, 0))
    wave = add((thump(1.3, 160, 48, .08), .7), (band(noise(1.3, 31), 55, 190) * flutter(1.3, 20, 32) * swell, 1.5),
               (hiss(1.3, [(0, 420), (.38, 1500), (.8, 1000), (1.3, 380)], 33, 1.8) * swell, 2.4),
               (hiss(1.1, [(0, 700), (.4, 2300), (1.1, 900)], 36, .9) * curve(1.1, (0, 0), (.35, .8), (1.1, 0)), 1.2, .15),
               (grains(1.2, lambda q: chitin(q, 1.6) * .3, np.sort(rng.uniform(.1, 1, 14)), 37), .6))
    shot = add((sweep(noise(.22, 41), [(0, 1900), (.09, 1000), (.22, 520)], .9) * decay(.22, .035, .004), 1.5),
               (osc(curve(.22, (0, 260), (.1, 120))) * decay(.22, .018, .003), .4), (chitin(np.random.default_rng(3), 1.15), .3))
    jet = curve(.85, (0, .8), (.06, 1), (.5, .7), (.85, 0))
    ray = add((thump(.3, 170, 60, .06), .7), (drive(osc(curve(.85, (0, 88), (.12, 71), (.85, 54)) * flutter(.85, 60, 43, .12), shape="saw") * jet, 3), .3),
              (hiss(.85, [(0, 500), (.1, 1500), (.85, 700)], 44, 1.9) * jet * flutter(.85, 24, 47, .5), 3), (band(noise(.85, 48), 90, 380) * jet, .7))
    blast = add((thump(.6, 175, 52, .05), .7), (sweep(noise(.6, 51), [(0, 1500), (.1, 700), (.6, 260)], 1.6) * decay(.6, .07, .004), 1.7),
                (grains(.6, lambda q: band(noise(.025, int(q.integers(999))), 500, 2600) * decay(.025, .006, .001) * q.uniform(.2, 1), np.sort(rng.uniform(.08, .5, 40) ** 1.1), 52), .5))
    roar = add((screech(1.75, [(0, 82), (.25, 142), (.9, 128), (1.75, 66)], [(0, 420, 1300), (.3, 980, 2300), (1, 760, 1900), (1.75, 380, 1100)], 61)
                * curve(1.75, (0, .3), (.07, .9), (.35, 1), (1.05, .85), (1.75, 0)), 1), (rattle(1.6, 40, 16, 62, 1.3) * curve(1.6, (0, .6), (.5, 1), (1.6, .3)), .32, .06),
               (thump(.8, 140, 55, .1), .4), (hiss(1.6, [(0, 600), (.5, 1700), (1.6, 500)], 63) * curve(1.6, (0, .2), (.5, 1), (1.6, 0)), .8, .1))
    cracks = grains(1.1, lambda q: add((modes(.18, [(170, 1, .03), (460, .8, .02), (980, .8, .012), (1750, .4, .008)], .0006), .9), chitin(q)), [.0, .3, .55, .72, .86, .96, 1.03], 71)
    pour = curve(1.75, (0, 1), (.5, .7), (1.75, 0))
    fall = add((screech(1.12, [(0, 150), (.2, 168), (.7, 104), (1.12, 52)], [(0, 900, 2200), (.4, 1000, 2000), (1.12, 330, 800)], 72) * curve(1.12, (0, .7), (.1, 1), (.8, .6), (1.12, .15)), 1.35),
               (cracks * curve(1.1, (0, .7), (1.1, 1)), 1.1), (band(noise(1.2, 73), 50, 170) * curve(1.2, (0, .1), (1.1, 1), (1.2, .5)), .9),
               (thump(1.5, 190, 42, .13, 4), 1.35, 1.1), (modes(.5, [(118, 1, .08), (310, .8, .05), (720, .7, .03), (1540, .5, .016)], .0008), 1.2, 1.1),
               (sweep(noise(1.2, 74), [(0, 1800), (.25, 700), (1.2, 240)], 1.7) * decay(1.2, .16, .003), 2.2, 1.1),
               (hiss(1.75, [(0, 1700), (.6, 1100), (1.75, 420)], 75, 1.7) * pour, 1.9, 1.2), (rattle(1.2, 17, 4, 76, 1.5) * decay(1.2, .4), .3, 1.4))
    voices = {"tell": tell, "blow": blow, "wave": wave, "shot": shot, "ray": ray, "blast": blast, "roar": space(roar, .4, .18, 2200), "fall": space(fall, .3, .16, 2000)[:int(2.4 * RATE)]}
    return {k: band(x, 0, 4300, .12) for k, x in voices.items()}  # Dark, and small files.
