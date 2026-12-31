"""The Red Armoured General: a drawn katana, the war drum, lacquered plates, a shout through an iron mask."""
from math import cos, pi, sin

import numpy as np
from PIL import Image

from kit import RATE, TONES, Cell, add, band, curve, decay, drive, grains, modes, noise, osc, space, sweep, value_noise

RED = TONES["blade"]


def tones(text):
    return [tuple(int(c[i:i + 2], 16) for i in (0, 2, 4)) for c in text.split()]


INK = tones("120a12")[0]
STEEL = tones("1a2030 3c4a60 6e8098 a8b8c8 e8f0f4")
GOLD = tones("3c200e 80501a c08a2c ecc050 fff0a0")
LACQUER = tones("2a0a12 5e1220 98202a cc3c2c f06a44")
CLOTH = tones("260a16 4a1022 741a2e 9c2838 c04444")
WOOD = tones("1c1014 4a2a1e 744428")


def cell(w, h=None):
    """A Cell measured in pixels."""
    c = Cell(w, h)
    c.x, c.y = c.px + .5, c.py + .5
    return c


# Rows of the atlas. manners/Blade.cpp has the same places.

def cut(c, f):
    """A stroke that stays in the air: drawn, white hot, then it falls apart. It goes to the right."""
    u = (c.x - 48) / 47
    y = c.y - 8 - 2.6 * u * u + 1.3
    fat = (1.4, 2.1, 1.7, 1.3, 1.1, 1)[f] * np.clip(1 - np.abs(u) ** 2.4, 0, 1)
    shown = (np.abs(y) < fat) & (u < (.25, 1, 1, 1, 1, 1)[f])
    if f > 2:  # Splinters drift off the line.
        part = np.floor(c.x / 7)
        shown = (np.abs(y - (f - 2) * 1.1 * np.sin(part * 2.4)) < fat) & (value_noise(c.x * .42, c.x * 0, 6) > (.3, .45, .6)[f - 3])
    c.put(shown, RED[(4, 4, 3, 3, 2, 2)[f]])
    c.put(shown & (np.abs(y) < fat * .5), RED[(5, 5, 5, 4, 3, 2)[f]])
    c.outline(RED[0])


def planted(c, kind):
    """What earlier battles left in the ground: a sword, a snapped blade, the stump of a spear, arrows."""
    if kind == 0:
        c.shade(c.line([(13, 44), (10.5, 17)], 1.8), .95 - (c.x - 9 - (44 - c.y) * -.09) * .13, STEEL[1:5])
        c.put(c.line([(6, 16.5), (15, 15.5)], 1.6), GOLD[2])
        c.shade(c.line([(10.3, 14), (9, 3)], 1.8), np.where((c.py + c.px) % 4 < 2, .8, .2), CLOTH[0:4])
    elif kind == 1:
        c.shade(c.poly([(9, 45), (10, 19), (13, 24), (14.5, 16), (16, 45)]), 1.1 - (c.x - 9) * .15, STEEL[1:5])
        c.put(c.line([(12.6, 24), (12.4, 44)], .7), STEEL[1])
    elif kind == 2:
        c.shade(c.line([(9, 45), (15, 9)], 1.7), .8 - (c.x - 8 - (45 - c.y) * .16) * .2, WOOD[1:3] + [(156, 100, 56)])
        c.put(c.line([(14.2, 10), (12.6, 5)], .8) | c.line([(15.6, 10), (17, 3)], .8), WOOD[2])
        c.shade(c.poly([(13, 14), (22, 18), (19, 21), (22, 27), (12, 24)]), .7 - (c.x - 12) * .05, CLOTH[1:5])
    else:
        for x0, x1, top in ((8, 4, 14), (13, 14, 8), (17, 21, 18)):
            c.put(c.line([(x0, 45), (x1, top)], .9), WOOD[2])
            for k in range(9):  # Grey feathers, barred, slanting to the nock.
                y, mid = top + 1 + k, x1 + (x0 - x1) * (k + 1) / 31
                far = min(3.2, .8 + k * .8, (9.5 - k) * 1.6)
                c.put((c.py == int(y)) & (np.abs(c.x - mid) < far) & (np.abs(c.x - mid) > .6), CLOTH[2] if k in (3, 6) else STEEL[3 - k % 2])
    c.outline(INK)
    ground = 42 + 1.2 * np.sin(c.x * .9)
    c.rgba[c.y > ground] = 0
    earth = (np.hypot((c.x - 12) / 11, (c.y - 43) / 3.2) < 1 + .15 * np.sin(c.x * 1.7)) & (c.y > ground - 1)
    c.put(earth, (28, 16, 22))
    c.put(earth & (c.y < ground + .6), (72, 46, 50))


def banner(c, f):
    """His standard on its pole, torn by arrows, with the golden sun."""
    c.shade(c.line([(7, 78), (7, 2)], 1.6), .9 - (c.x - 5) * .25, WOOD[0:3])
    c.put(c.line([(6, 4), (39, 5)], 1), WOOD[2])
    c.put(np.hypot(c.x - 7, c.y - 2.6) < 2.6, GOLD[3])
    wave = 1.7 * np.sin(c.y * .16 - f * pi / 2) * np.clip((c.y - 6) / 24, 0, 1)
    x, end = c.x - wave, 57 + 6 * np.sin(c.x * .55 + 1) + 5 * np.sin(c.x * 1.35)
    cloth = (x > 10) & (x < 38) & (c.y > 6) & (c.y < end)
    fold = .56 + .24 * np.sin(c.y * .16 - f * pi / 2 + x * .11) - (x - 10) * .007
    c.shade(cloth, fold, CLOTH[1:5])
    c.shade(cloth & (np.hypot(x - 24, c.y - 23) < 8), fold + .2, GOLD[1:4])
    for hx, hy, r in ((16, 40, 2.8), (31, 34, 2.2), (28, 47, 3.4)):
        c.rgba[np.hypot((x - hx) * 1.2, c.y - hy) < r + .8 * np.sin(c.y * 2)] = 0
    c.outline(INK)


def rag(c, f):
    """A strip torn off the banner."""
    y = c.y - 12 - 3.4 * np.sin(c.x * .36 - f * pi / 2)
    wide = 4.6 - .12 * c.x + 1.2 * np.sin(c.x * 1.4)
    c.shade((np.abs(y) < wide) & (c.x > 2) & (c.x < 21 + np.sin(c.y * 2)), .55 + .4 * np.cos(c.x * .36 - f * pi / 2) - y * .04, CLOTH[1:5])
    c.outline(INK)


def plate(c, f):
    """Lamellae of his armour, still laced, tumbling."""
    turn, flat = .3 + f * .8, (1, .75, .42, .8)[f]
    u, v = (c.x - 10) * cos(turn) + (c.y - 10) * sin(turn), (-(c.x - 10) * sin(turn) + (c.y - 10) * cos(turn)) / flat
    body = (np.abs(u) < 7.5) & (np.abs(v) < 5.4)
    c.shade(body, .8 - (v % 3.7) * .2 - u * .02, LACQUER[1:5])
    c.put(body & (np.abs(u % 5 - 2.5) < .7) & (v % 3.7 < 1.5), GOLD[2])
    c.outline(INK)


def helm(c, f=0):
    """His helmet with the iron mask still in it."""
    for s in (-1, 1):
        horn = [(28 + s * 6, 17), (28 + s * 17, 15), (28 + s * 22, 8), (28 + s * 20, 1)]
        c.shade(c.line(horn, 3, .9), .95 - c.y * .035 - (c.x - 28) * .006, GOLD[1:5])
    for k in range(3):  # The neck guard, one band under the other.
        y = 24 + k * 5
        c.shade((np.abs(c.y - y) < 2.6) & (np.abs(c.x - 28) < 14 + k * 2.6 + (c.y - y) * .4), .8 - (c.y - y + 2.6) * .15 - (c.x - 14) * .008, LACQUER[1:5])
    c.shade((np.hypot((c.x - 28) / 14, (c.y - 21) / 12.5) < 1) & (c.y < 22.5), .95 - np.hypot(c.x - 23, c.y - 12) * .05, LACQUER[1:5])
    for x in (19, 24, 32, 37):
        c.put((np.abs(c.x - x - (c.y - 9) * (x - 28) * .02) < .6) & (c.y > 11) & (c.y < 19), LACQUER[1])
    c.shade((c.y > 20) & (c.y < 24) & (np.abs(c.x - 28) < 14.5), .8 - (c.x - 14) * .02, GOLD[1:4])
    c.shade(np.hypot(c.x - 28, c.y - 16) < 4.2, .95 - np.hypot(c.x - 27, c.y - 14.5) * .13, GOLD[1:5])
    face = (np.abs(c.x - 28) < 9.6 - np.clip(c.y - 33, 0, 9) * .7) & (c.y > 24) & (c.y < 41)
    c.shade(face, .75 - (c.x - 19) * .03 - (c.y - 24) * .015, STEEL[0:4])
    for s in (-1, 1):
        c.put(c.poly([(28 + s * 2, 29.5), (28 + s * 8, 26.5), (28 + s * 7.6, 30.5), (28 + s * 3, 31)]), INK)
        c.put(c.line([(28 + s * 4, 38), (28 + s * 5, 33.5)], 1, .5), (236, 224, 200))
    c.put((np.abs(c.x - 28) < 5.6) & (np.abs(c.y - 36.5) < 1.7), RED[1])
    c.put((np.abs(c.x - 28) < 5) & (np.abs(c.y - 36) < .8) & (c.px % 2 == 0), (236, 224, 200))
    c.outline(INK)


def katana(c, f=0):
    """His own sword, upright in the ground."""
    bow = 15 + 2.4 * ((c.y - 24) / 62) ** 2 - 1.2
    blade = (np.abs(c.x - bow) < 2.6) & (c.y > 25) & (c.y < 88)
    c.shade(blade, .95 - (c.x - bow + 2.6) * .15 + .14 * (value_noise(c.y * .3, c.y * 0, 3) - .5), STEEL[1:5])
    c.put(blade & (np.abs(c.x - bow - .4 - .6 * np.sin(c.y * .7)) < .6), STEEL[4])
    c.shade(np.hypot((c.x - 14) / 8, (c.y - 24) / 2.6) < 1, .9 - (c.x - 6) * .045, GOLD[1:5])
    c.shade((np.abs(c.x - 14) < 2.5) & (c.y > 2) & (c.y < 22), np.where((c.py + np.abs(c.px - 13)) % 5 < 2, .15, .8), CLOTH[0:5])
    c.shade((np.abs(c.x - 14) < 2.9) & (c.y < 4), .7, GOLD[1:4])
    for k in range(2):
        c.put(c.line([(15, 22), (21 + 2 * k, 28 + k * 2), (20 + 3 * k, 37 + 3 * k)], 1), CLOTH[3 + k])
    c.outline(INK)


def dust(c, f):
    k = (f + .5) / 5
    lump = value_noise(c.x * .16 + f * .4, c.y * .16 + f * .5, 21)
    d = np.hypot((c.x - 16) / (8 + 7 * k), (c.y - 20 + 6 * k) / (6 + 6 * k))
    c.shade((d < .72 + .5 * lump) & (lump > .12 + .52 * max(0, k - .3)), .95 - d * .45 - (c.y - 10) * .02, tones("2c1a22 4a2c32 6e4442 8c5e52"))


def crack(c, f=0):
    """The ground splits to the right."""
    fat = 3.4 * np.clip((62 - c.x) / 62, 0, 1)
    y = c.y - 16 - 5 * (value_noise(c.x * .13, c.x * 0, 14) - .5) - 3 * (value_noise(c.x * .4, c.x * 0, 5) - .5)
    c.put((np.abs(y) < fat) & (c.x > 1), RED[0])
    c.put((np.abs(y) < fat * .4) & (c.x > 1) & (c.x < 40), RED[1])
    for x, s in ((14, -1), (24, 1), (36, -1), (44, 1)):
        c.put(c.line([(x, 16), (x + 6, 16 + s * 5), (x + 13, 16 + s * 9)], 1.2, .5), RED[0])


def oni(c, f=0):
    """The demon on his mask, only light: it roars over him when he breaks."""
    x, y = (c.x - 40) / 40, (c.y - 40) / 40
    ax = np.abs(x)
    out = np.zeros(x.shape)
    head = (ax < .62 - .22 * np.clip(y - .1, 0, 1) - .3 * np.clip(-y - .25, 0, 1)) & (y > -.52) & (y < .9)
    grain = value_noise(c.x * .3, c.y * .1, 12)
    out[head] = (.2 + .3 * grain)[head]
    out[c.line([(26, 22), (15, 14), (12, 2)], 4, .8) | c.line([(54, 22), (65, 14), (68, 2)], 4, .8)] = .62
    brow = np.abs(y + .27 - .42 * (ax - .12) * -1) < .075
    out[brow & (ax > .06) & (ax < .56)] = .85
    out[(np.abs(y + .1 + .3 * (ax - .3)) < .085) & (ax > .13) & (ax < .46)] = 1
    out[(np.abs(ax - .1 - .5 * np.clip(y - .05, 0, 1)) < .05) & (y > -.02) & (y < .3)] = .7
    mouth = (ax < .42) & (np.abs(y - .5) < .24 * np.sqrt(np.clip(1 - (ax / .44) ** 2, 0, 1)))
    out[mouth] = 0
    lips = (ax < .5) & (np.abs(y - .5) < .33 * np.sqrt(np.clip(1 - (ax / .52) ** 2, 0, 1))) & ~mouth
    out[lips] = .75
    teeth = mouth & ((np.abs(y - .5) > .13) & (c.px % 5 > 0)) | (mouth & (np.abs(ax - .27) < .05) & (y > .38))
    out[teeth] = 1
    out[(y > .82 - .5 * ax) & (grain < .42) & (out < .6)] = 0  # It frays into smoke below.
    level = (out * 5).astype(int)
    for k in range(1, 6):
        c.put(level == k, RED[(1, 1, 2, 2, 3, 4)[k]], (0, 90, 120, 160, 185, 215)[k])


def shine(c, f=0):
    r = np.hypot(c.x - 32, c.y - 32) / 32
    c.rgba[...] = (*RED[2], 0)
    c.rgba[..., 3] = (np.clip(1 - r, 0, 1) ** 1.5 * 14).astype(int) * 9


def atlas():
    out = Image.new("RGBA", (416, 272))

    def row(draw, x, y, w, h, frames=1):
        for f in range(frames):
            c = cell(w, h)
            draw(c, f)
            out.paste(Image.fromarray(c.rgba), (x + w * f, y))

    row(cut, 0, 0, 96, 16, 4)
    row(lambda c, f: cut(c, f + 4), 0, 16, 96, 16, 2)
    row(planted, 0, 32, 24, 48, 4)
    row(rag, 96, 32, 24, 24, 4)
    row(plate, 96, 56, 20, 20, 4)
    row(helm, 192, 32, 56, 44)
    row(dust, 248, 32, 32, 32, 5)
    row(crack, 192, 80, 64, 32)
    row(banner, 0, 112, 44, 80, 4)
    row(katana, 176, 112, 28, 92)
    row(oni, 208, 112, 80, 80)
    row(shine, 288, 112, 64, 64)
    return out


# --- Voices ---

def loud(x):
    return x / np.abs(x).max()


def drum(seconds, hz, half, seed=1):
    """The great war drum: a slack skin that drops in pitch, its odd overtones, and the stick on it."""
    x = decay(seconds, half)
    skin = sum(a * osc(hz * k * curve(seconds, (0, 1.7), (.03, 1.12), (seconds, .94)), shape=s) * .5 ** (np.arange(len(x)) / RATE / (half * h))
               for k, a, h, s in ((1, 1, 1, "tri"), (1.59, .6, .6, "sine"), (2.14, .45, .45, "sine"), (2.92, .3, .3, "sine")))
    stick = loud(band(noise(seconds, seed), 260, 2600) * decay(seconds, .011, .001))
    return loud(skin * np.minimum(1, np.arange(len(x)) / RATE / .002)) + .55 * stick


def blade(seconds, hz, half):
    """A katana rings: thin, long, with a slow beat."""
    return loud(modes(seconds, [(hz * k, a, half * h) for k, a, h in ((1, .7, 1), (1.004, .6, .95), (1.72, .5, .8), (2.41, .5, .6), (3.3, .25, .4), (4.4, .1, .25))]))


def scrape(seconds, path, seed):
    """Steel leaves the scabbard."""
    grit = .5 + 4 * np.abs(band(noise(seconds, seed + 1), 0, 60))
    return loud(sweep(noise(seconds, seed), path, .5) * grit.clip(0, 1.6))


def clatter(seconds, times, seed):
    """Lacquered plates knock on each other: dry, wooden, a little iron."""
    def knock(r):
        hz = r.uniform(420, 1500)
        return r.uniform(.35, 1) * (modes(.09, [(hz, 1, .009), (hz * 1.53, .7, .007), (hz * 2.7, .3, .004)], .0006) + .4 * band(r.uniform(-1, 1, int(.09 * RATE)), 700, 3000) * decay(.09, .004, .0005))
    return loud(grains(seconds, knock, times, seed))


def shout(seconds, pitch, vowels, seed, breath=.35):
    """A man behind an iron mask. The throat rasps, and the mask answers with its own three tones."""
    shake = band(noise(seconds, seed), 0, 18)
    f = curve(seconds, *pitch) * (1 + .05 * shake / np.abs(shake).max())
    rasp = 1 - .5 * (np.sin(2 * pi * np.cumsum(f) / RATE / 2) > .2) * curve(seconds, (0, .3), (seconds * .4, 1), (seconds, .6))
    source = osc(f, shape="saw") * rasp + .6 * osc(f * 1.007, shape="saw") + breath * band(noise(seconds, seed + 2), 300, 5000)
    voice = loud(sum(gain * sweep(source, path, wide) for gain, wide, path in vowels) + .16 * band(source, 70, 260))
    mask = sum(sweep(voice, [(0, hz)], .12) for hz in (640, 1130, 1870))
    return loud(drive(voice + .5 * loud(mask), 2.2))


def sounds():
    """Every layer is brought to the same height first, so the numbers in add() are its share."""
    tell = add((drum(.4, 88, .07), .8), (drum(.3, 104, .045, 2), .45, .2), (drum(.3, 104, .045, 3), .55, .34), (drum(.3, 104, .045, 4), .7, .45),
               (scrape(.62, [(0, 800), (.4, 1800), (.62, 3000)], 5) * curve(.62, (0, .15), (.45, 1), (.62, 0)), .75, .03),
               (blade(.34, 1240, .12), .3, .54))
    blow = add((loud(sweep(noise(.22, 6), [(0, 3000), (.07, 1500), (.22, 420)], .9) * decay(.22, .045, .002)), 1),
               (drum(.5, 92, .06, 7), .85),
               (blade(.7, 1080, .1), .4, .012),
               (clatter(.5, (.02, .05, .07, .11, .13, .19, .26), 8), .4))
    roll = np.concatenate([np.arange(.1, .8, .085), np.arange(.14, .8, .13)])
    wave = add((drum(1, 64, .15, 9), 1), (drum(.8, 73, .1, 10), .6, .16),
               (loud(band(noise(1, 11), 160, 1100) * (.4 + 3 * np.abs(band(noise(1, 12), 0, 20)))) * curve(1, (0, .6), (.2, 1), (1, 0)), .8),
               (clatter(1, roll, 13) * curve(1, (0, .8), (.4, 1), (1, .1)), .75))
    shot = add((loud(sweep(noise(.3, 14), [(0, 900), (.05, 1900), (.3, 520)], .8) * decay(.3, .05, .009)), 1),
               (loud(band(noise(.3, 15), 160, 480) * decay(.3, .035, .005)), .5),
               (blade(.3, 860, .035), .16))
    hum = osc(curve(.88, (0, 74), (.1, 110), (.88, 104)), shape="saw") + osc(curve(.88, (0, 75), (.1, 111.4), (.88, 105.6)), shape="saw")
    ray = add((scrape(.3, [(0, 1000), (.16, 2700), (.3, 2200)], 16) * decay(.3, .07, .004), .9),
              (loud(sweep(hum, [(0, 300), (.12, 1300), (.88, 480)], 1.5)) * decay(.88, .24, .01), .8),
              (blade(.88, 930, .22), .35, .05),
              (drum(.4, 96, .06, 17), .6),
              (loud(band(noise(.88, 18), 400, 2200) * (np.abs(band(noise(.88, 19), 0, 45)) * 5) ** 2) * decay(.88, .3, .01), .4))
    blast = add((loud(sweep(noise(.2, 20), [(0, 2400), (.05, 1400), (.2, 600)], 1) * decay(.2, .024, .001)), 1),
                (drum(.34, 118, .04, 21), .75), (blade(.4, 1420, .05), .22, .02), (clatter(.34, (.05, .09, .16), 22), .3))
    cry = shout(1.5, [(0, 96), (.22, 122), (.5, 205), (.95, 188), (1.5, 104)],
                [(1, .5, [(0, 360), (.35, 460), (.55, 780), (1.0, 760), (1.5, 420)]), (.8, .42, [(0, 780), (.35, 900), (.55, 1260), (1.0, 1180), (1.5, 820)]), (.32, .35, [(0, 2300), (.6, 2650), (1.5, 2250)])], 23)
    roar = space(add((cry * curve(1.5, (0, .35), (.12, .6), (.5, 1), (.95, .9), (1.5, 0)), 1), (drum(.7, 66, .14, 24), .8), (drum(.7, 66, .14, 25), .75, .5),
                     (clatter(1.4, np.concatenate([np.linspace(.03, .3, 7), np.linspace(.52, 1.0, 11)]), 26), .22), (blade(.9, 1080, .16), .12, .5)), .3, .16, 2400)
    gasp = shout(.9, [(0, 168), (.14, 190), (.5, 120), (.9, 78)], [(1, .5, [(0, 760), (.4, 620), (.9, 340)]), (.7, .45, [(0, 1250), (.9, 760)]), (.25, .35, [(0, 2500), (.9, 2100)])], 27, .6)
    heap = np.concatenate([np.linspace(1.11, 1.35, 12), 1.36 + np.linspace(0, 1, 12) ** 1.7 * .55])
    fall = add((gasp * curve(.9, (0, 1), (.4, .7), (.9, 0)), .55), (drum(.5, 88, .07, 28), .4), (drum(.5, 84, .07, 29), .35, .42), (drum(.5, 80, .07, 30), .3, .84),
               (clatter(1.0, (.05, .1, .3, .36, .62, .7, .74, .95), 31), .28),
               (drum(1.1, 64, .17, 32), 1.2, 1.1), (loud(drive(band(noise(.7, 33), 120, 2200) * decay(.7, .06, .001), 3)), .7, 1.1),
               (clatter(2.1, heap, 34), .8),
               (blade(.95, 760, .2), .34, 1.42), (loud(band(noise(.1, 35), 200, 1800) * decay(.1, .012, .001)), .5, 1.42),
               (drum(.55, 66, .1, 36), .5, 1.8))
    return {"tell": tell, "blow": blow, "wave": wave, "shot": shot, "ray": ray, "blast": blast, "roar": roar, "fall": fall}
