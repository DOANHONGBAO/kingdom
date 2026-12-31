"""The forms six adventurers take while their special item burns, in the Dawn Knight's style.

Fox spirit, dark lord, shadow fiend, storm titan, blood bat lord and war machine. draw_heroes.py writes them.
"""
from math import cos, pi, sin

from draw_style_sample import Figure, PALETTE
from redraw_heroes import diamond, lit, sword

PALETTE.update({
    "foxfur": ("6f8bb8", "cfdfec", "f4fafc", "ffffff"),
    "foxsilk": ("1d2f5c", "2f5794", "4f8cc4", "93d0ea"),
    "voidcloth": ("1d1533", "392a5c", "5d458a", "9a7cc4"),
    "voidwing": ("241536", "4d2a66", "7a4596", "b981cf"),
    "nightfur": ("15142a", "2a2a4a", "474a75", "7f86b4"),
    "bonehorn": ("5a4a52", "a8937f", "dcc9a4", "fff3d2"),
    "titanstone": ("2a3348", "56657c", "8a9bab", "cfdce0"),
    "bloodcloth": ("3a1328", "7c1f36", "b53a48", "ee7f74"),
    "batfur": ("2a2030", "54414f", "836a72", "bda39c"),
    "mechred": ("4d1a30", "a02e3a", "d9544a", "ff9f77"),
    "mechwhite": ("4b5570", "9aa7bb", "dde4e8", "ffffff"),
})

SHAPE_KEYS = ("0x", "2x", "3x", "4x", "5x", "6x")


def plume(points, wide, steps=8):
    """Outline of a tail that swells in the middle and ends in a point."""
    (x0, y0), (x1, y1), (x2, y2) = points
    left, right = [], []
    for i in range(steps + 1):
        t = i / steps
        u = 1 - t
        x, y = u*u*x0 + 2*u*t*x1 + t*t*x2, u*u*y0 + 2*u*t*y1 + t*t*y2
        dx, dy = u*(x1-x0) + t*(x2-x1), u*(y1-y0) + t*(y2-y1)
        n = max(1e-6, (dx*dx + dy*dy)**.5)
        r = wide * (.35 + 1.5*t) * (1 - t**4) if t < 1 else 0
        left.append((x - dy/n*r, y + dx/n*r))
        right.append((x + dy/n*r, y - dx/n*r))
    return left + right[::-1]


def tail(c, points, wide, fur, tip):
    c.shape(plume(points, wide), fur)
    (x0, y0), (x1, y1), (x2, y2) = points
    def at(t):
        u = 1 - t
        return u*u*x0 + 2*u*t*x1 + t*t*x2, u*u*y0 + 2*u*t*y1 + t*t*y2
    c.shape(plume((at(.66), at(.84), at(1)), wide*.72), tip, 1)


def wing(c, side, root, reach, top, skin, vein, flap):
    """A bat wing: three fingers with a scalloped edge."""
    x, y = root
    def at(a, b):
        return x + side*a*reach, y - b*top - flap*a
    joint = at(.42, 1)
    tips = [at(1, .72), at(.95, .1), at(.62, -.32)]
    c.shape([(x, y), joint, tips[0], at(.8, .32), tips[1], at(.64, .02), tips[2], at(.34, -.12), (x, y+14)], skin)
    for tip in tips:
        c.seam(vein, joint, (tip[0] - side*1.6, tip[1]), 1.1)
    c.seam(vein, (x, y), joint, 1.8)
    c.shape([(joint[0]-2, joint[1]+3), (joint[0]+side*2, joint[1]-8), (joint[0]+3, joint[1]+3)], "bonehorn", 1)


def flame(c, x, y, size, outer, inner, phase):
    k = 1.5*sin(phase)
    c.mark(outer, (x-size*.6, y), (x-size*.75, y-size*.7), (x-size*.2+k, y-size*2), (x+size*.2, y-size*1.1),
           (x+size*.55+k, y-size*1.4), (x+size*.7, y-size*.3), (x+size*.3, y+size*.5), (x-size*.3, y+size*.5))
    c.mark(inner, (x-size*.3, y), (x-size*.2+k*.5, y-size), (x+size*.3, y-size*.3), (x+size*.15, y+size*.2))


def legs(c, walk, material, claw=None):
    for x, k in ((27, walk), (47, -walk)):
        c.shape([(x+2, 64), (x+16, 64), (x+15+k, 77), (x+20+k, 84), (x+17+k, 88), (x+k, 88), (x-1+k, 80)], material)
        if claw:
            for i in range(3):
                c.mark(claw, (x+7+4*i+k, 85), (x+11+4*i+k, 86), (x+11.5+4*i+k, 90))


def fox(c, p, walk, hit, sway):
    glow = "a8f4ff"
    for i, (mx, my, ex, ey) in enumerate(((0, 88, -4, 62), (2, 74, 0, 38), (12, 60, 7, 17), (24, 50, 25, 3))):
        k = sway*(.5 + .4*i) + 2*sin(p.phase + i)
        tail(c, ((32, 70), (mx + 5, my), (ex + 8 + k*.6, ey + 3)), 7.4, "foxfur", "foxsilk")
    legs(c, walk, "foxsilk")
    c.shape([(27, 44), (44, 40), (64, 46), (66, 60), (60, 78), (47, 73), (33, 81), (21-sway*.5, 78), (24, 60)], "foxsilk")
    c.shape([(33, 46), (50, 45), (60, 54), (54, 62), (42, 66), (32, 60)], "foxfur")
    c.seam("dfaf63", (29, 66), (60, 65), 2)
    diamond(c, 45, 65, "sungold", glow, 4)
    # The mask: a white fox with a long muzzle.
    c.shape([(23, 30), (17, 1), (32, 13), (43, 13), (56, 0), (56, 21), (60, 31), (72, 39), (71, 43), (58, 47), (43, 50), (29, 43)], "foxfur")
    for a, b, d in (((20, 7), (29, 16), (24, 24)), ((54, 5), (53, 18), (46, 15))):
        c.mark("2f5794", a, b, d)
    c.mark("b53a48", (37, 15), (42, 15), (43, 23), (41, 28), (38, 23))
    for a, b in (((26, 37), (34, 40)), ((28, 42), (35, 43))):
        c.seam("b53a48", a, b, 1.1)
    c.mark("17203c", (28, 27), (38, 32), (41, 37), (33, 36))
    c.mark("17203c", (57, 26), (49, 32), (47, 37), (54, 35))
    c.mark("4fb4e8", (31, 30), (38, 34), (38, 36), (33, 34))
    c.mark("4fb4e8", (55, 29), (50, 34), (50, 36), (54, 33))
    c.mark("17203c", (67, 37), (73, 39), (70, 43))
    c.seam("17203c", (54, 44), (66, 43), .9)
    # A bow of blue fire.
    y, a = 52 - 3*hit, 68 - 11*hit
    c.shape([(66, y-31), (78, y-26), (88, y-14), (91, y), (87, y+13), (78, y+25), (66, y+31), (76, y+17), (81, y), (76, y-17)], "foxsilk", 1)
    lit(c, (79, y-22), (87, y-7), glow)
    lit(c, (87, y+7), (79, y+21), glow)
    c.seam("e8fbff", (67, y-29), (a, y), .9)
    c.seam("e8fbff", (a, y), (67, y+29), .9)
    c.shape([(58, y-3), (67, y-4), (69, y+4), (59, y+4)], "foxfur", 1)
    lit(c, (a, y), (90, y), "e8fbff")
    flame(c, 91, y+1, 5 + 2*hit, "4fb4e8", "ffffff", p.phase)
    for i, (x, v) in enumerate(((10, 12), (81, 13))):
        flame(c, x, v + 2*sin(p.phase + 2*i), 4, "4fb4e8", "e8fbff", p.phase + i)


def dark_lord(c, p, walk, hit, sway):
    glow = "ff7af0"
    for side in (-1, 1):
        wing(c, side, (46 + side*12, 48), 36, 36, "voidwing", "b981cf", 5*p.flap)
    c.shape([(27, 46), (46, 40), (63, 46), (67, 64), (72, 84), (62-walk*.4, 90), (54, 84), (46, 91), (37, 85), (27+walk*.4, 91), (17-sway, 86), (24, 66)], "voidcloth")
    c.mark("1d1533", (44, 62), (51, 62), (54, 82), (46, 88), (40, 82))
    for a, b in (((35, 62), (28, 85)), ((58, 62), (65, 83))):
        c.seam("dfaf63", a, b, 1.4)
    c.shape([(33, 48), (48, 52), (62, 47), (58, 61), (48, 67), (37, 61)], "silver")
    diamond(c, 48, 58, "sungold", glow, 6)
    for side in (-1, 1):  # Horned shoulders.
        x = 47 + side*17
        c.shape([(x-side*8, 45), (x+side*2, 39), (x+side*13, 32), (x+side*9, 45), (x+side*8, 54), (x-side*3, 56)], "sungold")
    # A crowned skull under great horns.
    for side in (-1, 1):
        x = 48 + side*12
        c.shape([(x-side*3, 22), (x+side*7, 21), (x+side*13, 12), (x+side*9, -3), (x+side*20, 9), (x+side*17, 23), (x+side*7, 31), (x-side*2, 31)], "bonehorn")
    c.shape([(32, 26), (36, 14), (48, 9), (60, 14), (65, 26), (64, 38), (57, 49), (43, 50), (34, 40)], "voidcloth")
    c.shape([(37, 27), (48, 23), (62, 26), (62, 36), (57, 41), (55, 48), (44, 48), (42, 41), (37, 36)], "bonehorn")
    c.mark("1a0d28", (40, 31), (49, 33), (48, 38), (42, 38))
    c.mark("1a0d28", (61, 30), (53, 33), (54, 38), (60, 37))
    lit(c, (44, 35), (46, 35), glow)
    lit(c, (56, 35), (58, 34), glow)
    c.seam("1a0d28", (46, 44), (55, 44), 1)
    c.shape([(35, 25), (34, 10), (41, 17), (48, 4), (55, 17), (63, 9), (62, 25), (48, 21)], "sungold", 1)
    diamond(c, 48, 17, "sungold", glow, 4)
    # A staff that holds a black sun.
    y = 24 - 6*hit
    c.seam("1a1226", (75, 87), (80, y+8), 4)
    c.seam("a8937f", (75, 86), (80, y+8), 1.8)
    c.shape([(63, 53), (75, 54), (80, 61), (72, 65), (62, 62)], "sungold", 1)
    c.shape([(74, y+12), (69, y), (72, y-14), (76, y-3), (85, y-3), (91, y-14), (92, y+1), (86, y+12)], "bonehorn", 1)
    r = 7 + 3*hit
    c.mark(glow, *((80.5 + (r+1.8)*cos(i*pi/6), y - 4 + (r+1.8)*1.2*sin(i*pi/6)) for i in range(12)))
    c.mark("1a0d28", *((80.5 + r*.8*cos(i*pi/6), y - 4 + r*.96*sin(i*pi/6)) for i in range(12)))
    c.mark("ffe0ff", (77, y-7), (80, y-9), (80, y-6))


def fiend(c, p, walk, hit, sway):
    glow = "ff6ee0"
    for i, (x, y) in enumerate(((3, 56), (0, 36), (9, 17), (27, 7))):  # Tongues of shadow stream behind.
        k = 3*sin(p.phase + i*1.3) + sway
        tail(c, ((40, 62), (20 + 3*i, 66 - 12*i), (x + 3 + k, y)), 5.6, "nightfur", "voidwing")
    legs(c, walk, "nightfur", "dcc9a4")
    c.shape([(24, 46), (44, 39), (66, 45), (71, 58), (60, 73), (50, 68), (45, 78), (37, 69), (27, 77), (21, 62)], "nightfur")
    c.shape([(34, 49), (48, 46), (60, 52), (54, 62), (43, 66), (34, 59)], "voidcloth")
    for y in (52, 57, 62):
        c.seam("b981cf", (39, y), (55, y-1.5), 1)
    # Horned demon mask with a burning grin.
    for side in (-1, 1):
        x = 48 + side*12
        c.shape([(x-side*4, 21), (x+side*5, 19), (x+side*10, 9), (x+side*5, -4), (x+side*17, 6), (x+side*15, 21), (x+side*5, 30)], "voidwing")
    c.shape([(43, 15), (47, -3), (53, 14)], "voidwing", 1)
    c.shape([(28, 27), (34, 14), (48, 10), (62, 14), (69, 27), (66, 40), (57, 50), (42, 50), (31, 41)], "nightfur")
    c.mark("0e0b1c", (35, 26), (50, 29), (65, 25), (64, 39), (56, 47), (43, 47), (35, 39))
    c.mark(glow, (37, 26), (48, 32), (46, 35), (39, 32))
    c.mark(glow, (64, 25), (54, 32), (56, 35), (62, 31))
    c.mark("fff0ff", (43, 31), (47, 32), (45, 34))
    c.mark("fff0ff", (59, 30), (55, 32), (57, 34))
    c.mark(glow, (38, 38), (45, 41), (56, 41), (63, 37), (57, 46), (44, 46))
    for x in (42, 47, 52, 57):
        c.mark("0e0b1c", (x, 40), (x+2, 40), (x+1, 44.5))
    for side in (-1, 1):
        x = 47 + side*20
        c.shape([(x-side*7, 44), (x+side*3, 36), (x+side*12, 40), (x+side*9, 51), (x, 57), (x-side*7, 54)], "voidwing")
        c.shape([(x+side*2, 41), (x+side*8, 26), (x+side*8, 41)], "bonehorn", 1)
    # Two crooked scimitars.
    sword(c, (74, 59), -.95 + hit*1.35, "voidwing", "sungold", glow, 28)
    sword(c, (23, 66), 2.55 - hit*1.1, "voidwing", "sungold", glow, 24)


def titan(c, p, walk, hit, sway):
    glow = "9cf0ff"
    legs(c, walk, "titanstone")
    lit(c, (33+walk*.5, 72), (37+walk, 80), glow)
    lit(c, (56-walk*.5, 71), (58-walk, 80), glow)
    c.shape([(22, 45), (44, 37), (68, 43), (73, 58), (62, 73), (46, 77), (30, 73), (19, 60)], "titanstone")
    c.mark("1a2438", (38, 52), (47, 47), (57, 52), (55, 63), (47, 68), (39, 63))
    c.mark(glow, (41, 54), (47, 50), (54, 54), (52, 61), (47, 65), (42, 61))
    c.mark("ffffff", (45, 55), (50, 55), (48, 61))
    c.shape([(27, 68), (65, 67), (64, 74), (47, 80), (29, 75)], "sungold", 1)
    for side, x in ((-1, 20), (1, 73)):  # Boulders for shoulders, with split rock on top.
        c.shape([(x-side*11, 40), (x-side*3, 31), (x+side*8, 32), (x+side*14, 42), (x+side*12, 56), (x+side*1, 60), (x-side*10, 53)], "titanstone")
        for dx, h in ((-2, 18), (5, 22), (11, 24)):
            c.shape([(x+side*(dx-3.5), 35), (x+side*(dx+3), h), (x+side*(dx+3.5), 36)], "titanstone", 1)
        lit(c, (x-side*6, 46), (x+side*1, 42), glow)
        lit(c, (x+side*1, 42), (x+side*5, 50), glow)
    # A helm of rock with horns of lightning.
    for side in (-1, 1):
        x = 47 + side*14
        lit(c, (x, 22), (x+side*9, 17), glow, 3)
        lit(c, (x+side*9, 17), (x+side*6, 9), glow, 2.5)
        lit(c, (x+side*6, 9), (x+side*14, 0+2*sin(p.phase+side)), glow, 1.6)
    c.shape([(31, 25), (36, 12), (47, 8), (59, 12), (66, 25), (65, 38), (58, 48), (40, 49), (32, 39)], "titanstone")
    c.shape([(43, 14), (47, 3), (53, 14), (52, 30), (48, 35), (44, 30)], "sungold", 1)
    c.mark("121a2b", (34, 28), (44, 31), (52, 31), (64, 27), (63, 34), (53, 37), (44, 37), (35, 34))
    lit(c, (38, 32), (43, 34), glow, 1.6)
    lit(c, (54, 34), (61, 31), glow, 1.6)
    c.shape([(34, 40), (47, 38), (64, 39), (58, 52), (48, 58), (38, 53)], "dawnsteel", 1)
    for x in (42, 48, 54):
        c.seam("394261", (x, 42), (x, 52), 1)
    # The mountain hammer.
    y = 28 + 18*hit
    c.seam("1a1f2c", (66, 76), (82, y+4), 5)
    c.seam("bc925c", (66, 75), (82, y+4), 2.4)
    c.shape([(59, 62), (72, 57), (79, 63), (76, 72), (64, 74)], "titanstone")
    c.shape([(66, y-16), (90, y-17), (99, y-8), (98, y+5), (90, y+10), (67, y+9), (62, y-3)], "titanstone")
    c.shape([(70, y-18), (76, y-18), (76, y+11), (70, y+11)], "sungold", 1)
    c.shape([(88, y-19), (94, y-16), (94, y+10), (88, y+11)], "sungold", 1)
    lit(c, (84, y-12), (79, y-4), glow)
    lit(c, (79, y-4), (86, y-3), glow)
    lit(c, (86, y-3), (81, y+5), glow)


def bat_lord(c, p, walk, hit, sway):
    glow = "ff5a64"
    # The blood moon hangs behind the wings.
    def disc(x, y, r):
        return [(x + r*cos(i*pi/10), y + r*1.2*sin(i*pi/10)) for i in range(20)]
    c.shape(disc(47, 24, 24), "bloodcloth", 1)
    c.mark("d9544a", *disc(47, 23, 21))
    c.mark("b53a48", *disc(36, 16, 4))
    c.mark("b53a48", *disc(60, 9, 3))
    for side in (-1, 1):
        wing(c, side, (47 + side*11, 50), 38, 34, "bloodcloth", "ee7f74", 6*p.flap)
    legs(c, walk, "batfur", "dcc9a4")
    c.shape([(26, 47), (46, 41), (65, 46), (68, 60), (62, 76), (52, 71), (46, 82), (39, 72), (29, 79), (23-sway*.4, 64)], "nightfur")
    c.shape([(35, 48), (47, 52), (60, 47), (56, 60), (47, 67), (38, 60)], "bloodcloth")
    diamond(c, 47, 56, "sungold", glow, 5)
    c.shape([(27, 50), (20, 38), (23, 30), (34, 40), (44, 46), (54, 45), (66, 38), (72, 31), (73, 41), (67, 52), (55, 53), (47, 58), (38, 54)], "bloodcloth", 1)
    # A bat's head: tall ears, flat nose, long fangs.
    for a in ([(32, 25), (24, 2), (30, 3), (44, 16)], [(52, 16), (65, 1), (71, 1), (65, 25)]):
        c.shape(a, "batfur")
    c.mark("7c1f36", (32, 20), (28, 7), (38, 16))
    c.mark("7c1f36", (57, 15), (67, 6), (63, 20))
    c.shape([(30, 27), (36, 15), (48, 12), (61, 16), (68, 27), (66, 38), (58, 48), (43, 48), (33, 39)], "batfur")
    c.mark("1c1020", (35, 25), (47, 30), (45, 36), (38, 34))
    c.mark("1c1020", (66, 25), (55, 30), (56, 36), (63, 34))
    c.mark(glow, (38, 28), (46, 32), (43, 34), (39, 32))
    c.mark(glow, (64, 28), (56, 32), (58, 34), (63, 32))
    c.shape([(47, 31), (51, 28), (55, 31), (55, 36), (47, 36)], "bonehorn", 1)
    c.mark("1c1020", (39, 38), (62, 38), (58, 46), (44, 46))
    for x, h in ((41, 48), (47, 42), (53, 42), (58, 48)):
        c.mark("fff3d2", (x, 38), (x+3, 38), (x+1.5, h))
    # The scythe of the red moon.
    y = 15 + 24*hit
    c.seam("1c1020", (67, 86), (80, y+4), 4)
    c.seam("a8937f", (67, 85), (80, y+4), 1.8)
    c.shape([(60, 58), (72, 57), (77, 63), (71, 69), (60, 67)], "batfur", 1)
    c.shape([(75, y+7), (72, y-2), (80, y-9), (91, y-7), (98, y+3), (99, y+17), (95, y+28), (93, y+16), (88, y+8), (82, y+5)], "bloodcloth", 1)
    lit(c, (82, y-5), (91, y-2), "ffb0a4")
    lit(c, (92, y-1), (97, y+12), "ffb0a4")
    c.shape([(74, y+5), (67, y+1), (69, y-6), (77, y-4)], "sungold", 1)


def machine(c, p, walk, hit, sway):
    glow = "a4f6ff"
    for side in (-1, 1):  # Three blades of a jet wing.
        x = 46 + side*14
        for i, (a, b) in enumerate(((21, 2), (29, 18), (27, 36))):
            c.shape([(x, 44 + 5*i), (x+side*(a-7), b-sway*.5), (x+side*a, b-4-sway*.5), (x+side*(a+1), b+7), (x+side*5, 56 + 4*i)], "mechwhite")
            lit(c, (x+side*8, 41 + 4*i - (44-b)*.2), (x+side*(a-3), b+3), glow, 1)
        flame(c, x+side*4, 74, 5 + sin(p.phase*2), "ff9f3c", "fff6c0", p.phase)
    for x, k in ((25, walk), (47, -walk)):
        c.shape([(x+3, 62), (x+17, 62), (x+17+k, 74), (x+21+k, 83), (x+20+k, 89), (x-1+k, 89), (x-1+k, 81), (x+2+k, 73)], "mechred")
        c.shape([(x+4+k, 72), (x+15+k, 72), (x+14+k, 80), (x+5+k, 80)], "mechwhite", 1)
    c.shape([(25, 43), (46, 38), (66, 43), (69, 56), (58, 68), (35, 68), (22, 56)], "mechred")
    c.shape([(33, 46), (46, 50), (60, 46), (57, 60), (46, 66), (36, 60)], "mechwhite")
    diamond(c, 46, 56, "sungold", glow, 7)
    c.shape([(31, 65), (62, 65), (60, 72), (46, 76), (33, 72)], "sungold", 1)
    for side in (-1, 1):
        x = 46 + side*21
        c.shape([(x-side*9, 41), (x+side*1, 33), (x+side*13, 35), (x+side*12, 50), (x+side*3, 57), (x-side*8, 53)], "mechred")
        c.shape([(x-side*3, 37), (x+side*9, 38), (x+side*8, 43), (x-side*3, 43)], "sungold", 1)
    # War helm with a split golden crest.
    c.shape([(29, 27), (33, 14), (45, 8), (58, 12), (67, 24), (66, 37), (57, 48), (42, 48), (31, 41)], "mechred")
    c.shape([(36, 29), (47, 26), (65, 28), (65, 37), (57, 46), (44, 46), (37, 39)], "mechwhite", 1)
    c.mark("121a2b", (37, 28), (66, 26), (66, 35), (52, 38), (38, 35))
    lit(c, (42, 32), (49, 33), glow, 2.2)
    lit(c, (56, 33), (63, 30), glow, 2.2)
    for x in (47, 52, 57):
        c.seam("4b5570", (x, 40), (x, 45), .9)
    for side in (-1, 1):
        c.shape([(49, 24), (49 + side*8, 14), (49 + side*24, 0), (49 + side*19, 15), (49 + side*9, 23)], "sungold", 1)
    c.shape([(43, 23), (49, 10), (55, 23), (49, 29)], "mechred", 1)
    diamond(c, 49, 21, "sungold", glow, 3)
    # Siege cannon under the arm.
    y, back = 58, 5*hit
    c.shape([(39-back, y-5), (52-back, y-12), (76-back, y-12), (80-back, y-9), (95-back, y-9), (96-back, y+9), (80-back, y+9),
             (76-back, y+12), (53-back, y+12), (41-back, y+7)], "mechwhite")
    c.shape([(57-back, y-14), (65-back, y-14), (65-back, y+14), (57-back, y+14)], "mechred", 1)
    c.shape([(89-back, y-12), (97-back, y-12), (97-back, y+12), (89-back, y+12)], "sungold", 1)
    lit(c, (69-back, y-1), (85-back, y-1), glow, 2.6)
    if hit:
        flame(c, 96, y+2, 4 + 5*hit, "58d8f4", "ffffff", p.phase)


FIT = {"0x": .93, "2x": .9, "3x": .9, "4x": .9, "5x": .9, "6x": .9}
DRAW = dict(zip(SHAPE_KEYS, (fox, dark_lord, fiend, titan, bat_lord, machine)))


class ShapeFigure(Figure):
    """Shrinks a wide form towards its feet, so that horns and wings stay inside the cell."""
    fit = 1.0

    def point(self, x, y, fixed=False):
        return super().point(47 + (x - 47)*self.fit, 88 + (y - 88)*self.fit, fixed)


def shape_frame(width, height, key, pose):
    walk = 4.5*cos(pose.phase) if pose.action == 1 else 0
    hit = (0, .35, .72, 1, .63, .24)[pose.step] if pose.action == 2 else 0
    c = ShapeFigure(width, height, (pose.head - (36.5 - pose.big*1.2))*.95)
    c.fit = FIT[key]
    DRAW[key](c, pose, walk, hit, pose.sway)
    return c
