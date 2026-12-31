"""Poses, armour trims and sheets for the big bosses, on top of the brushes in grim.py. All shapes are original.

A boss sheet has five rows of eight frames:
  0 move   a loop
  1 blow   frames 0-4 wind up for a blow of the body, 5-7 strike and follow through
  2 call   the same for magic and shots
  3 rush   0-2 crouch, 3-7 a loop at full speed
  4 rest   0-3 worn out, 4-7 the roar between two health bars
Coordinates are sprite pixels: the ground at y = 0, up negative, the middle at x = 0, facing right.
"""

from contextlib import contextmanager

from PIL import Image

from grim import INK, TONES, Canvas, cos, np, pi, rgb, roll, sin, turn

COLS, ROWS = 8, 5
MOVE, BLOW, CALL, RUSH, REST = range(ROWS)


def tone(name, *stops):
    a, b, c = (np.array(rgb(v), float) for v in stops)
    TONES[name] = np.array([a, a + (b - a) * 0.42, a + (b - a) * 0.78, b + (c - b) * 0.12, b + (c - b) * 0.52, c]).round().astype(np.uint8)


tone("obsidian", "0d0b16", "2b2a3c", "7f86a0")
tone("soot", "120c14", "33262e", "6f5558")
tone("oldgold", "3a1a1c", "a8702a", "ffe08a")
tone("cape", "1c0814", "5c1424", "b03a34")
tone("bonewhite", "4a3440", "b8a284", "fff4d4")


tone("abyss", "07141f", "17505a", "6fd0b4")
tone("abyssdeep", "080c1c", "152f48", "3f7f92")
tone("drowned", "2a3350", "7f9aa8", "e4f4e6")
tone("coral", "3a1030", "a8385c", "ff9a90")
tone("kelp", "060d14", "123038", "2f6a5c")
tone("shroud", "0a0716", "241c40", "5f4c92")
tone("shroudlight", "120c26", "3a2c66", "8f74cc")
tone("grave", "2e2440", "9c8ca0", "f4ecdc")
tone("silver", "161a30", "68779c", "eef4ff")


tone("sungold", "2a0e18", "a0601c", "ffe07a")
tone("sandblack", "120a12", "3c2424", "9a6a48")
tone("lapis", "0c1238", "28489c", "80b8ff")
tone("glacier", "0a1236", "2f629c", "c8f0ff")
tone("deepice", "0a1230", "24487c", "7cc0ec")
tone("membrane", "0a0e2a", "26356e", "6a8ed0")
tone("oldice", "2c3c64", "9cb8cc", "ffffff")
tone("crust", "08060c", "261a26", "74505a")
tone("burnt", "100a10", "38262c", "9a6450")


def mix(a, b, k):
    if isinstance(a, tuple):
        return tuple(mix(u, v, k) for u, v in zip(a, b))
    return a + (b - a) * k


class Pose:
    """Named joints, blended between key poses."""

    def __init__(self, **joints):
        self.__dict__.update(joints)

    def to(self, other, k):
        return Pose(**{n: mix(v, getattr(other, n), k) for n, v in self.__dict__.items()})

    def but(self, **joints):
        return Pose(**{**self.__dict__, **joints})


def ease(k):
    return k * k * (3 - 2 * k)


# How far the wind-up has gone in frames 0-4, then how much of the strike is left in 5-7.
WIND = (0.3, 0.62, 0.88, 1.0, 1.0)
HOLD = (1.0, 0.9, 0.45)


def swing(rest, wind, hit, i):
    if i < 5:
        return rest.to(wind, ease(WIND[i]))
    return rest.to(hit, HOLD[i - 5])


class Lord(Canvas):
    """A canvas that knows its row, frame and wounds, and can draw a part enlarged or turned."""

    def __init__(self, row, i, wound, half=176, top=236, low=14):
        super().__init__(1.0, left=half, top=top, low=low)
        self.m = np.array([[1.0, 0, half], [0, 1.0, top], [0, 0, 1]])
        self.gx, self.gy = np.meshgrid(np.arange(self.w) + 0.5, np.arange(self.h) + 0.5)
        self.row, self.i, self.wound = row, i, wound
        self.p = 2 * pi * i / 8 if row != REST else 2 * pi * (i % 4) / 4
        if row == RUSH:
            self.p = 2 * pi * max(0, i - 3) / 5
        self.sin, self.cos = sin(self.p), cos(self.p)
        self.striking = row in (BLOW, CALL) and i >= 5
        self.winding = row in (BLOW, CALL) and i < 5
        self.roar = row == REST and i >= 4
        self.tired = row == REST and i < 4
        self.heat = {MOVE: 0.0, RUSH: 0.6}.get(row, 0.0)
        if self.winding:
            self.heat = WIND[i]
        elif self.striking or self.roar:
            self.heat = 1.0

    @contextmanager
    def around(self, x, y, k=1.0, a=0.0, flip=False, wide=1.0, tall=1.0, dx=0.0, dy=0.0):
        """Everything drawn inside is enlarged k times, stretched, turned clockwise by a around (x, y) and moved."""
        old = self.m, self.s, self.xx, self.yy
        go = np.array([[1, 0, x + dx], [0, 1, y + dy], [0, 0, 1.0]]) @ np.array([[k * cos(a), -k * sin(a), 0], [k * sin(a), k * cos(a), 0], [0, 0, 1]])
        go = go @ np.diag([-wide if flip else wide, tall, 1]) @ np.array([[1, 0, -x], [0, 1, -y], [0, 0, 1.0]])
        self.m, self.s = self.m @ go, self.s * k * (wide * tall) ** 0.5
        n = np.linalg.inv(self.m)
        self.xx = n[0, 0] * self.gx + n[0, 1] * self.gy + n[0, 2]
        self.yy = n[1, 0] * self.gx + n[1, 1] * self.gy + n[1, 2]
        yield
        self.m, self.s, self.xx, self.yy = old

    def spot(self, x, y):
        q = self.m @ (x, y, 1)
        return q[0], q[1]

    def limb(self, pts, a, b=None):
        b = a if b is None else b
        if len(pts) == 2:
            pts = [pts[0], mix(tuple(pts[0]), tuple(pts[1]), 0.5), pts[1]]
        p, q, w = (self.spot(*v) for v in pts)
        out = np.zeros((self.h, self.w), bool)
        n = max(26, int((np.hypot(q[0] - p[0], q[1] - p[1]) + np.hypot(w[0] - q[0], w[1] - q[1])) * 1.6))
        for i in range(n + 1):
            t = i / n
            u = 1 - t
            x, y = (u * u * p[j] + 2 * u * t * q[j] + t * t * w[j] for j in (0, 1))
            r = max(0.52, (a + (b - a) * t) * self.s)
            part = np.s_[max(0, int(y - r) - 1) : max(0, int(y + r) + 2), max(0, int(x - r) - 1) : max(0, int(x + r) + 2)]
            out[part] |= (self.gx[part] - x) ** 2 + (self.gy[part] - y) ** 2 <= r * r
        return out

    def dot(self, color, *pts, on=False):
        for v in pts:
            x, y = self.spot(*v)
            m = (np.floor(self.gx) == np.floor(x)) & (np.floor(self.gy) == np.floor(y))
            self.tint(m, color) if on else self.flat(m, color)

    def rim(self, mask, name, wide=2, bias=0.0):
        """A band of another metal along the edge of a plate."""
        m = mask
        for _ in range(wide):
            m = m & roll(m, 1, 0) & roll(m, -1, 0) & roll(m, 0, 1) & roll(m, 0, -1)
        edge = mask & ~m
        self.put(edge, name, 1.3, "metal", bias=bias, line=False)
        dark = m & ~(roll(m, 1, 0) & roll(m, 0, 1) & roll(m, -1, 0) & roll(m, 0, -1))
        self.tint(dark, "0a0610", 0.55)
        return edge

    def crack(self, *pts, color="ff9a30", core="fff0a0", wide=1.0):
        """A glowing split along a broken line."""
        for a, b in zip(pts, pts[1:]):
            self.tint(self.limb([a, b], wide + 1.6), color, 0.35)
        for a, b in zip(pts, pts[1:]):
            self.tint(self.limb([a, b], wide), color, 1)
        for a, b in zip(pts, pts[1:-1]):
            self.tint(self.limb([a, b], max(0.5, wide - 0.7)), core, 1)

    def scar(self, *pts, wide=0.6):
        for a, b in zip(pts, pts[1:]):
            self.tint(self.limb([a, b], wide), "08050c", 0.85)

    def spike(self, a, angle, long, fat, name="bone", bend=0.0, tex="rough"):
        """A horn or spike. A bend curls it."""
        m = turn(a, angle, long * 0.55)
        return self.put(self.limb([a, m, turn(m, angle + bend, long * 0.55)], fat, 0.6), name, max(1.5, fat * 0.8), tex)

    def rivets(self, color, *pts):
        for x, y in pts:
            self.dot("0a0610", (x + 1, y + 1), on=True)
            self.dot(color, (x, y), on=True)


def arm_of(root, angle, length, curl=0.0, wave=0.0, phase=0.0, n=14, late=1.0):
    """Points of a tentacle or tail that leaves root at an angle, curls and ripples."""
    pts, a = [root], angle
    for i in range(n):
        t = (i + 1) / n
        a = angle + curl * t ** late + wave * t * sin(phase + 4.2 * t)
        pts.append(turn(pts[-1], a, length / n))
    return pts


def tube(c, pts, a, b, name, bulge=None, tex=None, bias=0.0, seed=0, power=1.0):
    m = np.zeros((c.h, c.w), bool)
    n = len(pts) - 1
    r = [a + (b - a) * (i / n) ** power for i in range(n + 1)]
    for i in range(n):
        m |= c.limb([pts[i], pts[i + 1]], r[i], r[i + 1])
    return c.put(m, name, bulge or max(2, a * 0.7), tex, bias=bias, seed=seed)


def dance(c, x, y, wide, tall, n, seed=0, colors=("7a1420", "f0641e", "ffc040", "fff6b0")):
    """A bed of separate flames."""
    for i in range(n):
        t = (i + 0.5) / n * 2 - 1
        h = tall * (0.62 + 0.38 * sin(c.p * 2 + i * 2.4 + seed)) * (1 - 0.45 * t * t)
        c.fire(x + t * wide, y, max(2.5, wide / n * 1.7), max(4, h), c.p + i * 1.3 + seed, colors)


SOLE = 14  # Rows of a cell below the ground, as Art::lordSole.


def cell(job):
    draw, row, i, wound = job
    c = Lord(row, i, wound)
    draw(c)
    return np.array(c.image())


def sheet(draw, wound, pool):
    """Every pose on one page, cut to the widest and tallest of them. Returns the page and the walking strip."""
    shots = pool.map(cell, [(draw, row, i, wound) for row in range(ROWS) for i in range(COLS)])

    for k, a in enumerate(shots):
        if a[0, :, 3].any() or a[:, 0, 3].any() or a[:, -1, 3].any():
            print(f"{getattr(draw, '__name__', draw)} row {k // COLS} frame {k % COLS} touches the edge")

    def page(shots, cols, low):
        alpha = np.max([a[..., 3] for a in shots], axis=0) > 0
        ys, xs = np.nonzero(alpha)
        mid = shots[0].shape[1] // 2
        half, top = int(max(mid - xs.min(), xs.max() + 1 - mid)), int(ys.min())
        bottom = shots[0].shape[0] - (0 if low is None else low)
        out = Image.new("RGBA", (2 * half * cols, (bottom - top) * (len(shots) // cols)))
        for k, a in enumerate(shots):
            out.paste(Image.fromarray(a[top:bottom, mid - half : mid + half]), (k % cols * 2 * half, k // cols * (bottom - top)))
        return out.quantize(255, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)

    return page(shots, COLS, None), page(shots[:COLS], COLS, SOLE - 1)


__all__ = ["BLOW", "CALL", "COLS", "INK", "Lord", "MOVE", "Pose", "REST", "ROWS", "RUSH", "TONES", "arm_of", "cos", "dance", "ease", "mix", "np", "sheet",
           "pi", "rgb", "roll", "sin", "swing", "tone", "tube", "turn"]
