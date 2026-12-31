"""The Reaper of the Eclipse: whetted steel, a funeral bell far away, the breath of many dead voices, violet soul fire."""
from math import cos, pi, sin

import numpy as np
from PIL import Image

from kit import RATE, TONES, Cell, add, band, curve, decay, drive, grains, modes, noise, osc, space, sweep, value_noise

SOUL = TONES["scythe"]


def tones(text):
    return [tuple(int(c[i:i + 2], 16) for i in (0, 2, 4)) for c in text.split()]


BONE = tones("2a2234 5c4f66 93879a c8bdc0 ece4d8")
STEEL = tones("161a30 36405e 65749a a2b1cc e4ecf6")
WOOD = tones("1e0f16 54301e 8c5628 bd8644")
CLOTH = tones("120a22 241644 3a2468 54368e 7450b4")


def cell(w, h=None):
    """A Cell measured in pixels."""
    c = Cell(w, h)
    c.x, c.y = c.px + .5, c.py + .5
    return c


# Rows of the atlas. manners/Scythe.cpp has the same places.

def soul(c, f):
    """A torn soul: a gaunt face with its jaw dropped, and what is left of the body dragged behind in strands."""
    sway = 3.2 * np.sin(c.y * .2 - f * pi / 2) * np.clip((c.y - 18) / 18, 0, 1)
    x, y = c.x - 16 - sway, c.y
    skin = np.interp(y, [2, 4, 8, 13, 16, 22, 25, 27], [0, 4.5, 7.4, 7.2, 5.2, 4.2, 3, 0])
    veil = np.interp(y, [15, 20, 28, 40, 47], [0, 8.5, 6.5, 4.5, 1]) + 1.6 * np.sin(y * .9 + f)
    strand = np.abs(value_noise(c.x * .42 - sway * .42, y * .09 + f * .8, 5) - .5) * 2
    body = (np.abs(x) < veil) & (strand > .04 + np.clip(y - 26, 0, 30) * .02)
    c.shade(body, .62 - np.abs(x) * .035 - np.clip(y - 20, 0, 30) * .02, SOUL[1:4])
    for s in (-1, 1):  # Thin arms claw upwards.
        hand = (16 + s * 11.5 + .8 * sin(f * pi / 2 + s), 11 + 1.5 * sin(f * pi / 2 + s))
        c.put(c.line([(16 + s * 5, 24), (16 + s * 11.5, 21), hand], 1.4, .9), SOUL[3])
        for k in (-1, 0, 1):
            c.put(c.line([hand, (hand[0] + k * 2.2, hand[1] - 4.5)], .6), SOUL[4])
    c.shade(np.abs(x) < skin, .9 - np.hypot(x + 3, (y - 7) * .6) * .06, SOUL[2:6])
    for s in (-1, 1):
        c.put(np.abs(x - s * 3.5) + np.abs(y - 11.5 + s * x * .25) * .8 < 2.7, SOUL[0])
        c.put((np.abs(x - s * 5) < .8) & (y > 14.5) & (y < 20), SOUL[1])
    c.put((np.abs(x) < 2.3 - .25 * np.abs(y - 20)) & (np.abs(y - 20) < 4.6 + .5 * (f % 2)), SOUL[0])
    c.outline(SOUL[0])


def wisp(c, f):
    """A tongue of soul fire with a second one beside it."""
    d = np.full(c.x.shape, 9.)
    for at, top, wide in ((7.2, 1 + f % 2, 4.6), (10.6, 7 + (f + 1) % 3, 3.2)):
        lean = 2.6 * np.sin(c.y * .42 - f * pi / 2) * np.clip((17 - c.y) / 14, 0, 1)
        half = np.where(c.y > 17, wide * np.sqrt(np.clip(1 - ((c.y - 17) / 5.5) ** 2, 0, 1)), wide * np.clip((c.y - top) / (17 - top), 0, 1) ** 1.15)
        d = np.minimum(d, np.abs(c.x - at - lean) / np.maximum(half, .1))
    c.shade(d < 1, .98 - d * .55 - np.clip(16 - c.y, 0, 16) * .05, SOUL[1:6])
    c.outline(SOUL[0])


def rag(c, f):
    """A shred of the shroud that tumbles."""
    turn, flat = .5 + f * .75, (1, .72, .4, .75)[f]
    u, v = (c.x - 12) * cos(turn) + (c.y - 12) * sin(turn), (-(c.x - 12) * sin(turn) + (c.y - 12) * cos(turn)) / flat
    edge = 2.6 * np.sin(u * 1.5 + 1) + 1.6 * np.sin(u * 2.9)
    c.shade((np.abs(u) < 8 - .2 * v) & (v > -6 + .8 * np.sin(u * .5)) & (v < 5 + edge), .55 - v * .05 + .28 * np.sin(u * .9 + v * .2 + f), CLOTH[1:5])
    c.outline(CLOTH[0])


def hand(c, f):
    """The hand of a dead one claws out of the ground, holds, and sinks back."""
    up, grip = ((17, .1), (4, .0), (0, .35), (1, .9), (15, 1.))[f]
    y = up + 40
    wrist, palm = (16 + .5 * f, y - 21), (16.5 + .5 * f, y - 26)
    lines = [([(13.5, y), (wrist[0] - 1.8, wrist[1])], 1.5, 1.2), ([(17.5, y), (wrist[0] + 1.6, wrist[1] + .5)], 1.5, 1.2)]
    for i, a in enumerate((-.85, -.35, .1, .55)):
        far = (9.5, 12.5, 13, 10.5)[i]
        mid = (palm[0] + far * .55 * sin(a), palm[1] - far * .55 * cos(a))
        bend = a + grip * (1.9 if a > -.1 else 1.2)
        lines.append(([palm, mid, (mid[0] + far * .5 * sin(bend), mid[1] - far * .5 * cos(bend))], 1.35, .75))
    lines.append(([(wrist[0] + 1, wrist[1] - 1), (wrist[0] + 7, wrist[1] - 4), (wrist[0] + 8 - 2 * grip, wrist[1] - 8)], 1.4, .8))
    mask = np.zeros(c.x.shape, bool)
    for path, wide, thin in lines:
        mask |= c.line(path, wide, thin)
    mask |= np.hypot(c.x - palm[0], (c.y - palm[1] - 1.5) * .8) < 3.6
    ground = 36 + .9 * np.sin(c.x * 1.1)
    c.shade(mask & (c.y < ground), .92 - (c.x - 8) * .032 - np.clip(c.y - 22, 0, 20) * .03, BONE[1:5])
    c.outline(BONE[0])
    c.rgba[c.y >= ground] = 0
    crack = np.hypot((c.x - 16) / 12.5, (c.y - 36) / 3.4) < 1 + .16 * np.sin(c.x * 2.1)
    c.put(crack & (c.y >= ground - 1.2), SOUL[0])
    c.put(crack & (np.abs(c.y - 37) < .8) & (np.abs(c.x - 16) < 8), SOUL[2 if f % 4 else 1])


def gash(c, f):
    """Where the scythe went through the ground: a bent rift, first burning, then dead. Its back is to the right."""
    bow = c.x - 13 - 7 * (1 - ((c.y - 32) / 32) ** 2) + 1.3 * (value_noise(c.y * .4, c.x * 0, 8) - .5)
    fat = (5.6, 5.0, 4.2, 3.4)[f] * np.clip(1 - ((c.y - 32) / 31) ** 2, 0, 1) ** .7
    d = np.abs(bow)
    c.put(d < fat, SOUL[0])
    c.put((d < fat) & (bow < 1 - fat), CLOTH[3])
    hot = fat * (.62, .46, .28, 0)[f]
    c.put(d < hot, SOUL[(3, 2, 2, 1)[f]])
    c.put(d < hot * .5, SOUL[(5, 4, 3, 1)[f]])
    for k in range(5):  # Splits leave it outwards.
        y = 12 + k * 10
        c.put(c.line([(17 + 3 * sin(k * 2.), y), (23 + k % 2 * 3, y + 3 * sin(k * 4.)), (28 + k % 3, y + 4 * sin(k * 3. + 1))], 1.2, .5), SOUL[0 if f else 1])


def eclipse(c, f=0):
    """The black sun: a corona torn by the wind around nothing."""
    x, y = c.x - 48, c.y - 48
    r, a = np.hypot(x, y), np.arctan2(y, x)
    around = (a + pi) / (2 * pi) + (r - 24) * .0022  # The rays lean, as in a slow whirl.
    ray = 1 - 2 * np.abs((around * 22) % 1 - .5)
    far = 27 + ray ** 1.6 * (6 + 15 * value_noise(around * 11, r * 0, 3, 11) ** 1.4)
    c.shade((r < far) & (r > 24), 1.1 - (r - 24) / np.maximum(far - 24, 1) * 1.05, SOUL[1:6])
    c.put(r <= 26.5, (8, 4, 16))
    c.put((r <= 26.5) & (r > 24.6) & (x + y < 6), SOUL[4])
    c.outline(SOUL[0])


def skull(c, f=0):
    x, y = c.x - 16, c.y - 14
    head = (np.hypot(x * .92, y * 1.02) < 11) | ((np.abs(x) < 6.6) & (y > 4) & (y < 14))
    c.shade(head, .95 - np.hypot(x + 4, y + 5) * .055, BONE[1:5])
    for s in (-1, 1):
        c.put(np.hypot(x - s * 4.6, (y - 1.6) * 1.05) < 3.3, BONE[0])
        c.put(np.hypot(x - s * 4.4, y - 1.8) < 1.4, SOUL[4])
    c.put((np.abs(x) < 1.6 * np.clip((y - 4) / 3, 0, 1)) & (y < 7.4), BONE[0])
    c.put((y > 9) & (y < 13) & (np.abs(x) < 6) & (c.px % 3 == 0), BONE[0])
    c.put((np.abs(y - 9.4) < .6) & (np.abs(x) < 6), BONE[0])
    c.put(c.line([(12, 3), (14, 7), (12, 9), (15, 12)], .7), BONE[1])
    c.outline(tones("0e0a18")[0])


def scythe(c, f=0):
    """His weapon, planted like the mark of a grave."""
    c.shade(c.line([(33, 110), (36, 62), (41, 16)], 2.7, 2.3), .7 - (c.x - 34 - (110 - c.y) * .08) * .16, WOOD[1:4])
    for y in (98, 74, 48, 34):
        c.shade((np.abs(c.y - y) < 2) & (np.abs(c.x - 33.2 - (110 - y) * .078) < 3.6), .75 - (c.x - 32 - (110 - y) * .078) * .14, STEEL[1:5])
    outer, inner = np.hypot(c.x - 42, (c.y - 62) * .96), np.hypot(c.x - 33, (c.y - 73) * .97)
    moon = (outer < 50) & (inner > 50.5) & (c.x > 41) & (c.y < 86)
    c.shade(moon, .15 + (outer - 36) * .02 + (inner < 53.5) * .75 + .16 * value_noise(c.x * .3, c.y * .3, 4), STEEL[1:5])
    c.put(moon & (outer > 48), STEEL[1])
    for k in range(4):  # Runes that still burn.
        a = -1.28 + k * .3
        x, y = 42 + 44.4 * cos(a), 62 + 45.5 * sin(a)
        c.put(moon & c.line([(x - 2, y - 2), (x + 1.4, y), (x - 1, y + 2.4)], .9), SOUL[4])
    c.shade(c.poly([(42, 10), (26, 1), (30, 10), (22, 14), (33, 18), (42, 22)]), .9 - c.y * .035, STEEL[1:5])
    c.shade(np.hypot(c.x - 40, (c.y - 16) * .95) < 7.5, .95 - np.hypot(c.x - 37, c.y - 13) * .07, BONE[1:5])
    for x in (37.4, 43):
        c.put(np.hypot(c.x - x, c.y - 16.5) < 1.7, BONE[0])
    c.outline(tones("0c0a16")[0])


def shine(c, f=0):
    r = np.hypot(c.x - 32, c.y - 32) / 32
    c.rgba[...] = (*SOUL[2], 0)
    c.rgba[..., 3] = (np.clip(1 - r, 0, 1) ** 1.5 * 14).astype(int) * 9


def atlas():
    out = Image.new("RGBA", (320, 304))

    def row(draw, x, y, w, h, frames=1):
        for f in range(frames):
            c = cell(w, h)
            draw(c, f)
            out.paste(Image.fromarray(c.rgba), (x + w * f, y))

    row(soul, 0, 0, 32, 48, 4)
    row(wisp, 128, 0, 16, 24, 4)
    row(rag, 192, 0, 24, 24, 4)
    row(skull, 288, 0, 32, 32)
    row(hand, 0, 48, 32, 40, 5)
    row(gash, 160, 48, 32, 64, 4)
    row(eclipse, 0, 112, 96, 96)
    row(scythe, 96, 112, 96, 112)
    row(shine, 192, 112, 64, 64)
    return out


# --- Voices ---

def shaky(seconds, points, seed, amount=.03, speed=9):
    """A pitch that no living throat holds still."""
    wobble = band(noise(seconds, seed), 0, speed)
    return curve(seconds, *points) * (1 + amount * wobble / np.abs(wobble).max())


def dead(seconds, pitches, points, vowels, seed, breath=.5):
    """Many voices that breathe the same word. points bend the pitch, vowels are (gain, width, (time, Hz) ...)."""
    source = band(noise(seconds, seed), 150, 6000) * breath
    for i, hz in enumerate(pitches):
        wave = osc(shaky(seconds, [(at, k * hz) for at, k in points], seed + 7 * i, .035, 7 + i), shape="saw")
        source = source + wave * (.75 + .25 * np.sin(np.arange(len(wave)) / RATE * (17 + 3.1 * i))) / len(pitches) * 1.8
    return sum(gain * sweep(source, path, wide) for gain, wide, path in vowels)


def bell(seconds, hz, half, seed=0):
    """A cracked church bell: the hum below, a flat third, and partials that beat."""
    parts = [(.5, .55, 1.5), (1, .8, 1), (1.006, .5, .9), (1.19, .65, .75), (1.5, .3, .5), (2, .55, .5), (2.013, .3, .45), (2.52, .3, .3), (3.01, .25, .2), (4.2, .18, .12), (5.4, .1, .07)]
    return modes(seconds, [(hz * k, a, half * h) for k, a, h in parts]) + band(noise(seconds, 40 + seed), 300, 2400) * decay(seconds, .012) * .5


def steel(seconds, hz, half):
    """The edge of the great blade rings, thin and slightly sour."""
    return modes(seconds, [(hz * k, a, half * h) for k, a, h in ((1, .8, 1), (1.414, .5, .8), (2.09, .6, .7), (2.76, .4, .5), (3.38, .3, .4), (4.61, .16, .3))])


def whet(seconds, path, seed, rate=46):
    """Steel drawn along steel."""
    grit = .55 + .45 * np.abs(band(noise(seconds, seed + 1), 0, rate) * 6).clip(0, 1)
    return sweep(noise(seconds, seed), path, .55) * grit


def loud(x):
    return x / np.abs(x).max()


def sounds():
    """Every layer is brought to the same height first, so the numbers in add() are its share."""
    tell = add((loud(bell(.88, 98, .16)), .5),
               (loud(whet(.88, [(0, 900), (.45, 1700), (.88, 3300)], 3)) * curve(.88, (0, .3), (.1, .5), (.7, 1), (.88, 0)), .75),
               (loud(steel(.5, 1180, .16)) * curve(.5, (0, 0), (.06, 1), (.5, 1)), .1, .36),
               (loud(dead(.88, (73, 91, 110), [(0, .8), (.88, 1.35)], [(1, .7, [(0, 420), (.88, 820)]), (.8, .5, [(0, 1100), (.88, 1600)])], 11, .7)) * curve(.88, (0, .5), (.6, 1), (.88, 0)), .7))
    blow = add((osc(curve(.4, (0, 230), (.05, 105), (.4, 52)), shape="tri") * decay(.4, .055), .85),
               (loud(drive(band(noise(.3, 2), 140, 1800) * decay(.3, .022, .001), 3)), .75),
               (loud(sweep(noise(.45, 6), [(0, 2600), (.12, 1300), (.45, 300)], 1.1) * decay(.45, .08, .004)), 1),
               (loud(steel(.75, 840, .1)), .2),
               (loud(dead(.75, (82, 103), [(0, 1.3), (.75, .7)], [(1, .6, [(0, 950), (.75, 400)]), (.6, .5, [(0, 1900), (.75, 1000)])], 23, .8) * decay(.75, .16, .06)), .75))
    wave = space(add((loud(bell(1.0, 82, .25)), .55),
                     (osc(curve(.8, (0, 130), (.12, 64), (.8, 42)), shape="tri") * decay(.8, .13), .6),
                     (loud(sweep(noise(1.0, 8), [(0, 300), (.4, 1100), (1.0, 350)], 1.4)) * curve(1.0, (0, .5), (.3, 1), (1.0, 0)), .8),
                     (loud(dead(1.0, (69, 87, 104, 131), [(0, 1.1), (1.0, .75)], [(1, .6, [(0, 760), (1.0, 400)]), (.8, .5, [(0, 1400), (1.0, 950)])], 31)) * curve(1.0, (0, .1), (.3, 1), (1.0, 0)), .8)), .3, .2, 2200)
    spin = .6 + .4 * np.sin(2 * pi * np.cumsum(curve(.36, (0, 34), (.36, 18))) / RATE)  # The blades turn as they leave.
    shot = add((loud(sweep(noise(.36, 12), [(0, 1100), (.08, 1500), (.36, 520)], .9) * spin * decay(.36, .075, .008)), 1),
               (loud(band(noise(.36, 13), 150, 420) * decay(.36, .05, .006)), .5),
               (loud(steel(.36, 930, .045)), .1))
    fire = band(noise(.88, 14), 160, 1100) * (.5 + 4 * np.abs(band(noise(.88, 15), 0, 26))).clip(0, 1.5)
    ray = add((loud(dead(.88, (98, 104, 147, 156), [(0, .7), (.12, 1), (.88, 1.06)], [(1, .5, [(0, 420), (.15, 820), (.88, 700)]), (.8, .4, [(0, 1000), (.15, 1450), (.88, 1200)]), (.35, .5, [(0, 2300), (.88, 2700)])], 41, .45)) * decay(.88, .4, .008), .8),
              (loud(fire * decay(.88, .3, .004)), .7),
              (loud(band(noise(.2, 16), 300, 3000) * decay(.2, .02, .001)), .6),
              (osc(curve(.3, (0, 190), (.08, 80), (.3, 60)), shape="tri") * decay(.3, .06), .6),
              (loud(steel(.6, 1310, .1)), .1))
    blast = add((loud(whet(.2, [(0, 2700), (.07, 1500), (.2, 700)], 17) * decay(.2, .03, .001)), .9),
                (loud(whet(.2, [(0, 2100), (.07, 1200), (.2, 600)], 19) * decay(.2, .035, .001)), .8, .06),
                (osc(curve(.3, (0, 200), (.05, 105), (.3, 66)), shape="tri") * decay(.3, .04), .65),
                (loud(dead(.55, (110, 139), [(0, 1.2), (.55, .6)], [(1, .6, [(0, 820), (.55, 360)]), (.7, .5, [(0, 1500), (.55, 800)])], 47, 1.2) * decay(.55, .1, .02)), .7))
    throat = [(1, .55, [(0, 330), (.45, 640), (1.1, 860), (1.6, 360)]), (.9, .45, [(0, 850), (.5, 1150), (1.1, 1500), (1.6, 780)]), (.3, .4, [(0, 2100), (1, 2700), (1.6, 2000)])]
    cry = dead(1.65, (55, 65.5, 82, 98, 116), [(0, .7), (.4, 1), (.95, 1.22), (1.65, .55)], throat, 53, .6)
    torn = 1 - .45 * np.abs(band(noise(1.65, 54), 0, 14)) / .12  # It breaks as it goes.
    roar = space(add((drive(loud(cry * torn.clip(.25, 1)) * curve(1.65, (0, .25), (.4, 1), (1.1, .85), (1.65, 0)), 1.8), 1),
                     (osc(shaky(1.65, [(0, 58), (.5, 74), (1.65, 46)], 57, .06), shape="saw") * curve(1.65, (0, .3), (.4, 1), (1.65, 0)), .28),
                     (loud(bell(1.3, 98, .3)), .4),
                     (loud(whet(.9, [(0, 1200), (.9, 2900)], 59)) * curve(.9, (0, 0), (.6, 1), (.9, 0)), .3, .2)), .25, .2, 2600)
    last = dead(1.12, (62, 78, 93, 124), [(0, .9), (.8, 1.35), (1.12, 1.6)], [(1, .5, [(0, 480), (1.12, 950)]), (.8, .45, [(0, 1000), (1.12, 1800)])], 61, .5)
    flown = dead(1.5, (131, 147, 175, 196), [(0, 1.1), (1.5, .55)], [(1, .5, [(0, 900), (1.5, 400)]), (.7, .45, [(0, 1700), (1.5, 850)])], 67, 1.2)
    fall = add((loud(bell(1.1, 98, .3)), .4), (loud(bell(.6, 92.5, .25, 1)), .35, .55),
               (loud(last) * curve(1.12, (0, .3), (1.05, 1), (1.12, 0)), .5),
               (osc(curve(1.0, (0, 180), (.1, 78), (1.0, 40)), shape="tri") * decay(1.0, .16), 1, 1.1),
               (loud(drive(band(noise(.9, 71), 110, 2600) * decay(.9, .07, .001), 3)), .9, 1.1),
               (loud(flown) * decay(1.5, .42, .1), .65, 1.15),
               (loud(modes(.5, [(172, 1, .05), (311, .6, .04)])), .5, 1.42), (loud(steel(1.3, 610, .3)), .22, 1.42),
               (loud(bell(1.1, 65.4, .32, 2)), .4, 1.6),
               (loud(grains(1.5, lambda r: band(r.uniform(-1, 1, 900), 500, 2200) * decay(900 / RATE, .006, .001), np.linspace(0, 1, 16) ** 1.6, 73)), .3, 1.14))
    return {"tell": tell, "blow": blow, "wave": wave, "shot": shot, "ray": ray, "blast": blast, "roar": roar, "fall": fall}
