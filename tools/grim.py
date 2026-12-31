"""Pixel brushes for the grim cast (Pillow, NumPy). All shapes are original.

Every part is a mask that swells like a real body: its normals catch a light from the upper left and
pick one of six tones of a ramp whose shadows turn towards violet. Coordinates are logical, with the
ground at y = 0 and up negative, so the same drawing can be cut at a larger scale for elites.
"""

from math import cos, pi, sin

import numpy as np
from PIL import Image, ImageColor

INK = (18, 12, 24)
# Deep, middle, light.
RAMPS = {
    "goblin": "26331f 6c8a2f c9d865", "orc": "23301f 587042 aebd72", "flesh": "46233a a8655a eab58c",
    "rot": "26313a 6c8468 bccb92", "pale": "39365a 9a93a6 e8dfd6", "bone": "47343f b39c7c f7ecc8",
    "oldbone": "3a2c33 8f7658 dcc290", "steel": "232a40 6c7d94 e4eef2", "iron": "1c1e30 4c566c a8b7c4",
    "black": "14121f 34334a 7a7c96", "gold": "4a2320 c0812a ffe88a", "bronze": "3a1f24 98592f eeb268",
    "wood": "2c1b22 6e452e b9834c", "leather": "2a1a22 6d4230 b77b4a", "hide": "33242a 85644a cdaa78",
    "red": "3c1026 a82a30 f0704a", "wine": "2a0f28 742038 c8504e", "purple": "20143c 5a3488 b47adc",
    "indigo": "171a3e 3c4a8a 8a9ede", "teal": "10283a 24726e 7cd0b0", "moss": "1e2c2a 4c6636 9cae58",
    "ooze": "123430 3a9048 b8f06a", "fur": "241e2e 5c5464 b2a8a8", "brownfur": "2c1a20 74492f c48c54",
    "whitefur": "39426c 98aac6 f4fafa", "ice": "1d3a74 4f9ed2 dcfaff", "frost": "263058 6a8ab8 d2ecf8",
    "stone": "2a2836 6e6a72 bcb6a6", "sandstone": "43283a ae7a4c f0d088", "lavarock": "1e1420 4c3338 946054",
    "ember": "7a1420 f0641e ffe27a", "sand": "42263a b4824a f2d48c", "scale": "10303a 2f7e5a a4d470",
    "redscale": "340e28 a03030 f08c50", "bluescale": "16204e 3a66b0 94d8f0", "demon": "2e0e26 8c2a30 e07848",
    "chitin": "241230 6a2c3c cc6c54", "amber": "3c1c22 a0602a eebc5c", "gore": "300a20 94203a f06a5c",
    "night": "141430 38386e 8480c0", "sinew": "40162e a84450 f0a08c", "rust": "2e1a24 8a4a34 d08a5a",
    "deadwood": "1c1622 57463f a8906e", "crystal": "2a1458 7a48c0 e0b8ff",
}


def ramp(name):
    a, b, c = (np.array(ImageColor.getrgb("#" + v), float) for v in RAMPS[name].split())
    out = [a, a + (b - a) * 0.42, a + (b - a) * 0.78, b + (c - b) * 0.12, b + (c - b) * 0.52, c]
    return np.array(out).round().astype(np.uint8)


TONES = {k: ramp(k) for k in RAMPS}


def rgb(c):
    return ImageColor.getrgb("#" + c) if isinstance(c, str) else c


def noise(x, y, seed=0):
    v = np.sin(x * 127.1 + y * 311.7 + seed * 74.7) * 43758.5453
    return v - np.floor(v)


def roll(m, dx, dy):
    """Shifted copy with an empty border."""
    out = np.zeros_like(m)
    h, w = m.shape[:2]
    out[max(0, dy) : h + min(0, dy), max(0, dx) : w + min(0, dx)] = m[max(0, -dy) : h + min(0, -dy), max(0, -dx) : w + min(0, -dx)]
    return out


class Canvas:
    def __init__(self, scale=1.0, elite=False, left=64, top=84, low=6):
        self.s, self.elite = scale, elite
        self.w, self.h = round(2 * left * scale), round((top + low) * scale)
        self.mid, self.ground = round(left * scale), round(top * scale)
        self.px = np.zeros((self.h, self.w, 3), np.uint8)
        self.on = np.zeros((self.h, self.w), bool)
        self.ink = np.zeros((self.h, self.w, 3), np.uint8)
        yy, xx = np.mgrid[: self.h, : self.w]
        self.xx, self.yy = (xx + 0.5 - self.mid) / scale, (yy + 0.5 - self.ground) / scale

    # ---- masks
    def blob(self, x, y, rx, ry=None, power=2.0, turn=0.0):
        ry = ry or rx
        dx, dy = self.xx - x, self.yy - y
        if turn:
            dx, dy = dx * cos(turn) + dy * sin(turn), dy * cos(turn) - dx * sin(turn)
        return (abs(dx) / rx) ** power + (abs(dy) / ry) ** power <= 1

    def box(self, x0, y0, x1, y1):
        return (self.xx >= x0) & (self.xx <= x1) & (self.yy >= y0) & (self.yy <= y1)

    def poly(self, *pts):
        m = np.zeros((self.h, self.w), bool)
        for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]):
            if y0 != y1:
                cross = ((y0 <= self.yy) != (y1 <= self.yy)) & (self.xx < (x1 - x0) * (self.yy - y0) / (y1 - y0) + x0)
                m ^= cross
        return m

    def limb(self, pts, a, b=None):
        """A tapering tube through two or three points; with three, the middle one bends it."""
        b = a if b is None else b
        if len(pts) == 2:
            pts = [pts[0], ((pts[0][0] + pts[1][0]) / 2, (pts[0][1] + pts[1][1]) / 2), pts[1]]
        (x0, y0), (x1, y1), (x2, y2) = pts
        m = np.zeros((self.h, self.w), bool)
        n = 26
        for i in range(n + 1):
            t = i / n
            u = 1 - t
            x, y, r = u * u * x0 + 2 * u * t * x1 + t * t * x2, u * u * y0 + 2 * u * t * y1 + t * t * y2, max(0.52 / self.s, a + (b - a) * t)
            i0, i1 = int((x - r) * self.s + self.mid) - 1, int((x + r) * self.s + self.mid) + 2
            j0, j1 = int((y - r) * self.s + self.ground) - 1, int((y + r) * self.s + self.ground) + 2
            part = np.s_[max(0, j0) : max(0, j1), max(0, i0) : max(0, i1)]
            m[part] |= (self.xx[part] - x) ** 2 + (self.yy[part] - y) ** 2 <= r * r
        return m

    def ragged(self, m, deep=2.0, seed=0, width=2.2):
        """Tears the lower edge of a cloth."""
        cut = np.zeros_like(m)
        bite = (deep * self.s * noise(np.floor(self.xx[0] / width), 0 * self.xx[0], seed)).round().astype(int)
        for i in np.nonzero(m.any(0))[0]:
            rows = np.nonzero(m[:, i])[0]
            low = rows.max()
            if len(rows) < 2 * bite[i] + 2:  # Too thin to tear without leaving crumbs.
                continue
            cut[low - bite[i] + 1 : low + 1, i] = True
        return m & ~cut

    # ---- paint
    def lay(self, mask, colors, ink=INK):
        self.px[mask] = colors
        self.on |= mask
        self.ink[mask] = ink

    def put(self, mask, tone, bulge=3.5, tex=None, bias=0.0, line=True, ink=INK, seed=0):
        if not mask.any():
            return mask
        tones = TONES[tone]
        if line:
            rim = (roll(mask, 1, 0) | roll(mask, -1, 0) | roll(mask, 0, 1) | roll(mask, 0, -1)) & ~mask & self.on
            self.px[rim] = (tones[0] * 0.45 + np.array(INK) * 0.55).astype(np.uint8)
        # Height from the distance to the edge, then normals.
        r = max(1, round(bulge * self.s))
        d, m = np.zeros(mask.shape), mask
        for k in range(r):
            d += m
            m = m & roll(m, 1, 0) & roll(m, -1, 0) & roll(m, 0, 1) & roll(m, 0, -1)
            if k % 2:
                m = m & roll(m, 1, 1) & roll(m, -1, -1) & roll(m, 1, -1) & roll(m, -1, 1)
        z = r * np.sqrt(np.clip(1 - (1 - d / r) ** 2, 0, 1))
        z = (2 * z + roll(z, 1, 0) + roll(z, -1, 0) + roll(z, 0, 1) + roll(z, 0, -1)) / 6
        gx, gy = (roll(z, -1, 0) - roll(z, 1, 0)) / 2, (roll(z, 0, -1) - roll(z, 0, 1)) / 2
        lum = (gx * 0.5 + gy * 0.68 + 0.56) / np.sqrt(gx**2 + gy**2 + 1)
        ys, xs = np.nonzero(mask)
        cx, cy = self.xx[0, int(xs.mean())], self.yy[int(ys.mean()), 0]
        x, y = np.floor(self.xx - cx + 40), np.floor(self.yy - cy + 80)
        v = lum * 4.3 + 0.35 + bias - 0.9 * np.clip((self.yy - cy) / max(6, (ys.max() - ys.min()) / self.s), -0.5, 0.5)
        crack = None
        if tex == "fur":
            v += 1.5 * (noise(np.floor((x + y * 0.5) / 1.6), np.floor((y - x * 0.4) / 3), seed) - 0.5)
        elif tex == "cloth":
            v += 0.9 * np.sin((self.xx - cx) * 1.25 + (self.yy - cy) * 0.12 + seed)
        elif tex == "fold":  # Wide folds of a heavy cloak.
            v += 1.15 * np.sin((self.xx - cx) * 0.4 + (self.yy - cy) * 0.05 + 0.8 * np.sin(self.yy * 0.07 + seed) + seed) + 0.5 * (noise(np.floor(x / 2), np.floor(y / 5), seed) - 0.5)
        elif tex == "metal":
            v = (v - 2.7) * 1.45 + 2.6 - 0.5 * (noise(np.floor((x - y) / 2), np.floor((x + y) / 5), seed) > 0.8)
        elif tex == "scale":
            v += 0.75 * (((x + 2 * (np.floor(y / 3) % 2)) % 4 < 2) * 1.0 - 0.5) - 0.7 * (y % 3 == 2)
        elif tex in ("stone", "lava"):
            best = np.full((2, *mask.shape), 99.0)  # Cells of rock: dark between the two nearest seeds.
            gx0, gy0 = np.floor(x / 5.5), np.floor(y / 5.5)
            for i in (-1, 0, 1):
                for j in (-1, 0, 1):
                    a, b = gx0 + i, gy0 + j
                    q = np.hypot(x - 5.5 * (a + noise(a, b, seed)), y - 5.5 * (b + noise(b, a, seed + 3)))
                    best = np.sort(np.concatenate([best, q[None]]), 0)[:2]
                    if i == j == 0:
                        v += 0.9 * (noise(a, b, seed + 9) - 0.5)
            crack = best[1] - best[0] < (0.75 if tex == "stone" else 0.6)
        elif tex == "rough":
            v += 1.1 * (noise(np.floor(x / 2), np.floor(y / 2), seed) - 0.5)
        idx = np.clip(np.round(v), 1, 5).astype(int)
        # The far edge catches a little cold light so dark bodies keep their shape.
        far = mask & ~roll(mask, -1, 0) & (idx <= 1) & roll(mask, 0, -1) & roll(mask, 0, 1)
        color = tones[idx]
        if far.any():
            color[far] = (tones[2] * 0.7 + np.array((70, 84, 140)) * 0.3).astype(np.uint8)
        if crack is not None:
            color[crack] = TONES["ember"][4] if tex == "lava" else tones[0]
            if tex == "lava":
                soft = (best[1] - best[0] < 1.15) & ~crack
                color[soft] = TONES["ember"][2]
        self.lay(mask, color[mask], ink)
        return mask

    def flat(self, mask, color, ink=INK):
        self.lay(mask, rgb(color), ink)

    def tint(self, mask, color, k=1.0):
        m = mask & self.on
        self.px[m] = (self.px[m] * (1 - k) + np.array(rgb(color)) * k).astype(np.uint8)

    def dot(self, color, *pts, on=False):
        for x, y in pts:
            m = (np.floor(self.xx + 1e-6) == round(x)) & (np.floor(self.yy + 1e-6) == round(y))
            self.tint(m, color) if on else self.flat(m, color)

    def bar(self, color, x, y, w=1, h=1):
        self.flat(self.box(round(x), round(y), round(x) + w, round(y) + h), color)

    def glow(self, x, y, color, r=3.0, k=0.45):
        d = np.hypot(self.xx - x - 0.5, self.yy - y - 0.5)
        self.tint(d < r, color, k * 0.5)
        self.tint(d < r * 0.6, color, k)

    def eye(self, x, y, color="ffd23c", core="fff8d0", w=2, h=1, halo=2.6):
        """A burning eye in its socket."""
        x, y = round(x), round(y)
        self.glow(x + w / 2 - 0.5, y + h / 2 - 0.5, color, halo + 0.6, 0.22)
        self.bar("120a18", x - 1, y - 1, w + 1, h + 2)
        self.bar(color, x, y, w, h)
        self.bar(core, x + w - 1, y, 1, 1)

    def fire(self, x, y, wide, tall, phase, tones=("a01c28", "f0641e", "ffc040", "fff6b0"), ink=(74, 14, 34), lean=0.0):
        """Tongues of flame rising from (x, y)."""
        t = np.clip((y - self.yy) / tall, -0.3, 1.2)
        for color, size in zip(tones, (1, 0.74, 0.5, 0.26)):
            sway = 1.5 * np.sin(phase + t * 5) * t + lean * t * tall
            edge = wide * size * np.sqrt(np.clip(1 - np.clip(-t / 0.3, 0, 1) ** 2, 0, 1)) * np.clip(1 - t / size, 0, 1) ** 0.75
            edge = edge * (0.8 + 0.3 * np.sin(self.xx * 1.9 / max(1, wide / 5) + phase * 2) * np.clip(t * 2, 0, 1))
            self.flat((abs(self.xx - x - sway) < edge) & (t > -0.3), color, ink)

    def orb(self, x, y, r, tones=("1c6070", "5ee0b0", "f4fff0")):
        self.glow(x, y, tones[1], r * 2.6, 0.35)
        for c, k in zip(tones, (1, 0.7, 0.35)):
            self.flat(self.blob(x + 0.5 - (1 - k) * r * 0.3, y + 0.5 - (1 - k) * r * 0.3, r * k + 0.15), c, tuple(v // 3 for v in rgb(tones[0])))

    def image(self):
        out = np.zeros((self.h, self.w, 4), np.uint8)
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            m = roll(self.on, dx, dy) & ~self.on
            out[m, :3] = roll(self.ink, dx, dy)[m]
            out[m, 3] = 255
        out[self.on, :3] = self.px[self.on]
        out[self.on, 3] = 255
        return Image.fromarray(out)


def turn(p, a, reach):  # Angle 0 points up and grows clockwise.
    return p[0] + reach * sin(a), p[1] - reach * cos(a)


def strip(frames):
    """Cut frames to the drawing, keeping the middle centred and the ground near the lower edge."""
    shots = [np.array(f.image()) for f in frames]
    alpha = np.max([a[..., 3] for a in shots], axis=0) > 0
    ys, xs = np.nonzero(alpha)
    mid, ground = frames[0].mid, frames[0].ground
    half, top, low = int(max(mid - xs.min(), xs.max() + 1 - mid)), int(ys.min()), int(max(ground + 2, ys.max() + 1))
    out = Image.new("RGBA", (2 * half * len(shots), low - top))
    for i, a in enumerate(shots):
        out.paste(Image.fromarray(a).crop((mid - half, top, mid + half, low)), (2 * half * i, 0))
    return out


__all__ = ["INK", "TONES", "Canvas", "cos", "np", "noise", "pi", "sin", "strip", "turn"]
