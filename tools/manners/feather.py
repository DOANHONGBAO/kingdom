"""The Tengu Twins: war fans, black wings, whirlwinds, a flute, and a throat that is half raven and half man."""

from math import cos, pi, sin, tau

import numpy as np
from PIL import Image

from kit import *
from kit import value_noise as grain

RED, BLUE = TONES["feather"], TONES["gale"]
WING = [(14, 13, 22), (32, 32, 48), (54, 58, 80), (88, 96, 122), (134, 144, 168)]
GOLD = [(58, 30, 16), (120, 70, 26), (190, 128, 44), (240, 200, 104)]


# --- Atlas -------------------------------------------------------------------------------------------------------

def turned(c, x, y, a):
    """Coordinates along and across a direction from a point."""
    u, v = c.x - x, c.y - y
    return u * cos(a) + v * sin(a), -u * sin(a) + v * cos(a)


def quill(c, x, y, a, long, wide, tones, tip):
    """One feather that starts at (x, y). Its lower edge has the color of the tip."""
    u, v = turned(c, x, y, a)
    k = np.clip(u / long, 0, 1)
    v = v - .06 * long * np.sin(k * pi)
    half = wide * np.clip((1 - k) * 2.2, 0, 1) ** .7 * np.clip(.45 + k * 3, 0, 1)
    inside = (u > 0) & (u < long)
    c.put(inside & (np.abs(v) < half + .035), tones[0])
    split = (np.sin(k * 24 * long + np.abs(v) / wide * 2.5) > .9) & (np.abs(v) > half * .4)
    vane = inside & (np.abs(v) < half) & ~split
    c.shade(vane, .7 - .5 * v / wide - .25 * (k < .3), tones[1:5])
    c.put(vane & (v > half * .5) & (k > .55), tip)
    c.put(inside & (k < .92) & (np.abs(v) < .012), tones[0])


def fan(c, k, tones):
    """A war fan of feathers on iron ribs, from shut (0) to open (1). The hinge is below."""
    half = .1 + 1.1 * k
    u, v = c.x * 1.5, c.y - .84
    d, a = np.hypot(u, v), np.arctan2(u, -v)
    place = (a / half + 1) * 4.5
    fold, n = np.remainder(place, 1), np.floor(place)
    off = np.abs(fold - .5) * 2
    long = 1.6 + .1 * np.sin(n * 2.4) - .3 * off ** 2.5
    vane = (np.abs(a) < half) & (d > .5) & (d < long)
    torn = (np.sin(d * 34 + off * 3) > .9) & (off > .35) & (d > .8)
    c.shade(vane, .8 - .55 * fold - .15 * (d < .8), WING[0:4])
    hot = vane & (d > 1.02 + .1 * off + .1 * grain(c.px / 3, c.py / 3, 13))
    c.shade(hot, .3 + .9 * (d - 1) - .35 * fold, tones[1:5])
    c.put(vane & (torn | (off > .93)), WING[0])
    c.shade((np.abs(a) < half) & (d < 1.4) & (off < .13 / np.maximum(d, .35)), .85 - .4 * d, GOLD)
    c.put(np.hypot(u, v) < .1, GOLD[2])
    c.outline(WING[0])


def whirl(c, f, tones):
    """A pillar of wind, narrow at its foot, with torn feathers in it."""
    up = (1 - c.y) / 2
    lean = .12 * np.sin(up * 5 + f * pi / 2)
    half = .13 + .68 * up ** 1.2 + .05 * np.sin(up * 21 + f * pi / 2)
    u = (c.x - lean) / half
    dip = np.sqrt(np.clip(1 - u * u, 0, 1)) * (.5 + up)
    front, back = (np.sin(up * 38 + s * dip * 2.6 - u * 1.1 + f * pi / 2) for s in (1, -1))
    torn = grain(u * 2.5 - f * 1.5, up * 13, 15)
    body = (np.abs(u) < 1) & (up > .04) & (up < .96)
    c.put(body & (back > .35) & (torn > .45), tones[0])
    c.put(body & (back > .75) & (torn > .55), tones[1])
    lit = body & (front > .05 + .5 * np.abs(u + .2) ** 3) & (torn > .22 + .35 * np.clip(up - .8, 0, 1) * 3)
    c.shade(lit, .3 + .42 * front - .3 * u, tones[1:5])
    c.put(lit & (front < .3), tones[0])
    for i in range(4):
        a = i * 2.3 + f * pi / 2
        if sin(a) > -.35:
            h = .2 + .19 * i
            quill(c, .12 * sin(h * 5 + f * pi / 2) + (.15 + .5 * h) * cos(a), 1 - 2 * h, .6 * cos(a) + 2.7, .5, .075, WING, WING[4])


def raven(c, f, tone, rim):
    """Flies to the right, lit from below by fire or by cold wind."""
    beat = (-1, -.45, .75, .2)[f]
    c.put(c.poly([(-.1, 0), (.28, -.04), (.42, .55 * beat), (.3, .98 * beat), (.12, .8 * beat), (-.05, .92 * beat), (-.1, .5 * beat)]), WING[1])
    c.put(c.poly([(-.4, .0), (-.97, -.1), (-.86, .06), (-.97, .2), (-.35, .2)]), WING[1])
    body = (np.hypot((c.x + .02) / .56, (c.y - .07) / .23) < 1) | (np.hypot(c.x - .5, c.y + .06) < .2)
    c.shade(body, .55 - c.y * 1.6, WING[1:5])
    c.put(body & (c.y > .16), rim)
    c.put(c.poly([(.62, -.16), (.98, .03), (.6, .08)]), GOLD[1])
    near = c.poly([(-.3, .05), (.24, .0), (.12, .55 * beat), (-.08, .95 * beat), (-.3, .8 * beat), (-.5, .97 * beat), (-.6, .7 * beat), (-.78, .66 * beat), (-.5, .3 * beat)])
    c.shade(near, .95 - np.abs(c.y) * .8, WING[1:5])
    c.put(near & (np.abs(c.y) > .5 + .25 * np.abs(np.sin(c.x * 9))), rim)
    c.put(np.maximum(np.abs(c.x - .53), np.abs(c.y + .09)) < .05, tone)
    c.outline(WING[0])


def loose(c, f, tones):
    """A black feather that turns as it falls. Its edge still burns, or freezes."""
    a = (.3, .1, -.25, .1)[f]
    u, v = turned(c, -.92 * cos(a), -.92 * sin(a), a)
    k = u / 1.84
    v = v + .16 * np.sin(k * pi) * (1 if f % 2 else -1)
    half = (.27, .2, .3, .12)[f] * np.clip(1 - k, 0, 1) ** .55 * np.clip((k - .16) * 6, 0, 1)
    split = (np.sin(k * 30 + np.abs(v) * 14) > .72) & (np.abs(v) > half * .5) & (k < .8)
    vane = (np.abs(v) < half) & ~split
    c.shade(vane, .6 - .9 * v - .2 * (v > 0), WING[1:5])
    c.put(vane & (v > half * .62) & (k > .35), tones[3])
    c.put((k > 0) & (k < .92) & (np.abs(v) < .035), WING[4])
    c.outline(WING[0])


def furrows(c, tones, hot):
    """Three cuts that a fan leaves in the ground, bent around the one who struck."""
    for i, r in enumerate((.96, .72, .5)):
        d, a = np.hypot(c.x + 1.05, c.y * .62) / 1.9, np.arctan2(c.y * .62, c.x + 1.05)
        off = np.abs(a) / (.36 - .04 * i)
        rough = .02 * (grain(c.a * 6, c.r * 7, 33 + i) - .5)
        gap = np.abs(d - r + rough)
        cut = (off < 1) & (gap < .034 * (1 - off ** 2) + .004)
        c.put((off < 1) & (gap < .06 * (1 - off ** 2)) & (grain(c.px / 2, c.py / 2, 35) > .4), WING[1])
        c.put(cut, WING[0])
        if hot:
            c.put(cut & (gap < .012) & (off < .8) & (grain(c.px / 4, c.py / 4, 37) > .35), tones[2])
        else:
            c.put((off < .8) & (np.abs(d - r - .045) < .009), tones[2])


def mask(c, tones, side):
    """The mask of the red demon, broken in two along a jagged line. side: -1 left, 1 right."""
    x, y = c.x * 1.22 - .12 * (side > 0), c.y * 1.08
    face = np.hypot(x / .74, (y + .02) / (.92 - .12 * (y > 0))) < 1
    crack = .12 * np.sign(np.sin(y * 9)) * np.abs(np.sin(y * 4.5)) + .06
    half = (x - crack) * side > .02
    c.shade(face & half, .56 - .4 * x - .34 * y - .2 * grain(c.px / 3, c.py / 3, 47), tones[0:4])
    split = np.abs(grain(c.x * 3 + 5, c.y * 3, 49) - .5) < .03
    c.put(face & half & split, tones[0])
    for s in (-1, 1):
        u, v = (x - s * .34) * s, y + .2
        c.put(face & half & (np.abs(v + .16 + u * .35) < .1) & (np.abs(u) < .28), (172, 178, 196))  # Brows of white hair.
        eye = (np.abs(u) < .19) & (np.abs(v - .05 + .3 * u) < .085)
        c.put(eye & face & half, WING[0])
        c.put(eye & face & half & (np.hypot(u, v - .04) < .055), GOLD[3])
    mouth = (np.abs(y - .5 - .3 * x * x) < .12) & (np.abs(x) < .45)
    c.put(mouth & half & face, WING[0])
    c.put(mouth & half & face & (np.sin(x * 26) > .1) & (y < .56), (232, 224, 200))
    if side > 0:  # The long nose stays on one piece.
        nose = c.line([(.1, .06), (.55, .16), (.98, -.02)], .15, .08)
        c.put(c.line([(.1, .1), (.55, .22), (.97, .04)], .16, .08), tones[0])
        c.shade(nose, .6 - (y - .06) * 2.6, tones[1:4])
    c.put(face & half & (y < -.72 + .1 * np.abs(x)), WING[1])
    c.outline(WING[0])


def staff(c):
    """The ringed staff, snapped."""
    c.shade(c.line([(-.9, .85), (.3, -.35)], .07, .07), .6 - c.y * .3, GOLD[:3])
    c.shade((np.abs(np.hypot(c.x - .52, c.y + .56) - .3) < .075), .7 - .7 * c.y - .5 * c.x, GOLD)
    for x, y in ((.2, -.62), (.84, -.4), (.72, -.16)):
        c.put(np.abs(np.hypot(c.x - x, c.y - y) - .1) < .04, GOLD[3])
    c.outline(WING[0])


def wing(c, k, tones):
    """One great wing with its root at the lower left. k: 0 folded to 1 spread."""
    c.x, c.y = c.x * 1.24 + .22, c.y * 1.24 - .36
    for row, (n, long, wide) in enumerate(((10, 1.5, .1), (9, .85, .1), (7, .45, .09))):
        for i in range(n):
            p = i / (n - 1)
            a = -1.5 + .3 * (1 - k) + p * (1.5 * k + .3)
            root = .7 * (1 - p) * (.4 + .6 * k)
            quill(c, -.84 + root * .5, .62 - root * 1.0, a, long * (.62 + .38 * sin(pi * (.2 + .62 * p))) * (.8 + .2 * k), wide,
                  [WING[0], *WING[row:row + 3], WING[min(4, row + 2)]], tones[2] if row == 0 else WING[row])
    c.shade(c.line([(-.86, .8), (-.8, .4), (-.62, .1), (-.46, -.14)], .1, .05), .6 - c.y * .4, WING[1:4])
    c.outline(WING[0])


def dust(c, tones):
    """Wind that ran in circles over the ground."""
    d = np.hypot(c.x, c.y)
    turn = c.a - 2.4 * np.log(d + .1)
    arms = np.sin(turn * 4) + .5 * np.sin(turn * 11 + 2)
    torn = grain(turn / tau * 16 + 32, d * 14, 57, 16)
    c.shade((d > .22) & (d < .97) & (arms > .5 + .3 * d) & (torn > .3), .85 - d * .75 + .3 * (torn - .5), [WING[1], tones[0], tones[1], tones[2]], 255)


def atlas():
    img = Image.new("RGBA", (512, 480))

    def place(x, y, w, h, draw, *args):
        c = Cell(w, h)
        draw(c, *args)
        img.paste(Image.fromarray(c.rgba), (x, y))

    for row, tones in enumerate((RED, BLUE)):
        for i in range(5):
            place(96 * i, 64 * row, 96, 64, fan, (0, .3, .72, 1, .94)[i], tones)
        for i in range(4):
            place(256 * row + 64 * i, 128, 64, 96, whirl, i, tones)
            place(256 * row + 32 * i, 224, 32, 32, raven, i, tones[4], tones[2])
            place(256 * row + 128 + 32 * i, 224, 32, 32, loose, i, tones)
        place(128 * row, 256, 128, 96, furrows, tones, row == 0)
        place(256 + 64 * row, 256, 64, 64, mask, RED, 2 * row - 1)
        place(256 + 128 * row, 352, 128, 128, dust, tones)
    place(384, 256, 64, 64, staff)
    for i in range(2):
        place(128 * i, 352, 128, 128, wing, (.35, 1)[i], RED)
    return img


# --- Sounds ------------------------------------------------------------------------------------------------------

def bend(seconds, seed, much, speed=8):
    x = band(noise(seconds + .5, seed), 0, speed)
    return 1 + much * (x / np.abs(x).max())[:int(seconds * RATE)]


def flap(seconds, low=95, seed=3, high=900):
    """One beat of a great wing: air pushed down, then the quills rattle."""
    air = sweep(noise(seconds, seed), [(0, 220), (seconds * .35, high), (seconds, 260)], 1.4) * np.sin(pi * np.minimum(1, t(seconds) / seconds)) ** 1.4
    return add(air, (osc(curve(seconds, (0, low), (seconds, low * .55))) * decay(seconds, seconds * .2, .012), .5))


def rattle(seconds, at, n, gap, seed, pitch=1500):
    """The ribs of a fan that snap one after the other."""
    def rib(g):
        f = pitch * g.uniform(.75, 1.25)
        return modes(.05, [(f * .37, .9, .009), (f, .8, .006), (f * 1.83, .35, .003)], .0006) * g.uniform(.6, 1)
    return grains(seconds, rib, at + np.cumsum(np.linspace(1.5, .5, n) * gap), seed)


def pipe(freq, seed, breath=.6):
    """A bamboo flute blown too hard: mostly breath that finds a pitch."""
    n = len(freq) / RATE
    wind = noise(n, seed)
    times = np.linspace(0, n, 12)
    path = [(x, float(np.interp(x, t(n), freq))) for x in times]
    tone = osc(freq * bend(n, seed, .012, 14), shape="tri") * bend(n, seed + 1, .35, 26)
    return add((tone, .45), (sweep(wind, path, .22), breath * 2), (sweep(wind, [(x, 2 * f) for x, f in path], .25), breath * .8), (band(wind, 300, 2600), breath * .22))


def croak(seconds, pitch, seed, rate=27):
    """A raven: a throat that opens and shuts."""
    f = pitch * bend(seconds, seed, .1, 40)
    gate = np.clip(osc(rate * bend(seconds, seed + 1, .22, 9), shape="tri") * .8 + .45, .06, 1)
    voice = (osc(f, shape="saw") + .8 * noise(seconds, seed + 2)) * gate
    return drive(sum(g * sweep(voice, p, w) for g, p, w in ((1, [(0, 620), (.1, 1050), (seconds, 640)], .7), (.7, [(0, 1500), (.1, 1900), (seconds, 1350)], .5), (.35, [(0, 210), (seconds, 190)], .9))), 5)


def man(seconds, points, seed):
    """The roar of the man in it."""
    f = curve(seconds, *points) * bend(seconds, seed, .06, 24)
    voice = osc(f, shape="saw") + .6 * osc(f * .5, shape="saw") + .35 * noise(seconds, seed + 3)
    return drive(sum(g * sweep(voice, p, w) for g, p, w in ((1, [(0, 420), (seconds * .3, 780), (seconds, 430)], .7), (.85, [(0, 900), (seconds * .3, 1220), (seconds, 850)], .5),
                                                         (.25, [(0, 2500), (seconds, 2200)], .4), (.3, [(0, 170), (seconds, 140)], .9))), 5)


def storm(seconds, points, seed, turn):
    """Wind that runs in a circle past the ear."""
    round_ = .55 + .45 * osc(turn)
    return sweep(noise(seconds, seed), points, .9) * round_ + .5 * sweep(noise(seconds, seed + 1), [(x, f * 2.3) for x, f in points], .45) * (1.1 - round_)


def sounds():
    out = {}
    s = .8  # A fan opens and the flute screams over a rising wing.
    out["tell"] = add((rattle(s, 0, 9, .012, 3), 1.1), (pipe(curve(s, (0, 640), (.1, 830), (.3, 800), (.62, 1240), (s, 1180)), 5) * curve(s, (0, .3), (.06, 1), (.4, .7), (.62, 1), (s, 0)), .8),
                      (flap(.42, 120, 7), 1.4), (flap(.4, 140, 8, 1200), 1.7, .38))
    s = .55  # Iron ribs through the air, then the hit.
    out["blow"] = add((sweep(noise(s, 11), [(0, 2300), (.07, 1500), (.2, 600), (s, 250)], 1.2) * decay(s, .07, .003), 2.6), (rattle(s, .0, 7, .009, 12, 1250), 1.3),
                      (drive(osc(80 + 150 * .5 ** (t(s) / .025)) * decay(s, .042, .002), 3), .8), (rattle(s, .16, 6, .03, 13, 900), .5))
    s = 1.25  # The whirlwind is let go.
    out["wave"] = add((storm(s, [(0, 420), (.25, 1150), (s, 260)], 17, curve(s, (0, 6), (.4, 13), (s, 5))) * curve(s, (0, .8), (.08, 1), (.6, .7), (s, 0)), 3.2),
                      (flap(.5, 95, 18), 1.8), (drive(osc(curve(s, (0, 120), (.15, 58), (s, 44))) * decay(s, .16), 2), .7), (pipe(curve(s, (0, 330), (.4, 520), (s, 300)), 19, .8) * curve(s, (0, 0), (.3, 1), (s, 0)), .4))
    s = .22  # Quills leave the fan.
    flick = .55 + .45 * osc(curve(s, (0, 62), (s, 38)))
    out["shot"] = add((sweep(noise(s, 23), [(0, 700), (.05, 1450), (s, 520)], .9) * decay(s, .045, .008) * flick, 1.6), (osc(curve(s, (0, 260), (s, 130)), shape="tri") * decay(s, .025, .004), .25),
                      (rattle(s, .0, 2, .02, 24, 800), .25))
    s = .85  # Wind pressed through the staff.
    held = curve(s, (0, .9), (.05, 1), (.55, .8), (s, 0))
    out["ray"] = add((pipe(curve(s, (0, 420), (.07, 660), (.5, 615), (s, 440)), 29, .8) * held, .8), (drive(storm(s, [(0, 1900), (.12, 800), (s, 480)], 30, curve(s, (0, 26), (s, 17))) * held, 2), .9),
                     (osc(curve(s, (0, 150), (.1, 92), (s, 80)), shape="tri") * held * bend(s, 31, .3, 20), .25), (modes(s, [(1180, .5, .09), (1765, .35, .06), (2630, .15, .03)]), .3))
    s = .5  # A knot of wind bursts and drops its feathers.
    out["blast"] = add((sweep(noise(s, 37), [(0, 1500), (.06, 800), (.25, 300), (s, 700)], 1.3) * decay(s, .07, .003), 2.8), (drive(osc(72 + 110 * .5 ** (t(s) / .03)) * decay(s, .05, .002), 2), .75),
                       (flap(.24, 150, 38, 1300), 1.1, .13), (rattle(s, .1, 5, .05, 39, 700), .25))
    s = 1.8  # Two croaks, and the man takes over from the bird.
    out["roar"] = band(add((croak(.42, 150, 41), .9), (croak(.95, 128, 44, 24) * curve(.95, (0, 1), (.5, .7), (.95, 0)), .8, .36),
                           (man(1.4, [(0, 95), (.3, 142), (.8, 118), (1.4, 70)], 47) * curve(1.4, (0, 0), (.2, 1), (.9, .8), (1.4, 0)), 1.1, .38), (flap(.55, 90, 48), 1.2), (flap(.6, 80, 49), 1.4, .55)), high=4000)
    s = 3.  # The cry breaks, the wings give out, and only ravens are left.
    crows = [(croak(.3, 165 - 9 * i, 80 + i, 25 + i) * decay(.3, .14, .01), .5 * .74 ** i, 1.55 + .27 * i + .05 * (i % 2)) for i in range(5)]
    out["fall"] = band(add((man(1.1, [(0, 150), (.25, 165), (1.1, 82)], 61) * curve(1.1, (0, .7), (.1, 1), (.8, .6), (1.1, 0)), .8), (croak(.8, 175, 62) * decay(.8, .3, .01), .5),
                           (flap(.3, 110, 63), 1.0, .1), (flap(.26, 118, 64), .9, .42), (flap(.2, 125, 65), .8, .7), (flap(.16, 130, 66), .7, .9),
                           (drive(osc(50 + 130 * .5 ** (t(1.5) / .05)) * decay(1.5, .16, .002), 4), 1.2, 1.1), (rattle(1.2, 0, 14, .02, 67, 1100), 1.2, 1.1),
                           (drive(storm(1.9, [(0, 1700), (.2, 700), (1., 420), (1.9, 200)], 68, curve(1.9, (0, 15), (1.9, 4))) * decay(1.9, .35, .003), 2), 1.7, 1.1),
                           (pipe(curve(1.7, (0, 960), (.3, 800), (1.7, 392)), 70, .7) * curve(1.7, (0, 0), (.25, 1), (1.7, 0)), .28, 1.25), *crows), high=3800)
    for voice in ("tell", "wave", "ray"):
        out[voice] = band(out[voice], high=4600)
    return out
