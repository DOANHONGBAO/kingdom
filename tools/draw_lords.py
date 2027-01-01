"""Draw the six main bosses. All shapes are original. See lordkit.py for the rows of a sheet.

python tools/draw_lords.py                    writes every sheet
python tools/draw_lords.py --preview FILE 0   a board of boss 0
"""

from grim import noise
from lordkit import *


def gauntlet(c, x, y, a, tone_="obsidian", claw="bonewhite", r=9, spread=1.0, open_=False):
    c.put(c.blob(x, y, r, r * 0.92, 2.4), tone_, 5, "metal", bias=0.2)
    if open_:
        for i in range(4):
            b = a + (i - 1.5) * 0.5 * spread
            k = turn((x, y), b, r * 0.9)
            m = turn(k, b, 6)
            c.put(c.limb([k, m, turn(m, b + 0.35, 8)], 2.7, 0.7), tone_, 2, "metal", bias=0.5)
    else:
        for i in range(4):
            c.put(c.blob(*turn(turn((x, y), a, r * 0.55), a + pi / 2, (i - 1.5) * 4.1), 2.7, 3.4), tone_, 2, bias=0.6)


def cinder_blade(c, hand, a, long=88, glow=0.4):
    """A slab of black iron, broken along its edge, still burning inside."""
    n = a + pi / 2
    at = lambda t, s: turn(turn(hand, a, t), n, s)
    c.put(c.limb([at(-20, 0), at(9, 0)], 2.6), "leather", 2, "rough")
    c.put(c.blob(*at(-22, 0), 4.6), "oldgold", 3, "metal")
    blade = c.poly(at(10, -9), at(24, -11), at(38, -8), at(44, -12), at(66, -11), at(long - 2, -8), at(long + 9, 3), at(long - 6, 11),
                   at(70, 9), at(62, 12.5), at(48, 10), at(40, 13), at(24, 10), at(10, 10))
    c.put(blade, "obsidian", 5, "metal", bias=0.35)
    c.rim(blade, "iron", 2, 0.9)
    lit = "ff7a22" if glow < 0.8 else "ffb040"
    c.crack(at(12, 0), at(24, 2), at(33, -2), at(47, 2), at(58, -1), at(long - 14, 1), at(long - 2, 3), color=lit, wide=1.1 + 1.2 * glow)
    for t, s, u, v in ((24, 2, 30, 8), (47, 2, 53, -6), (62, 0, 68, 6)):
        c.crack(at(t, s), at(u, v), color=lit, wide=0.8)
    guard = c.poly(at(6, -20), at(10, -21), at(13, -8), at(15, 0), at(13, 8), at(10, 21), at(6, 20), at(4, 0))
    c.put(guard, "oldgold", 3, "metal")
    for s in (-1, 1):
        c.spike(at(8, 19 * s), a + s * 0.9, 9, 2.4, "oldgold", -s * 0.9, "metal")
    c.put(c.blob(*at(9, 0), 5), "oldgold", 3, "metal")
    c.orb(*at(9, 0), 2.2, ("7a1420", "f0641e", "fff0b0"))
    if glow > 0.7:
        for i in range(7):
            q = at(20 + 11 * i, 10 * (-1) ** i)
            c.fire(q[0], q[1], 4, 9 + 5 * sin(c.p * 2 + i * 2), c.p + i)


ASH = Pose(x=0.0, y=-2.0, lean=0.0, head=(8.0, -100.0), tilt=0.0, sword=(49.0, -45.0), cut=2.22, off=(-47.0, -38.0), palm=3.3, foot=(-23.0, 24.0),
           cape=0.0, jaw=0.0)


def ash_pose(c):
    r, i = c.row, c.i
    raised = ASH.but(x=-7.0, y=1.0, lean=-7.0, head=(1.0, -101.0), tilt=-0.1, sword=(19.0, -119.0), cut=-0.62, off=(-34.0, -83.0), palm=0.2, foot=(-29.0, 27.0), cape=4.0, jaw=4.0)
    slam = ASH.but(x=12.0, y=12.0, lean=17.0, head=(30.0, -86.0), tilt=0.16, sword=(68.0, -34.0), cut=1.9, off=(-37.0, -51.0), palm=4.4, foot=(-33.0, 33.0), cape=-24.0, jaw=8.0)
    plant = ASH.but(y=-3.0, lean=-3.0, head=(4.0, -105.0), tilt=-0.08, sword=(41.0, -58.0), cut=2.9, off=(-49.0, -117.0), palm=0.1, cape=8.0, jaw=6.0)
    throw = ASH.but(x=5.0, y=2.0, lean=9.0, head=(16.0, -98.0), tilt=0.08, sword=(44.0, -54.0), cut=2.9, off=(36.0, -58.0), palm=1.7, cape=-12.0, jaw=10.0)
    if r == MOVE:
        return ASH.but(y=-1 - 2.4 * abs(c.sin), head=(8 + c.sin, -100 - 2 * abs(c.sin)), sword=(49 + 2 * c.cos, -45 + 1.6 * c.sin), cut=2.22 + 0.05 * c.sin,
                       off=(-47 - 3 * c.cos, -38 + 1.5 * c.sin), foot=(-23 + 6 * c.cos, 24 - 6 * c.cos), cape=5 * c.sin)
    if r == BLOW:
        q = swing(ASH, raised, slam, i)
        return q.but(x=q.x + (i % 2) * 1.2) if i in (3, 4) else q
    if r == CALL:
        return swing(ASH, plant, throw, i)
    if r == RUSH:
        low = ASH.but(x=-6.0, y=13.0, lean=16.0, head=(17.0, -84.0), tilt=0.1, sword=(-19.0, -36.0), cut=-1.75, off=(33.0, -49.0), palm=1.3, foot=(-36.0, 24.0), cape=6.0, jaw=4.0)
        fly = low.but(x=6.0, y=7.0, lean=25.0, head=(38.0, -86.0), tilt=0.22, sword=(48.0, -46.0), cut=1.5, off=(-20.0, -52.0), palm=4.6, cape=-34.0, jaw=9.0)
        if i < 3:
            return ASH.to(low, (0.5, 0.9, 1.0)[i])
        return fly.but(y=7 - 4 * abs(c.sin), foot=(-20 + 22 * c.cos, 8 - 22 * c.cos), cape=-34 + 4 * c.sin)
    if c.tired:
        return ASH.but(x=2.0, y=21 + 2 * c.sin, lean=12.0, head=(20.0, -68 + 3 * c.sin), sword=(64.0, -58.0), cut=3.1, off=(-38.0, -31.0), palm=3.0, tilt=0.22, foot=(-32.0, 20.0), cape=-4.0, jaw=5.0)
    return ASH.but(x=-2 + (i % 2) * 2.0, y=2.0, lean=-9.0, head=(-2.0 + (i % 2), -108.0), tilt=-0.16, sword=(63.0, -73.0), cut=0.75, off=(-60.0, -79.0), palm=-0.7, foot=(-30.0, 30.0), cape=12.0, jaw=12.0)


def ash_head(c, gx, gy, jaw, glow, dim):
    """A horned crown welded onto a skull that still screams."""
    w, hot = c.wound, c.heat
    tall = (17 if dim else 42) + 14 * hot + 8 * w
    dance(c, gx - 1, gy - 12, 18, tall, 6, 1)
    for s in (-1, 1):  # Great horns, forward and up.
        broken = w and s < 0
        base = (gx + s * 15 - 1, gy - 8)
        m = (gx + s * 43 - 1, gy + 2)
        tip = (gx + s * 37 - 1, gy - 44)
        if broken:
            c.put(c.limb([base, (gx + s * 25, gy - 9), (gx + s * 29, gy - 15)], 6.6, 5), "bonewhite", 4, "rough")
            c.flat(c.blob(gx + s * 30, gy - 17, 4.6, 2.4, 2, -0.5), "4a3440")
            c.dot(glow, (gx + s * 30, gy - 17), (gx + s * 30 + 1, gy - 17))
        else:
            c.put(c.limb([base, m, tip], 6.8, 0.7), "bonewhite", 4, "rough", bias=0.1)
            for k in range(4):
                t = 0.14 + 0.15 * k
                u = 1 - t
                bx, by = (u * u * base[j] + 2 * u * t * m[j] + t * t * tip[j] for j in (0, 1))
                c.tint(c.limb([(bx - 1, by - 5), (bx + 1, by + 5)], 0.6), "3a2430", 0.7)
        ring = c.blob(base[0] + s, base[1], 4.4, 7.6)
        c.put(ring, "oldgold", 3, "metal")
    c.flat(c.poly((gx - 9, gy + 7), (gx + 16, gy + 7), (gx + 13, gy + 15 + jaw), (gx - 5, gy + 15 + jaw)), "20060c")
    if jaw > 3:
        c.fire(gx + 5, gy + 13 + jaw * 0.6, 6, 5 + jaw, c.p)
    mand = c.poly((gx - 13, gy + 6), (gx - 9, gy + 8), (gx - 6, gy + 13 + jaw), (gx + 11, gy + 13 + jaw), (gx + 15, gy + 8), (gx + 18, gy + 6), (gx + 16, gy + 17 + jaw), (gx + 9, gy + 23 + jaw), (gx - 3, gy + 23 + jaw), (gx - 11, gy + 16 + jaw))
    c.put(mand, "bonewhite" if w == 2 else "obsidian", 4, "rough" if w == 2 else "metal", bias=0.2)
    skull = c.poly((gx - 18, gy - 12), (gx - 11, gy - 20), (gx + 13, gy - 20), (gx + 19, gy - 12), (gx + 20, gy + 2), (gx + 15, gy + 10), (gx - 10, gy + 10), (gx - 17, gy + 2))
    c.put(skull, "bonewhite", 9, "rough", bias=0.1)
    for s, ex in ((-1, gx - 6), (1, gx + 11)):  # Sockets full of embers.
        c.flat(c.poly((ex - s * 6, gy + 1), (ex + s * 6.5, gy - 7), (ex + s * 7, gy - 1), (ex + s * 2, gy + 5), (ex - s * 4, gy + 4.5)), "14060c")
        c.glow(ex, gy - 0.5, glow, 7, 0.55)
        c.flat(c.poly((ex - s * 3.6, gy + 1.5), (ex + s * 4.5, gy - 3.4), (ex + s * 3.5, gy + 1.5), (ex, gy + 2.8)), glow)
        if not dim:
            c.flat(c.blob(ex + 1, gy - 0.2, 1.7, 1.3), "fff6c8")
    c.flat(c.poly((gx + 3, gy + 2), (gx + 6, gy + 8), (gx, gy + 8)), "14060c")
    for k in range(6):
        t = gx - 7 + 4 * k
        c.put(c.poly((t - 1.8, gy + 8), (t + 1.8, gy + 8), (t, gy + 14 + (k % 2) * 2)), "bonewhite", 1.4, bias=0.7)
        c.put(c.poly((t - 1.4, gy + 15 + jaw), (t + 1.6, gy + 15 + jaw), (t + 0.2, gy + 10 + jaw)), "bonewhite", 1.4, bias=0.2)
    # The helm over the brow, with a nose guard, until it breaks.
    helm = c.poly((gx - 21, gy + 3), (gx - 21, gy - 14), (gx - 13, gy - 24), (gx + 14, gy - 24), (gx + 22, gy - 14), (gx + 23, gy + 2), (gx + 17, gy - 7), (gx + 8, gy - 4),
                  (gx + 6, gy + 7), (gx + 2.5, gy + 9), (gx, gy - 4), (gx - 12, gy - 7), (gx - 17, gy + 6))
    if w == 2:  # Split from the brow to the nose.
        helm &= c.xx < gx + 5 - (c.yy - gy) * 0.35 + 2 * abs((c.yy * 0.25) % 2 - 1)
    c.put(helm, "obsidian", 6, "metal", bias=0.45)
    if w < 2:
        c.rim(helm, "oldgold", 2)
    # The crown: seven iron tines, soldered with gold.
    for k in range(7):
        t = -1 + k / 3
        if w == 2 and k > 4 or w and k == 1:
            continue
        n = 17 if k % 2 == 0 else 10
        n += 8 * (k == 3)
        b = (gx + 0.5 + t * 19, gy - 19 - 3 * (1 - t * t))
        c.put(c.poly((b[0] - 3.6, b[1] + 3), (b[0] - 2.6 + t * 2, b[1] - n * 0.5), (b[0] + t * 5, b[1] - n), (b[0] + 2.6 + t * 2, b[1] - n * 0.5), (b[0] + 3.6, b[1] + 3)), "oldgold", 2.2, "metal")
    band = c.poly((gx - 21, gy - 15), (gx - 11, gy - 23), (gx + 13, gy - 23), (gx + 22, gy - 15), (gx + 21, gy - 10), (gx + 11, gy - 16), (gx - 10, gy - 16), (gx - 20, gy - 10))
    if w == 2:
        band &= c.xx < gx + 6
    c.put(band, "oldgold", 2.6, "metal", bias=0.2)
    if w < 2:
        c.orb(gx + 1, gy - 19, 3, ("7a1420", "f0641e", "fff0b0"))
    if w == 1:
        c.crack((gx + 13, gy - 22), (gx + 10, gy - 15), (gx + 15, gy - 9), color=glow, wide=1)
    if w == 2:
        c.crack((gx + 8, gy - 19), (gx + 12, gy - 13), (gx + 10, gy - 8), color=glow, wide=1)


def ashlord(c):
    """A king burned inside his own armour. The furnace in his chest never went out."""
    q = ash_pose(c)
    w, hot = c.wound, c.heat
    dim = c.tired
    x, y = q.x, q.y
    hip, chest = (x, y - 37), (x + q.lean * 0.8, y - 66)
    glow = "b8481c" if dim else "ff8a28"

    # The burning cape, torn into tongues.
    cx, cy = chest[0] - 8, chest[1] - 14
    sway = q.cape
    cloth = c.poly((cx - 16, cy - 2), (cx + 26, cy - 2), (cx + 40 + sway * 0.4, cy + 40), (cx + 46 + sway, -2), (cx - 2 + sway * 1.4, 0), (cx - 56 + sway * 1.8, -4), (cx - 40 + sway, cy + 36))
    cloth = c.ragged(cloth, 20 + 6 * w, 5 + w, 5.0)
    c.put(cloth, "cape", 7, "fold", bias=-0.4)
    low = cloth & ~roll(cloth, 0, -3)
    c.tint(low, "ff7a22", 0.9)
    c.tint(cloth & ~roll(cloth, 0, -6) & ~low, "a82a20", 0.7)
    if w or hot > 0.5:
        for k in range(5):
            c.fire(cx - 46 + 20 * k + sway * 1.4, -7, 5, 11 + 7 * sin(c.p * 2 + k * 2) + 4 * w, c.p + k)

    # The arm without a weapon, behind the body.
    def off_arm():
        s = (chest[0] - 25, chest[1] - 8)
        h = q.off
        e = ((s[0] + h[0]) / 2 - 11, (s[1] + h[1]) / 2 + 5)
        bare = w == 2
        c.put(c.limb([s, e, h], 8.5, 6.5), "lavarock" if bare else "obsidian", 5, "lava" if bare else "metal")
        m = turn(h, np.arctan2(e[0] - h[0], h[1] - e[1]), 12)
        cuff = c.limb([turn(h, np.arctan2(m[0] - h[0], h[1] - m[1]), 7), m], 9, 10.5)
        c.put(cuff, "obsidian", 5, "metal", bias=0.1)
        c.rim(cuff, "oldgold", 2)
        fire = c.row == CALL and c.i < 7
        gauntlet(c, h[0], h[1], q.palm, open_=fire or c.roar or c.row in (MOVE, RUSH))
        if fire:
            r = 5 + 12 * hot if c.winding else 9
            f = turn(h, q.palm, 14 + r * 0.7)
            c.glow(f[0], f[1], "ff8a28", r * 2, 0.4)
            c.fire(f[0], f[1] + r * 0.6, r, r * 2.6, c.p * 2)
            c.orb(f[0], f[1], r * 0.62, ("c03a18", "ffb040", "fffbe0"))
    if q.off[0] < 10:
        off_arm()

    # Legs like pillars.
    for side, fx in ((-1, q.foot[0]), (1, q.foot[1])):
        lift = 0
        if c.row == MOVE:
            lift = 6 * max(0, side * c.sin)
        elif c.row == RUSH and c.i >= 3:
            lift = 9 * max(0, side * c.sin)
        f = (x + fx, -lift)
        knee = ((hip[0] + side * 13 + f[0]) / 2 + 5, (hip[1] + f[1]) / 2 - 2)
        c.put(c.limb([(hip[0] + side * 12, hip[1] + 4), knee], 10, 9), "soot", 5, "metal")
        shin = c.poly((knee[0] - 9, knee[1] - 3), (knee[0] + 9, knee[1] - 4), (f[0] + 11, f[1] - 7), (f[0] - 11, f[1] - 7))
        c.put(shin, "obsidian", 6, "metal")
        c.rim(shin, "oldgold", 2, -0.3)
        c.put(c.poly((f[0] - 13, f[1]), (f[0] - 12, f[1] - 9), (f[0] + 5, f[1] - 11), (f[0] + 20, f[1] - 3), (f[0] + 19, f[1])), "obsidian", 5, "metal", bias=0.2)
        for k in range(3):
            c.spike((f[0] + 8 + 5 * k, f[1] - 4), 1.9, 5, 1.8, "bonewhite")
        kn = c.poly((knee[0] - 9, knee[1] - 4), (knee[0], knee[1] - 13), (knee[0] + 10, knee[1] - 4), (knee[0] + 1, knee[1] + 9))
        c.put(kn, "oldgold", 4, "metal")
        c.tint(c.blob(knee[0] + 0.5, knee[1] - 2, 2.4, 3), "2a0a10", 0.9)

    # Skirt of plates and a torn tabard.
    for k, (a, b) in enumerate(((-24, -13), (24, 13), (-13, -2), (13, 2))):
        s = -1 if k % 2 == 0 else 1
        plate = c.poly((hip[0] + b, hip[1] - 4), (hip[0] + a, hip[1] - 2), (hip[0] + a * 1.22, hip[1] + 17), (hip[0] + (a + b) * 0.56, hip[1] + 24), (hip[0] + b * 1.05, hip[1] + 18))
        c.put(plate, "obsidian", 4, "metal", bias=-0.1)
        c.rim(plate, "oldgold", 2, -0.2)
    tab = c.ragged(c.poly((hip[0] - 8, hip[1] - 2), (hip[0] + 8, hip[1] - 2), (hip[0] + 10 + sway * 0.2, hip[1] + 33), (hip[0] - 9 + sway * 0.2, hip[1] + 34)), 9, 3 + w, 3)
    c.put(tab, "cape", 3, "cloth", bias=0.5)
    c.tint(tab & ~roll(tab, 0, -2), "ff7a22", 0.9)

    # The cuirass with an open furnace for a heart.
    body = c.poly((hip[0] - 16, hip[1] + 2), (chest[0] - 31, chest[1] - 3), (chest[0] - 24, chest[1] - 21), (chest[0] + 25, chest[1] - 21), (chest[0] + 32, chest[1] - 3), (hip[0] + 17, hip[1] + 2))
    c.put(body, "obsidian", 11, "metal", bias=0.0, seed=2)
    c.rim(body, "iron", 2, 0.2)
    c.put(c.box(hip[0] - 18, hip[1] - 4, hip[0] + 18, hip[1] + 4), "oldgold", 3, "metal")
    c.put(c.blob(hip[0] + 1, hip[1], 7.5, 7), "oldgold", 4, "metal", bias=0.3)
    for s in (-2.4, 3.2):
        c.flat(c.blob(hip[0] + 1 + s, hip[1] - 1, 1.7, 2), "1a0810")
    hx, hy = chest[0] + 3, chest[1] + 4
    maw = c.poly((hx - 17, hy - 10), (hx, hy - 15), (hx + 17, hy - 10), (hx + 13, hy + 7), (hx, hy + 18), (hx - 12, hy + 7))
    c.flat(maw, "2a0810")
    beat = 0.5 + 0.5 * sin(c.p * 2)
    for size, col in ((1.0, "6a141c"), (0.84, "b8301c"), (0.64, "f0641e"), (0.42, "ffb040"), (0.2, "fff4b8")):
        k = size * (0.62 if dim else 0.86 + 0.08 * beat + 0.12 * hot)
        c.tint(c.blob(hx, hy + 1, 17 * k, 17 * k, 1.7) & maw, col, 1)
    for s in (-1, 1):  # Iron ribs over the fire.
        for k in range(3):
            if w and s > 0 and k == 1:
                continue
            c.put(c.limb([(hx + s * 19, hy - 9 + 8 * k), (hx + s * 9, hy - 11 + 8 * k), (hx + s * 2.5, hy - 5 + 8 * k)], 2.6, 1.2), "oldgold", 2, "metal")
    if w:
        c.crack((hx + 17, hy - 9), (hx + 22, hy - 14), (hx + 21, hy - 19), color=glow, wide=1.2)
        c.crack((hx - 14, hy + 4), (hx - 20, hy + 8), (hx - 18, hy + 16), (hx - 23, hy + 20), color=glow, wide=1.2)
        c.crack((hx + 12, hy + 8), (hx + 17, hy + 13), (hx + 13, hy + 21), color=glow, wide=1.1)
    if w == 2:
        c.crack((hx - 17, hy - 10), (hx - 23, hy - 6), (hx - 27, hy - 9), color=glow, wide=1.5)
        c.crack((hx, hy + 18), (hx + 3, hy + 25), (hx - 2, hy + 31), color=glow, wide=1.5)

    # Pauldrons: a snarling skull on each shoulder, ringed with spikes.
    def shoulder(s):
        px, py = chest[0] + s * 31, chest[1] - 14
        if w == 2 and s < 0:  # Torn off: the fire comes out here.
            dance(c, px + 3, py + 4, 13, 27, 4, 2)
            c.put(c.blob(px + 3, py + 4, 13, 10, 2.2), "lavarock", 6, "lava", seed=4)
            return
        for k in range(3):
            a = s * (0.15 + 0.5 * k)
            if w and s > 0 and k == 1:
                c.spike(turn((px, py), a, 12), a, 7, 4, "obsidian", 0, "metal")
                continue
            c.spike(turn((px, py), a, 12), a, 20 - 3 * k, 4.4, "obsidian", -s * 0.5, "metal")
        plate = c.blob(px, py, 18.5, 14.5, 2.5) | c.blob(px + s * 3, py + 9, 15, 9, 2.3)
        c.put(plate, "obsidian", 8, "metal", bias=0.25, seed=s)
        c.rim(plate, "oldgold", 3)
        c.put(c.blob(px + s * 1, py + 1, 9.5, 8.6, 2.3), "bonewhite", 5, "rough", bias=-0.2)
        c.put(c.poly((px - 5 + s, py + 7), (px + 6 + s, py + 7), (px + 4 + s, py + 14), (px - 3 + s, py + 14)), "bonewhite", 2.5, bias=-0.6)
        for e in (-4, 4):
            c.flat(c.blob(px + s + e, py + 1, 2.9, 2.5), "16080e")
            c.dot(glow, (px + s + e, py + 1), (px + s + e + 1, py + 1))
        c.flat(c.poly((px + s, py + 4), (px + s + 2, py + 8), (px + s - 2, py + 8)), "16080e")
        for k in range(4):
            c.tint(c.box(px + s - 4.5 + 2.8 * k, py + 9, px + s - 3.6 + 2.8 * k, py + 14), "16080e", 0.9)
    shoulder(-1)
    shoulder(1)

    # The head.
    gx, gy = x + q.head[0], y + q.head[1]
    c.put(c.limb([(chest[0] + 2, chest[1] - 17), (gx - 2, gy + 14)], 11), "soot", 5)
    with c.around(gx, gy + 8, 1.28, q.tilt):
        ash_head(c, gx, gy, q.jaw, glow, dim)

    # The sword arm.
    s = (chest[0] + 30, chest[1] - 6)
    h = q.sword
    e = ((s[0] + h[0]) / 2 + 9, (s[1] + h[1]) / 2 + 7)
    if h[0] < 0:
        e = ((s[0] + h[0]) / 2, (s[1] + h[1]) / 2 + 12)
    cinder_blade(c, h, q.cut, glow=max(0.3 + 0.25 * w, hot) if not dim else 0.1)
    c.put(c.limb([s, e, h], 8.5, 7), "obsidian", 5, "metal")
    b = np.arctan2(e[0] - h[0], h[1] - e[1])
    cuff = c.limb([turn(h, b, 7), turn(h, b, 15)], 9.5, 11)
    c.put(cuff, "obsidian", 5, "metal", bias=0.2)
    c.rim(cuff, "oldgold", 2)
    c.spike(turn(h, b, 15), b + 0.5, 13, 3.4, "obsidian", 0.2, "metal")
    gauntlet(c, h[0], h[1], q.cut + pi / 2)
    if q.off[0] >= 10:
        off_arm()
    # Sparks climb from him all the time.
    for k in range(6 + 5 * w):
        t = (c.p / (2 * pi) + k * 0.381) % 1
        c.dot("ffb040" if k % 2 else "ff6a22", (gx - 42 + (k * 37) % 84 + 4 * sin(c.p + k), -20 - 140 * t))


# ------------------------------------------------------------------ 1: the queen of the deep
QUEEN = Pose(x=0.0, y=0.0, lean=0.0, head=(6.0, -118.0), tilt=0.0, fork=(47.0, -78.0), cut=0.12, orb=(-42.0, -84.0), power=0.3, lift=0.0, sweep=0.0, maw=2.0, hair=0.0)


def queen_pose(c):
    r, i = c.row, c.i
    if r == MOVE:
        return QUEEN.but(x=2 * c.cos, y=-2 + 2.5 * c.sin, head=(6 + c.cos, -119 + 3 * c.sin), fork=(47 + 2 * c.sin, -78 + 3 * c.cos), orb=(-42 - 2 * c.sin, -84 + 3 * c.sin), maw=2 + c.sin, hair=4 * c.sin)
    if r == BLOW:  # The arms of the sea rise behind her like a wave, then fall.
        up = QUEEN.but(x=-10.0, y=-7.0, lean=-9.0, head=(-7.0, -124.0), tilt=-0.14, fork=(44.0, -104.0), cut=-0.45, orb=(-50.0, -72.0), lift=1.0, sweep=-0.35, maw=9.0, hair=8.0)
        hit = QUEEN.but(x=12.0, y=9.0, lean=17.0, head=(29.0, -103.0), tilt=0.2, fork=(66.0, -54.0), cut=1.9, orb=(-32.0, -86.0), lift=0.12, sweep=1.0, maw=12.0, hair=-18.0)
        return swing(QUEEN, up, hit, i)
    if r == CALL:
        up = QUEEN.but(y=-12.0, lean=-3.0, head=(2.0, -128.0), tilt=-0.18, fork=(55.0, -100.0), cut=0.35, orb=(-46.0, -136.0), power=1.0, lift=0.45, maw=5.0, hair=12.0)
        out = QUEEN.but(x=4.0, y=-3.0, lean=8.0, head=(17.0, -116.0), tilt=0.1, fork=(46.0, -56.0), cut=0.5, orb=(50.0, -84.0), power=0.8, lift=0.25, sweep=0.3, maw=10.0, hair=-12.0)
        return swing(QUEEN, up, out, i)
    if r == RUSH:
        low = QUEEN.but(x=-10.0, y=12.0, lean=8.0, head=(4.0, -97.0), tilt=0.12, fork=(26.0, -58.0), cut=1.2, orb=(-44.0, -62.0), lift=0.2, sweep=-0.8, maw=6.0, hair=6.0)
        fly = QUEEN.but(x=14.0, y=8.0, lean=36.0, head=(56.0, -96.0), tilt=0.42, fork=(70.0, -68.0), cut=1.5, orb=(-4.0, -58.0), sweep=-1.7, maw=12.0, hair=-34.0)
        return QUEEN.to(low, (0.5, 0.9, 1.0)[i]) if i < 3 else fly.but(y=8 + 3 * c.sin, hair=-34 + 5 * c.sin)
    if c.tired:
        return QUEEN.but(x=3.0, y=23 + 2 * c.sin, lean=13.0, head=(27.0, -86 + 3 * c.sin), tilt=0.42, fork=(66.0, -60.0), cut=0.06, orb=(-34.0, -40.0), power=0.0, lift=-0.5, maw=5.0, hair=-5.0)
    return QUEEN.but(x=(i % 2) * 2.0, y=-9.0, lean=-6.0, head=(-3.0, -126.0), tilt=-0.24, fork=(64.0, -106.0), cut=0.7, orb=(-62.0, -108.0), power=1.0, lift=0.75, maw=16.0, hair=16.0)


def trident(c, h, a, glow, lit):
    at = lambda t, s: turn(turn(h, a, t), a + pi / 2, s)
    c.put(c.limb([at(-66, 0), at(42, 0)], 2.3), "abyssdeep", 2, "metal", bias=1.1)
    for t in range(-50, 40, 12):
        c.put(c.limb([at(t, -3), at(t + 2, 3)], 1.2), "oldgold", 1, line=False)
    for s in (-1, 1):
        c.put(c.limb([at(38, 0), at(42, 20 * s), at(66, 13 * s)], 3.4, 0.7), "oldgold", 2.4, "metal")
        c.put(c.poly(at(63, 14 * s), at(58, 20 * s), at(56, 15 * s)), "oldgold", 1.2)
    c.put(c.poly(at(40, -4), at(60, -5), at(80, 0), at(60, 5), at(40, 4)), "oldgold", 2.6, "metal", bias=0.3)
    c.orb(*at(41, 0), 4 + lit, ("0c4858", glow, "f0fffa"))


def suckers(c, pts, r, side, n0=3):
    for i in range(n0, len(pts) - 2):
        (x0, y0), (x1, y1) = pts[i], pts[i + 1]
        a = np.arctan2(x1 - x0, y0 - y1) + side * pi / 2
        k = r * (1 - 0.8 * i / len(pts))
        q = turn(pts[i], a, k * 0.5)
        c.tint(c.blob(q[0], q[1], max(1.1, k * 0.36)), "f0a8a0", 0.9)
        c.tint(c.blob(q[0] + 0.4, q[1] + 0.4, max(0.5, k * 0.14)), "4a1030", 0.95)


def queen_head(c, x, y, glow, jaw, dim, hair):
    """A drowned face under a crown of coral. Her lower jaw is not her own."""
    w = c.wound
    # Antlers of coral.
    for s in (-1, 1):
        if w and s < 0:
            c.put(c.limb([(x - 11, y - 14), (x - 17, y - 21)], 4.4, 3.4), "coral", 2.4, "rough")
            continue
        a, m, t = (x + s * 11, y - 14), (x + s * 34, y - 18), (x + s * 30, y - 49)
        c.put(c.limb([a, m, t], 4.8, 1.0), "coral", 2.8, "rough")
        for f, b, n in ((0.38, 1.45, 14), (0.6, 1.0, 14), (0.72, -0.7, 13)):
            u = 1 - f
            q = tuple(u * u * a[j] + 2 * u * f * m[j] + f * f * t[j] for j in (0, 1))
            c.put(c.limb([q, turn(q, s * b, n * 0.6), turn(q, s * b * 0.6, n)], 2.8, 0.8), "coral", 1.8, "rough", bias=0.2)
    # Fins for ears.
    for s in (-1, 1):
        fin = c.poly((x + s * 14, y - 8), (x + s * 33, y - 12), (x + s * 27, y - 3), (x + s * 34, y + 3), (x + s * 26, y + 6), (x + s * 28, y + 14), (x + s * 14, y + 8))
        c.put(fin, "abyss", 2.4, bias=0.2)
        for v in (-10, 2, 12):
            c.scar((x + s * 14, y), (x + s * 29, y + v), wide=0.55)
    # A mouth like a lamprey's, below the pale mask.
    c.put(c.blob(x + 1, y + 13 + jaw * 0.5, 14, 11 + jaw * 0.55, 2.2), "abyss", 5, "rough")
    c.flat(c.blob(x + 2, y + 13 + jaw * 0.6, 9.5, 5.5 + jaw * 0.6, 2.2), "1c0416")
    c.glow(x + 2, y + 14 + jaw * 0.6, "c0285c", 6 + jaw * 0.4, 0.5)
    for k in range(12):
        a = k * pi / 6 + 0.2
        q = (x + 2 + 9.6 * sin(a), y + 13 + jaw * 0.6 - (5.4 + jaw * 0.6) * cos(a))
        c.put(c.poly((q[0] - 1.8 * cos(a), q[1] - 1.8 * sin(a)), (q[0] + 1.8 * cos(a), q[1] + 1.8 * sin(a)), (q[0] - (4.2 + jaw * 0.12) * sin(a), q[1] + (4.2 + jaw * 0.12) * cos(a))), "bonewhite", 1, bias=0.8)
    face = c.poly((x - 15, y - 10), (x - 9, y - 19), (x + 11, y - 19), (x + 17, y - 10), (x + 17, y + 1), (x + 11, y + 9), (x + 5, y + 12), (x - 3, y + 12), (x - 9, y + 9), (x - 15, y + 1))
    if w == 2:
        face &= ~c.poly((x + 5, y + 13), (x + 7, y + 4), (x + 3, y - 1), (x + 9, y - 9), (x + 6, y - 14), (x + 13, y - 22), (x + 30, y - 20), (x + 25, y + 15))
        c.put(c.blob(x + 9, y - 4, 9.5, 13), "abyss", 5, "rough", bias=0.3)
        for ex, ey, r in ((x + 9, y - 10, 2.4), (x + 14, y - 5, 2), (x + 9, y + 3, 1.8)):
            c.flat(c.blob(ex, ey, r + 1.2), "10040e")
            c.flat(c.blob(ex, ey, r), glow)
            c.dot("ffffff", (ex, ey))
    c.put(face, "drowned", 7, bias=0.5)
    eyes = ((-1, x - 6),) if w == 2 else ((-1, x - 6), (1, x + 9))
    for s, ex in eyes:  # Pits under a hard brow, with a cold spark in each.
        c.flat(c.poly((ex - s * 5.8, y + 2), (ex + s * 6, y - 7.5), (ex + s * 6.6, y - 1), (ex + s * 3, y + 5), (ex - s * 3.6, y + 6)), "07060f")
        c.tint(c.poly((ex + s * 6, y + 4), (ex + s * 7.4, y + 1), (ex + s * 3, y + 10), (ex + s * 1, y + 9)), "2a3350", 0.65)
        if not dim:
            c.glow(ex + s, y - 0.4, glow, 6, 0.4)
        c.flat(c.poly((ex - s * 3, y + 2.2), (ex + s * 4.4, y - 2.8), (ex + s * 3.4, y + 1.6), (ex, y + 3.2)), glow if not dim else "2f6a70")
        if not dim:
            c.flat(c.blob(ex + 0.7, y + 0.6, 1.4, 1.1), "ffffff")
        for k in (-2.2, 1.2):  # Black tears.
            c.tint(c.limb([(ex + k, y + 5), (ex + k * 1.2, y + 11)], 0.6), "07060f", 0.95)
    c.tint(c.limb([(x + 1.6, y + 3), (x + 0.6, y + 6)], 0.6) | c.limb([(x + 3.4, y + 3), (x + 4.2, y + 6)], 0.6), "07060f", 0.9)
    c.scar((x - 13, y - 9), (x - 8, y - 6), (x - 9, y - 12))
    if w:
        c.crack((x - 3, y - 18), (x + 1, y - 11), (x - 2, y - 6), (x + 2, y + 2), color=glow, core="ffffff", wide=0.7)
    # A pale tiara grown out of teeth.
    for k in range(7):
        t = -1 + k / 3
        if w == 2 and k > 4:
            continue
        b = (x + 1 + t * 15, y - 15 - 4 * (1 - t * t))
        c.put(c.poly((b[0] - 3, b[1] + 3), (b[0] + t * 5, b[1] - (15 if k % 2 else 9) - 6 * (k == 3)), (b[0] + 3, b[1] + 3)), "oldgold", 1.8, "metal")
    band = c.poly((x - 16, y - 9), (x - 9, y - 18), (x + 11, y - 18), (x + 18, y - 9), (x + 16, y - 6), (x + 9, y - 13), (x - 8, y - 13), (x - 14, y - 6))
    if w == 2:
        band &= c.xx < x + 6
    c.put(band, "oldgold", 2.2, "metal")
    # The lure hangs in front, as on the fish of the dark.
    tip = (x + 27 + hair * 0.25, y - 22 + 2 * c.sin)
    c.flat(c.limb([(x + 1, y - 19), (x + 14, y - 46), tip], 0.9, 0.7), "2f6a5c")
    c.orb(tip[0], tip[1], 4.4 if not dim else 2.4, ("0c4858", glow, "f4fffa"))


def abyssqueen(c, pose=None):
    q, w, hot, dim = pose or queen_pose(c), c.wound, c.heat, c.tired
    glow = "4a8a90" if dim else ("7affdc" if w < 2 else "ff6ab0")
    x, y = q.x, q.y
    hip, chest = (x + q.lean * 0.2, y - 46), (x + q.lean, y - 84)

    def tentacles(back):
        spec = (((-1, 2.05, 100, 0.0), (1, 2.05, 100, 1.4), (-1, 2.5, 78, 2.2), (1, 2.5, 80, 3.1)) if back else
                ((-1, 2.2, 88, 0.6), (1, 2.2, 90, 2.0), (-1, 2.62, 66, 1.2), (1, 2.62, 68, 2.8)))
        for k, (s, a, long, ph) in enumerate(spec):
            root = (hip[0] + s * (15 if back else 20 - 4 * (k > 1)), hip[1] + (8 if back else 16))
            curl, wave = -s * 1.35, 0.35
            a = s * a
            if q.sweep < 0:  # Streams behind her.
                a, curl = a + (s > 0) * -q.sweep * 0.75 - (s < 0) * -q.sweep * 0.05, curl * (1 + q.sweep * 0.55) + q.sweep * 0.35 * (s > 0)
            if q.sweep > 0 and s > 0:
                a, curl, long = a - 0.6 * q.sweep, curl + 0.9 * q.sweep, long * (1 + 0.32 * q.sweep)
            if back and q.lift > 0:  # Rises like a wave about to break.
                a, curl, long = mix(a, s * (0.5 if k < 2 else 1.05), q.lift), mix(curl, s * (1.9 if k < 2 else 1.3), q.lift), long * (1 + (0.62 if k < 2 else 0.5) * q.lift)
            pts = arm_of(root, a, long, curl, wave, c.p + ph)
            pts = [(px, min(py, 3.0 - 0.15 * (px - x) * 0)) for px, py in pts]
            fat = 12.5 if back else 10
            if w and k == 0 and back or w == 2 and k == 2 and not back:  # Cut off, still bleeding light.
                pts = pts[:8]
                tube(c, pts, fat, 6.5, "abyssdeep" if back else "abyss", 6, "rough", seed=k)
                c.glow(*pts[-1], glow, 8, 0.6)
                c.flat(c.blob(pts[-1][0], pts[-1][1], 4.6), "c0285c")
                continue
            tube(c, pts, fat, 1.0, "abyssdeep" if back else "abyss", 6, "rough", bias=0.2 if back else 0.1, seed=k, power=0.8)
            suckers(c, pts, fat, s if not (back and q.lift > 0.5) else -s)
            if not back:
                for j in (3, 5, 7):
                    c.tint(c.blob(pts[j][0] - 2 * s, pts[j][1] - 1.5, 1.6), glow, 0.55 + 0.4 * hot)

    # Hair like kelp in a slow current.
    gx, gy = x + q.head[0], y + q.head[1]
    for k in range(7):
        a = pi + (k - 3) * 0.3
        pts = arm_of((gx + (k - 3) * 5, gy - 8), a - 0.02 * q.hair, 74 + 9 * (k % 3), -(k - 3) * 0.18 - 0.02 * q.hair, 0.4, c.p + k * 0.9)
        tube(c, pts, 6.4, 1.2, "kelp", 3.4, "fur", bias=0.4 if k % 2 else 0.0, seed=k)
    tentacles(True)

    def arm(s, h, fat=5.2):
        sh = (chest[0] + s * 21, chest[1] - 9)
        e = ((sh[0] + h[0]) / 2 + s * 8, (sh[1] + h[1]) / 2 + 9)
        c.put(c.limb([sh, e, h], fat, fat * 0.72), "drowned", 3.4, bias=-0.1)
        fin = c.poly((e[0] + s * 1, e[1] - 4), (e[0] + s * 15, e[1] + 1), (e[0] + s * 7, e[1] + 4), (e[0] + s * 11, e[1] + 11), (e[0] - s * 1, e[1] + 6))
        c.put(fin, "abyss", 1.8, bias=0.3)
        c.put(c.blob(h[0], h[1], 5.4, 5), "drowned", 3)
        return e

    def claws(h, a):
        for k in range(4):
            b = a + (k - 1.5) * 0.45
            m = turn(h, b, 8)
            c.put(c.limb([h, m, turn(m, b + 0.4, 8)], 2, 0.6), "drowned" if k % 2 else "drowned", 1.4, bias=0.3)

    # A second pair of arms, thin and black, folded behind the first.
    for s in (-1, 1):
        root = (chest[0] + s * 14, chest[1] + 2)
        spread = q.lift * 14 + hot * 8
        el, h = (root[0] + s * (20 + spread * 0.4), root[1] + 6 - spread), (root[0] + s * (15 + spread), root[1] + 24 - spread * 2.2 + 2 * c.sin)
        c.put(c.limb([root, el, h], 3.8, 2.2), "abyssdeep", 2.4, "rough", bias=0.5)
        for k in range(4):
            c.put(c.limb([h, turn(h, s * (2.8 - 0.5 * k) - spread * 0.03 * s, 11)], 1.4, 0.5), "abyssdeep", 1, bias=0.8)
    if q.orb[0] < 20:
        e = arm(-1, (x + q.orb[0], y + q.orb[1]))

    # Her body, and the mouth that opens in it.
    skirt = c.poly((hip[0] - 16, hip[1] - 9), (hip[0] + 16, hip[1] - 9), (hip[0] + 29, hip[1] + 21), (hip[0] + 13, hip[1] + 29), (hip[0], hip[1] + 24), (hip[0] - 13, hip[1] + 29), (hip[0] - 29, hip[1] + 21))
    c.put(skirt, "abyss", 9, "scale", bias=-0.2)
    c.rim(skirt, "oldgold", 2, -0.4)
    body = c.poly((hip[0] - 14, hip[1] - 4), (chest[0] - 13, chest[1] + 16), (chest[0] - 21, chest[1] - 12), (chest[0] - 10, chest[1] - 21), (chest[0] + 10, chest[1] - 21), (chest[0] + 21, chest[1] - 12), (chest[0] + 13, chest[1] + 16), (hip[0] + 14, hip[1] - 4))
    c.put(body, "drowned", 8, bias=-0.4)
    shell = c.poly((chest[0] - 21, chest[1] - 13), (chest[0] - 9, chest[1] - 19), (chest[0], chest[1] - 10), (chest[0] + 9, chest[1] - 19), (chest[0] + 21, chest[1] - 13), (chest[0] + 18, chest[1] + 3), (chest[0], chest[1] + 10), (chest[0] - 18, chest[1] + 3))
    c.put(shell, "abyssdeep", 5, "metal", bias=0.7)
    c.rim(shell, "oldgold", 2)
    c.orb(chest[0], chest[1] - 5, 3.6 + hot, ("0c4858", glow, "ffffff"))
    for s in (-1, 1):  # Gills.
        for k in range(3):
            c.tint(c.limb([(chest[0] + s * 7, chest[1] + 9 + 4 * k), (chest[0] + s * 12, chest[1] + 7 + 4 * k)], 0.8), "a8285c", 0.95)
    mx, my, gape = hip[0] + q.lean * 0.2, hip[1] - 1, 5 + q.maw * 0.8
    lips = c.blob(mx, my, 13 + gape * 0.55, 7 + gape, 2.1)
    c.put(lips, "coral", 4, "rough", bias=-0.6)
    c.flat(c.blob(mx, my, 10.5 + gape * 0.5, 4.4 + gape, 2.1), "1c0416")
    c.glow(mx, my + 2, "c0285c" if not hot else glow, 9 + gape * 0.5, 0.5)
    for k in range(9):
        t = -1 + k / 4
        ww, hh = 10.5 + gape * 0.5, 4.4 + gape
        yy = hh * max(0.15, 1 - t * t) ** 0.5
        n = 5.5 + gape * 0.45
        for sgn in (-1, 1):
            c.put(c.poly((mx + t * ww - 1.8, my + sgn * yy), (mx + t * ww + 1.8, my + sgn * yy), (mx + t * ww * 0.88, my + sgn * (yy - n * (1 - 0.4 * abs(t))))), "bonewhite", 1.2, bias=0.6)
    tentacles(False)
    # A collar of gold and pearls, then the head.
    c.put(c.limb([(chest[0], chest[1] - 16), (gx, gy + 12)], 7), "drowned", 4, bias=-0.8)
    for s in (-1, 1):
        sh = (chest[0] + s * 19, chest[1] - 15)
        for k in range(4):
            c.spike(sh, s * (0.35 + 0.42 * k), 19 - 2 * k, 3.4, "coral", s * 0.3)
        plate = c.blob(sh[0], sh[1], 11, 9, 2.4)
        c.put(plate, "abyssdeep", 5, "metal", bias=0.7)
        c.rim(plate, "oldgold", 2)
    h = (x + q.fork[0], y + q.fork[1])
    arm(1, h)
    with c.around(gx, gy + 8, 1.3, q.tilt):
        queen_head(c, gx, gy, glow, q.maw * 0.8, dim, q.hair)
    trident(c, h, q.cut, glow, hot * 2)
    for k in range(4):
        c.put(c.blob(h[0] - 3 + 2.4 * k, h[1] + 1.5 * (k % 2), 2, 2.6), "drowned", 1.4, bias=0.4)
    o = (x + q.orb[0], y + q.orb[1])
    if q.orb[0] >= 20:
        arm(-1, o)
    claws(o, 0.1 if q.power > 0.4 else -2.7)
    if q.power > 0.2:
        r = 3 + 9 * q.power
        u = (o[0], o[1] - 9 - r)
        c.orb(u[0], u[1], r, ("0c4858", glow, "f4fffa"))
        for k in range(5):
            a = c.p + k * 2 * pi / 5
            c.flat(c.blob(u[0] + (r + 7) * cos(a), u[1] + (r + 7) * 0.5 * sin(a), 1.7), "d8fff4")
    for k in range(9):  # Bubbles.
        t = (c.p / (2 * pi) + k * 0.271) % 1
        c.tint(c.blob(x - 60 + (k * 47) % 120, -10 - 120 * t, 1 + k % 3), "b8fff0", 0.6)


# ------------------------------------------------------------------ 2: death under the eclipse
DEATH = Pose(x=0.0, y=-14.0, lean=0.0, head=(8.0, -112.0), tilt=0.06, scythe=(41.0, -66.0), cut=0.16, free=(-37.0, -56.0), palm=3.6, trail=0.0, halo=0.0, jaw=1.0, open=0.0)


def death_pose(c):
    r, i = c.row, c.i
    if r == MOVE:
        return DEATH.but(y=-15 + 5 * c.sin, head=(8 + c.sin, -112 + 1.5 * c.cos), scythe=(41 + 2 * c.cos, -66 + 2 * c.sin), cut=0.16 + 0.05 * c.sin, free=(-37 - 2 * c.sin, -56 + 3 * c.cos), trail=6 * c.sin)
    if r == BLOW:  # Draws the blade far behind him, then mows.
        back = DEATH.but(x=-8.0, y=-24.0, lean=-10.0, head=(-1.0, -117.0), tilt=-0.1, scythe=(-20.0, -100.0), cut=-1.05, free=(-38.0, -66.0), palm=3.4, trail=12.0, halo=0.7, jaw=5.0)
        mow = DEATH.but(x=14.0, y=-7.0, lean=20.0, head=(32.0, -97.0), tilt=0.28, scythe=(44.0, -60.0), cut=1.42, free=(-30.0, -92.0), palm=-1.0, trail=-26.0, halo=0.7, jaw=9.0)
        return swing(DEATH, back, mow, i)
    if r == CALL:
        up = DEATH.but(y=-30.0, lean=-2.0, head=(4.0, -114.0), tilt=-0.16, scythe=(52.0, -72.0), cut=0.3, free=(-47.0, -124.0), palm=0.0, halo=1.0, jaw=7.0, open=0.6)
        out = DEATH.but(x=3.0, y=-20.0, lean=8.0, head=(17.0, -109.0), tilt=0.14, scythe=(46.0, -62.0), cut=0.4, free=(52.0, -104.0), palm=1.5, trail=-14.0, halo=1.0, jaw=10.0, open=0.4)
        return swing(DEATH, up, out, i)
    if r == RUSH:
        low = DEATH.but(x=-10.0, y=-10.0, lean=4.0, head=(6.0, -98.0), tilt=0.1, scythe=(-28.0, -60.0), cut=-1.9, free=(26.0, -70.0), palm=1.2, trail=10.0, halo=0.5, jaw=5.0)
        fly = DEATH.but(x=16.0, y=-14.0, lean=40.0, head=(56.0, -88.0), tilt=0.5, scythe=(8.0, -58.0), cut=-1.35, free=(78.0, -58.0), palm=1.5, trail=-58.0, halo=0.6, jaw=10.0)
        return DEATH.to(low, (0.5, 0.9, 1.0)[i]) if i < 3 else fly.but(y=-14 + 3 * c.sin, trail=-58 + 6 * c.sin)
    if c.tired:
        return DEATH.but(x=-2.0, y=9 + 2 * c.sin, lean=14.0, head=(25.0, -82 + 3 * c.sin), tilt=0.45, scythe=(58.0, -62.0), cut=0.05, free=(-32.0, -34.0), palm=3.2, halo=-0.6, jaw=4.0)
    return DEATH.but(x=(i % 2) * 2.0, y=-27.0, lean=-7.0, head=(0.0, -116.0), tilt=-0.24, scythe=(62.0, -92.0), cut=0.85, free=(-62.0, -98.0), palm=-0.6, halo=1.0, jaw=13.0, open=1.0)


def scythe(c, h, a, glow, lit):
    with c.around(h[0], h[1], 1.0, a):
        x, y = h
        c.put(c.limb([(x + 4, y + 58), (x - 3, y), (x + 1, y - 62)], 2.7), "wood", 2, "rough", bias=0.1)
        for v in (-50, -34, -6, 12, 40):
            c.put(c.box(x - 4.4, y + v, x + 3.6, y + v + 3), "silver", 1.4, "metal", line=False)
        c.spike((x + 4, y + 57), pi, 13, 3.4, "silver", 0, "metal")
        outer = c.blob(x + 21, y - 22, 66, 58, 2.0)
        inner = c.blob(x + 12, y - 5, 66, 58, 2.0)
        blade = outer & ~inner & (c.xx > x - 8) & (c.yy < y - 8)
        c.put(blade, "silver", 6, "metal", bias=0.3)
        edge = blade & (roll(inner, 0, -3) | roll(inner, -2, -2))
        c.tint(edge, "ffffff" if lit < 0.6 else glow, 0.85)
        spine = c.blob(x + 21, y - 22, 66, 58, 2.0) & ~c.blob(x + 20, y - 18, 65, 57, 2.0) & blade
        c.tint(spine, "2a2448", 0.75)
        for k in range(3):  # Runes in the steel.
            q = (x + 14 + 15 * k, y - 71 + 1.5 * k * k)
            c.crack((q[0], q[1] - 2), (q[0] + 3, q[1] + 1), (q[0], q[1] + 4), color=glow, core="ffffff", wide=0.7)
        c.put(c.poly((x - 5, y - 70), (x - 26, y - 82), (x - 18, y - 67), (x - 25, y - 60), (x - 5, y - 58)), "silver", 3, "metal")
        c.put(c.blob(x + 0.5, y - 65, 8, 9, 2.4), "grave", 4, "rough")
        for s in (-3, 3):
            c.flat(c.blob(x + 0.5 + s, y - 65, 2.1, 2.3), "0c0618")
            c.dot(glow, (x + s, y - 65))


def bony(c, a, e, h, fat=3.0, name="grave"):
    c.put(c.limb([a, e], fat, fat * 0.8), name, 1.8, "rough")
    c.put(c.blob(e[0], e[1], fat * 1.25), name, 2)
    for k in (-1, 1):
        n = np.arctan2(h[0] - e[0], e[1] - h[1]) + pi / 2
        c.put(c.limb([turn(e, n, k * 1.6), turn(h, n, k * 1.4)], fat * 0.5), name, 1.2, line=False)


def finger(c, h, a, spread=1.0, long=15, name="grave"):
    c.put(c.blob(h[0], h[1], 4.6, 4.4), name, 2.4, "rough")
    for k in range(5):
        b = a + (k - 2) * 0.36 * spread
        m = turn(h, b, long * 0.5)
        t = turn(m, b + 0.3, long * 0.62)
        c.put(c.limb([h, m], 1.5, 1.3), name, 1, bias=0.2)
        c.put(c.limb([m, t], 1.4, 0.5), name, 1, bias=0.5)


def death_skull(c, x, y, glow, jaw, dim):
    w = c.wound
    if w == 2:
        for s in (-1, 1):  # Antlers, once the hood is gone.
            a, m, t = (x + s * 9, y - 15), (x + s * 34, y - 24), (x + s * 27, y - 58)
            c.put(c.limb([a, m, t], 4, 0.8), "grave", 2.4, "rough")
            for f, b, n in ((0.35, 1.5, 15), (0.55, 1.05, 16), (0.72, -0.6, 13)):
                u = 1 - f
                q = tuple(u * u * a[j] + 2 * u * f * m[j] + f * f * t[j] for j in (0, 1))
                c.put(c.limb([q, turn(q, s * b, n)], 2.3, 0.6), "grave", 1.5, "rough")
        for k in range(5):
            c.fire(x - 10 + 5.5 * k, y - 15, 5, 17 + 7 * sin(c.p * 2 + k * 2), c.p + k, ("2a1458", "7a3cc8", "d08cff", "ffffff"), (24, 10, 44))
    else:
        hood = c.poly((x - 21, y + 21), (x - 26, y - 2), (x - 21, y - 22), (x - 8, y - 33), (x - 14, y - 44), (x + 6, y - 35), (x + 19, y - 24), (x + 25, y - 6), (x + 22, y + 16), (x + 8, y + 26), (x - 9, y + 27))
        c.put(hood, "shroud", 8, "fold", bias=0.3)
        hole = c.poly((x - 13, y + 17), (x - 16, y - 3), (x - 10, y - 18), (x + 6, y - 22), (x + 17, y - 12), (x + 20, y + 3), (x + 15, y + 17), (x + 3, y + 23))
        c.flat(hole, "07040f")
        c.rim(hood, "silver", 2, -0.6)
        c.flat(hole, "07040f")
    c.flat(c.poly((x - 7, y + 7), (x + 13, y + 7), (x + 11, y + 14 + jaw), (x - 3, y + 14 + jaw)), "14061e")
    if hot := c.heat > 0.5:
        c.glow(x + 4, y + 12, glow, 7, 0.6)
    mand = c.poly((x - 11, y + 4), (x - 6, y + 8), (x - 3, y + 12 + jaw), (x + 10, y + 12 + jaw), (x + 13, y + 7), (x + 16, y + 4), (x + 14, y + 15 + jaw), (x + 7, y + 21 + jaw), (x - 1, y + 21 + jaw), (x - 9, y + 14 + jaw))
    c.put(mand, "grave", 3, "rough", bias=-0.3)
    head = c.poly((x - 14, y - 9), (x - 8, y - 18), (x + 9, y - 19), (x + 16, y - 10), (x + 17, y + 1), (x + 13, y + 6), (x + 11, y + 10), (x - 6, y + 10), (x - 8, y + 6), (x - 14, y + 1))
    c.put(head, "grave", 7, "rough", bias=0.5)
    for s, ex in ((-1, x - 5), (1, x + 9)):
        c.flat(c.poly((ex - s * 5.5, y + 1), (ex + s * 5, y - 7), (ex + s * 6, y - 1), (ex + s * 3, y + 4.6), (ex - s * 3, y + 5)), "0a0414")
        c.glow(ex, y, glow, 7, 0.5)
        c.flat(c.blob(ex + 0.4, y + 0.2, 2.6 if not dim else 1.4, 1.8 if not dim else 1), glow)
        if not dim:
            c.flat(c.blob(ex + 0.8, y, 1.1), "ffffff")
    c.flat(c.poly((x + 2.4, y + 2), (x + 5, y + 7), (x, y + 7)), "0a0414")
    for k in range(7):
        t = x - 5 + 2.7 * k
        c.tint(c.box(t, y + 8, t + 0.9, y + 11), "14061e", 0.9)
        c.put(c.poly((t - 1, y + 13 + jaw), (t + 1.2, y + 13 + jaw), (t, y + 9.6 + jaw)), "grave", 1, bias=0.5, line=False)
    c.scar((x - 9, y - 16), (x - 6, y - 10), (x - 9, y - 7))
    if w:
        c.crack((x + 6, y - 18), (x + 3, y - 11), (x + 7, y - 7), color=glow, core="ffffff", wide=0.8)


def reaper(c, armed=True):
    q, w, hot, dim = death_pose(c), c.wound, c.heat, c.tired
    glow = "7a4a9a" if dim else "d68cff"
    x, y = q.x, q.y
    hip, chest = (x + q.lean * 0.2, y - 38), (x + q.lean, y - 80)
    # The dark sun stands behind him, wherever he goes.
    sx, sy, r = chest[0] - 7, chest[1] - 26, 47 + 5 * q.halo
    if not dim:
        for rr, k in ((r + 13, 0.16), (r + 8, 0.25), (r + 4, 0.35)):
            pass
    rays = 16
    for k in range(rays):
        a = 2 * pi * k / rays + 0.12 * sin(c.p) + c.p / rays * (c.row == CALL)
        if w and k in (12, 13) or w == 2 and k in (3, 8, 9):
            continue
        n = (17 if k % 2 == 0 else 9) + 6 * q.halo + 2 * sin(c.p * 2 + k)
        b = turn((sx, sy), a, r - 1)
        tip = turn((sx, sy), a + 0.05, r + max(3, n))
        c.put(c.poly(turn(b, a + pi / 2, 4.6), tip, turn(b, a - pi / 2, 4.6)), "silver" if k % 2 == 0 else "shroudlight", 2, "metal")
    ring = c.blob(sx, sy, r) & ~c.blob(sx, sy, r - 8)
    if w:
        ring &= ~c.poly((sx - 60, sy - 34), (sx - 26, sy - 26), (sx - 36, sy - 6), (sx - 66, sy - 8))
    if w == 2:
        ring &= ~c.poly((sx + 30, sy + 10), (sx + 70, sy + 4), (sx + 60, sy + 34), (sx + 26, sy + 28))
    c.flat(c.blob(sx, sy, r - 7), "090512")
    c.tint(c.blob(sx, sy, r - 7) & ~c.blob(sx + 4, sy + 4, r - 9), glow, 0.75)
    c.put(ring, "silver", 4, "metal", bias=-0.3)
    for k in range(12):
        a = 2 * pi * k / 12
        c.tint(c.limb([turn((sx, sy), a, r - 6), turn((sx, sy), a, r - 2)], 0.7), "160e2c", 0.9)
    for k in range(3 + 2 * int(hot * 2)):  # Souls circle in the dark.
        a = c.p * 1 + k * 2.1
        c.tint(c.blob(sx + 28 * cos(a), sy + 28 * sin(a), 1.4), "ffffff", 0.8)

    # Three layers of shroud, torn to nothing at the hem.
    def robe(wide, low, name, seed, k, bias):
        t = q.trail * k
        pts = [(chest[0] - 17, chest[1] - 14), (chest[0] + 17, chest[1] - 14), (chest[0] + 21, chest[1] + 12)]
        n = 7
        hem = []
        for j in range(n + 1):
            u = 1 - 2 * j / n
            hem.append((hip[0] + u * wide + t * (1.15 - 0.3 * u) + 3 * sin(c.p + j * 1.3 + seed), y + low - (0 if j % 2 else 17) + abs(q.trail) * 0.24 * (0.5 - u)))
        pts += [(hip[0] + wide * 0.62 + t * 0.4, hip[1] + 8)] + hem + [(hip[0] - wide * 0.72 + t * 0.55, hip[1] + 6), (chest[0] - 22, chest[1] + 12)]
        m = c.put(c.ragged(c.poly(*pts), 7, seed, 2.6), name, 7, "fold", bias=bias, seed=seed)
        c.tint(m & ~roll(m, 0, -2), glow, 0.5)
        return m
    robe(46 + 5 * w, 16, "shroud", 1, 1.25, -0.5)
    if q.free[0] < 20:
        free(c, q, chest, x, y, glow)
    robe(35, 10, "shroudlight", 4, 0.95, -0.7)
    # Ribs show where the cloth has rotted away.
    wide = 9 + 6 * q.open + 3 * (w == 2)
    gap = c.poly((chest[0] - wide, chest[1] - 12), (chest[0] + wide + 4, chest[1] - 12), (chest[0] + wide + 1, chest[1] + 15), (hip[0] + 4, hip[1] + 5), (chest[0] - wide + 4, chest[1] + 15))
    c.flat(gap, "08040f")
    if hot > 0.4 or w == 2:
        c.glow(chest[0] + 2, chest[1] + 5, glow, 13, 0.55)
        c.flat(c.blob(chest[0] + 2, chest[1] + 5, 4 + 2 * hot), glow)
        c.flat(c.blob(chest[0] + 2, chest[1] + 5, 2 + hot), "ffffff")
    c.put(c.limb([(chest[0] + 2, chest[1] - 12), (hip[0] + 3, hip[1] + 2)], 1.9), "grave", 1.6, "rough")
    for k in range(5):
        v = chest[1] - 9 + 6 * k
        u = wide + 2 - 1.1 * k
        for s in (-1, 1):
            c.put(c.limb([(chest[0] + 2, v), (chest[0] + 2 + s * u, v - 2), (chest[0] + 2 + s * u * 0.8, v + 5)], 1.5, 0.9), "grave", 1.2, bias=-0.1)
    for s in (-1, 1):  # A heavy mantle with a chain across.
        mant = c.poly((chest[0] + s * 4, chest[1] - 21), (chest[0] + s * 21, chest[1] - 21), (chest[0] + s * 34, chest[1] - 7), (chest[0] + s * 30, chest[1] + 9), (chest[0] + s * 21, chest[1] + 1), (chest[0] + s * 15, chest[1] + 11), (chest[0] + s * 9, chest[1] - 4))
        c.put(mant, "shroudlight", 5, "cloth", bias=0.1)
        c.rim(mant, "silver", 2, -0.5)
        c.put(c.blob(chest[0] + s * 23, chest[1] - 14, 7, 6.6), "grave", 3.4, "rough")
        for d in (-2.4, 2.4):
            c.flat(c.blob(chest[0] + s * 23 + d, chest[1] - 14, 1.5, 1.7), "0a0414")
    for k in range(9):
        t = k / 8
        c.put(c.blob(chest[0] - 20 + 40 * t, chest[1] - 8 + 14 * (1 - (2 * t - 1) ** 2), 2.4, 1.8), "silver", 1.2, "metal")
    if w == 2:  # Two more arms were folded inside.
        for s in (-1, 1):
            a = (chest[0] + s * 12, chest[1] + 5)
            up = 12 * hot
            e = (a[0] + s * 24, a[1] + 11 - up)
            h = (a[0] + s * 38, a[1] - 4 - up * 1.4 + 3 * c.sin)
            bony(c, a, e, h, 2.5)
            finger(c, h, s * 0.6, 1, 12)
    gx, gy = x + q.head[0], y + q.head[1]
    h = (x + q.scythe[0], y + q.scythe[1])
    s = (chest[0] + 24, chest[1] - 4)
    e = ((s[0] + h[0]) / 2 + 9, (s[1] + h[1]) / 2 + 13)
    sleeve = c.ragged(c.poly((s[0] - 9, s[1] - 7), (s[0] + 8, s[1] - 6), mix(s, e, 0.9), (mix(s, e, 0.75)[0] - 5, mix(s, e, 0.75)[1] + 19), (s[0] - 10, s[1] + 10)), 7, 9, 2.4)
    c.put(sleeve, "shroudlight", 4, "fold")
    with c.around(gx, gy + 8, 1.2, q.tilt):
        death_skull(c, gx, gy, glow, q.jaw, dim)
    if armed:
        scythe(c, h, q.cut, glow, hot)
    bony(c, mix(s, e, 0.6), e, h, 3.4)
    finger(c, h, q.cut + pi / 2, 0.5, 9)
    if q.free[0] >= 20:
        free(c, q, chest, x, y, glow)
    for k in range(7 + 3 * w):  # Motes of night.
        t = (c.p / (2 * pi) + k * 0.31) % 1
        c.dot(glow, (x - 50 + (k * 41) % 100 + q.trail * 0.4, -4 - 60 * t))


def free(c, q, chest, x, y, glow):
    s, h = (chest[0] - 22, chest[1] - 8), (x + q.free[0], y + q.free[1])
    e = ((s[0] + h[0]) / 2 - 9, (s[1] + h[1]) / 2 + 13)
    bony(c, s, e, h, 3.4)
    c.put(c.ragged(c.poly((s[0] - 8, s[1] - 6), (s[0] + 9, s[1] - 7), (s[0] + 10, s[1] + 10), (mix(s, e, 0.8)[0] + 4, mix(s, e, 0.8)[1] + 18), mix(s, e, 0.95)), 7, 3, 2.4), "shroudlight", 4, "cloth")
    finger(c, h, q.palm, 1.2)
    if c.row == CALL:
        r = 4 + 9 * c.heat
        u = turn(h, q.palm, 14 + r)
        c.glow(u[0], u[1], glow, r * 2, 0.45)
        c.flat(c.blob(u[0], u[1], r + 1.6), glow)
        c.flat(c.blob(u[0], u[1], r), "0a0414")
        c.flat(c.blob(u[0] - r * 0.3, u[1] - r * 0.3, r * 0.25), "ffffff")


# ------------------------------------------------------------------ 3: the golden scorpion
STING = Pose(x=0.0, y=0.0, lean=0.0, head=(34.0, -58.0), tilt=0.0, near=(62.0, -26.0), aim=1.75, far=(74.0, -62.0), aim2=1.3, gape=0.35, tail=(-0.95, 2.95), reach=1.0, jaw=1.0, tuck=0.0)


def sting_pose(c):
    r, i = c.row, c.i
    if r == MOVE:
        return STING.but(y=-1 - 1.6 * abs(c.sin), head=(34 + c.cos, -58 + 1.4 * c.sin), near=(62 + 3 * c.sin, -26 + 2 * c.cos), far=(74 - 3 * c.sin, -62 + 2 * c.sin), gape=0.35 + 0.16 * c.sin, tail=(-0.95 + 0.05 * c.sin, 2.95 + 0.12 * c.cos))
    if r == BLOW:  # Claws wide open, the tail drawn back like a bow, then everything comes down in front.
        up = STING.but(x=-12.0, y=-5.0, lean=-10.0, head=(20.0, -66.0), tilt=-0.2, near=(52.0, -62.0), aim=0.35, far=(66.0, -106.0), aim2=0.1, gape=0.85, tail=(-1.35, 2.3), reach=1.12, jaw=7.0)
        hit = STING.but(x=14.0, y=5.0, lean=12.0, head=(43.0, -47.0), tilt=0.2, near=(80.0, -16.0), aim=1.9, far=(82.0, -40.0), aim2=1.75, gape=0.02, tail=(-0.32, 3.05), reach=1.32, jaw=9.0)
        return swing(STING, up, hit, i)
    if r == CALL:  # Digs in, and the sting drips light.
        up = STING.but(y=7.0, head=(32.0, -52.0), tilt=-0.1, near=(58.0, -14.0), aim=2.4, far=(72.0, -32.0), aim2=2.2, gape=0.2, tail=(-0.5, 2.2), reach=1.3, jaw=4.0)
        out = STING.but(x=5.0, y=2.0, lean=6.0, head=(40.0, -56.0), tilt=0.12, near=(66.0, -24.0), aim=1.9, far=(78.0, -54.0), aim2=1.4, gape=0.6, tail=(-0.55, 2.9), reach=1.25, jaw=9.0)
        return swing(STING, up, out, i)
    if r == RUSH:
        low = STING.but(x=-9.0, y=8.0, head=(30.0, -46.0), tilt=0.05, near=(42.0, -22.0), aim=1.2, far=(56.0, -48.0), aim2=0.9, gape=0.6, tail=(-1.5, 2.2), jaw=4.0, tuck=0.4)
        fly = STING.but(x=12.0, y=3.0, lean=8.0, head=(43.0, -52.0), tilt=0.1, near=(92.0, -32.0), aim=1.6, far=(94.0, -56.0), aim2=1.5, gape=0.7, tail=(-1.45, 1.35), reach=0.86, jaw=9.0, tuck=0.0)
        return STING.to(low, (0.5, 0.9, 1.0)[i]) if i < 3 else fly.but(y=3 - 3 * abs(c.sin), near=(86 + 3 * c.sin, -32), far=(88 - 3 * c.sin, -56))
    if c.tired:
        return STING.but(y=15 + c.sin, head=(35.0, -37 + 2 * c.sin), tilt=0.3, near=(70.0, -8.0), aim=1.8, far=(80.0, -22.0), aim2=1.8, gape=0.15, tail=(-1.75, 1.1), reach=0.8, jaw=5.0, tuck=-0.3)
    return STING.but(x=(i % 2) * 2.0, y=-8.0, lean=-8.0, head=(26.0, -70.0), tilt=-0.24, near=(68.0, -58.0), aim=0.7, far=(78.0, -102.0), aim2=0.5, gape=0.95, tail=(-0.85, 2.6), reach=1.25, jaw=11.0)


def pincer(c, sh, h, a, gape, k, glow, bias=0.0, broken=False):
    """A claw as large as a man, with teeth inside."""
    e = ((sh[0] + h[0]) / 2 + 2, max(sh[1], h[1]) + 9 * k)
    c.put(c.limb([sh, e], 6.4 * k, 7 * k), "sungold", 4, "metal", bias=bias - 0.4)
    c.put(c.blob(e[0], e[1], 8.6 * k, 8 * k), "sandblack", 4, "metal", bias=bias)
    c.put(c.limb([e, h], 7.4 * k, 9 * k), "sungold", 4, "metal", bias=bias)
    with c.around(h[0], h[1], k, a):
        x, y = h
        if not broken:
            with c.around(x + 9, y - 13, 1.0, gape * 0.95):
                f = c.poly((x + 1, y - 9), (x + 7, y - 30), (x + 5, y - 47), (x - 1, y - 60), (x + 14, y - 52), (x + 22, y - 36), (x + 21, y - 17), (x + 12, y - 5))
                for t in range(4):
                    c.put(c.poly((x + 5 - 0.3 * t, y - 20 - 8 * t), (x - 2 + t * 0.7, y - 25 - 8 * t), (x + 5 - 0.3 * t, y - 27 - 8 * t)), "bonewhite", 1.2)
                c.put(f, "sungold", 6, "metal", bias=bias)
                c.rim(f, "sandblack", 2, 0.6)
        else:
            c.put(c.poly((x + 4, y - 8), (x + 9, y - 24), (x + 13, y - 19), (x + 17, y - 27), (x + 20, y - 8)), "sungold", 4, "metal", bias=bias)
            c.crack((x + 9, y - 22), (x + 13, y - 14), (x + 8, y - 8), color=glow, wide=1.1)
        g = c.poly((x - 12, y - 8), (x - 19, y - 26), (x - 17, y - 44), (x - 3, y - 64), (x - 7, y - 45), (x - 3, y - 28), (x + 3, y - 14), (x + 4, y - 4))
        for t in range(4):
            c.put(c.poly((x - 5 + t * -0.6, y - 20 - 8 * t), (x + 2 - t * 0.5, y - 25 - 8 * t), (x - 5 - t * 0.5, y - 28 - 8 * t)), "bonewhite", 1.2)
        c.put(g, "sungold", 7, "metal", bias=bias + 0.1)
        c.rim(g, "sandblack", 2, 0.6)
        palm = c.blob(x - 1, y - 8, 17, 15, 2.3)
        c.put(palm, "sungold", 8, "metal", bias=bias + 0.1)
        c.rim(palm, "sandblack", 2, 0.5)
        c.put(c.blob(x - 1, y - 9, 6.4, 7.6, 2), "lapis", 3, "metal", bias=0.3)
        c.flat(c.blob(x - 1, y - 9, 2.2, 3), glow)
        for q in ((-13, -16), (13, -12), (-9, 3), (9, 2)):
            c.dot("fff0b0", (x + q[0], y + q[1]), on=True)


def pharaoh(c, x, y, glow, jaw, dim):
    """The burial mask of a king, worn by something that eats kings."""
    w = c.wound
    # Mandibles and feelers underneath.
    c.flat(c.blob(x + 2, y + 16 + jaw * 0.4, 12, 7 + jaw * 0.5), "1a060c")
    c.glow(x + 2, y + 17 + jaw * 0.4, glow, 7, 0.35)
    for s in (-1, 1):
        a = (x + 2 + s * 11, y + 9)
        c.put(c.limb([a, (x + 2 + s * (18 + jaw), y + 20 + jaw), (x + 2 + s * (3 + jaw * 0.6), y + 28 + jaw)], 4.4, 0.8), "sandblack", 2.6, "metal", bias=0.8)
        c.put(c.limb([(a[0] - s * 5, a[1] + 2), (x + 2 + s * (8 + jaw * 0.5), y + 19 + jaw), (x + 2 + s * 1, y + 21 + jaw * 0.6)], 2.4, 0.6), "bonewhite", 1.5)
    # The striped headcloth, hooded like a cobra.
    cloth = c.poly((x - 14, y - 20), (x + 16, y - 20), (x + 29, y - 6), (x + 33, y + 13), (x + 20, y + 20), (x + 15, y + 6), (x - 12, y + 6), (x - 17, y + 20), (x - 31, y + 12), (x - 27, y - 7))
    c.put(cloth, "sungold", 6, "metal", bias=-0.2)
    for k in range(6):
        for s in (-1, 1):
            c.tint(c.limb([(x + 1 + s * 14, y - 14 + 5 * k), (x + 1 + s * 33, y - 9 + 6.4 * k)], 1.25) & cloth, "1c3480", 0.9)
    c.rim(cloth, "sandblack", 2, 0.2)
    face = c.poly((x - 13, y - 14), (x - 8, y - 19), (x + 11, y - 19), (x + 16, y - 14), (x + 16, y + 2), (x + 11, y + 12), (x + 6, y + 17), (x - 2, y + 17), (x - 8, y + 12), (x - 13, y + 2))
    if w:
        bite = c.poly((x + 5, y - 22), (x + 9, y - 14), (x + 5, y - 7), (x + 10, y - 1), (x + 7, y + 6), (x + 12, y + 14), (x + 24, y + 10), (x + 24, y - 22))
        if w == 2:
            bite |= c.poly((x - 20, y + 2), (x - 8, y + 5), (x - 4, y + 11), (x + 1, y + 8), (x + 14, y + 20), (x - 16, y + 22))
        c.put(c.blob(x + 3, y - 2, 13, 16), "sandblack", 6, "rough", bias=0.4)
        for ex, ey, r in ((x + 11, y - 12, 2.2), (x + 13, y - 5, 2.6), (x + 11, y + 2, 1.7), (x + 9, y + 8, 1.4)):  # Eyes that the mask hid.
            c.flat(c.blob(ex, ey, r + 1.1), "0c0408")
            c.flat(c.blob(ex, ey, r), glow)
            c.dot("ffffff", (ex, ey))
        face &= ~bite
    c.put(face, "sungold", 7, "metal", bias=0.7)
    for s, ex in ((-1, x - 5.5), (1, x + 8.5)):  # Hollow pits, painted round with lapis.
        if w and s > 0:
            continue
        rim = c.poly((ex - s * 6.6, y + 1), (ex + s * 7, y - 10), (ex + s * 7.6, y - 1), (ex + s * 3.4, y + 6), (ex - s * 4, y + 6))
        c.tint(rim & face, "1c3480", 1)
        c.flat(c.poly((ex - s * 5.2, y + 0.8), (ex + s * 6, y - 8), (ex + s * 6.4, y - 1), (ex + s * 2.6, y + 4.4), (ex - s * 3.2, y + 4.4)), "0c0408")
        c.tint(c.poly((ex + s * 1, y + 6), (ex + s * 3.4, y + 6), (ex + s * 3, y + 14)) & face, "1c3480", 1)
        if not dim:
            c.glow(ex + s, y - 1, glow, 6, 0.4)
        c.flat(c.poly((ex - s * 2.8, y + 1.6), (ex + s * 4.6, y - 3.6), (ex + s * 3.4, y + 1), (ex, y + 2.4)), glow if not dim else "7a5020")
        if not dim:
            c.flat(c.blob(ex + 0.6, y - 0.2, 1.3, 1), "ffffff")
    c.flat(c.poly((x + 1.8, y + 3), (x + 4.4, y + 8), (x - 0.8, y + 8)) & face, "0c0408")
    # Fangs in place of a mouth: the lips rotted off long ago.
    lip = c.poly((x - 9, y + 10), (x + 12, y + 10), (x + 9, y + 19), (x - 6, y + 19))
    c.flat(lip, "14040a")
    for k in range(6):
        t = x - 6.4 + 3.4 * k
        c.put(c.poly((t - 1.7, y + 9.6), (t + 1.7, y + 9.6), (t + 0.2, y + 17 + 4 * (k in (1, 4)) + jaw * 0.3)), "bonewhite", 1.2, bias=0.5)
    c.scar((x - 11, y - 12), (x - 8, y - 8), (x - 11, y - 4))
    if w:
        c.crack((x + 4, y - 18), (x + 1, y - 11), (x + 5, y - 6), color=glow, wide=0.8)
    # A crest of black glass blades behind a disc of the sun.
    for k in range(5):
        t = k - 2
        c.put(c.poly((x + 1.5 + 5 * t - 3, y - 17), (x + 1.5 + 8.4 * t, y - 38 + 5 * abs(t)), (x + 1.5 + 5 * t + 3, y - 17)), "sandblack", 2, "metal", bias=0.9)
    band = c.poly((x - 15, y - 13), (x - 9, y - 21), (x + 12, y - 21), (x + 18, y - 13), (x + 12, y - 15), (x - 9, y - 15))
    c.put(band, "sungold", 2.2, "metal", bias=0.6)
    c.put(c.blob(x + 1.5, y - 21, 6.2), "sungold", 3, "metal", bias=0.4)
    c.flat(c.blob(x + 1.5, y - 21, 3.6), "14060c")
    c.flat(c.blob(x + 1.5, y - 21, 2.4 if not dim else 1.2), glow)
    for s in (-1, 1):  # Horns of black glass.
        c.put(c.limb([(x + 1 + s * 14, y - 17), (x + 1 + s * 36, y - 19), (x + 1 + s * 30, y - 50)], 5, 0.8), "sandblack", 2.6, "metal", bias=0.9)


def scorpion_tail(c, q, body, glow):
    w, hot, dim = c.wound, c.heat, c.tired
    # The tail: beads of gold plate, each with its spine, and a sting like a curved sword.
    root = (body[0] - 36, body[1] - 4)
    pts = arm_of(root, q.tail[0], 148 * q.reach, q.tail[1], 0.07, c.p, 9, 1.25)
    for k in range(9):
        a, b = pts[k], pts[k + 1]
        r = 12.5 - 0.75 * k
        turned = np.arctan2(b[0] - a[0], a[1] - b[1])
        out = turned - pi / 2
        c.spike(turn(mix(a, b, 0.5), out, r * 0.6), out + 0.25, 13 - 0.6 * k, 3.2, "sandblack", 0.3, "metal")
        seg = c.limb([mix(a, b, 0.1), b], r, r * 0.92)
        c.put(seg, "sungold", 5, "metal", bias=0.1, seed=k)
        c.tint(c.limb([turn(a, turned + pi / 2, r), turn(a, turned - pi / 2, r)], 1.1) & seg, "1c0c10", 0.9)
        side = turn(mix(a, b, 0.6), turned + pi / 2, r * 0.5)
        c.put(c.blob(side[0], side[1], 3.2, 3.2), "lapis" if k % 2 else "sandblack", 1.6, "metal", line=False, bias=0.4)
        if w and k in (2, 5) or w == 2 and k in (3, 7):
            c.crack(turn(a, turned + 1.2, r), mix(a, b, 0.6), turn(b, turned - 1.2, r * 0.8), color=glow, wide=1)
    a, b = pts[-2], pts[-1]
    d = np.arctan2(b[0] - a[0], a[1] - b[1])
    bulb = turn(b, d, 7)
    c.put(c.blob(bulb[0], bulb[1], 13.5, 12), "sungold", 6, "metal", bias=0.2)
    c.put(c.blob(bulb[0], bulb[1], 7, 6.4), "sandblack", 3, "metal")
    c.orb(bulb[0] - 0.5, bulb[1] - 0.5, 3.4 + 2.2 * hot, ("7a1420", glow, "fffbe0"))
    m, tip = turn(bulb, d + 0.15, 17), turn(bulb, d + 0.75, 35)
    c.put(c.limb([turn(bulb, d, 7), m, tip], 6, 0.6), "sandblack", 3, "metal", bias=1.1)
    if not dim:
        c.glow(tip[0], tip[1], glow, 5 + 8 * hot, 0.5)
        drop = (c.p / (2 * pi)) % 1
        c.flat(c.blob(tip[0], tip[1] + 3 + 12 * drop, 1.7, 2.3), glow)


def scorpion(c, tail=True):
    q, w, hot, dim = sting_pose(c), c.wound, c.heat, c.tired
    glow = "a8742c" if dim else ("ffd23c" if w < 2 else "ff5a2c")
    x, y = q.x, q.y
    body = (x - 8 + q.lean * 0.4, y - 40)

    def legs(back):
        for k in range(4):
            ph = c.p * (1 if c.row != RUSH else 1) + k * pi / 2 + (pi if back else 0)
            root = (body[0] - 20 + 14 * k, body[1] + 6)
            s = (-1, -0.45, 0.35, 0.9)[k]
            moving = c.row == MOVE or c.row == RUSH and c.i > 2
            step, up = (7 * cos(ph), 6 * max(0, -sin(ph))) if moving else (0, 0)
            foot = (body[0] - 8 + s * 78 * (1 - 0.3 * q.tuck) + step + (6 if back else 0), (-5 if back else 2) - up)
            knee = (mix(root[0], foot[0], 0.62), min(root[1], foot[1]) - 31 + (8 if back else 0) + (12 if dim else 0) - 4 * k % 3)
            sk = dict(bias=-0.6 if back else 0.1)
            c.put(c.limb([root, (mix(root[0], knee[0], 0.4), knee[1] - 4), knee], 7.4, 5), "sungold", 3, "metal", **sk)
            c.put(c.limb([knee, (foot[0] + (8 if foot[0] > knee[0] else -8), mix(knee[1], foot[1], 0.45)), foot], 5.6, 0.8), "sandblack", 3, "metal", bias=0.1 if back else 0.7)
            c.put(c.blob(knee[0], knee[1], 5.6, 5.2), "sungold", 3, "metal", **sk)
            c.spike(knee, s * 0.4, 11, 2.4, "sandblack", 0, "metal")
    legs(True)
    pincer(c, (body[0] + 30, body[1] - 10), (x + q.far[0], y + q.far[1]), q.aim2, q.gape, 0.86, glow, bias=-0.6)

    if tail:
        scorpion_tail(c, q, body, glow)

    # Overlapping plates of the back.
    for k in range(5):
        px, r = body[0] - 38 + 15 * k, (19, 24, 27, 27, 25)[k]
        plate = c.blob(px, body[1] + 2 - (0, 3, 5, 5, 3)[k] + 0.9 * sin(c.p + k), 17, r, 2.3)
        c.put(plate, "sungold", 8, "metal", bias=0.1, seed=k)
        c.rim(plate, "sandblack", 2, 0.4)
        c.put(c.poly((px - 6, body[1] - r + 7), (px - 3, body[1] - r - 10 - 3 * (k % 2)), (px + 6, body[1] - r + 6)), "sandblack", 2, "metal", bias=0.7)
        if k in (1, 2, 3):
            c.put(c.blob(px + 1, body[1] - 6, 5, 6.6), "lapis", 2.6, "metal", bias=0.2)
            c.flat(c.blob(px + 1, body[1] - 6, 1.6, 3.2), glow if hot > 0.3 else "d8a040")
        if w and k == 1 or w == 2 and k in (2, 4):
            c.crack((px - 8, body[1] - 17), (px - 2, body[1] - 9), (px - 7, body[1] + 2), (px + 1, body[1] + 12), color=glow, wide=1.3)
    belly = c.poly((body[0] - 46, body[1] + 8), (body[0] + 38, body[1] + 8), (body[0] + 28, body[1] + 22), (body[0] - 34, body[1] + 21))
    c.put(belly, "sandblack", 5, "scale", bias=0.2)
    legs(False)
    gx, gy = x + q.head[0], y + q.head[1]
    c.put(c.limb([(body[0] + 24, body[1] - 2), (gx - 4, gy + 6)], 17), "sandblack", 7, "metal", bias=0.3)
    with c.around(gx, gy + 6, 1.22, q.tilt):
        pharaoh(c, gx, gy, glow, q.jaw, dim)
    pincer(c, (body[0] + 27, body[1] + 6), (x + q.near[0], y + q.near[1]), q.aim, q.gape, 1.1, glow, bias=0.1, broken=w == 2)
    for k in range(8 + 3 * w):  # Sand runs off its shell.
        t = (c.p / (2 * pi) + k * 0.37) % 1
        c.dot("f2d48c" if k % 2 else "c8903c", (body[0] - 52 + (k * 53) % 104, body[1] + 6 + 36 * t))


# ------------------------------------------------------------------ 4: the everlasting ice dragon
DRAKE = Pose(x=0.0, y=-30.0, lean=0.0, neck=(-0.15, 1.1), long=62.0, face=1.65, gape=0.12, flap=0.0, fold=0.0, tail=(-2.05, -1.3), legs=0.0, breath=0.0)


def drake_pose(c):
    r, i = c.row, c.i
    if r == MOVE:
        return DRAKE.but(y=-32 - 6 * c.sin, neck=(-0.15 + 0.04 * c.cos, 1.1 + 0.06 * c.sin), flap=c.cos, gape=0.12 + 0.05 * c.sin, legs=c.sin * 0.15)
    if r == BLOW:  # The neck coils back, then the jaws snap far ahead.
        up = DRAKE.but(x=-12.0, y=-44.0, neck=(-1.0, 2.9), long=74.0, face=1.5, gape=0.95, flap=1.25, legs=0.5)
        hit = DRAKE.but(x=15.0, y=-23.0, lean=10.0, neck=(1.0, 0.95), long=78.0, face=1.85, gape=0.02, flap=-1.1, legs=-0.4)
        return swing(DRAKE, up, hit, i)
    if r == CALL:  # Rears up and draws breath.
        up = DRAKE.but(x=-5.0, y=-37.0, neck=(-0.3, 0.35), long=70.0, face=0.75, gape=0.75, flap=0.7, breath=1.0, legs=0.2)
        out = DRAKE.but(x=3.0, y=-32.0, lean=5.0, neck=(0.1, 1.55), long=70.0, face=1.95, gape=1.05, flap=-0.5, breath=1.6, legs=-0.1)
        return swing(DRAKE, up, out, i)
    if r == RUSH:
        low = DRAKE.but(x=-10.0, y=-26.0, neck=(-0.6, 2.2), long=62.0, face=1.6, gape=0.3, flap=1.4, legs=0.4)
        fly = DRAKE.but(x=6.0, y=-34.0, lean=20.0, neck=(1.35, 0.3), long=72.0, face=1.65, gape=0.7, flap=0.5, fold=1.0, legs=-1.0, tail=(-1.62, -0.15))
        return DRAKE.to(low, (0.5, 0.9, 1.0)[i]) if i < 3 else fly.but(y=-34 + 3 * c.sin, flap=0.5 + 0.25 * c.sin)
    if c.tired:
        return DRAKE.but(y=-4 + c.sin, neck=(1.15, 1.0), long=64.0, face=2.0, gape=0.3 + 0.1 * c.sin, flap=-1.35, fold=0.25, legs=0.9, tail=(-1.75, -0.2))
    return DRAKE.but(x=(i % 2) * 2.0, y=-42.0, neck=(-0.4, 0.8), long=72.0, face=1.0, gape=1.1, flap=1.3 - 0.3 * (i % 2), breath=0.5, legs=0.3)


def wing(c, root, near, flap, fold, glow):
    """Four fingers of bone with a torn sail between them."""
    w, s = c.wound, 1 if near else -1
    up = 0.62 - 0.78 * flap
    if near:  # Spread to the left of the body, the far one to the right.
        a0 = -(0.8 + 0.42 * (up - 0.62)) - 0.6 * fold
    else:
        a0 = 0.85 + 0.42 * (up - 0.62) - 1.9 * fold
    a0 = a0 if near else a0
    elbow = turn(root, a0 * 0.75, 36)
    wrist = turn(elbow, a0 * 1.15, 34)
    tips = []
    d = -1 if near else 1
    if not near and fold > 0.5:
        d = -1
    for k in range(4):
        a = a0 + d * (0.22 + 0.5 * k) * (1 - 0.35 * fold)
        tips.append(turn(wrist, a, (62, 70, 66, 54)[k]))
    edge = [wrist]
    chain = tips + [(root[0] + d * 10, root[1] + 22)]
    for k, t in enumerate(chain):
        edge.append(t)
        if k < len(chain) - 1:
            u = chain[k + 1]
            mid = mix(t, u, 0.5)
            edge.append(mix(mid, wrist, 0.26))
    sail = c.poly(*edge, root, elbow)
    if w:
        for k, (f, r) in enumerate(((0.62, 7), (0.45, 5), (0.75, 5)) if w == 1 else ((0.62, 12), (0.45, 9), (0.75, 9), (0.5, 8))):
            h = mix(wrist, mix(chain[k], chain[k + 1], 0.5), f)
            sail &= ~c.blob(h[0], h[1], r, r * 1.5, 2, a0 + k)
    c.put(sail, "membrane", 5, "rough", bias=-0.1 if near else -0.9, seed=3)
    rim = sail & ~roll(sail, 0, -2)
    c.tint(rim, "a8e0ff", 0.55 if near else 0.3)
    for k, t in enumerate(tips):  # Frost lies along the veins.
        c.tint(c.limb([mix(wrist, t, 0.3), mix(mix(wrist, t, 0.7), chain[k + 1], 0.3)], 0.6) & sail, "a8e0ff", 0.45)
    bone = "oldice" if w == 2 else "glacier"
    b = 0.1 if near else -0.7
    for t in tips:
        m = mix(wrist, t, 0.55)
        n = np.arctan2(t[0] - wrist[0], wrist[1] - t[1]) - d * pi / 2
        c.put(c.limb([wrist, turn(m, n, 6), t], 2.8, 0.6), bone, 1.6, "rough", bias=b)
    c.put(c.limb([root, elbow], 7, 5), bone, 3.4, "scale", bias=b)
    c.put(c.limb([elbow, wrist], 5, 3.6), bone, 2.8, "scale", bias=b)
    for q, r in ((elbow, 5.4), (wrist, 5)):
        c.put(c.blob(q[0], q[1], r, r), bone, 2.6, bias=b)
        c.spike(q, a0 - d * 0.7, 14, 3, "oldice", 0, "rough")
    del s, glow


def drake_head(c, x, y, a, gape, glow, dim, breath):
    """Long jaws under a crown of icicles. Half of the face has come off by the end."""
    w = c.wound
    with c.around(x, y, 1.2, a - pi / 2):
        for k, (px, py, ang, n) in enumerate(((-6, -9, -1.25, 34), (-11, -4, -1.5, 27), (-12, 3, -1.8, 21), (3, -12, -0.95, 24))):
            if w and k == 3:
                n = 8
            c.spike((x + px, y + py), ang, n, 4.6 - 0.5 * k, "oldice", 0.35 if k != 2 else -0.3, "rough")
        # The lower jaw swings from the ear.
        with c.around(x - 5, y + 5, 1.0, gape * 0.62):
            low = c.poly((x - 10, y + 3), (x + 4, y + 4), (x + 30, y + 6), (x + 38, y + 3), (x + 37, y + 9), (x + 26, y + 13), (x + 6, y + 14), (x - 9, y + 11))
            for k in range(6):
                c.put(c.poly((x + 10 + 4.8 * k - 1.8, y + 7), (x + 10 + 4.8 * k + 1.8, y + 7), (x + 11 + 4.8 * k, y - 1 - 3 * (k == 5))), "oldice", 1.2, bias=0.9)
            c.put(low, "oldice" if w == 2 else "glacier", 4, "rough" if w == 2 else "scale", bias=-0.3)
            for k in range(3):
                c.spike((x + 2 + 9 * k, y + 12), 2.6, 9 - k, 2.2, "oldice")
        if gape > 0.25:
            c.tint(c.poly((x - 3, y + 3), (x + 24, y + 3), (x + 20, y + 4 + 20 * gape), (x + 1, y + 7 + 6 * gape)) & ~c.on, "0a1024", 1)
            c.flat(c.poly((x - 2, y + 2), (x + 14, y + 2), (x + 10, y + 4 + 12 * gape), (x + 1, y + 6 + 5 * gape)), "0a1230")
            c.glow(x + 8, y + 6 + 4 * gape, glow, 6 + 5 * breath, 0.6)
        up = c.poly((x - 13, y + 5), (x - 13, y - 7), (x - 4, y - 14), (x + 8, y - 13), (x + 18, y - 7), (x + 32, y - 7), (x + 40, y - 3), (x + 40, y + 3), (x + 34, y + 6), (x + 8, y + 5), (x + 2, y + 9), (x - 8, y + 10))
        for k in range(7):
            c.put(c.poly((x + 9 + 4.6 * k - 2, y + 3), (x + 9 + 4.6 * k + 2, y + 3), (x + 9 + 4.6 * k, y + 10 + 4 * (k in (1, 5)) + (k % 2))), "oldice", 1.2, bias=0.9)
        c.put(up, "oldice" if w == 2 else "glacier", 7, "rough" if w == 2 else "scale", bias=0.3)
        if w == 2:
            c.put(up & c.poly((x - 14, y + 12), (x - 14, y - 16), (x + 2, y - 16), (x - 1, y - 8), (x + 5, y - 3), (x, y + 4), (x + 2, y + 12)), "glacier", 4, "scale")
            c.scar((x + 20, y - 1), (x + 34, y - 1), wide=0.6)
        c.put(c.poly((x - 1, y - 9), (x + 5, y - 15), (x + 17, y - 9), (x + 15, y - 5), (x + 7, y - 7)), "oldice", 2.4, "rough", bias=0.3)  # Brow.
        c.flat(c.poly((x + 2, y - 6), (x + 14, y - 5), (x + 11, y + 0.6), (x + 4, y + 0.4)), "060a1c")
        if not dim:
            c.glow(x + 8, y - 2.6, glow, 8, 0.5)
        c.flat(c.poly((x + 4, y - 4.6), (x + 13, y - 3.8), (x + 10, y - 0.6), (x + 5.4, y - 0.8)), glow if not dim else "3a6890")
        c.flat(c.blob(x + 9, y - 2.6, 0.9, 1.6), "ffffff" if not dim else "0a1230")
        c.flat(c.blob(x + 36, y - 3, 1.7, 1.2), "060a1c")
        for k in range(3):
            c.put(c.poly((x + 18 + 6 * k, y - 6), (x + 19 + 6 * k, y - 13 + 2 * k), (x + 23 + 6 * k, y - 6)), "oldice", 1.4)
        c.scar((x + 15, y + 1), (x + 22, y - 3), (x + 27, y - 1))
        if w:
            c.crack((x - 7, y - 11), (x - 3, y - 4), (x - 8, y + 2), color=glow, core="ffffff", wide=0.9)
        if breath:
            r = 4 + 6 * min(1, breath)
            v = (x + 34 + r, y + 6 + 8 * gape)
            c.orb(v[0], v[1], r, ("1c4a9c", glow, "ffffff"))
            for k in range(6):
                b = c.p + k * pi / 3
                c.put(c.poly(turn(turn(v, b, r + 9), b + pi / 2, 1.7), turn(v, b, r + 3), turn(turn(v, b, r + 9), b - pi / 2, 1.7), turn(v, b, r + 15)), "oldice", 1, line=False, bias=0.8)


def drake(c):
    q, w, hot, dim = drake_pose(c), c.wound, c.heat, c.tired
    glow = "5a8ab0" if dim else ("6ff0ff" if w < 2 else "c8a0ff")
    x, y = q.x, q.y
    hip, chest = (x - 26 + q.lean * 0.2, y - 36), (x + 8 + q.lean, y - 50 + 0.2 * q.lean)
    wing(c, (chest[0] + 4, chest[1] - 13), False, q.flap, q.fold, glow)
    # Tail with a flail of icicles.
    pts = arm_of((hip[0] - 6, hip[1] + 4), q.tail[0], 100, q.tail[1], 0.3, c.p, 12)
    pts = [(a, min(b, -1.0)) for a, b in pts]
    for k in range(1, 11):
        a, b = pts[k], pts[k + 1]
        d = np.arctan2(b[0] - a[0], a[1] - b[1])
        c.spike(turn(a, d + pi / 2, 5 - 0.35 * k), d + pi / 2 - 0.5, 11 - 0.5 * k, 2.3, "oldice")
    tube(c, pts, 13, 2.4, "glacier", 6, "scale", bias=-0.1, power=0.8)
    d = np.arctan2(pts[-1][0] - pts[-2][0], pts[-2][1] - pts[-1][1])
    for k in range(5):
        c.spike(pts[-1], d + (k - 2) * 0.6, 15 - 3 * abs(k - 2), 3, "oldice")

    def leg(s, back):
        base = (hip[0] + 2, hip[1] + 10) if s < 0 else (chest[0] - 2, chest[1] + 17)
        sw = q.legs * 0.5
        a = (pi + 0.1 * s) + sw + (0.25 if back else -0.05)
        knee = turn(base, a - 0.5 * s * -1, 19)
        foot = turn(knee, a + 0.45 * s * -1 + sw * 0.8, 20)
        if foot[1] > -3:
            foot = (foot[0], -3)
        name, bi = "glacier", -0.8 if back else 0.0
        c.put(c.limb([base, knee], 11 if s < 0 else 8.6, 6.4), name, 5, "scale", bias=bi)
        c.put(c.limb([knee, foot], 6, 4.4), name, 3.4, "scale", bias=bi)
        for k in range(4):
            u = pi + (k - 1.4) * 0.45 + sw * 0.6 - 0.35
            c.spike(foot, u, 13, 2.8, "oldice", -0.6)
        c.put(c.blob(foot[0], foot[1], 5.4, 4.6), name, 2.6, bias=bi)
    leg(-1, True)
    leg(1, True)
    # The trunk: scales outside, a cage of ribs around a cold star.
    trunk = c.limb([hip, (x - 8, y - 38), chest], 19, 24)
    c.put(trunk, "glacier", 11, "scale", bias=0.0, seed=1)
    for k in range(6):  # Spines down the back.
        t = k / 5
        b = (mix(hip[0] - 12, chest[0] + 6, t), mix(hip[1] - 15, chest[1] - 21, t))
        c.spike(b, -0.55 + 0.1 * t, 17 + 4 * (k % 2), 4, "oldice", -0.4)
    cage = c.blob(chest[0] - 1, chest[1] + 5, 16 + 3 * (w > 0), 15, 2.2)
    c.flat(cage, "080e24")
    c.glow(chest[0] - 1, chest[1] + 5, glow, 15 + 3 * hot, 0.55)
    c.orb(chest[0] - 1, chest[1] + 5, (4 if dim else 6) + 2.5 * hot, ("1c4a9c", glow, "ffffff"))
    for k in range(4 if w < 2 else 3):
        v = chest[1] - 8 + 8 * k
        c.put(c.limb([(chest[0] - 18, v - 3), (chest[0] - 1, v + 5), (chest[0] + 17, v - 3)], 2.3, 1.7), "oldice", 1.8, "rough")
    if w:
        c.crack((hip[0] - 8, hip[1] - 12), (hip[0] + 1, hip[1] - 3), (hip[0] - 5, hip[1] + 5), (hip[0] + 6, hip[1] + 13), color=glow, core="ffffff", wide=1.2)
    if w == 2:
        c.crack((hip[0] + 4, hip[1] - 14), (hip[0] + 13, hip[1] - 4), (hip[0] + 9, hip[1] + 6), color=glow, core="ffffff", wide=1.2)
    leg(-1, False)
    wing(c, (chest[0] - 12, chest[1] - 14), True, q.flap, q.fold, glow)
    leg(1, False)
    # Neck and head.
    pts = arm_of((chest[0] + 8, chest[1] - 7), q.neck[0], q.long, q.neck[1], 0.0, 0.0, 12)
    for k in range(1, 12, 2):
        a, b = pts[k], pts[min(12, k + 1)]
        d = np.arctan2(b[0] - a[0], a[1] - b[1])
        c.spike(turn(a, d - pi / 2, 7), d - pi / 2 - 0.5, 15 - 0.5 * k, 3.4, "oldice", -0.3)
    tube(c, pts, 15.5, 9, "glacier", 7, "scale", bias=0.1)
    for k in range(1, 12):  # Belly plates.
        a, b = pts[k], pts[k + 1] if k < 12 else pts[k]
        d = np.arctan2(b[0] - a[0], a[1] - b[1])
        r = 15.5 - 0.54 * k
        c.tint(c.limb([turn(a, d + pi / 2, r * 0.25), turn(a, d + pi / 2 + 0.25, r * 0.95)], 1.5), "d4f6ff", 0.55)
    head = turn(pts[-1], q.face, 7)
    drake_head(c, head[0], head[1], q.face, q.gape, glow, dim, q.breath)
    for k in range(8 + 3 * w):  # Snow falls out of the wings.
        t = (c.p / (2 * pi) + k * 0.29) % 1
        c.dot("e8fbff", (x - 88 + (k * 61) % 176 + 5 * sin(c.p + k), y - 60 + (60 - y) * t))


# ------------------------------------------------------------------ 5: the black sun
SUN = Pose(x=0.0, y=-84.0, turn=0.0, lid=0.62, look=(0.0, 0.0), maw=0.35, flare=1.0, blow=0.0, near=(68.0, -46.0), near2=(-68.0, -46.0), high=(74.0, -112.0), high2=(-74.0, -112.0), palm=0.0, ring=0.0)


def sun_pose(c):
    r, i = c.row, c.i
    if r == MOVE:
        f = 3 * c.sin
        return SUN.but(y=-84 + f, look=(2 * c.cos, 0.6 * c.sin), near=(68.0, -46 - f), near2=(-68.0, -46 + f), high=(74.0, -112 + f), high2=(-74.0, -112 - f), flare=1 + 0.12 * c.sin, ring=0.12 * c.sin)
    if r == BLOW:  # All hands go up over the crown, then hammer the ground.
        up = SUN.but(y=-90.0, lid=0.9, look=(3.0, 3.0), maw=0.8, flare=1.35, near=(43.0, -152.0), near2=(-43.0, -152.0), high=(18.0, -166.0), high2=(-18.0, -166.0), palm=0.6, ring=0.5)
        hit = SUN.but(x=6.0, y=-68.0, turn=0.1, lid=1.0, look=(3.0, 4.0), maw=1.0, flare=1.6, near=(76.0, -9.0), near2=(-66.0, -9.0), high=(101.0, -20.0), high2=(-92.0, -20.0), palm=3.14, ring=-0.5)
        return swing(SUN, up, hit, i)
    if r == CALL:  # The eye opens to the full and the hands spread like rays.
        up = SUN.but(y=-94.0, lid=1.2, maw=0.15, flare=1.45, near=(96.0, -66.0), near2=(-96.0, -66.0), high=(84.0, -138.0), high2=(-84.0, -138.0), palm=1.0, ring=1.0)
        out = SUN.but(y=-86.0, lid=1.25, look=(5.0, 1.0), maw=1.0, flare=1.75, near=(108.0, -56.0), near2=(-108.0, -56.0), high=(94.0, -146.0), high2=(-94.0, -146.0), palm=1.2, ring=1.6)
        return swing(SUN, up, out, i)
    if r == RUSH:
        low = SUN.but(x=-12.0, y=-80.0, turn=-0.25, lid=0.5, look=(5.0, 0.0), maw=0.4, blow=0.3, near=(38.0, -48.0), near2=(-62.0, -52.0), high=(44.0, -112.0), high2=(-66.0, -112.0), palm=0.4)
        fly = SUN.but(x=16.0, y=-72.0, turn=0.34, lid=1.0, look=(6.0, 1.0), maw=1.15, flare=1.2, blow=1.0, near=(84.0, -34.0), near2=(-46.0, -30.0), high=(92.0, -98.0), high2=(-48.0, -116.0), palm=1.5)
        return SUN.to(low, (0.5, 0.9, 1.0)[i]) if i < 3 else fly.but(y=-72 + 3 * c.sin)
    if c.tired:
        return SUN.but(y=-58 + 2 * c.sin, turn=0.2, lid=0.22, look=(2.0, 5.0), maw=0.5, flare=0.38, near=(56.0, -7.0), near2=(-56.0, -7.0), high=(80.0, -14.0), high2=(-80.0, -14.0), palm=2.9)
    return SUN.but(x=(i % 2) * 2.0, y=-92.0, lid=1.3, maw=1.35, flare=1.7, near=(90.0, -52.0), near2=(-90.0, -52.0), high=(80.0, -146.0), high2=(-80.0, -146.0), palm=0.5, ring=0.8)


def corona(c, x, y, r, long, blow, dim, w):
    """Tongues of the eclipse, licking outward and swept back in a rush."""
    dx, dy = c.xx - x, c.yy - y
    d, a = np.hypot(dx, dy), np.arctan2(dy, dx)
    swirl = a + 0.012 * (d - r)  # The tongues bend as they rise.
    shape = 0.34 * abs(np.sin(swirl * 6 + 0.8 * np.sin(swirl * 2 + c.p))) + 0.4 * abs(np.sin(swirl * 11 - 0.9 * np.sin(swirl * 3 - c.p))) + 0.26 * abs(np.sin(swirl * 19 + c.p))
    shape = np.clip(shape * 1.25 - 0.12, 0, 1) ** 2.1
    reach = 5 + long * (6 + 36 * shape) * (1 + 0.95 * blow * np.clip(-np.cos(a - 0.2), 0, 1) - 0.7 * blow * np.clip(np.cos(a), 0, 1))
    k = (d - r) / reach + 0.1 * (noise(np.floor(c.gx), np.floor(c.gy), c.i) - 0.5) * (d > r + 3)
    cols = (("2a1020", "4a1c28", "74302c", "9a5034", "b87848") if dim else ("3c0a1c", "7a1420", "c82c18", "f0701c", "ffb83c", "fff4b8") if w < 2 else
            ("34083c", "7a1258", "d02458", "ff5a3c", "ffb84a", "fffbe0"))
    for j, col in enumerate(cols):
        c.flat((k < (1 - j / len(cols)) ** 1.25) & (c.yy < 6), col, (30, 6, 22))


def hand_of_ash(c, h, to, a, side, hot, glow, fat=1.0):
    """A burnt hand that trails into smoke towards the sun."""
    for k in range(5):
        q = mix(h, to, 0.16 + 0.13 * k)
        c.flat(c.blob(q[0] + 2 * sin(c.p + k), q[1], (5.6 - 0.9 * k) * fat, (4.8 - 0.8 * k) * fat), ("38262c", "2a1a22", "20141c", "180e16", "120a12")[k])
        c.dot(glow, (q[0] + 2, q[1] - 1), on=True)
    with c.around(h[0], h[1], fat, a, flip=False):
        x, y = h
        wrist = c.poly((x - 7, y + 14), (x - 8, y + 4), (x + 8, y + 4), (x + 7, y + 14), (x + 2, y + 10), (x - 2, y + 15))
        c.put(wrist, "burnt", 3, "rough")
        for k in range(4):
            b = (k - 1.5) * 0.3
            r = turn((x - side * 1, y - 1), b, 8)
            m = turn(r, b, 9 + (k in (1, 2)) * 2)
            t = turn(m, b * 0.6 - side * 0.25, 11 + (k in (1, 2)) * 2)
            c.put(c.limb([r, m], 3, 2.5), "burnt", 1.8, "rough", bias=0.3)
            c.put(c.limb([m, t], 2.3, 0.5), "burnt", 1.4, bias=0.7)
            c.dot(glow, m, on=True)
        t = turn((x, y), -side * 1.15, 9)
        c.put(c.limb([(x, y), t, turn(t, -side * 0.5, 11)], 3.2, 0.6), "burnt", 1.6, "rough", bias=0.3)
        c.put(c.blob(x, y, 9.4, 9.6, 2.2), "burnt", 4, "rough", bias=0.1)
        for u in (((x - 5, y + 6), (x - 1, y), (x - 4, y - 5)), ((x + 5, y + 5), (x + 3, y - 2), (x + 5, y - 6)), ((x - 1, y), (x + 3, y - 2))):
            for v, z in zip(u, u[1:]):
                c.tint(c.limb([v, z], 0.55), glow, 0.95)
        if hot > 0.4:
            c.glow(x, y, glow, 11, 0.3)


def blacksun(c):
    q, w, hot, dim = sun_pose(c), c.wound, c.heat, c.tired
    glow = "b05a3c" if dim else ("ffb030" if w < 2 else "ff5a78")
    x, y, r = q.x, q.y, 47
    # Broken rings of gold that once held it.
    for k, (rr, tilt, name) in enumerate(((68, 0.42 + q.ring * 0.5, "oldgold"), (62, -0.6 - q.ring * 0.4, "bronze"))):
        big = c.blob(x, y, rr, rr * 0.3, 2, tilt) & ~c.blob(x, y, rr - 5, rr * 0.3 - 4.4, 2, tilt)
        if w > k or w == 2:
            ang = np.arctan2(c.yy - y, c.xx - x)
            big &= abs(np.remainder(ang - (2.3 if k else -0.9), 2 * pi) - pi) > (0.75 if w < 2 else 1.25)
        c.put(big, name, 2.4, "metal", bias=-0.3)
    corona(c, x, y, r - 2, q.flare * (1 + 0.1 * w), q.blow, dim, w)
    for h, s in ((q.high, 1), (q.high2, -1)):
        p = (x + h[0], h[1])
        base = s * (0.55 + 0.4 * (q.palm > 0.9)) if q.palm < 2 else pi - s * 0.35
        if c.row == RUSH and c.i > 2:
            base = 1.4
        hand_of_ash(c, p, (x, y), base, s, hot, glow, 0.95)
    with c.around(x, y, 1.0, q.turn):
        ball = c.blob(x, y, r)
        c.put(ball, "crust", 24, "lava" if w == 2 else "stone", bias=-0.35, seed=5)
        c.tint(ball & ~c.blob(x + 3, y + 3, r - 2.4), "ffd070" if not dim else "a86038", 0.75)
        if w == 1:  # The crust has fallen off in places.
            hole = np.zeros_like(ball)
            for ax, ay, rr in ((-34, -20, 13), (33, 26, 14), (-26, 33, 10), (36, -14, 9)):
                hole |= c.blob(x + ax, y + ay, rr, rr * 0.8, 1.5, ax * 0.1)
            c.put(hole & ball, "crust", 3, "lava", bias=0.4, seed=8)
        # A brow of black horns, like a crown pushed through the crust.
        for k in range(7):
            a = -0.96 + 0.32 * k
            if w and k == 1 or w == 2 and k == 4:
                continue
            b = turn((x, y), a, r - 6)
            c.put(c.limb([b, turn(b, a, 13), turn(turn(b, a, 13), a * 1.3 + (0.25 if a > 0 else -0.25 if a < 0 else 0), 13 + 6 * (k == 3) + 4 * (k % 2))], 5.4, 0.8), "burnt", 3, "metal", bias=0.3)
        # The one eye.
        ex, ey, wide, high = x + 1, y - 12, 28, 15 * q.lid
        for k in range(3):
            c.scar((ex - 34 + 3 * k, ey - 6 - 5 * k), (ex - 18 + 4 * k, ey - 15 - 3 * k - high * 0.3), wide=0.8)
            c.scar((ex + 34 - 3 * k, ey - 6 - 5 * k), (ex + 18 - 4 * k, ey - 15 - 3 * k - high * 0.3), wide=0.8)
        t = np.clip(1 - ((c.xx - ex) / wide) ** 2, 0, 1)
        lids = (abs(c.yy - ey - 1.5) < (high + 4.5) * t ** 0.7) & (t > 0)
        c.put(lids, "burnt", 3, "rough", bias=0.1)
        eye = (c.yy > ey - high * t ** 0.8) & (c.yy < ey + high * 0.8 * t ** 0.8) & (t > 0.02)
        c.flat(eye, "2a0810")
        inner = eye & roll(eye, 0, 2) & roll(eye, 1, 0)
        c.flat(inner, "f0c060" if not dim else "8a5a40")
        c.tint(inner & (c.yy < ey - high * 0.45), "a03a1c", 0.6)
        for k in range(8):  # Veins.
            a = k * pi / 4 + 0.35
            c.tint(c.limb([(ex + 24 * cos(a), ey + 13 * sin(a)), (ex + 13 * cos(a + 0.2), ey + 7 * sin(a + 0.2))], 0.6) & inner, "c02818", 0.9)
        px, py = ex + q.look[0] * 1.5, ey + q.look[1]
        c.flat(c.blob(px, py, 11.4, 11.4) & inner, "7a1018")
        c.flat(c.blob(px, py, 9.6, 9.6) & inner, "f04818" if not dim else "7a3a28")
        c.flat(c.blob(px, py, 6.6, 7) & inner, "ffb030" if not dim else "a8603c")
        c.flat(c.blob(px, py, 2.4 + 1.2 * hot, 10.5) & inner, "08040a")
        c.flat(c.blob(px - 3.4, py - 4, 1.7) & inner, "ffffff")
        # A mouth that runs across the whole disc.
        my, gap = y + 17, 4 + 13 * q.maw
        u = np.clip(1 - ((c.xx - x - 1) / 36) ** 2, 0, 1)
        curve = my + 5 * u - 3
        lips = (c.yy > curve - 5.4 * u ** 0.4) & (c.yy < curve + (gap + 5) * u ** 0.6) & (u > 0) & ball
        c.put(lips, "burnt", 3, "rough", bias=0.1)
        hole = (c.yy > curve - 1.5 * u) & (c.yy < curve + gap * u ** 0.7) & (u > 0.04) & ball
        c.flat(hole, "1c0408")
        c.tint(hole & (c.yy > curve + gap * 0.35), "8a1c18", 0.8)
        c.tint(hole & (c.yy > curve + gap * 0.62), glow, 0.9)
        for k in range(9):
            t = -0.88 + 0.22 * k
            v = max(0.0, 1 - t * t)
            tx, top = x + 1 + 36 * t, my + 5 * v - 3
            n = (6 + 7 * q.maw) * v ** 0.5
            c.put(c.poly((tx - 2.9, top - 2), (tx + 2.9, top - 2), (tx + 0.4, top - 1 + n)) & ball, "bonewhite", 1.4, bias=0.4)
            if k % 2:
                bot = top + gap * v ** 0.7
                c.put(c.poly((tx - 2.6, bot + 1), (tx + 2.6, bot + 1), (tx, bot - n * 0.8)) & ball, "bonewhite", 1.4)
        if w == 2:  # More eyes open where the crust has fallen away.
            for ax, ay, s in ((-34, 5, 5), (36, 1, 4.4), (-27, -32, 4.4), (28, -31, 5), (-22, 35, 3.6), (25, 34, 3.8)):
                c.flat(c.blob(x + ax, y + ay, s + 2, s + 0.8), "12060c")
                c.flat(c.blob(x + ax, y + ay, s, s - 1), "ffe28a")
                c.flat(c.blob(x + ax + 0.6, y + ay, s * 0.48, s * 0.7), "d02818")
                c.flat(c.blob(x + ax + 0.6, y + ay, 0.9, s * 0.6), "08040a")
    for h, s in ((q.near2, -1), (q.near, 1)):
        p = (x + h[0], h[1])
        base = s * (0.9 + 0.35 * (q.palm > 0.9)) if q.palm < 2 else pi - s * 0.2
        if c.row == RUSH and c.i > 2:
            base = 1.7
        if c.row == BLOW and c.i < 5:
            base = -s * 0.25
        hand_of_ash(c, p, (x, y), base, s, hot, glow, 1.2)
    for k in range(8 + 4 * w):  # Ash rises.
        t = (c.p / (2 * pi) + k * 0.33) % 1
        c.dot("ffb040" if k % 3 else "ff5a28", (x - 70 + (k * 59) % 140, y + 60 - 130 * t))


LORDS = [ashlord, abyssqueen, reaper, scorpion, drake, blacksun]


def board(k, file, wounds=(0, 1, 2), cells=((0, 0), (0, 4), (1, 3), (1, 5), (2, 4), (2, 5), (3, 4), (4, 1), (4, 5))):
    from PIL import Image
    shots = []
    for w in wounds:
        for row, i in cells:
            c = Lord(row, i, w)
            LORDS[k](c)
            shots.append(c.image())
    n = len(cells)
    wide, tall = shots[0].size
    cols = n if len(wounds) > 1 else min(n, 5)
    page = Image.new("RGBA", (wide * cols, tall * -(-len(shots) // cols)), "#4a4038")
    for j, s in enumerate(shots):
        page.alpha_composite(s, (j % cols * wide, j // cols * tall))
    page.save(file)


def write(keys):
    import json
    from multiprocessing import Pool
    from pathlib import Path
    root = Path(__file__).resolve().parents[1] / "assets_custom"
    (root / "bosses").mkdir(exist_ok=True)
    with Pool() as pool:
        for k in keys:
            for w in range(3):
                page, strip = sheet(LORDS[k], w, pool)
                page.save(root / f"bosses/boss{k}w{w}.png", optimize=True)
                if w == 0:  # Stands in where a single strip is asked for.
                    strip.save(root / f"cast/boss{k}.png", optimize=True)
                print(k, w, page.size, (root / f"bosses/boss{k}w{w}.png").stat().st_size)


if __name__ == "__main__":
    import sys
    if "--preview" in sys.argv:
        at = sys.argv.index("--preview")
        file, k = sys.argv[at + 1], int(sys.argv[at + 2])
        board(k, file, tuple(map(int, sys.argv[at + 3])) if len(sys.argv) > at + 3 else (0, 1, 2))
    else:
        write([int(v) for v in sys.argv[1:]] or range(len(LORDS)))
