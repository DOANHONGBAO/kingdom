"""The Black Sun: a dead star with an eye. Crust, corona, bent light, and a choir that loses its pitch."""

from math import cos, pi, sin, tau

import numpy as np
from PIL import Image

from kit import *
from kit import value_noise as grain

T = TONES["sun"]
CRUST = [(8, 6, 14), (24, 16, 26), (44, 30, 38), (74, 52, 52), (116, 86, 70)]  # Of its shell and hands.


# --- Atlas -------------------------------------------------------------------------------------------------------

def angle(a):
    return np.remainder(a + pi, tau) - pi


def nova(c, k):
    """A shell of plasma that opens and is torn into threads. k runs from 0 to 1."""
    lean = c.a + (c.r - .5) * .5
    thread = .6 * grain(lean / tau * 64 + 64, c.r * 3.5 - k * 2, 3, 64) + .4 * grain(lean / tau * 19 + 19, c.r * 2, 4, 19)
    front = (.36 + .52 * k) * (.86 + .28 * grain(c.a / tau * 13 + 13, 0 * c.r + k, 5, 13))
    depth = (front - c.r) / (.34 - .12 * k)  # 0 at the front, 1 at its inner edge.
    tail = (depth > 0) & (depth < 1) & (thread > .22 + .3 * k + .36 * depth)
    ahead = (depth <= 0) & (depth > -.45) & (thread > .66 - .5 * depth)
    c.shade(tail | ahead, 1.02 - np.abs(depth) * .8 - .42 * k + .5 * (thread - .5), T[1:6])
    c.outline(T[0])


def eclipse(c):
    lean = c.a + (c.r - .6) * .9
    long = .68 + .3 * np.abs(np.sin(lean * 3.5 + 1.1 * np.sin(lean * 2))) ** 3
    hair = grain(lean / tau * 70 + 70, c.r * 2, 9, 70)
    c.shade((c.r < long) & (hair > (c.r - .63) * 2.4), 1.05 - (c.r - .58) * 2.9 + .3 * (hair - .5), T[1:5])
    c.put(c.r < .615, T[5])
    c.put(c.r < .585, T[0])
    c.put((c.r < .56) & (c.r > .5) & (np.abs(angle(c.a - 2.3)) < .7), T[1])
    bead = np.hypot(c.x - .43, c.y + .43)  # The last light over the rim.
    c.put((bead < .1) | ((np.abs(c.x - .43) < .025) | (np.abs(c.y + .43) < .025)) & (bead < .26), T[5])


def lens(c):
    """Light that bends around a mass: broken thin arcs, each of its own length."""
    for i, (r, at, half) in enumerate(((.93, .3, .75), (.88, 3.3, .95), (.76, 1.9, .7), (.71, 5.1, .85), (.58, .2, .6), (.54, 3.6, .7))):
        off = np.abs(angle(c.a - at)) / half
        d = np.abs(c.r - r + .05 * off)
        c.put((off < 1) & (d < .03 * (1.1 - off)), T[3], 150)
        c.put((off < .7) & (d < .012), T[4], 220)


def scorch(c):
    """Glass and soot where the corona touched the ground. The cracks still glow."""
    edge = .74 + .2 * grain(c.a / tau * 14 + 14, c.r, 21, 14)
    soot = c.r < edge
    dust = grain(c.px / 3, c.py / 3, 23)
    c.shade(soot & ((c.r < edge - .22) | (dust > .5)), .15 + .6 * dust * (c.r > .3), CRUST[:3])
    for i in range(9):
        a, bend = i * tau / 9 + .3 * sin(i * 4), .25 * sin(i * 7)
        path = [(q * cos(a + bend * q + .16 * sin(q * 11 + i)), q * sin(a + bend * q + .16 * sin(q * 11 + i))) for q in np.linspace(.2, .5 + .2 * abs(sin(i * 3)), 7)]
        c.put(c.line(path, .022, .008) & soot, T[2])
        c.put(c.line(path[:4], .009, .004) & soot, T[3])


def maw(c, turn):
    """Matter that winds into a point. The middle stays black."""
    arms = np.sin(c.a * 5 + 9 * np.log(c.r + .08) + turn)
    dust = grain(c.a / tau * 18 + 18, c.r * 9, 31, 18)
    c.shade((arms > -.1 + c.r * .85) & (c.r < .97) & (dust > c.r * 1.1 - .4), .95 - c.r * .95 + .25 * (dust - .5), T[1:5])
    c.shade((c.r < .3) & (c.r > .2), 1.6 - c.r * 3.4, T[3:6])
    c.put(c.r < .235, T[0])


def flare(c, k):
    """A prominence: rises from the left edge, arches over, tears off."""
    sway = .5 * np.sin((c.x + 1) * 2.4 + k * 2) * (c.x + 1) * .42
    length = min(1, .45 + k * 1.3)
    along = (c.x + 1) / (2 * length)
    torn = grain(c.x * 4 - k * 6, c.y * 5, 41)
    v = np.abs(c.y - sway)
    wide = .36 * np.clip(1 - along, 0, 1) ** .7 * (1 - .35 * k) + .05
    wide = wide * np.clip(along * 7, .02, 1) ** .5  # A round root.
    body = (along < 1) & (v < wide * (.75 + .6 * torn)) & (torn > k * 1.1 - .55) & (along > (k - .55) * 1.5)
    c.shade(body, 1.1 - v / wide * .7 - along * .55 - k * .3, T[1:6])
    c.outline(T[0])


def coal(c, seed):
    lump = c.r < .62 + .26 * grain(c.a / tau * 7 + 7, 0 * c.r, seed, 7)
    c.shade(lump, .62 - .5 * (c.x + c.y) - .2 * grain(c.px / 3, c.py / 3, seed + 5), CRUST[:5])
    crack = np.abs(grain(c.x * 2.6 + seed, c.y * 2.6, seed + 9) - .5)
    c.put(lump & (crack < .08), T[2])
    c.put(lump & (crack < .032), T[4])
    c.outline(T[0])


def eye(c, lids):
    """Opens and shuts. lids: 0 shut to 1 wide."""
    x, y = c.x * 1.06, c.y * 1.36 - .02
    rim = np.clip(1 - x * x, 0, 1) ** .8
    slit = rim ** .5
    up, low = -.95 * rim * lids - .06 * slit, .62 * rim * lids + .05 * slit
    inside = (y > up) & (y < low) & (np.abs(x) < .96)
    hood = (y > up - .3 * slit) & (y < low + .2 * rim) & (np.abs(x) < .98)
    c.shade(hood, .55 - y * .35 - .3 * grain(c.px / 4, c.py / 3, 51), CRUST[:4])
    c.shade(inside, 1.05 - np.hypot(x * .85, y) * .9, T[2:6])
    iris = np.hypot(x, (y + .1) * .85)
    c.shade(inside & (iris < .43), .3 + .5 * np.abs(np.sin(c.a * 14)) * (iris > .2), T[1:4])
    c.put(inside & (np.abs(x) < .1 * (1 - np.abs(y + .1) ** 1.6)), T[0])
    c.put(inside & (np.hypot(x + .2, y + .34) < .05), T[5])
    for i in range(7):  # Cracks in the lids.
        a = -.8 + i * .27
        c.put(c.line([(a, -.5 * lids - .16), (a * 1.08, -.55 * lids - .34)], .02, .008) & hood, T[2])
    c.outline(T[0])


def plate(c, kind):
    if kind == 0:  # A horn of its crown.
        shape = c.poly([(-.8, .75), (-.1, .8), (.35, .1), (.85, -.85), (-.05, -.3), (-.6, .15)])
    elif kind == 1:  # Shell.
        shape = c.poly([(-.85, .1), (-.5, -.65), (.2, -.82), (.85, -.3), (.55, .35), (.1, .3), (-.1, .8), (-.55, .6)])
    elif kind == 2:  # A tooth with its gum.
        shape = c.poly([(-.6, -.75), (.6, -.7), (.45, -.2), (.08, .85), (-.4, -.1)])
    else:  # A burnt hand.
        shape = c.line([(-.05, .85), (0, .25)], .22, .3)
        for i, (x, y) in enumerate(((-.85, .1), (-.55, -.65), (-.05, -.9), (.45, -.72), (.85, -.05))):
            shape |= c.line([(0, .25), (x * .55, y * .5 + .05), (x, y)], .17, .045)
    dust = grain(c.px / 3, c.py / 3, 61 + kind)
    c.shade(shape, .72 - .38 * (c.x + c.y) - .3 * dust, [(120, 100, 84), (190, 170, 130), (236, 224, 184)] if kind == 2 else CRUST)
    crack = np.abs(grain(c.x * 2.4 + kind * 3, c.y * 2.4, 71) - .5)
    if kind != 2:
        c.put(shape & (crack < .055), T[3])
        c.put(shape & (crack < .02), T[4])
    c.outline(T[0])


def beam(c):
    """Light that breaks out of the shell, widest far from it."""
    v = np.abs(c.y) / (.12 + .8 * (c.x + 1) / 2)
    dim = 1 - (c.x + 1) / 2
    for bound, tone, a in ((1, 2, 70), (.6, 3, 110), (.25, 4, 170)):
        c.put((v < bound) & (dim > .02), T[tone], a)
    c.rgba[..., 3] = (c.rgba[..., 3] * np.ceil(np.clip(dim * 1.25, 0, 1) * 6) / 6).astype(np.uint8)


def flake(c, kind):
    a = kind * .8 + .4
    u, v = c.x * cos(a) + c.y * sin(a), -c.x * sin(a) + c.y * cos(a)
    ash = np.abs(u) / .8 + np.abs(v) / (.55 - .1 * kind) < 1
    c.shade(ash, .6 - .5 * v, CRUST[1:4])
    c.put(ash & (u > .35), T[3])


def atlas():
    img = Image.new("RGBA", (512, 456))

    def place(x, y, w, h, draw, *args):
        c = Cell(w, h)
        draw(c, *args)
        img.paste(Image.fromarray(c.rgba), (x, y))

    for i in range(4):
        place(128 * i, 0, 128, 128, nova, (.05, .32, .62, .92)[i])
        place(128 * i, 320, 128, 64, eye, (.05, .4, .8, 1)[i])
        place(48 * i, 384, 48, 48, plate, i)
        place(384 + 32 * i, 256, 32, 32, coal, 5 + i * 7)
        place(384 + 16 * i, 288, 16, 16, flake, i)
    place(0, 128, 128, 128, eclipse)
    place(128, 128, 128, 128, lens)
    place(256, 128, 128, 128, scorch)
    place(384, 128, 128, 128, maw, 0)
    for i in range(6):
        place(64 * i, 256, 64, 64, flare, i / 5)
    place(192, 384, 192, 48, beam)
    return img


# --- Sounds ------------------------------------------------------------------------------------------------------

def bend(seconds, seed, much, speed=7):
    """A slow random drift around 1, for pitches that nobody holds."""
    x = band(noise(seconds + .5, seed), 0, speed)
    return 1 + much * (x / np.abs(x).max())[:int(seconds * RATE)]


def choir(seconds, tones, fall, seed=3):
    """Throats on every tone, which drift apart. tones in Hz, fall: (time, factor) points of all pitches."""
    slide, x = curve(seconds, *fall), t(seconds) / seconds
    out = np.zeros(len(slide))
    for i, f in enumerate(tones):
        for j, off in enumerate((-.007, .006)):
            apart = 1 + (off * (1 + 5 * x)) * (1 if i % 2 else -1)
            out += osc(f * slide * apart * bend(seconds, seed + 5 * i + j, .012), shape="saw", phase=.37 * i + .2 * j)
    ah = sweep(out, [(0, 520), (seconds * .4, 760), (seconds, 380)], .7) + .7 * sweep(out, [(0, 900), (seconds * .4, 1250), (seconds, 800)], .5)
    return (ah + .22 * sweep(out, [(0, 2500), (seconds, 2300)], .5) + .3 * band(out, 60, 260)) / len(tones)


def plasma(seconds, points, seed, rate=38, wide=1.3):
    """Tearing: noise in a moving band, ripped by a fast uneven tremble."""
    rip = band(noise(seconds, seed + 40), rate * .5, rate * 2)
    return sweep(noise(seconds, seed), points, wide) * (.45 + .55 * np.clip(1 + 1.4 * rip / rip.std(), 0, 3))


def thump(seconds, high, low, half, amount=2.5):
    f = low + (high - low) * .5 ** (t(seconds) / .035)
    return drive(osc(f) * decay(seconds, half, .002), amount)


def embers(seconds, n, start, end, seed, high=2600):
    """Crackle that thins out."""
    rng = np.random.default_rng(seed)

    def crack(g):
        return sweep(noise(.03, int(g.integers(1e6))), [(0, g.uniform(700, high))], .8) * decay(.03, .005, .0008) * g.uniform(.3, 1)
    return grains(seconds, crack, start + (end - start) * rng.uniform(0, 1, n) ** 1.7, seed)


def sounds():
    out = {}
    s = .88  # Gravity takes hold: a knock, then everything is drawn in and up.
    rise = curve(s, (0, .35), (.12, .3), (.7, 1), (s, .1))
    out["tell"] = add((thump(.3, 170, 62, .06), .8),
                      (choir(s, (73.4, 103.8, 110, 155.6), [(0, 1), (.3, 1.02), (s, 1.33)], 11) * rise, 2.2),
                      (plasma(s, [(0, 350), (.75, 1900), (s, 1200)], 5) * rise ** 2, .8),
                      (osc(curve(s, (0, 48), (s, 78)), shape="tri") * rise, .5))
    s = .75  # The corona lashes out.
    out["blow"] = add((thump(s, 210, 54, .07, 4), .9),
                      (drive(plasma(s, [(0, 2400), (.1, 1300), (.6, 320)], 7, 46) * decay(s, .12, .004), 3), 1.5),
                      (sweep(osc(74 * bend(s, 9, .06), shape="saw"), [(0, 1100), (.5, 300)], 1.2) * decay(s, .13), .9), (embers(s, 26, .08, .7, 12), .8))
    s = 1.3  # A ring of night that rolls away.
    out["wave"] = add((thump(s, 130, 40, .17, 3), .9), (plasma(s, [(0, 1500), (.12, 420), (.55, 850), (s, 190)], 17, 17) * curve(s, (0, 1), (.1, .45), (.45, .8), (s, 0)), 1.9),
                      (choir(s, (55, 77.8, 116.5), [(0, 1), (s, .72)], 23) * decay(s, .45, .02), 1.8))
    s = .24  # A spark of the corona lets go.
    out["shot"] = add((sweep(noise(s, 31), [(0, 1300), (.2, 420)], 1.1) * decay(s, .05, .007), 1.5), (osc(curve(s, (0, 235), (.08, 140), (s, 95)), shape="tri") * decay(s, .035, .005), .4),
                      (embers(s, 5, .03, .2, 33, 1800), .5))
    s = .9  # Light under pressure.
    held = curve(s, (0, 1), (.08, .65), (.6, .75), (s, 0))
    burn = osc(98 * bend(s, 41, .03, 20), shape="saw") + .8 * osc(146.8 * bend(s, 42, .03, 20), shape="saw")
    out["ray"] = add((thump(.3, 260, 70, .05), .8), (drive(sweep(burn, [(0, 2100), (.14, 900), (.5, 1500), (s, 600)], 1.3) * held * (.7 + .3 * osc(31, s)), 3), .55),
                     (plasma(s, [(0, 2800), (.2, 1500), (s, 700)], 44, 60) * held, .6), (osc(55, s, "tri") * held, .2))
    s = .62  # An ember bursts.
    out["blast"] = add((thump(s, 185, 62, .05, 3), .8), (drive(sweep(noise(s, 51), [(0, 1900), (.12, 800), (s, 260)], 1.6) * decay(s, .075, .002), 3), 1.3), (embers(s, 22, .05, .55, 52), 1.5))
    s = 1.95  # The choir and one throat below it, both going flat.
    growl = osc(58 * curve(s, (0, .9), (.25, 1.25), (s, .66)) * bend(s, 61, .07, 26), shape="saw")
    mouth = sum(g * sweep(growl, p, w) for g, p, w in ((1, [(0, 260), (.3, 620), (s, 300)], .8), (.8, [(0, 800), (.35, 1350), (s, 700)], .6), (.3, [(0, 2300), (s, 1900)], .5)))
    swell = curve(s, (0, 0), (.03, .6), (.3, 1), (1.1, .8), (s, 0))
    out["roar"] = band(add((drive(mouth * 1.6, 4) * swell, .8), (choir(s, (55, 82.4, 116.5, 164.8, 233), [(0, 1.06), (.3, 1), (s, .8)], 63) * swell, 2.6),
                      (plasma(s, [(0, 500), (.4, 1700), (s, 500)], 64, 24) * swell, .4), (thump(.6, 120, 42, .2), .7), (osc(41, s) * swell, .35)), high=3600)
    s = 3.  # It falls into itself, one breath of nothing, and then all of it at once.
    pull = curve(s, (0, .25), (.1, .4), (.98, 1), (1.03, 0), (s, 0))
    after = curve(s, (0, 0), (1.1, 0), (1.14, 1), (1.7, .6), (s, 0))
    out["fall"] = band(add((thump(.6, 160, 45, .12), .5),
                      (choir(s, (73.4, 103.8, 146.8, 207.6), [(0, .8), (.98, 1.9), (1.1, 1), (s, .5)], 71) * (pull * .8 + after * .9), 2.2),
                      (plasma(s, [(0, 300), (.98, 2600), (1.1, 2200), (1.35, 700), (s, 160)], 72, 30) * pull, .6), (thump(1.9, 190, 43, .3, 4), 1.1, 1.1),
                      (drive(sweep(noise(1.9, 73), [(0, 2600), (.15, 900), (.8, 330), (1.9, 150)], 2) * decay(1.9, .27, .003), 3), 1.7, 1.1), (embers(s, 90, 1.2, 2.9, 74), .9),
                      (osc(36.7, s, "tri") * after, .4)), high=3400)
    for voice in ("tell", "wave", "ray"):
        out[voice] = band(out[voice], high=4200)
    return out
