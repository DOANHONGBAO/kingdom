"""Draw the six main bosses. All shapes are original. See lordkit.py for the rows of a sheet.

python tools/draw_lords.py                    writes every sheet
python tools/draw_lords.py --preview FILE 0   a board of boss 0
"""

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
    c.put(cloth, "cape", 7, "cloth", bias=-0.5)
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


LORDS = [ashlord]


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
