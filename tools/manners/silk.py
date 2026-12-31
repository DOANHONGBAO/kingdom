"""The Spider Queen: taut silk, black chitin with blood-red joints, egg sacs, and a hiss through mandibles."""

from math import cos, pi, sin, tau

import numpy as np
from PIL import Image

from kit import TONES, Cell, add, band, curve, decay, drive, grains, modes, noise, osc, space, sweep, value_noise

T, INK = TONES["silk"], (10, 6, 16)
SHELL = [(24, 20, 36), (44, 40, 62), (72, 70, 98), (120, 120, 152)]  # Of her own legs.
JOINT = [(74, 14, 34), (152, 30, 48), (222, 78, 78)]
SACK = [(74, 60, 84), (142, 122, 146), (204, 188, 200), (244, 236, 238)]


# --- Pieces. The layout is mirrored in src/arena/manners/Silk.cpp. ---

def seg(x, y, p, q, wide, thin):
    """Distance from a bar in parts of its half width, and how far along, and on which side."""
    dx, dy = q[0] - p[0], q[1] - p[1]
    u = np.clip(((x - p[0]) * dx + (y - p[1]) * dy) / max(1e-6, dx * dx + dy * dy), 0, 1)
    r = wide + (thin - wide) * u
    side = ((x - p[0]) * dy - (y - p[1]) * dx) / max(1e-6, np.hypot(dx, dy)) / r
    return np.hypot(x - p[0] - u * dx, y - p[1] - u * dy) / r, u, side


def leg(c, x, y, joints, wide=(3.4, 2.8, 2), ink=True):
    """A leg through its joints: ridged plates, thorns, a red knee and a bare point."""
    n = len(joints) - 1
    parts = []
    for i in range(n):
        a, b = wide[min(i, 2)], wide[min(i + 1, 2)] if i < n - 1 else .5
        d, u, side = seg(x, y, joints[i], joints[i + 1], a, b)
        parts.append((d < 1, u, side))
        (x0, y0), (x1, y1) = joints[i], joints[i + 1]
        dx, dy = x1 - x0, y1 - y0
        far = max(1., np.hypot(dx, dy))
        for k in (.3, .55, .8):
            p = (x0 + dx * k, y0 + dy * k)
            q = (p[0] + dy / far * 5 + dx / far * 3, p[1] - dx / far * 5 + dy / far * 3)
            c.put(seg(x, y, p, q, 1.1, .4)[0] < 1, SHELL[1])
    for mask, u, side in parts:
        c.shade(mask, .5 + .42 * side + .14 * np.sin(u * 22), SHELL)
    for i in range(1, n):
        d = np.hypot(x - joints[i][0], y - joints[i][1])
        c.put(d < wide[min(i, 2)] + 1.1, JOINT[0])
        c.put(d < wide[min(i, 2)] + .3, JOINT[1])
        c.put(np.hypot(x - joints[i][0] + 1, y - joints[i][1] + 1) < 1.2, JOINT[2])
    return c.outline(INK) if ink else c


def stab(f):
    """A leg strikes to the right. The point lands in frame 1. 112x48, 5 frames."""
    c = Cell(112, 48)
    x, y = c.px + .5, c.py + .5
    tip, knee = ((62, 6), (108, 34), (109, 34), (96, 30), (64, 22))[f], ((36, 6), (64, 9), (64, 10), (54, 6), (36, 5))[f]
    leg(c, x, y, [(1, 30), (20, 17 if f else 13), knee, tip], (4.4, 3.6, 2.8))
    return c


def severed(v):
    """Torn legs that lie about, curled. 48x32, 2 kinds."""
    c = Cell(48, 32)
    x, y = c.px + .5, c.py + .5
    leg(c, x, y, ([(5, 24), (14, 8), (31, 7), (42, 24)], [(4, 9), (18, 6), (34, 14), (28, 27)])[v], (3.2, 2.7, 2.1))
    end = np.hypot(x - (5, 4)[v], y - (24, 9)[v])
    c.put(end < 3.2, T[1])
    c.put(end < 2, T[2])
    return c


def web(broken):
    """A web on the ground, whole or torn. 128x96."""
    c = Cell(128, 96)
    x, y = c.px - 63.5, (c.py - 47.5) * 1.34
    d, a = np.hypot(x, y) / 62, np.arctan2(y, x)
    rng = np.random.default_rng(7)
    spokes = np.sort(np.arange(13) * tau / 13 + rng.uniform(-.13, .13, 13)) - pi
    ends = rng.uniform(.8, 1, 13)
    near = np.stack([np.remainder(a - s + pi, tau) - pi for s in spokes])
    strand = np.zeros(d.shape, bool)
    for i in range(13):
        strand |= (np.abs(np.sin(near[i])) * d * 62 < .75) & (np.abs(near[i]) < 1) & (d < ends[i])
    left = np.argmax(np.where(near >= 0, -near, -9), 0)
    lo = spokes[left]
    hi = np.where(left == 12, spokes[0] + tau, spokes[(left + 1) % 13])
    u = np.remainder(a - lo, tau) / (hi - lo)
    sag = d * (1 + .5 * u * (1 - u))
    thread = np.zeros(d.shape, bool)
    for i, q in enumerate((.13, .23, .34, .46, .58, .71, .84)):
        thread |= (np.abs(sag - q - .012 * np.sin(left * 5 + i)) < .012) & ((left * 7 + i * 3) % 11 > (1 if i < 5 else 3))
    if broken:
        gone = value_noise(c.px * .07, c.py * .08, 12) > .56
        strand &= ~gone
        thread &= ~gone & (value_noise(c.px * .13, c.py * .13, 13) < .6)
    both = strand | thread
    soft = np.zeros_like(both)
    soft[1:, 1:] = both[:-1, :-1]
    c.put(soft | np.roll(both, 1, 0), T[0], 255)
    c.put(thread, T[4])
    c.put(strand, T[5])
    dew = thread & (rng.uniform(0, 1, d.shape) < .05)
    c.put(dew, T[3])
    return c


def thread(f):
    """A strand under tension: singing twice, then torn. 160x16."""
    c = Cell(160, 16)
    x, y = c.px + .5, c.py - 7.5
    u = x / 160
    there = (u < .42) | (u > .6) if f == 2 else np.ones(x.shape, bool)
    if f == 2:
        waves = [np.where(u < .5, 6 * np.sin(u * 22) * u * 1.6, -6 * np.sin((1 - u) * 19) * (1 - u) * 1.6)]
    else:
        waves = [s * (3, 1.8)[f] * np.sin(u * pi * (3, 5)[f]) for s in (1, -1)]
    for w in waves:
        c.put((np.abs(y - w - 1) < .8) & there, T[0])
    for i, w in enumerate(waves):
        c.put((np.abs(y - w) < .6) & there, T[4 if i else 5])
    return c


def hole(v):
    """Where a leg went into the floor. 48x32, 2 kinds."""
    c = Cell(48, 32)
    x, y = c.px - 23.5, (c.py - 15.5) * 1.5
    d, a = np.hypot(x, y), np.arctan2(y, x)
    rng = np.random.default_rng(20 + v)
    for i in range(7):
        b, far = tau * i / 7 + rng.uniform(-.3, .3), rng.uniform(12, 22)
        mid = (far * .5 * cos(b + .25), far * .5 * sin(b + .25))
        for p, q, s in (((0, 0), mid, 1.8), (mid, (far * cos(b), far * sin(b)), 1.1)):
            c.put(seg(x, y, p, q, s, .7)[0] < 1, T[0])
    rim = 7 + 2 * np.sin(a * 3 + v)
    c.put(d < rim + 2.4, SHELL[2])
    c.put((d < rim + 2.4) & (y < -2), SHELL[3])
    c.put(d < rim, (12, 6, 16))
    c.put((np.hypot(x + 1, y - 3) < 4) & (d < rim), T[1])
    c.put(np.hypot(x + 2, y - 3.5) < 1.8, T[2])
    return c


def sack(f):
    """An egg in its cocoon swells, tears and lies empty. 32x32, 5 frames."""
    c = Cell(32)
    x, y = c.px - 15.5, c.py - 16.5
    fat = (9, 10.5, 12, 12, 11)[f]
    if f < 4:
        body = np.hypot(x / fat, y / (fat * 1.12)) < 1
        c.shade(body, .78 - .035 * (x + y) - .3 * np.hypot(x + 3, y + 4) / fat + .25 * (value_noise(c.px * .3, c.py * .5, 31) - .5), SACK)
        c.put(body & (np.abs(np.sin(x * .55 + y * .25)) < .16), SACK[1])
        c.put(body & (np.abs(np.sin(x * .2 - y * .6)) < .13), SACK[1])
        if f:  # A curled shadow shows through.
            for i in range(6):
                b = -2.2 + i * .5 + (i > 2) * 1.7
                mid = (1 + (1 + f) * 1.7 * cos(b), 2 + (1 + f) * 1.7 * sin(b))
                c.put((seg(x, y, (1, 2), mid, .8, .7)[0] < 1) & body, SACK[0])
                c.put((seg(x, y, mid, (mid[0] * .75, mid[1] + 2.5), .7, .5)[0] < 1) & body, SACK[0])
            c.put(np.hypot((x - 1) / (1 + f * .7), (y - 3) / (1.6 + f * .8)) < 1, T[1])
        if f == 3:
            for i in range(6):
                a = tau * i / 6 + .3
                c.put(seg(x, y, (1, 2), (11 * cos(a), 11 * sin(a)), 1.8, .5)[0] < 1, T[0])
    else:
        rag = 1.6 * np.sin(np.arctan2(y - 6, x) * 9 + 1)
        c.shade((np.hypot(x, (y - 6) * 2.1) < 12.5 + rag), .55 - .03 * x, SACK[:3])
        c.put(np.hypot(x, (y - 4.6) * 2.5) < 7.5, T[0])
        c.put(np.hypot(x + 1, (y - 5.6) * 3.2) < 4, T[1])
    return c.outline(T[0])


def brood(f):
    """Black young that flee to the right. 16x16, 4 frames."""
    c = Cell(16)
    x, y = c.px - 7.5, c.py - 7.5
    for i in range(4):
        for s in (-1, 1):
            step = 1.4 * sin(f * pi / 2 + i * pi + (s > 0) * pi)
            root = (2.4 - i * 1.5, 0)
            c.put(seg(x, y, root, (root[0] + (1.5 - i) * 1.5 + step, s * 5.6), .8, .5)[0] < 1, SHELL[0])
    c.put(np.hypot((x + 2.4) / 3.4, y / 2.7) < 1, SHELL[1])
    c.put(np.hypot((x - 2) / 2.2, y / 1.8) < 1, SHELL[0])
    c.put(np.hypot(x + 3, y + 1) < 1.1, SHELL[3])
    c.put(np.hypot(x + 2.4, y - .8) < .9, JOINT[1])
    return c


def shard(v):
    """Splinters of the shell. 16x16, 4 kinds."""
    c = Cell(16)
    rng = np.random.default_rng(60 + v)
    turns = np.sort(rng.uniform(0, tau, 5))
    pts = [(rng.uniform(.4, .85) * cos(a), rng.uniform(.4, .8) * sin(a)) for a in turns]
    pts = [(-.75, .1 + .1 * v), (-.1, -.62), (.8, -.3 + .1 * v), (.2, .5)] if v % 2 else pts + [(-.7, .5)]
    c.shade(c.poly(pts), .62 - .4 * c.y - .3 * c.x, SHELL if v < 3 else JOINT)
    return c.outline(INK)


def venom(v):
    """48x32, 2 kinds. Dark, so that nobody takes it for a warning."""
    c = Cell(48, 32)
    x, y = c.px - 23.5, (c.py - 15.5) * 1.6
    d = np.hypot(x, y) + 7 * (value_noise(c.px * .16, c.py * .2, 70 + v) - .5)
    c.put(d < 17, T[0])
    c.put(d < 15, T[1])
    c.put((d < 12) & (value_noise(c.px * .2, c.py * .3, 73 + v) > .55), T[2])
    c.put((np.abs(d - 11) < 1) & (x + y < -6), T[4])
    rng = np.random.default_rng(75 + v)
    for _ in range(7):
        a, q, s = rng.uniform(0, tau), rng.uniform(17, 22), rng.uniform(.9, 2.2)
        c.put(np.hypot(x - q * cos(a), y - q * sin(a)) < s, T[1])
    return c


def husk():
    """What stays: her empty shell on its back, the legs drawn in. 112x80."""
    c = Cell(112, 80)
    x, y = c.px + .5 - 56, c.py + .5
    for s in (-1, 1):
        for root, knee, foot, tip in (((8, 50), (15, 20), (9, 5), (3, 22)), ((18, 52), (32, 22), (24, 7), (12, 25)), ((26, 58), (48, 36), (42, 17), (25, 31))):
            tilt = 2 * s
            leg(c, x, y, [(s * root[0], root[1]), (s * knee[0], knee[1] + tilt), (s * foot[0], foot[1] + tilt), (s * tip[0], tip[1])], (3, 2.3, 1.8), False)
    c.outline(INK)
    d = np.hypot(x / 31, (y - 60) / 16)
    c.put(d < 1.06, INK)
    c.shade(d < 1, .74 - .012 * x - .022 * (y - 52) + .3 * (value_noise(c.px * .2, c.py * .25, 80) - .5), SHELL)
    for i in range(4):
        c.put((np.abs(np.hypot((x + 44 - i * 14) / 26, (y - 60) / 26) - 1) < .035) & (d < .97), SHELL[0])
    split = np.abs(y - 58 - 1.6 * np.sin(x * .7) - 1.2 * np.sin(x * .31 + 1)) / np.maximum(.1, 7 * (1 - (x / 21) ** 2))
    c.put((split < 1) & (np.abs(x) < 21), JOINT[1])
    c.put((split < .72) & (np.abs(x) < 20), INK)
    return c


def atlas():
    out = Image.new("RGBA", (512, 192))

    def lay(cells, x, y):
        for c in cells:
            out.paste(Image.fromarray(c.rgba), (x, y))
            x += c.w

    lay([web(False), web(True), husk()], 0, 0)
    lay([brood(f) for f in range(4)], 368, 0)
    lay([shard(v) for v in range(4)], 368, 16)
    lay([thread(f) for f in range(3)], 0, 96)
    lay([stab(f) for f in range(4)], 0, 112)
    lay([severed(v) for v in range(2)], 0, 160)
    lay([hole(v) for v in range(2)], 96, 160)
    lay([venom(v) for v in range(2)], 192, 160)
    lay([sack(f) for f in range(5)], 288, 160)
    return out


# --- Voices ---

def string(freq, seconds, soft=.5, seed=1, bend=0., tear=0.):
    """A plucked thread: noise that runs round in a loop. bend slackens it."""
    size = int(32000 / freq)
    rng = np.random.default_rng(seed)
    loop = np.convolve(np.tile(rng.uniform(-1, 1, size), 2), np.ones(3) / 3, "same")[:size]
    n, out = int(seconds * 32000), np.empty(int(seconds * 32000 * (1 + abs(bend))) + size)
    for i in range(0, len(out), size):
        part = out[i:i + size]
        part[:] = loop[:len(part)]
        loop = (1 - soft * .5) * loop + soft * .5 * np.roll(loop, 1)
        loop = loop * .994
    x = out[np.minimum(len(out) - 1, np.cumsum(np.linspace(1 + bend, 1 - tear, n)).astype(int))]
    return x - x.mean()


def clack(rng):
    """Two plates of chitin meet."""
    k = rng.uniform(.8, 1.25)
    x = modes(.05, [(430 * k, 1, .007), (1010 * k, .8, .006), (1720 * k, .6, .004), (2650 * k, .3, .003)], .0006)
    return (x + .5 * band(rng.uniform(-1, 1, len(x)), 600, 3500) * decay(.05, .004, .0005)) * rng.uniform(.4, 1)


def rattle(seconds, start, stop, first, last, seed):
    """Clacks that come faster or slower, from first to last each second."""
    times, at, rng = [], start, np.random.default_rng(seed)
    while at < stop:
        times.append(at)
        at += rng.uniform(.75, 1.25) / (first + (last - first) * (at - start) / (stop - start))
    return grains(seconds, clack, times, seed + 1)


def shriek(seconds, pitch, seed, beat=(34, 52)):
    """A throat of plates: a rough tone, chopped by the scraping of her mandibles."""
    n = int(seconds * 32000)
    rng = np.random.default_rng(seed)
    k = max(4, int(seconds * 45))
    shake = 1 + .05 * np.interp(np.linspace(0, k - 1, n), np.arange(k), rng.uniform(-1, 1, k))
    f = curve(seconds, *pitch) * shake
    raw = osc(f, shape="saw") + .8 * osc(f * 1.06, shape="saw") + .6 * noise(seconds, seed + 1)
    e = seconds
    mouth = add(sweep(raw, [(0, 600), (e * .3, 1050), (e, 520)], .7), (sweep(raw, [(0, 1500), (e * .3, 2350), (e, 1300)], .55), .8), (sweep(raw, [(0, 180), (e * .3, 260), (e, 130)], 1.2), 1.1))
    chop = .5 + .5 * np.sin(np.cumsum(np.linspace(*beat, n)) / 32000 * tau)
    return drive(mouth * (.35 + .65 * chop ** 2), 2.2)


def hiss(seconds, seed, *points):
    return sweep(noise(seconds, seed), points, .9)


def sounds():
    out = {}
    out["tell"] = add((rattle(.75, 0, .72, 13, 44, 1), .9), (hiss(.75, 2, (0, 1300), (.75, 2900)) * curve(.75, (0, .3), (.65, 1), (.75, 0)), .7),
                      (shriek(.75, [(0, 70), (.75, 125)], 3) * curve(.75, (0, .7), (.65, 1), (.75, 0)), .5))

    point = modes(.2, [(310, 1, .02), (740, .8, .014), (1330, .6, .01), (2210, .4, .006)], .0006)
    thud = drive(osc(curve(.3, (0, 240), (.04, 110), (.3, 60)), shape="tri") * decay(.3, .045, .001), 3)
    out["blow"] = add((hiss(.06, 4, (0, 900), (.06, 2200)) * curve(.06, (0, .2), (.05, 1), (.06, .3)), .4), (point, .8, .012), (thud, 1, .012),
                      (band(noise(.25, 5), 300, 2600) * decay(.25, .03, .001), 1, .012), (rattle(.4, .05, .33, 60, 20, 6), .35))

    low = drive(string(62, 1.2, .35, 7, .25), 3)
    roll = band(noise(1.2, 8), 120, 900) * decay(1.2, .2, .004) * (.55 + .45 * np.sin(np.cumsum(np.linspace(26, 11, int(1.2 * 32000))) / 32000 * tau))
    out["wave"] = add((low * decay(1.2, .3, .002), .9), (string(187, 1, .3, 9, .3) * decay(1, .2), .5), (roll, 1.3), (rattle(1.25, .05, 1.05, 48, 12, 10) * curve(1.25, (0, 1), (1.25, .1)), .6),
                      (drive(osc(curve(1, (0, 150), (.2, 85), (1, 48)), shape="tri") * decay(1, .17, .001), 2.5), 1.6))

    out["shot"] = add((sweep(noise(.18, 11), [(0, 1700), (.06, 800), (.18, 420)], 1.2) * decay(.18, .022, .002), 1.2), (string(205, .18, .7, 12, .3) * decay(.18, .035, .002), .5),
                      (osc(curve(.14, (0, 230), (.14, 105)), shape="tri") * decay(.14, .025, .002), .7))

    pull = add((string(80, .85, .3, 13, .55, .25), 1), (string(122, .85, .3, 14, .5, .3), .7), (string(270, .7, .4, 15, .6, .3), .35, .02))
    strain = sweep(noise(.85, 16), [(0, 900), (.85, 2500)], .8) * curve(.85, (0, .8), (.06, .3), (.6, .7), (.85, 0)) * (.4 + .6 * np.abs(osc(38, .85)))
    out["ray"] = add((drive(pull * .9, 3) * decay(.87, .4, .001)[:len(pull)], 1), (strain, .7), (drive(osc(curve(.6, (0, 170), (.1, 95), (.6, 58)), shape="tri") * decay(.6, .11, .001), 2), 1.3))

    def fibre(rng):
        long = rng.uniform(.004, .016)
        return band(rng.uniform(-1, 1, int(long * 32000)), 500, 3000) * decay(long, long / 3, .0004)[:int(long * 32000)] * rng.uniform(.3, 1)

    rip = grains(.45, fibre, np.sort(np.random.default_rng(17).uniform(0, 1, 90) ** 1.5 * .4), 18)
    out["blast"] = add((sweep(rip, [(0, 1500), (.45, 750)], 2), 1.6), (drive(osc(curve(.45, (0, 200), (.04, 100), (.45, 48)), shape="tri") * decay(.45, .06, .001), 3), .9),
                       (sweep(noise(.3, 19), [(0, 900), (.3, 300)], 1.5) * decay(.3, .035, .002), 1), (string(132, .5, .6, 20, .4, .3) * decay(.5, .08), .5))

    held = curve(1.35, (0, .5), (.06, 1), (.9, .85), (1.35, 0))
    out["roar"] = space(add((shriek(1.35, [(0, 105), (.25, 215), (.8, 180), (1.35, 85)], 21) * held, 1), (hiss(1.35, 22, (0, 1500), (.5, 2800), (1.35, 1700)) * curve(1.35, (0, .2), (.5, .8), (1.35, 0)), .55),
                            (drive(osc(curve(1.35, (0, 60), (.3, 88), (1.35, 50)), shape="saw") * held, 2), .4), (rattle(1.55, .7, 1.5, 40, 14, 23), .4)), .55, .16, 2400)

    held = curve(1.15, (0, .8), (.05, 1), (.9, .8), (1.15, 0))
    husk_ = drive(osc(curve(1.1, (0, 210), (.05, 88), (1.1, 38)), shape="tri") * decay(1.1, .16, .001), 4)
    crunch = grains(.8, clack, np.sort(np.random.default_rng(24).uniform(0, 1, 60) ** 2.2 * .7), 25)
    burst = sweep(noise(1.2, 26), [(0, 1900), (.12, 800), (1.2, 260)], 1.8) * decay(1.2, .13, .001)
    snaps = add(*[(string(f, .7, .3, 30 + i, .5) * decay(.7, .13), .55, at) for i, (f, at) in enumerate(((150, .25), (118, .55), (176, .8), (88, 1.12), (74, 1.5)))])
    out["fall"] = space(add((shriek(1.15, [(0, 230), (.3, 260), (1.15, 90)], 27, (60, 24)) * held, 1.1), (snaps, .8), (husk_, 1.6, 1.1), (burst, 1.7, 1.1), (crunch, .8, 1.1),
                            (hiss(1.3, 28, (0, 2300), (1.3, 700)) * decay(1.3, .2, .1), .4, 1.35), (rattle(1.35, 0, 1.2, 34, 6, 29) * curve(1.35, (0, .8), (1.35, .3)), .55, 1.3)), .5, .14, 2200)
    # Small speakers lose the depths, so the middle carries the voice as well.
    lift = {"tell": 0, "blow": 1.6, "wave": .8, "shot": .5, "ray": .6, "blast": 1.5, "roar": .8, "fall": 1.4}
    return {k: band(add(x, (band(x, 330, 3000), lift[k])), 0, 4800, .12) for k, x in out.items()}
