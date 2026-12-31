"""Draw the four sub-bosses that no chief plays (Pillow, NumPy). All shapes are original.

boss6 rune engine, boss7 rotten tree, boss8 crystal slime king, boss9 spider queen. KEYc.png is the
pose while one calls an attack. Run with --preview FILE [KEY...] to look at them.
"""

import json
import sys

from PIL import Image

from draw_monsters import OUT, Step, crownspikes, skullface
from grim import Canvas, cos, np, pi, sin, strip, turn


def bones(c, a, b, fat=1.0, tone="bone"):
    """A long bone with two knobs at each end."""
    c.put(c.limb([a, b], fat), tone, 1.2, line=False)
    dx, dy = b[0] - a[0], b[1] - a[1]
    n = max(1e-3, (dx * dx + dy * dy) ** 0.5)
    for x, y in (a, b):
        for k in (-1, 1):
            c.put(c.blob(x - k * dy / n * fat, y + k * dx / n * fat, fat * 0.95), tone, 1, line=False)


def rune(c, x, y, glow, kind=0, r=2.4):
    marks = (((0, -1), (0, 1), (0.8, 0)), ((-0.8, -1), (0.8, 0), (-0.8, 1)), ((0, -1), (-0.8, 0.2), (0.8, 0.2)))[kind % 3]
    c.glow(x, y, glow, r * 1.8, 0.4)
    pts = [(x + r * a, y + r * b) for a, b in marks]
    for p, q in zip(pts, pts[1:]):
        c.flat(c.limb([p, q], 0.42), glow)


def engine(c, s):
    """A siege machine of black stone and rusted iron, woken by the runes in its chest."""
    glow = "ff8a3c" if c.cast else "58e0e8"
    core = ("7a1420", "f0641e", "fff0b0") if c.cast else ("104858", "38c0d0", "e8ffff")
    y = -29 - 0.6 * s.bob
    # Broken pillars on its back.
    for x, a, n in ((-15, -0.5, 13), (-7, -0.18, 17), (8, 0.16, 16), (15, 0.46, 12)):
        p, q = (x, y - 6), turn((x, y - 6), a, n)
        c.put(c.limb([p, q], 3, 2.6), "black", 2.4, "stone", seed=x)
        c.put(c.poly((q[0] - 2.8, q[1] + 1), (q[0] - 1.8, q[1] - 3), (q[0], q[1] - 0.6), (q[0] + 2, q[1] - 4), (q[0] + 2.8, q[1] + 1)), "stone", 1.4)
    for side in (-1, 1):
        st, up = 2 * s.cos * side, 2 * max(0, -s.sin * side)
        x = side * 9
        c.put(c.poly((x - 5, -17), (x + 5, -17), (x + 6 + st, -8 - up), (x - 6 + st, -8 - up)), "black", 3, "stone", seed=side)
        c.put(c.poly((x - 6.4 + st, -9 - up), (x + 6 + st, -9 - up), (x + 8 + st, -up), (x - 8 + st, -up)), "stone", 3, "stone", bias=-0.5, seed=3 + side)
        c.put(c.box(x - 6.6 + st, -10.6 - up, x + 6.6 + st, -8.2 - up), "rust", 1.2, "metal")

    def arm(side):
        act = getattr(c, "act", None)
        lift, reach = (act.fists[side > 0], act.reach[side > 0]) if act else (21 if c.cast and side > 0 else 0, 0)
        k = 1.4 * s.sin * side
        sh, elbow = (side * 19, y - 3), (side * 27 + reach * 0.45, y + 9 - lift * 0.7 + k)
        fist = (side * (26 if not lift else 24) + reach, -8 - lift * 1.75 + k)
        c.put(c.limb([sh, elbow, fist], 5, 5.4), "black", 4, "stone", seed=5 * side)
        c.put(c.blob(sh[0], sh[1] - 1, 9, 8.4, 2.6), "stone", 5, "stone", bias=-0.2, seed=11 * side)
        for i in range(3):  # Spikes of iron over the shoulder.
            a = side * (-0.1 + 0.5 * i)
            q = turn((sh[0], sh[1] - 1), a, 7)
            c.put(c.limb([q, turn(q, a, 7)], 1.9, 0.4), "rust", 1.3, "metal")
        rune(c, sh[0], sh[1], glow, 1 if side > 0 else 2, 2.8)
        x, v = fist
        c.put(c.box(x - 6.6, v - 7.4, x + 6.6, v - 4), "rust", 1.4, "metal", seed=side)
        c.put(c.poly((x - 7.6, v - 4), (x + 7.4, v - 4.6), (x + 8.6, v + 3), (x + 5, v + 8), (x - 6, v + 8), (x - 8.6, v + 2)), "stone", 4, "stone", bias=0.1, seed=7 * side)
        for i in range(4):
            c.tint(c.limb([(x - 5 + 3.4 * i, v + 2), (x - 5 + 3.2 * i, v + 7.4)], 0.6), "120c18", 0.85)

    arm(-1)
    c.put(c.poly((-20, y - 5), (-12, y - 14), (12, y - 14), (20, y - 5), (15, y + 7), (9, y + 15), (-9, y + 15), (-15, y + 7)), "stone", 7, "stone", bias=-0.5, seed=1)
    # Iron ribs open over the furnace heart.
    c.flat(c.blob(0, y + 3, 8.4, 8.4), "100a16")
    c.orb(0, y + 3, 4.6 + 0.5 * s.sin, core)
    for side in (-1, 1):
        for i in range(3):
            v = y - 3 + 5 * i
            c.put(c.limb([(side * 13, v - 2), (side * 8, v - 1), (side * (3.4 + 0.8 * abs(i - 1)), v + 2)], 1.6, 0.6), "rust", 1.2, "metal", seed=i)
    for x, v, k in ((-13, y - 3, 0), (12, y + 1, 1), (-10, y + 11, 2), (9, y + 11, 0)):
        rune(c, x, v, glow, k, 1.6)
    c.put(c.box(-10, y + 12.5, 10, y + 16.5), "rust", 1.6, "metal")
    # The head: a cracked iron mask without a neck.
    hx, hy = 2, y - 14 + 0.5 * s.sin
    c.put(c.poly((hx - 8, hy + 7), (hx - 9, hy - 3), (hx - 5, hy - 9), (hx + 5, hy - 9), (hx + 9, hy - 3), (hx + 8, hy + 7), (hx + 4, hy + 10), (hx - 4, hy + 10)), "iron", 4, "metal", bias=-0.4)
    c.flat(c.poly((hx - 7, hy - 2.6), (hx - 0.6, hy + 0.6), (hx - 1, hy + 2.6), (hx - 6.4, hy + 1.4)), "0c0812")
    c.flat(c.poly((hx + 7.6, hy - 2.6), (hx + 1.6, hy + 0.6), (hx + 2, hy + 2.6), (hx + 7, hy + 1.4)), "0c0812")
    for side in (-1, 1):
        e = (hx + 0.4 + side * 3.8, hy + 0.2)
        c.glow(*e, glow, 5, 0.5)
        c.flat(c.poly((e[0] + side * 2.6, e[1] - 1.2), (e[0] - side * 1.8, e[1] + 1), (e[0] + side * 1.6, e[1] + 1.2)), glow)
        c.put(c.limb([(hx + side * 7, hy - 5), (hx + side * 13, hy - 7), (hx + side * 12, hy - 15)], 2.2, 0.5), "rust", 1.5, "metal")
    c.flat(c.box(hx - 5, hy + 4.4, hx + 5.6, hy + 8.4), "0c0812")
    if c.cast:
        c.tint(c.box(hx - 5, hy + 4.4, hx + 5.6, hy + 8.4), glow, 0.8)
    for i in range(5):  # A grate for teeth.
        c.put(c.box(hx - 4.6 + 2.2 * i, hy + 4, hx - 3.6 + 2.2 * i, hy + 8.8), "steel", 0.8, line=False)
    c.put(c.poly((hx - 1.2, hy - 11), (hx + 1.8, hy - 11), (hx + 1.6, hy + 1), (hx + 0.3, hy + 3.4), (hx - 1, hy + 1)), "rust", 1.2, "metal")
    arm(1)


def rotten(c, s):
    """A dead tree that eats: a trunk split into jaws, claws for roots, skulls caught in the bark."""
    glow = "ff6a2a" if c.cast else "b8f04a"
    sway = 1.2 * s.sin
    # Bare branches like antlers.
    for x, a, n, f in ((-9, -0.75, 24, 3.2), (-3, -0.22, 25, 2.8), (6, 0.3, 26, 3), (10, 0.85, 22, 2.8)):
        p = (x, -43)
        m = turn(p, a * 0.6, n * 0.55)
        q = turn(m, a * 1.3, n * 0.5)
        q = (q[0] + sway, q[1])
        c.put(c.limb([p, m, q], f, 0.7), "deadwood", 2.2, "rough", bias=-0.7)
        for t, b, g in ((0.5, -0.8, 9), (0.62, 0.8, 8), (0.8, -0.6, 6)):
            u = 1 - t
            j = tuple(u * u * p[k] + 2 * u * t * m[k] + t * t * q[k] for k in (0, 1))
            c.put(c.limb([j, turn(j, a + b, g)], 1.2, 0.4), "deadwood", 1.2, bias=-0.6)
    # Roots like claws.
    for i, (x, reach) in enumerate(((-29, 0), (-20, 1), (-10, 0), (10, 1), (20, 0), (30, 1))):
        k = 1.6 * sin(s.p + i * 1.1)
        q = (x * 0.4, -12)
        c.put(c.limb([q, (x * 0.85, -15 - reach * 2 + k), (x, -1)], 4.4, 1), "deadwood", 2.8, "rough", bias=-0.5 + 0.3 * reach, seed=i)
        c.put(c.limb([(x, -3), (x + (2.6 if x > 0 else -2.6), 1)], 1.2, 0.4), "oldbone", 1, line=False)

    def arm(side):
        act = getattr(c, "act", None)
        up, reach = (act.fists[side > 0], act.reach[side > 0]) if act else (17 if c.cast else 0, 0)
        sh, el = (side * 14, -27), (side * 25, -35 - up * 0.3 + sway * side)
        hand = (side * 30 + reach, -22 - up * 1.7 + 1.4 * s.sin)
        el = (el[0] + reach * 0.5, el[1])
        high = up > 6
        c.put(c.limb([sh, el, hand], 4.2, 2.2), "deadwood", 3, "rough", bias=-0.2, seed=side + 20)
        for i in range(4):
            a = side * ((2.9 - 0.42 * i) if not high else (-0.5 + 0.45 * i))
            mid = turn(hand, a, 6)
            c.put(c.limb([hand, mid, turn(mid, a + side * (0.7 if not high else -0.5), 6)], 1.7, 0.4), "deadwood", 1.4, bias=0.2)

    arm(-1)
    trunk = c.poly((-15, 0), (-13, -14), (-16, -27), (-12, -40), (-15, -49), (-7, -44), (-4, -52), (1, -45), (6, -53), (8, -44),
                   (15, -50), (13, -38), (16, -27), (13, -14), (16, 0), (8, -3), (2, 0), (-6, -3))
    c.put(trunk, "deadwood", 8, "rough", bias=-0.4, seed=4)
    for x0, y0, x1, y1 in ((-11, -40, -13, -28), (-6, -44, -4, -38), (9, -44, 12, -30), (-10, -6, -9, 0), (9, -8, 10, -2), (3, -46, 3, -40)):
        c.tint(c.limb([(x0, y0), ((x0 + x1) / 2 + 1, (y0 + y1) / 2), (x1, y1)], 0.55), "160c14", 0.85)
    # The split: a maw from side to side with fangs of splintered wood.
    gape = (4 if c.cast else 0.8 * s.sin)
    maw = c.poly((-12, -26), (-6, -23), (0, -25), (7, -23), (13, -27), (10, -14 + gape), (4, -8 + gape), (-4, -8 + gape), (-10, -14 + gape))
    c.flat(maw, "12060e")
    c.glow(0, -15, glow, 8, 0.45)
    skullface(c, 1, -13.5 + gape * 0.4, 3.4, glow, "oldbone", True)
    for i in range(6):
        x = -9.5 + 3.9 * i
        c.put(c.poly((x - 1.7, -25.4 + abs(i % 2)), (x + 1.7, -25.4 + abs(i % 2)), (x + 0.3, -17.6 - 2 * (i % 2))), "bone", 1.1, bias=-0.2)
    for i in range(5):
        x = -6.6 + 3.3 * i
        v = -7.6 + gape - 1.5 * abs(i - 2)
        c.put(c.poly((x - 1.6, v), (x + 1.6, v), (x, v - 5.4 - (i % 2))), "bone", 1.1, bias=-0.4)
    # Hollow eyes under a heavy brow.
    for side in (-1, 1):
        x = side * 6.4 + 0.5
        c.flat(c.poly((x - side * 4, -30), (x + side * 4.6, -35), (x + side * 4.6, -30.6), (x, -28.4)), "0c060c")
        c.glow(x + side, -31.4, glow, 5, 0.5)
        c.flat(c.blob(x + side * 0.9, -31.2, 1.8, 1.1), glow)
        c.dot("ffffe0", (x + side * 0.9, -31.6))
        c.put(c.limb([(x - side * 5, -31), (x + side * 1, -34.6), (x + side * 7, -38)], 1.8, 1.2), "deadwood", 1.5, "rough")
    for x, v, r in ((-13, -9, 3.6), (12, -8, 3.2), (-1, -41, 3.2)):  # Its meals.
        c.flat(c.blob(x, v, r + 1.4, r + 1.6), "160c14")
        skullface(c, x, v, r, "2a1420", "oldbone", True)
    arm(1)
    x, v = -25 + sway, -47  # A skull hangs from the branch.
    c.flat(c.limb([(-20 + sway * 0.6, -58), (x, v - 4)], 0.45), "4a3a34")
    skullface(c, x, v, 3.2, glow, "oldbone", True)
    if c.cast:
        for i in range(6):
            a = s.p + i * pi / 3
            c.dot(glow, (30 * cos(a), -34 + 22 * sin(a)))


def deadface(c, x, y, glow, jaw):
    """The skull of a drowned king seen from the front, cracked and howling."""
    c.flat(c.poly((x - 6, y + 2), (x + 6, y + 2), (x + 5, y + 8 + jaw), (x - 5, y + 8 + jaw)), "14061e")
    c.put(c.poly((x - 7, y + 3), (x - 5, y + 4), (x - 4, y + 7 + jaw), (x + 4, y + 7 + jaw), (x + 5, y + 4), (x + 7, y + 3), (x + 5.6, y + 9 + jaw), (x + 2.6, y + 11.4 + jaw), (x - 2.6, y + 11.4 + jaw), (x - 5.6, y + 9 + jaw)), "oldbone", 1.6, "rough")
    c.put(c.poly((x - 9, y - 6), (x - 5, y - 10), (x + 5, y - 10), (x + 9, y - 6), (x + 9, y + 0.6), (x + 6.6, y + 4), (x + 4.4, y + 6.4), (x - 4.4, y + 6.4), (x - 6.6, y + 4), (x - 9, y + 0.6)), "bone", 5, "rough", bias=0.1)
    for side in (-1, 1):  # Sockets slant down to the nose; the cheeks are sunk.
        c.flat(c.poly((x + side * 1.4, y + 0.6), (x + side * 7.8, y - 4), (x + side * 7.6, y + 0.6), (x + side * 4, y + 3)), "0e0416")
        e = (x + side * 4.6, y - 0.4)
        c.glow(*e, glow, 3.6, 0.55)
        c.flat(c.blob(*e, 1.15, 0.9), glow)
        c.dot("ffffff", e)
        c.tint(c.blob(x + side * 6.4, y + 4, 1.6, 1.2), "3a2038", 0.7)
    c.flat(c.poly((x, y + 1.6), (x + 1.7, y + 4.4), (x - 1.7, y + 4.4)), "14061e")
    c.tint(c.limb([(x + 3, y - 9), (x + 1.6, y - 6), (x + 4, y - 3.6)], 0.45), "2a1430", 0.9)
    for i in range(5):
        v = x - 3.6 + 1.8 * i
        c.put(c.poly((v - 0.8, y + 6), (v + 0.8, y + 6), (v, y + 8.6 + (i % 2))), "bone", 0.7, bias=0.4, line=False)
        c.put(c.poly((v - 0.8, y + 8 + jaw), (v + 0.8, y + 8 + jaw), (v, y + 6 + jaw)), "bone", 0.7, line=False)


def king(c, s):
    """A hill of acid crystal. The dead king inside it still wears his crown."""
    glow = "ff5ae0" if c.cast else "c08cff"
    wide, tall = 26 + 1.2 * s.sin, 43 - 1.6 * s.sin + (5 if c.cast else 0)
    for x, a, n, f in ((-19, -0.75, 19, 4), (-11, -0.35, 26, 4.6), (12, 0.35, 25, 4.6), (20, 0.8, 18, 4), (-25, -1.15, 12, 3), (26, 1.2, 12, 3)):
        p = (x, -13 - tall * 0.35 * (1 - abs(x) / 30))
        q = turn(p, a, n + (4 if c.cast else 0))
        side = (cos(a) * f, sin(a) * f)
        k = turn(p, a, n * 0.66)
        c.put(c.poly((p[0] - side[0], p[1] - side[1]), (k[0] - side[0], k[1] - side[1]), q, (k[0] + side[0], k[1] + side[1]), (p[0] + side[0], p[1] + side[1])), "crystal", 1.6, bias=0.1)
        c.tint(c.poly((p[0] - side[0], p[1] - side[1]), (k[0] - side[0], k[1] - side[1]), q, p), "e8c8ff", 0.35)
    body = c.blob(0, -tall * 0.42, wide * 0.82, tall * 0.58, 2.3) | c.blob(0, -7, wide + 3, 8.6, 2.3)
    for i in range(7):  # Slow feet of slime.
        x = -27 + 9 * i
        body |= c.blob(x + sin(s.p + i), -2.4, 5, 3.4)
    body &= c.yy <= 1
    c.put(body, "purple", 9, None, bias=-0.7)
    c.tint(c.blob(1, -tall * 0.42, wide * 0.62, tall * 0.44) & body, "1a0c34", 0.62)
    # Half dissolved men: ribs, spines and arms reaching for the surface.
    for a, b in (((-16, -8), (-10, -13)), ((12, -5), (20, -9)), ((-6, -4), (3, -6)), ((15, -21), (12, -13))):
        bones(c, a, b, 0.9, "oldbone")
    bob = 0.8 * s.sin
    y = -30 + bob
    c.put(c.limb([(0, y + 6), (1, y + 14), (-1, y + 23)], 1.2), "bone", 1.2, "rough", line=False)
    for i in range(4):
        v = y + 10 + 3.2 * i
        for side in (-1, 1):
            c.put(c.limb([(0.4, v), (side * (8.6 - i), v - 1.4), (side * (7.4 - i), v + 3)], 0.95, 0.6), "bone", 1, bias=-0.3 - 0.2 * i, line=False)
    for side in (-1, 1):
        lift = c.act.fists[side > 0] if hasattr(c, "act") else 13 if c.cast else 0
        el, hand = (side * 15, y + 15 - lift), (side * 18, y + 7 - lift * 1.5 + s.cos)
        bones(c, (side * 6, y + 9), el, 1.1)
        bones(c, el, hand, 1)
        for i in range(4):
            a = side * (-0.4 + 0.42 * i)
            c.put(c.limb([hand, turn(hand, a, 5)], 0.7, 0.4), "bone", 0.8, line=False)
    deadface(c, 0, y, glow, 5.0 if c.cast else 1.4 + 0.7 * s.sin)
    small = ((-13, -20, 3), (13, -26, 2.8))
    for x, v, r in small:
        skullface(c, x, v + s.cos * 0.6, r, "3a1a50", "oldbone", True)
    # The slime closes over the bones.
    veil = body & (c.yy > y + 12 + 1.6 * np.sin(c.xx * 0.5 + s.p))
    c.tint(veil, "5a2ca0", 0.42)
    c.tint(body & (c.yy > -8), "3c1c78", 0.4)
    c.tint(c.limb([(-wide * 0.72, -tall * 0.4), (-wide * 0.66, -tall * 0.72), (-wide * 0.34, -tall * 0.93)], 1.3, 0.6) & body, "f0dcff", 0.85)
    for x, v, r in ((-18, -5, 1.6), (9, -10, 1.3), (22, -4, 1.4), (-9, -38, 1.2)):
        q = v - 2.4 * ((s.p / (2 * pi) + x * 0.13) % 1)
        c.tint(c.blob(x, q, r) & body, "e4b8ff", 0.65)
    # A broken crown, sunk into the skull.
    top = y - 8
    c.put(c.poly((-9, top + 2), (-10.6, top - 6), (-6, top - 2.4), (-4, top - 10), (-0.6, top - 3), (3, top - 11.6), (5, top - 2.6), (10.4, top - 7), (9, top + 2)), "gold", 1.8, "metal", bias=-0.4)
    for x in (-5, 0, 5):
        c.flat(c.blob(x, top - 0.2, 1.1), glow)
    for x, n in ((-15, 5), (-21, 3), (16, 6), (22, 3)):  # Drips down the flanks.
        c.put(c.limb([(x, -14), (x * 1.04, -14 + n + s.bob)], 1.4, 1.7) & body, "purple", 1.4, bias=0.8, line=False)


def queen(c, s):
    """Half a dead queen, half a spider. Her legs stand higher than her head."""
    glow = "ff3c4c" if c.cast else "ff5a78"
    y = -20 - 0.8 * s.bob
    act = getattr(c, "act", None)
    if act:
        y += act.sink
    hands = act.spell if act else c.cast

    def legs(near):
        for i in range(4):
            for side in (-1, 1):
                if (side > 0) != near:
                    continue
                k = sin(s.p + i * 1.7 + (side > 0) * 1.2)
                raised = c.cast and i == 3 and not act
                if act:
                    k *= act.scuttle
                root = (side * 7 - 1 + 1.3 * i * side, y + 4)
                knee = (side * (21 + 4 * i) - 2, y - (6 + 7.5 * i if i else 4) - (8 if raised else 0) + 0.6 * k)
                foot = (side * (18 + 7.4 * i) + 2.4 * k - 2, -max(0, 2.6 * k) - (26 if raised else 0))
                if raised:
                    foot = (side * 41, y - 8 + 2 * k)
                if act and i >= 2 and side > 0 or act and i == 3:  # Forelegs that stab.
                    knee = (knee[0] + act.stab[0] * 0.4, knee[1] + act.stab[1] * 0.6)
                    foot = (foot[0] + act.stab[0], min(2, foot[1] + act.stab[1] + 9 * (i == 2) * (act.stab[1] < 0)))
                c.put(c.limb([root, knee], 2.5, 1.7), "black", 1.8, "fur", bias=0.2 if near else -0.5, seed=i)
                c.put(c.limb([knee, foot], 1.8, 0.4), "black", 1.4, bias=0.5 if near else -0.2)
                c.put(c.blob(*knee, 1.9), "gore", 1.4)
                for t in (0.25, 0.5):
                    p = (knee[0] + (foot[0] - knee[0]) * t, knee[1] + (foot[1] - knee[1]) * t)
                    c.put(c.limb([p, (p[0] + side * 2.4, p[1] - 1.6)], 0.6, 0.3), "black", 0.6, line=False)

    legs(False)
    # The brood sac with a death's head on it.
    ax, ay = -13, y - 5 + 0.7 * s.sin
    c.put(c.blob(ax, ay, 15.4, 13.4, 2.1, -0.25), "black", 8, "fur", bias=0.1)
    c.tint(c.blob(ax - 1, ay - 2, 7.4, 6.6), "8c1430", 0.5)
    skullface(c, ax - 1, ay - 2, 5.4, "ff3c4c", "gore", True)
    for i in range(5):
        a = -1.9 + 0.55 * i
        q = turn((ax, ay), a, 13.2)
        c.put(c.limb([q, turn(q, a, 5)], 1.5, 0.3), "gore", 1.2)
    c.put(c.blob(3, y + 2, 9.4, 6.6, 2.2), "black", 4, "fur", bias=0.2, seed=2)
    for x, v in ((-1, y + 1), (2, y + 3), (6, y + 3), (9, y + 1)):
        c.flat(c.blob(x, v, 1), glow)
    for x in (2, 8):  # Fangs of the spider.
        c.put(c.limb([(x, y + 6), (x + 1.8, y + 9), (x - 0.4, y + 13)], 1.7, 0.4), "gore", 1.3)
    # Her body.
    bx, by = 6, y - 11
    c.put(c.ragged(c.poly((bx - 4, by - 3), (bx + 4, by - 3), (bx + 7, by + 14), (bx - 8, by + 14)), 4, 7, 1.5), "wine", 2.6, "cloth", bias=-0.2)
    c.put(c.poly((bx - 5, by - 7), (bx + 5, by - 7), (bx + 3, by + 3), (bx - 3, by + 3)), "pale", 2.6, bias=-0.3)
    for i in range(3):
        c.tint(c.limb([(bx - 3 + 0.4 * i, by - 3 + 2 * i), (bx + 3 - 0.4 * i, by - 3 + 2 * i)], 0.4), "3c2440", 0.8)
    for side in (-1, 1):
        sh = (bx + side * 5, by - 6)
        el, hand = ((bx + side * 11, by - 10), (bx + side * 13, by - 20 + s.sin)) if hands else ((bx + side * 10, by + 1), (bx + side * 12 + 2, by - 5 + s.sin))
        c.put(c.limb([sh, el, hand], 1.6, 1), "pale", 1.4, bias=-0.1)
        for i in range(4):
            a = side * (-0.5 + 0.5 * i) + (0 if hands else 0.5)
            c.put(c.limb([hand, turn(hand, a, 5.4)], 0.8, 0.3), "black", 0.8, line=False)
        c.put(c.limb([(bx + side * 3, by - 7), (bx + side * 8, by - 8), (bx + side * 9, by - 13)], 1.8, 0.4), "black", 1.4)
        if hands:
            c.orb(hand[0], hand[1] - 5, 2.2, ("5a0c28", "ff3c5c", "ffe0e0"))
    hx, hy = bx + 1, by - 14 + 0.4 * s.sin
    c.put(c.ragged(c.poly((hx - 5, hy - 6), (hx + 4, hy - 6), (hx + 7, hy + 12), (hx - 1, hy + 9), (hx - 11, hy + 15)), 5, 11, 1.3), "fur", 2.6, "cloth", bias=0.2)
    c.put(c.poly((hx - 4.6, hy - 5), (hx + 5, hy - 5), (hx + 5.6, hy + 1), (hx + 3, hy + 7), (hx - 1.4, hy + 7), (hx - 4.4, hy + 1)), "pale", 3, bias=0.1)
    for x, v, w in ((-3, -0.4, 2), (2, -0.4, 2), (-2, -3, 1), (2, -3, 1)):
        c.eye(hx + x, hy + v, glow, "ffe8e8", w, 1, 2)
    c.flat(c.poly((hx - 2, hy + 3), (hx + 3.6, hy + 3), (hx + 2.4, hy + (6.6 if c.cast else 5.2)), (hx - 0.6, hy + (6.6 if c.cast else 5.2))), "2a0614")
    for x in (-1.2, 2.6):
        c.put(c.limb([(hx + x, hy + 3), (hx + x, hy + 6.4)], 0.7, 0.3), "bone", 0.6, line=False)
    for i in range(5):  # A crown grown out of her own shell.
        a = -0.8 + 0.4 * i
        q = turn((hx + 0.3, hy - 1), a, 5.4)
        c.put(c.limb([q, turn(q, a * 1.1, 6 + 3 * (i % 2 == 0))], 1.5, 0.3), "black", 1.2, "metal", bias=0.6)
    c.flat(c.blob(hx + 0.4, hy - 6, 1.1), glow)
    legs(True)


SUBS = {"boss6": (engine, 1.5), "boss7": (rotten, 1.36), "boss8": (king, 1.6), "boss9": (queen, 1.5)}


def shot(key, n):
    draw, scale = SUBS[key[:5]]
    c = Canvas(scale, left=64, top=100)
    c.cast = key.endswith("c")
    draw(c, Step(n))
    return c


if __name__ == "__main__":
    keys = [k + pose for k in SUBS for pose in ("", "c")]
    if "--preview" in sys.argv:
        at = sys.argv.index("--preview")
        keys, cell = sys.argv[at + 2 :] or keys, 150
        page = Image.new("RGBA", (cell * -(-len(keys) // 2), cell * 2 if len(keys) > 1 else cell), "#5d7a4c")
        for i, key in enumerate(keys):
            c = shot(key, 1)
            layer = Image.new("RGBA", page.size)
            layer.paste(c.image(), (i // 2 * cell + cell // 2 - c.mid, i % 2 * cell + cell - 6 - c.ground))
            page.alpha_composite(layer)
        page.resize((page.width * 3, page.height * 3), 0).save(sys.argv[at + 1])
    else:
        for key in keys:
            strip([shot(key, n) for n in range(8)]).save(OUT / f"{key}.png", optimize=True)
        index = json.loads((OUT / "frames.json").read_text())
        (OUT / "frames.json").write_text(json.dumps({**index, **{k: 8 for k in keys}}, indent=1) + "\n")
