"""Shared pixel tools for the big-headed cast (Pillow, NumPy). All shapes are original.

One art pixel is two screen pixels. Parts are flat: a base tone, one shadow band below and to the
right, one light band above and to the left, and a dark outline. Everybody faces right.
"""

from math import cos, pi, radians, sin

import numpy as np
from PIL import Image, ImageColor, ImageDraw

INK = "1a1426"
# Shadow, base, light.
TONES = {
    "skin": "d98a62 ffc99a ffe3c0", "pale": "a99cc4 e6def2 ffffff", "bone": "a8937e ece0c4 fffdf0",
    "white": "9aa6cc e4ecfa ffffff", "steel": "5a6a96 9fb2d8 e2eefc", "iron": "343c5c 5b6890 94a6cc",
    "black": "1d1a30 35314f 575380", "night": "221c44 3d3470 6455a6", "gold": "b8641e ffb830 ffee90",
    "bronze": "6e3a28 b4683a eaa45c", "wood": "5a3428 96603a c88e52", "leather": "4c2c30 7e4a3a b4744a",
    "red": "8e1f3a e03a42 ff7c62", "crimson": "5a1434 a4243e dc4a4e", "orange": "b8401e ff8130 ffb85a",
    "flame": "e0481e ff9a2a ffe25c", "yellow": "c87a1c ffd23c fff49a", "green": "2a7048 4cb85a 98e66e",
    "forest": "1c4a3c 2f7a50 5cb468", "lime": "5a9430 a0dc48 dcff86", "teal": "1c6070 2ea8a0 7ae8cc",
    "blue": "2a48a0 3f82e8 80c4ff", "navy": "1e2a62 304c9c 5c86d4", "sky": "3a90cc 74d4f8 ccf8ff",
    "ice": "5a9cd8 a8e4fa f0ffff", "violet": "4c2a92 8a4ae0 c08cff", "void": "2c1650 54288c 8a4cc8",
    "pink": "b84a82 ff86b0 ffc4d6", "magenta": "8c1f70 dc3c9c ff88cc", "sand": "a4703a e2b464 fbe29c",
    "brown": "5c3430 96583c c88858", "fur": "80462c c87c40 f0b468", "gray": "565a70 8e94aa c4cad8",
    "stone": "4c4c60 7c8094 b0b6c4", "moss": "3e5a34 6c8c40 a4c058", "lava": "3a1a28 60283a 8c3c40",
    "blood": "6a0f2c c41f3c ff5a5c", "swamp": "2c4638 4c7450 84a868", "rose": "a8324e f2647c ffa8a8",
}
TONES = {k: [ImageColor.getrgb("#" + c) for c in v.split()] for k, v in TONES.items()}


def rgb(color):
    return ImageColor.getrgb("#" + color)


class Canvas:
    def __init__(self, w=72, h=60):
        self.w, self.h = w, h
        self.px = np.zeros((h, w, 4), np.uint8)
        self.yy, self.xx = np.mgrid[:h, :w]

    # ---- masks
    def blob(self, x, y, rx, ry=None, power=2.0, cut=None):
        ry = ry or rx
        m = (abs(self.xx - x) / (rx + 0.01)) ** power + (abs(self.yy - y) / (ry + 0.01)) ** power <= 1
        return m if cut is None else m & (self.yy <= cut)

    def box(self, x0, y0, x1, y1):
        return (self.xx >= round(x0)) & (self.xx <= round(x1)) & (self.yy >= round(y0)) & (self.yy <= round(y1))

    def poly(self, *points):
        im = Image.new("1", (self.w, self.h))
        ImageDraw.Draw(im).polygon([(round(x), round(y)) for x, y in points], fill=1)
        return np.array(im)

    def curve(self, p, q, r, a, b=None, steps=30):
        b = a if b is None else b
        m = np.zeros((self.h, self.w), bool)
        for i in range(steps + 1):
            t = i / steps
            u = 1 - t
            x, y = u * u * p[0] + 2 * u * t * q[0] + t * t * r[0], u * u * p[1] + 2 * u * t * q[1] + t * t * r[1]
            size = max(0.5, a + (b - a) * t) + 0.01
            x0, y0 = max(0, int(x - size) - 1), max(0, int(y - size) - 1)  # Only the pixels around the dab.
            part = np.s_[y0 : max(y0, int(y + size) + 2), x0 : max(x0, int(x + size) + 2)]
            m[part] |= (self.xx[part] - x) ** 2 + (self.yy[part] - y) ** 2 <= size * size
        return m

    def line(self, p, r, a, b=None):
        return self.curve(p, ((p[0] + r[0]) / 2, (p[1] + r[1]) / 2), r, a, b)

    # ---- paint
    def put(self, mask, tone, line=INK, depth=2, shine=1, shade=None):
        mask = np.asarray(mask, bool)
        if not mask.any():
            return mask
        dark, base, light = TONES[tone]
        pad = np.pad(mask, 6)
        def off(dx, dy):
            return pad[6 + dy : 6 + dy + self.h, 6 + dx : 6 + dx + self.w]
        if line:
            rim = (off(1, 0) | off(-1, 0) | off(0, 1) | off(0, -1)) & ~mask
            self.px[rim] = (*rgb(line), 255)
        self.px[mask] = (*base, 255)
        if depth:
            self.px[mask & (~off(0, depth) | ~off(max(1, depth // 2), max(1, depth // 2)))] = (*dark, 255)
        if shine:
            self.px[mask & off(0, depth) & off(1, depth) & (~off(0, -shine) | ~off(-shine, 0)) & (off(2, 0) & off(1, 1))] = (*light, 255)
        return mask

    def flat(self, mask, color):
        self.px[np.asarray(mask, bool)] = (*rgb(color), 255)

    # Only where something is already drawn.
    def tint(self, mask, color):
        self.px[np.asarray(mask, bool) & (self.px[..., 3] > 0)] = (*rgb(color), 255)

    def dot(self, color, *points):
        for x, y in points:
            x, y = round(x), round(y)
            if 0 <= x < self.w and 0 <= y < self.h:
                self.px[y, x] = (*rgb(color), 255)

    # A flame of three nested tones.
    def fire(self, x, y, wide, tall, phase, tones=("b8301e", "ff8a2a", "ffe25c"), line=None):
        for k, (color, size) in enumerate(zip(tones, (1, 0.68, 0.36))):
            m = np.zeros((self.h, self.w), bool)
            for i, side in enumerate((-0.55, 0, 0.55)):
                top = tall * size * (1 if side == 0 else 0.66) * (1 + 0.14 * sin(phase * 2 + 2.2 * i))
                m |= self.curve((x + side * wide * size, y - wide * 0.3), (x + side * wide * 1.5 * size, y - top * 0.5),
                                (x + side * wide * size + 1.4 * sin(phase + i), y - top), wide * 0.52 * size, 0.5)
            m |= self.blob(x, y - wide * 0.4 * size, wide * size, wide * 0.55 * size)
            if line and k == 0:
                self.put(m, "red", line, 0, 0)
            self.flat(m, color)

    def eyes(self, x, y, gap=5, color=INK, tall=3, wide=2, glint=True):
        for k in (0, 1):
            self.flat(self.box(x + k * gap, y, x + k * gap + wide - 1, y + tall - 1), color)
            if glint:
                self.dot("ffffff", (x + k * gap, y))

    # A lit eye: a dark socket with a glowing slit.
    def glare(self, x, y, color, gap=5, angry=True):
        for k in (0, 1):
            self.flat(self.box(x + k * gap, y, x + k * gap + 1, y + 2), color)
            self.dot("ffffff", (x + k * gap + 1, y + 1))
        if angry:
            self.dot(INK, (x, y), (x + gap + 1, y))

    def image(self):
        return Image.fromarray(self.px)


def turn(p, a, reach):  # Angle 0 points up and grows clockwise.
    return p[0] + reach * sin(a), p[1] - reach * cos(a)


def strip(frames, middle, foot):
    """Cut frames to the drawing, keeping the middle centred and the feet on the lower edge."""
    alpha = np.max([f.px[..., 3] for f in frames], axis=0) > 0
    ys, xs = np.nonzero(alpha)
    half = int(max(middle - xs.min(), xs.max() - middle)) + 1
    top, low = ys.min(), max(foot + 2, ys.max() + 1)
    out = Image.new("RGBA", (2 * half * len(frames), int(low - top)))
    for i, f in enumerate(frames):
        out.paste(f.image().crop((int(middle) - half, int(top), int(middle) + half, int(low))), (2 * half * i, 0))
    return out
