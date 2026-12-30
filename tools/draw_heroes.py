"""Draw the evolved forms of every hero as animation sheets (Pillow, NumPy).

All shapes are original. Each form is one entry of FORMS: a body, a head, a weapon and a few
ornaments, so a new hero needs new entries and, at most, a new head or weapon function.

A sheet has 8 columns and 3 rows: 6 standing, 8 walking and 6 striking frames that face right.
The feet stand at (CX, FOOT) of each frame. Run with --preview FILE for an enlarged overview.
"""

import sys
from math import cos, pi, radians, sin
from pathlib import Path

import numpy as np
from PIL import Image, ImageColor, ImageDraw

OUT = Path(__file__).resolve().parents[1] / "assets_custom/heroes"
W, H, CX, FOOT = 72, 60, 34, 52
INK = "17162b"
COUNTS = (6, 8, 6)

# Every ramp runs from shadow to light.
RAMP = {
    "steel": "2f3558 56638f 8c9dc4 c3d1e8 f6fbff",
    "blued": "1d2a52 2f4a86 4c78c0 86b4ea d8f0ff",
    "gold": "6b3420 a85f28 e2982f ffc94a fff3b0",
    "ember": "4a1230 8e2038 d8423f ff8a3c ffe07a",
    "red": "4c1430 8a2338 cc3a3e ee5f4c",
    "crimson": "380f2c 6c1a38 a92a3f d9484a",
    "white": "7a7fa8 b3b9d8 dfe4f4 ffffff",
    "ivory": "8a6f6a c9ab8e efdcb8 fffaea",
    "night": "14122a 241f48 3b3270 5d4fa0",
    "void": "120d22 23163f 3f2468 6a3a9c",
    "violet": "35205f 5b3596 8f58d8 c896ff",
    "green": "17382f 2a6044 4f9654 8fce6c",
    "teal": "143c4e 1f6a78 35a39c 86e6c6",
    "sky": "23407e 3a78c8 66c0f4 c4f6ff",
    "leather": "3a2230 5e3a34 94603f c98f5a",
    "skin": "a8644e d9946c f7c69a ffe2c0",
    "hair": "6b2f22 a8512a e08a3a ffc566",
    "silver": "5d6796 97a4d0 cfdaf4 ffffff",
    "fox": "7a2a1e c4502a f58a3a ffc478",
    "bone": "5b4a5c 9c8a86 d8ccb4 fff8e2",
    "scale": "3a0f22 741c2c b3322f e8603a",
    "flame": "b8283a f0563a ff9a3c ffd95a fffbd0",
    "holy": "d88a34 ffbe4a ffe58a fffce0",
    "moon": "5a55b8 8f96ee c8dcff ffffff",
    "wisp": "2456c8 3c9cf0 7ce6ff f0ffff",
    "dark": "2a0f4c 6a28b0 b45cff f0c4ff",
    "wood": "3d2530 6a4236 9c6a42 c99a60",
    "black": "0e0c1c 1c1a34 2f2d52 4c4c7c",
}
RAMP = {k: [ImageColor.getrgb("#" + c) for c in v.split()] for k, v in RAMP.items()}


class Canvas:
    def __init__(self):
        self.px = np.zeros((H, W, 4), np.uint8)

    # Light falls from the upper left. Rims catch it and undersides lose it.
    def put(self, mask, ramp, line=INK, light=0.0, soft=1.0):
        mask = np.asarray(mask, bool)
        if not mask.any():
            return
        tones = RAMP[ramp]
        ys, xs = np.nonzero(mask)
        cx, cy = (xs.min() + xs.max()) / 2, (ys.min() + ys.max()) / 2
        rx, ry = max(1, (np.ptp(xs) + 1) / 2), max(1, (np.ptp(ys) + 1) / 2)
        pad = np.pad(mask, 1)
        value = 0.52 + light - soft * (0.24 * (xs - cx) / rx + 0.3 * (ys - cy) / ry)
        value += 0.13 * ~pad[ys, xs + 1] + 0.07 * ~pad[ys + 1, xs]
        value -= 0.16 * ~pad[ys + 2, xs + 1] + 0.1 * ~pad[ys + 1, xs + 2]
        tone = np.clip((value * len(tones)).astype(int), 0, len(tones) - 1)
        if line:
            rim = pad[:-2, 1:-1] | pad[2:, 1:-1] | pad[1:-1, :-2] | pad[1:-1, 2:]
            self.px[rim & ~mask] = (*ImageColor.getrgb("#" + line), 255)
        self.px[ys, xs, :3] = np.array(tones)[tone]
        self.px[ys, xs, 3] = 255

    # Heat fades from the origin outwards. Used for flames and light.
    def heat(self, mask, ramp, origin, span, line=None):
        self.put(mask, ramp, line=line)
        ys, xs = np.nonzero(mask)
        far = np.hypot(xs - origin[0], ys - origin[1]) / span
        far += 0.05 * ((xs + ys) % 2)
        tones = RAMP[ramp]
        tone = np.clip(((1.05 - far) * len(tones)).astype(int), 0, len(tones) - 1)
        self.px[ys, xs, :3] = np.array(tones)[tone]

    def dots(self, points, color):
        for x, y in points:
            x, y = round(x), round(y)
            if 0 <= x < W and 0 <= y < H:
                self.px[y, x] = (*ImageColor.getrgb("#" + color), 255)


def shape(points):
    image = Image.new("1", (W, H))
    ImageDraw.Draw(image).polygon([(round(x), round(y)) for x, y in points], fill=1)
    return np.array(image)


def disc(x, y, rx, ry=None):
    ry = ry or rx
    yy, xx = np.mgrid[:H, :W]
    return ((xx - x) / (rx + 0.01)) ** 2 + ((yy - y) / (ry + 0.01)) ** 2 <= 1


def ring(x, y, outer, inner):
    return disc(x, y, outer) & ~disc(x, y, inner)


# A stroke along a quadratic curve whose half width runs from a to b.
def curve(p, q, r, a, b, steps=26):
    mask = np.zeros((H, W), bool)
    for i in range(steps + 1):
        t = i / steps
        u = 1 - t
        x = u * u * p[0] + 2 * u * t * q[0] + t * t * r[0]
        y = u * u * p[1] + 2 * u * t * q[1] + t * t * r[1]
        mask |= disc(x, y, max(0.5, a + (b - a) * t))
    return mask


def stroke(p, r, a, b=None):
    return curve(p, ((p[0] + r[0]) / 2, (p[1] + r[1]) / 2), r, a, a if b is None else b)


class Pose:
    def __init__(self, form, action, step):
        walk, strike = action == 1, action == 2
        self.action, self.step = action, step
        phase = 2 * pi * step / COUNTS[action]
        self.phase = phase
        self.stride = [round(3.4 * sin(phase)), round(-3.4 * sin(phase))] if walk else [0, 0]
        self.lift = [2 * (cos(phase) > 0.3), 2 * (cos(phase) < -0.3)] if walk else [0, 0]
        self.bob = int(walk and step % 4 in (1, 2)) - int(action == 0 and step in (2, 3))
        self.lean = (-1, -2, 1, 3, 2, 1)[step] if strike else int(walk)
        self.sway = sin(phase) * (1.6 if walk else 0.8) + (2.2 if walk else 0) + (step if strike else 0) * 0.5
        self.flap = sin(phase) * (0.2 if walk else 0.12) - (0.35 if strike and step in (2, 3) else 0)
        self.power = (0, 0.5, 1, 1, 0.6, 0.2)[step] if strike else 0.0
        grow = form["size"]
        self.leg, self.torso, self.head = 7 + grow + form.get("tall", 0), 8 + grow, 5 + 0.25 * grow
        self.x = CX + self.lean
        self.hip = FOOT - self.leg + self.bob
        self.neck = self.hip - self.torso
        self.hy = self.neck - self.head + 1.5
        self.shoulder = (self.x + 1, self.neck + 2.5)


# ---------------------------------------------------------------- behind the body
def wing(c, p, kind, ramp, span, far=False):
    side = 1 if far else -1
    span *= 0.72 if far else 1
    x, y = p.x + side * 2, p.neck + 3
    if kind == "feather":
        n, wide = 8, 1.1 + span * 0.075
        for i in range(n):
            t = i / (n - 1)
            a = radians(48 + 104 * t) + p.flap * (1.1 - t)
            size = span * (1 - 0.5 * t**1.4)
            tip = (x + side * size * sin(a), y + 0.5 - size * -cos(a) * -1)
            bend = (x + side * size * 0.62 * sin(a - 0.42), y - size * 0.62 * cos(a - 0.42) - 2)
            c.put(curve((x, y), bend, tip, wide, wide * 0.5), ramp, line=form_line(ramp), light=-0.18 * far + 0.14 - 0.2 * t)
        # Short coverts hide the roots.
        for i in range(4):
            a = radians(52 + 28 * i) + p.flap
            c.put(stroke((x, y), (x + side * span * 0.48 * sin(a), y - span * 0.48 * cos(a)), wide, wide * 0.8), ramp, line=form_line(ramp) if i == 3 else None,
                  light=0.26 - 0.2 * far - 0.05 * i)
    elif kind == "dragon":
        up = p.flap * 9
        root, elbow = (x, y + 1), (x + side * span * 0.42, y - span * 0.62 - up)
        tips = [(x + side * span * 1.02, y - span * 0.42 - up), (x + side * span * 0.98, y + span * 0.16 - up * 0.6),
                (x + side * span * 0.62, y + span * 0.48 - up * 0.2)]
        web = [root, elbow]
        for i, tip in enumerate(tips):
            web.append(tip)
            after = tips[i + 1] if i < 2 else root
            web.append(((tip[0] + after[0]) / 2 - side * span * 0.13, (tip[1] + after[1]) / 2 - span * 0.1))
        c.put(shape(web), ramp, light=-0.12 - 0.14 * far)
        for tip in tips:
            c.put(stroke(elbow, tip, 0.6), "scale", line=None, light=0.25)
        c.put(stroke(root, elbow, 1.3, 1), "scale", light=0.1)
        c.put(curve(elbow, (elbow[0], elbow[1] - 3), (elbow[0] - side * 2, elbow[1] - 5), 1, 0.5), "bone")
    else:  # Tongues of flame.
        mask = np.zeros((H, W), bool)
        for i in range(7):
            t = i / 6
            a = radians(34 + 96 * t) + p.flap
            size = span * (1 - 0.42 * t) * (1 + 0.12 * sin(p.phase * 2 + 2.1 * i))
            tip = (x + side * size * sin(a), y - size * cos(a) - 4)
            bend = (x + side * size * 0.8 * sin(a + 0.35), y - size * 0.45 * cos(a + 0.35) + 3)
            mask |= curve((x, y + 1), bend, tip, 3.2, 0.5)
        c.heat(mask, ramp, (x, y), span * (0.95 if far else 1.1), form_line(ramp))


def form_line(ramp):
    return {"flame": "6c1430", "dark": "1a0b36", "wisp": "152a70", "holy": "8a4a22", "moon": "2c2a70"}.get(ramp, INK)


def halo(c, p, kind, ramp):
    x, y = p.x - 1, p.hy
    if kind == "eclipse":  # A dark sun with a corona, behind the head.
        for i in range(12):
            a = pi * i / 6 + p.phase / 6
            size = 14 if i % 2 else 16.5
            c.put(stroke((x + 9 * cos(a), y + 9 * sin(a)), (x + size * cos(a), y + size * sin(a)), 1.2, 0.5), ramp,
                  line=form_line(ramp), light=0.15)
        c.put(disc(x, y, 11.5), ramp, line=form_line(ramp), light=0.25)
        c.put(disc(x, y, 9.3), "black", line=None, light=-0.2)
    elif kind == "ring":
        c.put(ring(x, y, 10.5, 8.7), ramp, line=form_line(ramp), light=0.2)
        for i in range(8):
            a = pi * i / 4 + p.phase / 8
            c.dots([(x + 12.5 * cos(a), y + 12.5 * sin(a))], "%02x%02x%02x" % RAMP[ramp][-1])
    elif kind == "crescent":
        c.put(disc(x - 1, y - 1, 11.5) & ~disc(x + 3, y - 4, 10), ramp, line=form_line(ramp), light=0.2)


def cape(c, p, ramp, trim, long, torn):
    top, hem = p.neck + 1, min(FOOT - 1, p.neck + 3 + (p.torso + p.leg) * long)
    back = p.x - 6 - 3 * long - p.sway * 1.6
    edge = []
    n = 6
    for i in range(n + 1):
        t = i / n
        drop = (2.6 if i % 2 else 0) * torn + sin(p.phase + 2.4 * t) * 0.9
        edge.append((back + (p.x + 3 - back) * t, hem - drop + 1.5 * (1 - t) * -p.power))
    mask = shape([(p.x + 3, top), (p.x - 4, top), (p.x - 6 - p.sway * 0.5, (top + hem) / 2), *edge])
    c.put(mask, ramp, light=-0.04)
    # Folds, then a coloured hem.
    for k in (0.3, 0.62):
        x0 = back + (p.x + 3 - back) * k
        fold = stroke((p.x - 2 + 3 * k, top + 4), (x0, hem - 3), 0.5) & mask
        c.px[fold, :3] = RAMP[ramp][0]
    if trim:
        shifted = np.zeros_like(mask)
        shifted[:-2] = mask[2:]
        low = mask & ~shifted
        low[: int(hem - 7)] = False
        c.px[low, :3] = RAMP[trim][-2]


def tails(c, p, n, ramp, tip):
    for i in range(n):
        t = i / max(1, n - 1)
        a = radians(208 + 96 * t) + 0.12 * sin(p.phase + i)
        size = 19 + 3 * sin(pi * t)
        root = (p.x - 3, p.hip + 1)
        end = (root[0] + size * cos(a), root[1] + size * sin(a) * 0.95 + 5)
        bend = (root[0] + size * 0.9 * cos(a - 0.7), root[1] + size * 0.7 * sin(a - 0.7) + 7)
        c.put(curve(root, bend, end, 1.4, 2.9), ramp, light=0.05)
        c.put(disc(*end, 2.4), tip, line=None, light=0.2)
        c.put(stroke(end, (end[0] - 1.5, end[1] - 4), 1.5, 0.5), tip, line=None, light=0.3)


def dragon_tail(c, p):
    root, end = (p.x - 3, p.hip + 1), (p.x - 20 - p.sway, FOOT - 5)
    c.put(curve(root, (p.x - 12, FOOT + 5), end, 2.8, 0.8), "scale")
    c.put(shape([(end[0] - 4, end[1] - 4), (end[0] + 2, end[1] - 2), (end[0], end[1] + 2)]), "ember")


# ---------------------------------------------------------------- body
def legs(c, p, ramp, boot):
    for i in (1, 0):
        hx = p.x + (2 if i == 0 else -2)
        fx, fy = hx + p.stride[i], FOOT - p.lift[i]
        knee = ((hx + fx) / 2 + 0.8, (p.hip + fy) / 2)
        c.put(curve((hx, p.hip), knee, (fx, fy - 2), 1.9, 1.5), ramp, light=-0.18 * i)
        c.put(shape([(fx - 2, fy - 4), (fx + 1, fy - 4), (fx + 3, fy - 1), (fx + 3, fy), (fx - 2, fy)]), boot, light=-0.12 * i)


def torso(c, p, form):
    x, top, hip = p.x, p.neck, p.hip
    kind, main, trim = form["body"], form["main"], form["trim"]
    if kind == "robe":
        flare = 7 + form["size"] * 0.7
        s = p.sway * 0.7
        c.put(shape([(x - 3, top + 1), (x + 4, top + 1), (x + 5, hip), (x + flare - s * 0.3 + p.stride[0] * 0.4, FOOT),
                     (x - flare - s, FOOT), (x - 5, hip)]), main)
        # Open front with a lighter panel, then the hem.
        c.put(shape([(x + 1, top + 3), (x + 3, top + 3), (x + 5 + p.stride[0] * 0.3, FOOT - 1), (x - p.stride[1] * 0.2, FOOT - 1)]),
              form.get("inner", trim), line=None, light=-0.05)
        hem = shape([(x - flare - s, FOOT - 2), (x + flare - s * 0.3 + p.stride[0] * 0.4, FOOT - 2),
                     (x + flare - s * 0.3 + p.stride[0] * 0.4, FOOT), (x - flare - s, FOOT)])
        c.put(hem & (c.px[..., 3] > 0), trim, line=None, light=0.12)
        c.put(shape([(x - 5, hip - 1), (x + 5, hip - 1), (x + 5, hip + 1), (x - 5, hip + 1)]), trim, light=0.1)
    elif kind == "plate":
        c.put(shape([(x - 4, hip - 1), (x + 4, hip - 1), (x + 6, hip + 4), (x + 1, hip + 3), (x - 5, hip + 4)]), main, light=-0.15)
        c.put(shape([(x - 5, top + 1), (x + 4, top + 1), (x + 5, top + 5), (x + 3, hip), (x - 3, hip), (x - 5, top + 5)]), main)
        c.put(shape([(x, top + 2), (x + 3, top + 2), (x + 3, hip + 6), (x + 1, hip + 7), (x, hip + 6)]), form.get("cloth", trim), line=None)
        c.put(shape([(x - 4, hip - 1), (x + 4, hip - 1), (x + 4, hip), (x - 4, hip)]), trim, light=0.15)
        c.dots([(x + 2, top + 4), (x + 1, top + 5), (x + 3, top + 5), (x + 2, top + 6)], form["glow"])
        c.dots([(x + 2, top + 5)], "ffffff")
    else:  # A slim tunic with a flared skirt.
        c.put(shape([(x - 4, top + 1), (x + 3, top + 1), (x + 3, hip - 2), (x - 3, hip - 2)]), main)
        c.put(shape([(x - 3, hip - 2), (x + 3, hip - 2), (x + 6, hip + 4), (x + 2, hip + 3), (x, hip + 5), (x - 3, hip + 3), (x - 6 - p.sway * 0.5, hip + 4)]),
              form.get("cloth", main), light=-0.05)
        c.put(stroke((x - 3, hip - 2), (x + 3, hip - 2), 0.6), trim, line=None, light=0.2)
        c.put(stroke((x - 3, top + 2), (x + 3, hip - 4), 0.5), trim, line=None, light=0.05)
        c.dots([(x + 1, hip - 2)], form["glow"])


def pauldron(c, p, form):
    n = form.get("shoulder", 0)
    if not n:
        return
    main, trim = form.get("guard", form["main"]), form["trim"]
    for side, light in ((1, -0.12), (-1, 0.08)):
        x, y = p.x + side * 5 - 0.5, p.neck + 2.5
        c.put(disc(x, y, 2.6 + 0.4 * n, 2.2 + 0.3 * n), main, light=light)
        c.put(stroke((x - 2 - 0.3 * n, y + 1.6), (x + 2 + 0.3 * n, y + 1.6), 0.5), trim, line=None, light=0.2 + light)
        if n > 2:
            c.put(curve((x + side, y - 1), (x + side * 4, y - 2), (x + side * (3 + n), y - 4 - n), 1.4, 0.5), trim, light=0.1)


def arm(c, p, form, hand, back=False):
    s = (p.x - 3, p.neck + 3) if back else p.shoulder
    mid = ((s[0] + hand[0]) / 2, (s[1] + hand[1]) / 2 + 1.5)
    c.put(curve(s, mid, hand, 1.6, 1.3), form.get("sleeve", form["main"]), light=-0.15 if back else 0.08)
    c.put(disc(hand[0], hand[1], 1.3), form.get("glove", "skin"), light=0.1)


# ---------------------------------------------------------------- heads
def face(c, p, eyes="2a2140"):
    x, y = p.x + 1, p.hy
    c.put(disc(x, y, p.head - 0.4, p.head - 0.6), "skin", light=0.16, soft=0.6)
    for dx in (1, 4):
        c.dots([(x + dx, y), (x + dx, y + 1)], eyes)
        c.dots([(x + dx, y - 0.0)], eyes)
    c.dots([(x, y + 2.4), (x + 4.4, y + 2.4)], "f09a80")


def hood(c, p, form):
    ramp, trim = form["hood"], form["trim"]
    x, y, r = p.x, p.hy, p.head
    c.put(curve((x + 1, y - r), (x - r - 4, y - r - 1), (x - r - 4 - p.sway * 0.4, y + 2), 3, 0.7), ramp, light=-0.1)
    hair(c, p, form, short=True)
    c.put(disc(x, y, r + 1.3, r + 1), ramp)
    c.put(disc(x + 2, y + 1, r - 0.9, r - 1.2), "black", line=None, light=-0.3)
    c.put(disc(x + 2.2, y + 1.4, r - 1.6, r - 1.8), "skin", line=None, light=0.15, soft=0.6)
    c.put(shape([(x - 1, y - 2), (x + 5, y - 2.4), (x + 3, y - 0.6), (x - 2, y + 1.4)]), form["hair"], line=None)
    c.dots([(x + 2, y + 1), (x + 2, y + 2), (x + 5, y + 1), (x + 5, y + 2)], "2a2140")
    c.put(curve((x + r, y - 3), (x, y - r - 2.6), (x - r + 1, y - 2), 0.6, 0.6), trim, line=None, light=0.2)
    if form.get("feather"):
        c.put(curve((x - 3, y - r), (x - 6, y - r - 6), (x - 12 - p.sway, y - r - 5), 1.4, 0.5), form["feather"])


def hair(c, p, form, short=False):
    ramp, x, y, r = form["hair"], p.x, p.hy, p.head
    if short:
        c.put(curve((x - 2, y + 2), (x - 5, y + 6), (x - 4 - p.sway * 0.6, y + 11), 1.8, 0.7), ramp)
        return
    long = form.get("mane", 1)
    for i, (dx, far) in enumerate(((-2, 0), (0, 3), (-1, -4))):
        end = (x - 9 * long ** 0.5 + far - p.sway * 1.7, y + 9 + 7 * long - abs(far) + sin(p.phase + i))
        c.put(curve((x + dx, y - 2), (x - r - 4, y + 2 + i), end, 2.8, 0.7), ramp, light=0.04 * i - 0.05)


def maiden(c, p, form):
    x, y, r, ramp = p.x, p.hy, p.head, form["hair"]
    c.put(disc(x - 0.6, y - 0.6, r + 1, r + 0.7), ramp)
    face(c, p, form.get("eyes", "2a2140"))
    # Fringe swept to one side, and a lock in front of the ear.
    c.put(shape([(x - r, y + 1), (x - r + 1, y - r + 1), (x + 1, y - r - 1), (x + r + 1, y - 2), (x + 4, y - 2), (x + 2, y - 3.4), (x, y - 1), (x - 2, y - 1), (x - 3, y + 4), (x - r, y + 4)]),
          ramp, line=None, light=0.12)
    trim = form["trim"]
    c.put(curve((x - 3, y - 3.4), (x + 2, y - 4.6), (x + r + 0.6, y - 2.6), 0.6, 0.6), trim, line=None, light=0.25)
    crest = form.get("crest")
    if crest == "gem":
        c.dots([(x + 3, y - 4), (x + 3, y - 5)], form["glow"])
        c.put(curve((x - 4, y - 1), (x - 8, y - 4), (x - 10, y - 8), 1.3, 0.5), form.get("feather", "white"))
    elif crest == "moon":
        c.put(disc(x + 2, y - r - 2, 3.4) & ~disc(x + 2, y - r - 3.8, 2.8), trim, light=0.2)
    elif crest == "crown":
        for dx, up in ((-3, 3), (0, 5), (3, 7), (6, 4)):
            c.put(stroke((x + dx, y - r + 0.6), (x + dx * 1.15, y - r - up), 1.1, 0.5), trim, light=0.15)
        c.dots([(x + 3, y - r - 1), (x + 3, y - r)], form["glow"])
    elif crest == "fox":
        for dx, light in ((5, -0.1), (-3, 0.05)):
            ear = [(x + dx - 3, y - r + 2), (x + dx - 1.5 - 0.3 * dx, y - r - 7), (x + dx + 2.6, y - r + 1)]
            c.put(shape(ear), ramp, light=light)
            c.put(shape([(x + dx - 1.2, y - r + 1), (x + dx - 1 - 0.25 * dx, y - r - 4), (x + dx + 1, y - r + 1)]), "fox", line=None)
        # The mask sits on the side of the head, with red markings.
        c.put(shape([(x + 1, y - 3), (x + r + 1, y - 3), (x + r + 2, y + 1), (x + r, y + 3), (x + 3, y + 1)]), "white", light=0.1)
        c.dots([(x + 3, y - 1), (x + 4, y - 1), (x + r + 1, y - 1)], "d8323f")
        c.dots([(x + 4, y - 2), (x + 4, y - 3), (x + r + 1, y + 1)], "d8323f")


def helmet(c, p, form):
    x, y, r = p.x, p.hy, p.head
    ramp, trim, glow = form.get("guard", form["main"]), form["trim"], form["glow"]
    crest = form["crest"]
    if crest in ("plume", "mane"):
        big, n = (1, 3) if crest == "plume" else (1.3, 5)
        strands = [curve((x + 3 - i, y - r), (x - 4 - 1.4 * i, y - r - 7 * big + 1.6 * i), (x - 8 * big - p.sway * 1.5 + i, y - 4 + 3.4 * i), 2.6, 0.8) for i in range(n)]
        c.put(np.any(strands, axis=0), form["plume"], light=0.08)
        for i in range(1, n):  # Partings between the strands.
            c.put(curve((x + 1 - i, y - r), (x - 5 - 1.4 * i, y - r - 5 * big + 1.6 * i), (x - 7 * big - p.sway * 1.5 + i, y - 3 + 3.4 * i), 0.5, 0.5), form["plume"], line=None, light=-0.35)
    if crest in ("horns", "dragon"):
        c.put(curve((x + 3, y - 3), (x + 10, y - 5), (x + 9, y - r - 8), 1.7, 0.5), form.get("horn", trim), light=-0.12)
    c.put(disc(x, y, r + 0.7, r + 0.5), ramp)
    if crest == "dragon":  # The upper jaw of a dragon frames the face.
        c.put(shape([(x - 3, y - r + 0.5), (x + 3, y - r - 1), (x + r + 5, y - 2.4), (x + r + 5, y - 0.4), (x + 2, y - 0.6), (x - 3, y + 1)]), ramp, light=0.1)
        c.dots([(x + 3, y - 3), (x + 4, y - 3)], glow)
        c.dots([(x + r + 3.6, y + 0.6), (x + r + 0.8, y + 0.6), (x + 4, y + 0.6)], "fff8e2")
        c.put(shape([(x + 1, y + 1), (x + r, y + 1), (x + r - 1, y + 4), (x + 1, y + 4)]), "black", line=None, light=-0.2)
        c.dots([(x + 2, y + 2), (x + 5, y + 2)], glow)
        for i in range(3):
            c.put(stroke((x - 1 - 2 * i, y - r + 1.6 * i), (x - 4 - 3 * i, y - r - 3 + 2.4 * i), 1.2, 0.5), "ember")
    else:
        # A dark visor with two lit eyes and a trimmed brow.
        c.put(shape([(x, y - 1), (x + r + 0.6, y - 1), (x + r + 0.4, y + 1.4), (x + 3.4, y + 1.6), (x + 3, y + 4.4), (x + 1.4, y + 4.4), (x + 1.4, y + 1.6), (x, y + 1.4)]), "black", line=None, light=-0.35)
        c.dots([(x + 1, y), (x + 2, y), (x + 5, y), (x + 4, y)], glow)
        c.put(curve((x - r + 1, y - 0.6), (x + 2, y - 3.6), (x + r + 1, y - 1.6), 0.7, 0.7), trim, line=None, light=0.2)
        c.put(stroke((x + 2, y - r), (x + 2.6, y - 2.4), 0.6), trim, line=None, light=0.25)
    if crest == "crown":
        for dx, up in ((-4, 1), (-1, 2.4), (2, 4.4), (5, 2)):
            c.put(stroke((x + dx, y - r + 1), (x + dx * 1.2, y - r - up), 1.2, 0.5), trim, light=0.1)
        c.dots([(x + 2, y - r), (x + 2, y - r - 1)], glow)
    if crest in ("horns", "dragon"):
        c.put(curve((x - 3, y - 2), (x - 10, y - 5), (x - 10, y - r - 8), 1.9, 0.5), form.get("horn", trim), light=0.12)


def wizard(c, p, form):
    x, y, r = p.x, p.hy, p.head
    trim, ramp, crest = form["trim"], form.get("hat", form["main"]), form["crest"]
    if crest != "blaze":
        c.put(disc(x + 1, y + 0.6, r - 0.2, r - 0.6), "skin", light=0.12, soft=0.6)
    if crest == "blaze":  # A burning head, crowned.
        locks = []
        for i in range(6):
            t, wave = i / 5, sin(p.phase * 2 + 1.7 * i)
            top = y - r - 4 - 7 * sin(pi * (t * 0.7 + 0.2)) - wave
            locks.append(curve((x - 4 + 7 * t, y), (x - 8 + 11 * t, y - r - 1), (x - 11 + 14 * t - p.sway, top), 3, 0.5))
        c.heat(np.any(locks, axis=0), "flame", (x + 1, y - 1), 17, form_line("flame"))
        c.put(disc(x + 1, y + 0.4, r - 0.1, r - 0.4), "black", light=-0.05)
        c.dots([(x + 2, y), (x + 3, y), (x + 5, y), (x + 2, y - 1), (x + 5, y - 1)], "ffe57a")
        c.put(curve((x - 4, y - 2.6), (x + 1, y - 4.4), (x + r + 0.6, y - 2.4), 0.9, 0.9), trim, light=0.2)
        for dx, up in ((-3, 4), (1, 7), (5, 5)):
            c.put(stroke((x + dx, y - 3.4), (x + dx * 1.15, y - 4 - up), 1.1, 0.5), trim, light=0.15)
        c.dots([(x + 1, y - 4), (x + 1, y - 5)], form["glow"])
    elif crest == "skull":
        c.put(curve((x + 3, y - 2), (x + 11, y - 3), (x + 11, y - r - 7), 1.8, 0.5), "bone", light=-0.15)
        c.put(disc(x - 0.6, y - 0.4, r + 1.6, r + 1.5), ramp)
        c.put(disc(x + 1.6, y + 0.4, r - 0.8, r - 1), "bone", light=0.12, soft=0.7)
        c.put(shape([(x + 0.6, y - 1), (x + 2.4, y - 1), (x + 2.4, y + 1), (x + 0.6, y + 1)]), "black", line=None, light=-0.4)
        c.put(shape([(x + 4.4, y - 1), (x + 6, y - 1), (x + 6, y + 1), (x + 4.4, y + 1)]), "black", line=None, light=-0.4)
        c.dots([(x + 2, y), (x + 5, y)], form["glow"])
        c.dots([(x + 1, y + 3), (x + 3, y + 3), (x + 5, y + 3)], "3a2a4a")
        c.put(curve((x - 2, y - 3), (x - 10, y - 3), (x - 11, y - r - 7), 2, 0.5), "bone", light=0.05)
        c.put(curve((x - 4, y - 3), (x + 1, y - 5.6), (x + r + 1, y - 2.8), 0.7, 0.7), trim, line=None, light=0.2)
    else:
        # The beard flows over the chest.
        long = form.get("beard", 8)
        c.put(shape([(x - 1, y + 3), (x + 3, y + 3), (x + 6, y + 3.4), (x + 5, y + long * 0.7), (x + 3 - p.sway * 0.4, y + 2 + long), (x, y + long * 0.8)]), "white", light=0.08)
        band = y - 3.4
        if crest == "mitre":  # A tall split hat with a gem.
            c.put(shape([(x - r - 0.6, band), (x - r - 1.4, band - 7), (x - 1, band - 15), (x + 3, band - 12), (x + r + 2, band - 6), (x + r + 1, band)]), ramp)
            c.put(shape([(x + 1, band), (x + 1, band - 9), (x + 3, band - 11), (x + 4, band - 9), (x + 4, band)]), trim, line=None, light=0.1)
            c.dots([(x + 2, band - 5), (x + 3, band - 5), (x + 2, band - 6), (x + 3, band - 6)], form["glow"])
            c.dots([(x + 2, band - 6)], "ffffff")
        else:
            tip = (x - 11 - p.sway, band - 8)
            c.put(curve((x + 0.5, band - 1), (x + 1, band - 15), tip, r + 0.2, 0.7), ramp)
            c.put(disc(*tip, 1.4), trim, light=0.2)
            c.put(shape([(x - r - 5, band + 1.4), (x - r, band - 1.4), (x + r, band - 1.4), (x + r + 5, band + 0.6), (x + r, band + 1.6), (x - r, band + 2)]), ramp, light=0.12)
        c.put(curve((x - r, band - 1.4), (x + 1, band - 0.2), (x + r + 0.8, band - 1.6), 1, 1), trim, line=None, light=0.1)
        c.dots([(x + 3, band - 1), (x + 3, band - 2)], form["glow"])
        c.put(shape([(x, y - 0.4), (x + 6, y - 0.4), (x + 6, y + 2), (x, y + 2)]), "skin", line=None, light=0.1, soft=0.4)
        c.dots([(x + 2, y), (x + 2, y + 1), (x + 5, y), (x + 5, y + 1)], "2a2140")
        if crest == "phoenix":
            plumes = [curve((x + 1 - 2 * i, band - 3), (x - 2 - 3 * i, band - 14 + i), (x - 9 - 3 * i - p.sway, band - 14 + 5 * i), 1.8, 0.7) for i in range(3)]
            c.heat(np.any(plumes, axis=0), "flame", (x + 1, band - 3), 19, INK)


# ---------------------------------------------------------------- weapons
def swing(p):  # Angle from straight up, clockwise.
    if p.action == 2:
        return radians((-38, -62, 34, 108, 122, 60)[p.step])
    return radians(52 + (6 * sin(p.phase) if p.action else 2 * sin(p.phase)))


def blade(c, form, hand, a, size, wide):
    d, n = (sin(a), -cos(a)), (cos(a), sin(a))
    at = lambda along, side=0: (hand[0] + d[0] * along + n[0] * side, hand[1] + d[1] * along + n[1] * side)
    ramp = form["blade"]
    body = shape([at(3, -wide), at(size - wide * 1.4, -wide * 0.9), at(size), at(size - wide * 1.4, wide * 0.9), at(3, wide)]) | stroke(at(3), at(size), 0.5)
    c.put(body, ramp, line=form_line(ramp), light=0.1)
    ys, xs = np.nonzero(body)
    side = (xs - hand[0]) * n[0] + (ys - hand[1]) * n[1]
    c.px[ys[side < -0.4], xs[side < -0.4], :3] = RAMP[ramp][-1]
    c.px[ys[side > wide * 0.5], xs[side > wide * 0.5], :3] = RAMP[ramp][1]
    if form.get("runes"):
        c.dots([at(k) for k in range(6, int(size) - 3, 3)], form["glow"])
    guard = 3 + wide * 0.7
    c.put(curve(at(3.4, -guard), at(1.4), at(3.4, guard), 0.9, 0.9), form["trim"], light=0.2)
    c.put(stroke(at(1), at(-3), 0.7), "leather")
    c.put(disc(*at(-4), 1.1), form["trim"], light=0.2)
    return at


def sword(c, p, form):
    a = swing(p)
    reach = 6 if p.action != 2 else (4, 3, 8, 8, 7, 6)[p.step]
    hand = (p.shoulder[0] + reach * (0.9 if p.action != 2 else 1) * max(0.35, abs(sin(a))) + 1, p.shoulder[1] + 4 - reach * 0.7 * max(0, cos(a)) * (p.action == 2))
    at = blade(c, form, hand, a, form["long"], form["wide"])
    if form.get("burn"):
        for i in range(5):
            q = at(6 + i * (form["long"] - 7) / 4, -form["wide"] - 0.6)
            c.put(stroke(q, (q[0] - 1.5 + sin(p.phase * 2 + i), q[1] - 3.4 - (i % 2)), 1, 0.5), form["burn"], line=None, light=0.1 + 0.12 * (i % 2))
    arm(c, p, form, hand)


def bow(c, p, form):
    pull = (0, 3, 5, 0, 0, 0)[p.step] if p.action == 2 else 0
    size, ramp = form["long"], form["blade"]
    raised = p.action == 2
    hand = (p.shoulder[0] + (9 if raised else 7), p.shoulder[1] + (1 if raised else 3))
    x, y = hand
    top, low = (x - 3 - pull * 0.3, y - size), (x - 3 - pull * 0.3, y + size)
    nock = (x - 3 - pull, y)
    back = (nock[0] - 0.5, y) if raised and pull else (p.x + 3, p.neck + 6)
    arm(c, p, form, back, back=True)
    c.dots([(top[0] + (nock[0] - top[0]) * t / size, top[1] + t) for t in range(int(size) + 1)], "e8ecff")
    c.dots([(low[0] + (nock[0] - low[0]) * t / size, low[1] - t) for t in range(int(size) + 1)], "e8ecff")
    c.put(curve((x, y), (x + 1.4, y - size * 0.75), top, 1.3, 0.6) | curve((x, y), (x + 1.4, y + size * 0.75), low, 1.3, 0.6), ramp, line=form_line(ramp), light=0.1)
    style = form.get("limb")
    if style:  # Blades or horns at both ends.
        for end, s in ((top, -1), (low, 1)):
            c.put(curve(end, (end[0] - 1, end[1] + 2 * s), (end[0] + 1.5, end[1] + 3.5 * s), 1.1, 0.5), style, line=form_line(style), light=0.2)
    c.put(disc(x + 1, y, 1.6), form["trim"], light=0.2)
    if raised and pull:
        c.put(stroke(nock, (x + 8, y), 0.5), form["arrow"], line=form_line(form["arrow"]), light=0.3)
        c.put(shape([(x + 6, y - 2), (x + 10, y), (x + 6, y + 2)]), form["arrow"], line=form_line(form["arrow"]), light=0.3)
    elif raised and p.step == 3:
        c.put(ring(x + 5, y, 4, 2.6), form["arrow"], line=None, light=0.3)
    arm(c, p, form, hand)
    c.dots([(x + 1, y)], form["glow"])


def quiver(c, p, form):
    x, y = p.x - 6, p.neck + 1
    c.put(stroke((x, y), (x + 4, y + 8), 1.8, 1.4), "leather", light=0.05)
    for i in range(3):
        c.put(stroke((x - 1 + 1.4 * i, y - 1), (x - 3 + 1.7 * i, y - 4 + i * 0.4), 0.6), form["arrow"], light=0.2)


def staff(c, p, form):
    thrust = (0, -2, 5, 6, 4, 1)[p.step] if p.action == 2 else 0
    hand = (p.shoulder[0] + 9 + thrust * 0.6, p.shoulder[1] + 3 - (abs(thrust) > 3))
    tilt = 0.08 + thrust * 0.05
    size = form["long"]
    top = (hand[0] + size * sin(tilt), hand[1] - size * cos(tilt))
    low = (hand[0] - 12 * sin(tilt), min(FOOT, hand[1] + 13 * cos(tilt)))
    c.put(stroke(low, top, 0.8), form.get("shaft", "wood"), light=0.08)
    x, y = top
    trim, glow = form["trim"], form["orb"]
    r = 2.6 + 0.35 * form["size"] + 1.5 * p.power
    kind = form["rod"]
    if kind == "sun":
        for i in range(8):
            a = pi * i / 4 + p.phase / 4
            c.put(stroke((x + 5 * cos(a), y - 3 + 5 * sin(a)), (x + 8.4 * cos(a), y - 3 + 8.4 * sin(a)), 1.1, 0.5), trim, light=0.2)
        c.put(ring(x, y - 3, 6.4, 4.4), trim, light=0.1)
    elif kind == "ring":
        c.put(ring(x, y - 3, 6.2, 4.6) & ~disc(x + 5, y - 7, 2.4), trim, light=0.15)
    elif kind == "phoenix":
        for s in (-1, 1):
            c.put(curve((x, y + 1), (x + 7 * s, y), (x + 6 * s, y - 8), 1.6, 0.5), trim, light=0.15 * (s < 0))
            c.put(curve((x, y + 2), (x + 8 * s, y + 3), (x + 9 * s, y - 3), 1.3, 0.5), "flame", light=0.05)
    elif kind == "scythe":
        c.put(curve((x - 2, y), (x + 8, y - 9), (x + 14, y + 4), 2.4, 0.5), form["blade"], line=form_line(form["blade"]), light=0.1)
        c.put(curve((x, y), (x - 5, y - 2), (x - 6, y - 7), 1.4, 0.5), "bone")
    else:
        for s in (-1, 1):
            c.put(curve((x, y + 1), (x + 5 * s, y - 1), (x + 3 * s, y - 6), 1.1, 0.5), trim, light=0.15 * (s < 0))
    oy = y - 3 if kind != "scythe" else y - 1
    c.put(disc(x, oy, r), glow, line=form_line(glow), light=0.12)
    c.dots([(x - 1, oy - 1)], "ffffff")
    if glow == "flame":
        for i in range(3):
            c.put(stroke((x - 1.6 + 1.6 * i, oy - r + 1), (x - 2.4 + 1.6 * i + sin(p.phase * 2 + i), oy - r - 3.4 + (i != 1)), 1.1, 0.5), glow, line=None, light=0.05 + 0.1 * i)
    arm(c, p, form, hand)


def orbs(c, p, form, front):
    n = form.get("orbs", 0)
    for i in range(n):
        a = p.phase + 2 * pi * i / n
        if (sin(a) > 0) != front:
            continue
        x, y = p.x + 15 * cos(a), p.hip - 5 + 4 * sin(a)
        c.put(disc(x, y, 1.9), form["orb"], line=form_line(form["orb"]), light=0.15)
        c.dots([(x - 0.6, y - 0.6)], "ffffff")


HEADS = {"hood": hood, "maiden": maiden, "helmet": helmet, "wizard": wizard}
WEAPONS = {"sword": sword, "bow": bow, "staff": staff}

# ---------------------------------------------------------------- the forms
ARCHER = dict(tall=1.5, body="tunic", weapon="bow", hair="hair", boots="leather", legs="leather", quiver=True)
KNIGHT = dict(body="plate", weapon="sword", head="helmet", glove="steel")
MAGE = dict(body="robe", weapon="staff", head="wizard", crest="hat")

# Keys are <hero><form>. Forms 1 to 4 come at levels 30, 60, 90 and 120, and x is the shape
# that a special item gives. Sizes add pixels to legs and torso.
FORMS = {
    # Nữ xạ thủ
    "01": ARCHER | dict(size=0, head="hood", hood="green", main="green", cloth="leather", trim="gold", feather="red", cape=("green", "gold", 0.62, 0),
                        blade="wood", limb="gold", arrow="steel", long=9, glow="ffe07a"),
    "02": ARCHER | dict(size=1, head="maiden", crest="gem", feather="teal", mane=0.8, main="teal", cloth="white", trim="gold", cape=("teal", "white", 0.85, 0.5),
                        blade="silver", limb="teal", arrow="wisp", long=10, glow="7ce6ff", sleeve="white", shoulder=1, guard="silver", eyes="1f6a78"),
    "03": ARCHER | dict(size=2, head="maiden", crest="moon", hair="silver", mane=1.3, main="night", cloth="violet", trim="silver", cape=("night", "silver", 0.95, 0.6),
                        blade="moon", limb="silver", arrow="moon", long=11, glow="c8dcff", sleeve="night", shoulder=2, guard="silver", halo=("crescent", "moon"),
                        wings=("feather", "moon", 17), boots="silver", legs="night", eyes="5b3596"),
    "04": ARCHER | dict(size=3, head="maiden", crest="crown", hair="silver", mane=1.6, main="white", cloth="violet", trim="gold", cape=("violet", "gold", 1.05, 0.7),
                        blade="gold", limb="holy", arrow="holy", long=13, glow="ffb52e", sleeve="white", shoulder=2, guard="gold", halo=("eclipse", "holy"),
                        wings=("feather", "white", 26), boots="gold", legs="white", eyes="b8283a"),
    "0x": ARCHER | dict(size=2, head="maiden", crest="fox", hair="white", mane=1.2, main="red", cloth="white", trim="gold", tails=(7, "white", "fox"),
                        blade="crimson", limb="wisp", arrow="wisp", long=11, glow="7ce6ff", sleeve="white", boots="black", legs="white", eyes="d8323f", quiver=False),
    # Kỵ sĩ bình minh
    "11": KNIGHT | dict(size=0, main="steel", cloth="red", trim="gold", crest="plume", plume="red", shoulder=1, cape=("red", "gold", 0.8, 0),
                        blade="steel", long=16, wide=1.5, glow="ffe07a", legs="steel", boots="steel"),
    "12": KNIGHT | dict(size=1, main="blued", cloth="white", trim="gold", crest="mane", plume="gold", shoulder=2, cape=("blued", "gold", 0.95, 0.3),
                        blade="silver", long=18, wide=1.9, glow="c4f6ff", legs="blued", boots="gold", glove="gold", runes=True),
    "13": KNIGHT | dict(size=2, main="gold", cloth="white", trim="white", crest="crown", shoulder=3, cape=("white", "gold", 1.05, 0.3),
                        blade="holy", long=21, wide=2.2, glow="fff6c0", legs="gold", boots="gold", glove="white", halo=("ring", "holy"), wings=("feather", "holy", 18), burn="holy"),
    "14": KNIGHT | dict(size=3, main="black", cloth="ember", trim="gold", crest="horns", shoulder=4, cape=("crimson", "flame", 1.12, 1),
                        blade="flame", long=24, wide=2.8, glow="ffb52e", legs="black", boots="gold", glove="gold", halo=("eclipse", "flame"), wings=("flame", "flame", 28), burn="flame", runes=False),
    "1x": KNIGHT | dict(size=2, main="scale", cloth="ember", trim="gold", crest="dragon", horn="bone", shoulder=3, tail=True,
                        blade="flame", long=20, wide=2.6, glow="ffe57a", legs="scale", boots="black", glove="black", wings=("dragon", "ember", 25), burn="flame"),
    # Pháp sư lửa
    "21": MAGE | dict(size=0, main="red", trim="gold", inner="crimson", orb="flame", rod="claw", long=12, glow="ffe07a", beard=8, cape=("crimson", None, 0.85, 0)),
    "22": MAGE | dict(size=1, main="ember", trim="gold", inner="ivory", crest="phoenix", orb="flame", rod="phoenix", long=13, glow="7ce6ff", beard=10, shoulder=1, guard="ember",
                      cape=("ember", "holy", 1, 0.8), hat="red"),
    "23": MAGE | dict(size=2, main="white", trim="gold", inner="crimson", crest="mitre", orb="flame", rod="ring", long=14, glow="ff5a4a", beard=13, shoulder=2, guard="crimson",
                      cape=("crimson", "gold", 1.1, 0.2), halo=("ring", "flame"), orbs=3, shaft="gold", sleeve="crimson"),
    "24": MAGE | dict(size=3, main="black", trim="gold", inner="flame", crest="blaze", orb="flame", rod="sun", long=15, glow="ff5a4a", shoulder=4, guard="crimson",
                      cape=("crimson", "flame", 1.12, 1), wings=("flame", "flame", 27), orbs=4, shaft="gold", sleeve="black", glove="flame"),
    "2x": MAGE | dict(size=2, main="void", trim="silver", inner="dark", crest="skull", orb="dark", rod="scythe", blade="dark", long=15, glow="f07cff", shoulder=3, guard="void",
                      cape=("black", "dark", 1.15, 1), wings=("flame", "dark", 21), orbs=3, shaft="bone", sleeve="void", glove="bone"),
}


def frame(name, action, step):
    form = FORMS[name]
    c, p = Canvas(), Pose(form, action, step)
    if "wings" in form:
        kind, ramp, span = form["wings"]
        wing(c, p, kind, ramp, span, far=True)
        wing(c, p, kind, ramp, span)
    if "halo" in form:
        halo(c, p, *form["halo"])
    if "tails" in form:
        tails(c, p, *form["tails"])
    if "cape" in form:
        cape(c, p, *form["cape"])
    if form.get("tail"):
        dragon_tail(c, p)
    if form.get("quiver"):
        quiver(c, p, form)
    if form["head"] == "maiden":
        hair(c, p, form)
    orbs(c, p, form, False)
    if form["body"] != "robe":
        legs(c, p, form["legs"], form["boots"])
    torso(c, p, form)
    pauldron(c, p, form)
    HEADS[form["head"]](c, p, form)
    WEAPONS[form["weapon"]](c, p, form)
    orbs(c, p, form, True)
    return Image.fromarray(c.px, "RGBA")


def sheet(name):
    image = Image.new("RGBA", (W * 8, H * 3))
    for row, count in enumerate(COUNTS):
        for n in range(count):
            image.paste(frame(name, row, n), (n * W, row * H))
    return image


# Icons of the special items, 24 by 24, drawn on the same canvas and cut out.
def item(name):
    c, x, y = Canvas(), 30, 30
    if name == "0":  # Fox mask.
        for s in (-1, 1):
            c.put(shape([(x + 2 * s, y - 4), (x + 8 * s, y - 11), (x + 8 * s, y - 1)]), "white", light=0.1 * -s)
            c.put(shape([(x + 5 * s, y - 5), (x + 7 * s, y - 8), (x + 7 * s, y - 3)]), "fox", line=None)
        c.put(shape([(x - 8, y - 3), (x, y - 6), (x + 8, y - 3), (x + 6, y + 4), (x, y + 10), (x - 6, y + 4)]), "white", light=0.1)
        for s in (-1, 1):
            c.put(curve((x + 2 * s, y + 2), (x + 4 * s, y - 1), (x + 7 * s, y - 2), 0.8, 0.5), "black", line=None)
            c.put(stroke((x + 3 * s, y + 4), (x + 6 * s, y + 3), 0.6), "red", line=None, light=0.1)
        c.put(shape([(x, y - 6), (x + 2, y - 3), (x, y), (x - 2, y - 3)]), "red", line=None, light=0.1)
        c.dots([(x, y + 7), (x - 1, y + 6), (x + 1, y + 6)], "2a2140")
    elif name == "1":  # Dragon orb held by a claw.
        c.put(disc(x, y - 1, 8), "ember", light=0.05)
        c.put(curve((x - 3, y + 3), (x + 1, y - 9), (x + 3, y + 2), 1.4, 0.7), "flame", line=None, light=0.05)
        c.dots([(x - 4, y - 5), (x - 3, y - 6), (x - 4, y - 4), (x - 5, y - 4)], "ffffff")
        for s in (-1, 0, 1):
            c.put(curve((x + 2 * s, y + 9), (x + 9 * s, y + 9), (x + 7 * s, y + 1 + 2 * (s == 0)), 1.7, 0.5), "gold", light=0.1 - 0.1 * s)
    else:  # Book of shadows.
        c.put(shape([(x - 8, y - 9), (x + 7, y - 9), (x + 9, y - 7), (x + 9, y + 10), (x - 6, y + 10), (x - 8, y + 8)]), "bone")
        c.put(shape([(x - 8, y - 9), (x + 7, y - 9), (x + 7, y + 8), (x - 8, y + 8)]), "void", light=0.1)
        c.put(shape([(x - 8, y - 9), (x - 6, y - 9), (x - 6, y + 8), (x - 8, y + 8)]), "violet", line=None)
        for px, py in ((-5, -8), (6, -8), (6, 7), (-5, 7)):
            c.put(disc(x + px, y + py, 1.4), "silver", line=None, light=0.2)
        c.put(disc(x + 0.5, y - 0.5, 5, 3.4), "dark", light=0.1)
        c.put(disc(x + 0.5, y - 0.5, 1, 2.6), "black", line=None, light=-0.4)
        c.dots([(x - 1, y - 2)], "ffffff")
    return Image.fromarray(c.px, "RGBA").crop((x - 12, y - 12, x + 12, y + 12))


def preview(path, names, frames, zoom):
    image = Image.new("RGBA", (W * len(names), H * len(frames)), "#5b9a57")
    for i, name in enumerate(names):
        for j, (action, step) in enumerate(frames):
            part = frame(name, action, step)
            image.paste(part, (i * W, j * H), part)
    image.resize((image.width * zoom, image.height * zoom), Image.NEAREST).save(path)


if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--preview":
        keys = [k for k in FORMS if len(sys.argv) < 4 or k[0] in sys.argv[3]]
        preview(sys.argv[2], keys, [(0, 0), (1, 1), (2, 2), (2, 3)], 4)
    else:
        OUT.mkdir(parents=True, exist_ok=True)
        for key in FORMS:
            sheet(key).save(OUT / f"hero{key}.png", optimize=True)
        for key in "012":
            item(key).save(OUT / f"item{key}.png", optimize=True)
