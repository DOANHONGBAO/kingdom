"""Draws the banner and the animated cards of README.md from the game's own sheets.

python tools/draw_readme.py [banner|buttons|heroes|troops|forms|bosses ...]
Writes the pictures of docs/media, except the demo and the man-*.webp screens, which come from the game itself. Run it again after a hero or a main boss is redrawn. Needs NumPy and Pillow.
"""

import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "assets_custom"
OUT = ROOT / "docs/media"
CELL = (72, 60)
IDLE, RUN, HIT = [(0, i) for i in range(6)], [(1, i) for i in range(8)], [(2, i) for i in range(6)]
GOLD, INK = (226, 170, 74), (16, 12, 26)
# File, glow of the card.
HEROES = [("xa-thu", (96, 190, 80)), ("ky-si", (90, 160, 230)), ("phap-su", (240, 110, 40)), ("sat-thu", (160, 90, 230)),
          ("bua-sam", (70, 130, 240)), ("ba-tuoc", (220, 50, 70)), ("tho-may", (60, 200, 190))]
BOSSES = [("lanh-chua-tro-tan", (240, 110, 40)), ("nu-vuong-vuc-sau", (60, 200, 170)), ("tu-than-nhat-thuc", (150, 90, 230)),
          ("bo-cap-hoang-kim", (230, 170, 60)), ("rong-bang", (90, 160, 240)), ("mat-troi-den", (240, 80, 40))]
# The title, eleven rows a letter.
LETTERS = {
    "K": "####..### .##...##. .##..##.. .##.##... .####.... .###..... .####.... .##.##... .##..##.. .##...##. ####..###",
    "I": "###### ..##.. ..##.. ..##.. ..##.. ..##.. ..##.. ..##.. ..##.. ..##.. ######",
    "N": "###...#### .###...##. .####..##. .##.#..##. .##.##.##. .##.##.##. .##..#.##. .##..####. .##...###. .##...###. ####...##.",
    "G": "..#####.# .##...### ##.....## ##......# ##....... ##....... ##..##### ##.....## ##.....## .##...### ..#####.#",
    "D": "#######.. .##...##. .##....## .##....## .##....## .##....## .##....## .##....## .##....## .##...##. #######..",
    "O": "..#####.. .##...##. ##.....## ##.....## ##.....## ##.....## ##.....## ##.....## ##.....## .##...##. ..#####..",
    "M": "###.....### .###...###. .####.####. .##.###.##. .##.###.##. .##..#..##. .##..#..##. .##.....##. .##.....##. .##.....##. ####...####",
}
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16 - .5


def sheet(path):
    return Image.open(ART / path).convert("RGBA")


def cell(img, size, row, col):
    w, h = size
    return img.crop((col * w, row * h, col * w + w, row * h + h))


def banded(value, stops):
    """Colors a 0..1 field with few flat steps and an ordered dither between them."""
    h, w = value.shape
    levels = len(stops) - 1
    v = np.clip(value * levels + np.tile(BAYER, (h // 4 + 1, w // 4 + 1))[:h, :w] * .9, 0, levels)
    return np.array(stops, np.uint8)[np.round(v).astype(int)]


def save(frames, name, scale, wait):
    OUT.mkdir(parents=True, exist_ok=True)
    big = [f.convert("RGB").resize((f.width * scale, f.height * scale), Image.NEAREST) for f in frames]
    file = OUT / f"{name}.webp"
    big[0].save(file, save_all=True, append_images=big[1:], duration=wait, loop=0, lossless=True, quality=80, method=4)
    print(f"{file.relative_to(ROOT)} {big[0].size} {len(big)} frames {file.stat().st_size // 1024} KB")


def card(w, h, glow, floor):
    """A dark framed tile with a glow of the hero's or boss's color behind the body."""
    y, x = np.mgrid[:h, :w]
    far = np.hypot((x - w / 2) / (w * .5), (y - h * .52) / (h * .55))
    mix = lambda k: tuple(int(a + (b - a) * k) for a, b in zip((20, 16, 32), glow))
    img = Image.fromarray(banded(np.clip(1 - far, 0, 1), [mix(0), mix(.07), mix(.15), mix(.25), mix(.36)]))
    d = ImageDraw.Draw(img)
    d.ellipse((w * .24, floor - h * .045, w * .76, floor + h * .045), fill=INK)
    d.rectangle((0, 0, w - 1, h - 1), outline=INK)
    d.rectangle((1, 1, w - 2, h - 2), outline=(92, 66, 58))
    for cx, sx in ((1, 1), (w - 2, -1)):
        for cy, sy in ((1, 1), (h - 2, -1)):
            d.line((cx, cy, cx + 7 * sx, cy), fill=GOLD)
            d.line((cx, cy, cx, cy + 7 * sy), fill=GOLD)
            d.point((cx + 2 * sx, cy + 2 * sy), fill=GOLD)
    return img


def heroes():
    for i, (name, glow) in enumerate(HEROES):
        s = sheet(f"cast/hero{i}.png")
        base = card(88, 76, glow, 63)
        frames, wait = [], []
        for part, ms in ((IDLE, 140), (IDLE, 140), (RUN, 90), (RUN, 90), (HIT, 90), (IDLE[:2], 140), (HIT, 90)):
            for row, col in part:
                f, body = base.copy(), cell(s, CELL, row, col)
                f.paste(body, (10, 11), body)
                frames.append(f)
                wait.append(ms)
        save(frames, f"hero-{name}", 3, wait)


def troops():
    sheets = [sheet(f"cast/ally{k}.png") for k in (3, 5, 4)]
    base = card(88, 76, (190, 170, 120), 63)
    frames = []
    for col in range(8):
        f = base.copy()
        for k, (x, floor) in enumerate(((23, 56), (64, 56), (44, 68))):
            s = sheets[k]
            body = s.crop((col * s.width // 8, 0, (col + 1) * s.width // 8, s.height))
            left, _, right, low = body.getbbox()
            f.paste(body, (x - (left + right) // 2, floor - low), body)
        frames.append(f)
    save(frames, "hero-doi-linh", 3, 130)


def forms():
    names = ["cast/hero1.png"] + [f"heroes/hero1{k}.png" for k in range(1, 5)]
    glows = [(90, 160, 230), (130, 150, 170), (200, 130, 70), (240, 190, 80), (190, 120, 250)]
    sheets, cards = [sheet(n) for n in names], [card(88, 76, g, 63) for g in glows]
    font = ImageFont.truetype(str(ART / "fonts/VT323-Regular.ttf"), 16)
    frames, wait = [], []
    for part, ms in ((IDLE, 140), (IDLE, 140), (HIT, 90)):
        for row, col in part:
            f = Image.new("RGB", (5 * 88 + 4 * 6, 94), INK)
            d = ImageDraw.Draw(f)
            d.fontmode = "1"
            for k in range(5):
                body = cell(sheets[k], CELL, row, col)
                f.paste(cards[k], (k * 94, 0))
                f.paste(body, (k * 94 + 10, 11), body)
                d.text((k * 94 + 44, 85), ("Cấp 1", "Cấp 30", "Cấp 60", "Cấp 90", "Cấp 120")[k], GOLD, font, "mm")
            frames.append(f)
            wait.append(ms)
    save(frames, "tien-hoa", 2, wait)


def bosses():
    w, h = 340, 246
    for i, (name, glow) in enumerate(BOSSES):
        s = sheet(f"bosses/boss{i}w0.png")
        size = s.width // 8, s.height // 5
        base = card(w, h, glow, 222)
        frames, wait = [], []
        for row, ms in ((0, 130), (0, 130), (1, 110)):
            for col in range(8):
                f, body = base.copy(), cell(s, size, row, col)
                f.paste(body, ((w - size[0]) // 2, 232 - size[1]), body)
                frames.append(f)
                wait.append(ms)
        save(frames, f"boss-{name}", 1, wait)


def castle(d, x, ground, tall, color, light):
    for dx, w, up in ((0, 16, .62), (22, 20, 1), (50, 14, .74), (72, 18, .5)):
        top = ground - int(tall * up)
        d.rectangle((x + dx, top, x + dx + w, ground), fill=color)
        for k in range(0, w + 1, 5):
            d.rectangle((x + dx + k, top - 4, x + dx + k + 2, top), fill=color)
        d.rectangle((x + dx + w // 2 - 1, top + 9, x + dx + w // 2, top + 12), fill=light)
    d.rectangle((x, ground - int(tall * .4), x + 90, ground), fill=color)


def banner():
    w, h, cx, cy, disk, ground, count = 640, 250, 320, 88, 66, 214, 12
    y, x = np.mgrid[:h, :w]
    sky = banded(np.clip(y / ground, 0, 1) ** 1.25, [(17, 12, 32), (30, 18, 48), (48, 25, 62), (76, 34, 70), (116, 47, 68), (168, 72, 60), (214, 112, 62)])
    far, angle = np.hypot(x - cx, y - cy), np.arctan2(y - cy, x - cx)
    rng = np.random.default_rng(7)
    stars = [(int(a), int(b), int(c)) for a, b, c in zip(rng.integers(4, w - 4, 80), rng.integers(4, 120, 80), rng.integers(0, count, 80))]
    embers = [(int(a), int(b), int(c), float(p)) for a, b, c, p in
              zip(rng.integers(0, w, 46), rng.integers(60, 235, 46), rng.integers(1, 3, 46), rng.random(46) * 6.28)]
    lords = []
    for key, at, flip, glow in ((2, (92, 118), False, (170, 90, 230)), (4, (548, 112), True, (80, 150, 240))):
        s = sheet(f"bosses/boss{key}w0.png")
        lords.append((s, (s.width // 8, s.height // 5), at, flip, glow))
    cast = [sheet(f"cast/hero{i}.png") for i in (3, 4, 2, 1, 0, 5, 6)]
    font = ImageFont.truetype(str(ART / "fonts/VT323-Regular.ttf"), 16)

    def words(text, scale, top, colors, img, middle=cx):
        if scale > 1:
            rows = ["..".join(r) for r in zip(*(LETTERS[c].split() for c in text))]
            m = Image.fromarray(np.array([[c == "#" for c in r] for r in rows]))
        else:
            m = Image.new("1", (font.getbbox(text)[2] + 2, 22))
            d = ImageDraw.Draw(m)
            d.fontmode = "1"
            d.text((1, 2), text, 1, font)
            m = m.crop(m.getbbox())
        m = m.resize((m.width * scale, m.height * scale), Image.NEAREST).convert("L")
        left = middle - m.width // 2
        for dx in range(-2, 3):
            for dy in range(-2, 5):
                img.paste(INK, (left + dx, top + dy), m)
        fill = np.zeros((m.height, m.width, 3), np.uint8)
        for r in range(m.height):
            fill[r] = colors[min(len(colors) - 1, r * len(colors) // m.height)]
        img.paste(Image.fromarray(fill), (left, top), m)

    frames = []
    for n in range(count):
        t = 2 * math.pi * n / count
        px = sky.copy()
        flame = disk + 5 + 3 * np.sin(angle * 9 + t) + 2.5 * np.sin(angle * 17 - 2 * t) + 1.5 * np.sin(angle * 31 + 3 * t)
        for reach, k in ((58, .10), (40, .16), (24, .24)):
            on = far < disk + reach + 2 * math.sin(t)
            px[on] = (px[on] * (1 - k) + np.array((255, 150, 80)) * k).astype(np.uint8)
        px[far < flame + 5] = (226, 104, 48)
        px[far < flame + 1] = (255, 196, 96)
        px[far < disk + 2.5] = (255, 246, 214)
        px[far < disk] = (12, 8, 22)
        img = Image.fromarray(px)
        d = ImageDraw.Draw(img)
        for sx, sy, phase in stars:
            if math.hypot(sx - cx, sy - cy) < disk + 60:
                continue
            bright = (phase + n) % count
            d.point((sx, sy), fill=(255, 226, 180) if bright < 7 else (130, 90, 110))
            if bright == 3:
                d.line((sx - 1, sy, sx + 1, sy), fill=(255, 240, 210))
                d.line((sx, sy - 1, sx, sy + 1), fill=(255, 240, 210))
        for a, b, tall in ((-10, 150, 24), (120, 270, 18), (330, 480, 20), (500, 660, 26)):
            d.polygon([(a, ground), ((a + b) // 2 - 20, ground - tall), ((a + b) // 2 + 30, ground - tall + 8), (b, ground)], fill=(74, 34, 62))
        castle(d, 178, ground, 62, (44, 22, 48), (255, 178, 84))
        castle(d, 372, ground, 54, (44, 22, 48), (255, 178, 84))
        for s, size, (lx, ly), flip, glow in lords:
            body = cell(s, size, 0, n * 8 // count)
            if flip:
                body = body.transpose(Image.FLIP_LEFT_RIGHT)
            at = lx - size[0] // 2, ly - size[1] // 2
            alpha = body.getchannel("A")
            for ox, oy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                img.paste(glow, (at[0] + ox, at[1] + oy), alpha)
            img.paste(Image.blend(body.convert("RGB"), Image.new("RGB", size, (34, 18, 46)), .32), at, alpha)
        d.rectangle((0, ground, w, h), fill=(24, 15, 32))
        for gx in range(0, w, 2):
            up = int(2 + 2 * math.sin(gx * .7) + 1.5 * math.sin(gx * .23))
            d.line((gx, ground - max(0, up), gx, ground), fill=(24, 15, 32))
        d.rectangle((0, ground + 26, w, h), fill=(17, 11, 24))
        for i, s in enumerate(cast):
            row, col = IDLE[(n // 2 + i) % 6]
            body = cell(s, CELL, row, col)
            hx, hy = cx + (i - 3) * 62 - 34, ground + 22 + (6 if i % 2 else 0) - 52
            d.ellipse((hx + 16, hy + 49, hx + 54, hy + 55), fill=(10, 7, 16))
            img.paste(body, (hx, hy), body)
        for ex, ey, size, phase in embers: # Each drifts up by a whole period, so the loop has no seam.
            span = 60
            up = (n / count + phase / 6.28) % 1
            tone = (255, 196, 96) if up < .4 else (226, 104, 48) if up < .75 else (130, 50, 50)
            qx, qy = int(ex + 4 * math.sin(phase + 6.28 * up)), int(ey - span * up)
            if math.hypot(qx - cx, qy - cy) > disk + 8:
                d.rectangle((qx, qy, qx + size - 1, qy + size - 1), fill=tone)
        words("KINGDOM", 3, 66, [(255, 246, 206), (255, 226, 140), (246, 190, 84), (214, 134, 50)], img)
        words("CỔNG NHẬT THỰC", 1, 112, [(255, 236, 200)], img)
        frames.append(img)
    save(frames, "banner", 2, 120)


def buttons():
    """The two links under the banner, framed like the buttons of the game."""
    font = ImageFont.truetype(str(ART / "fonts/VT323-Regular.ttf"), 64)
    for name, text, face, ink in (("nut-choi", "CHƠI TRÊN WEB", (226, 166, 66), INK), ("nut-tai", "TẢI BẢN WINDOWS", (44, 34, 62), (255, 236, 200))):
        img = Image.new("RGB", (130, 28), INK)
        d = ImageDraw.Draw(img)
        d.fontmode = "1"
        d.rectangle((1, 1, 128, 26), fill=GOLD)
        d.rectangle((2, 2, 127, 25), fill=INK)
        d.rectangle((3, 3, 126, 24), fill=face)
        d.line((3, 3, 126, 3), fill=tuple(min(255, c + 40) for c in face))
        d.line((3, 24, 126, 24), fill=tuple(c * 3 // 5 for c in face))
        for x in (9, 120):
            d.polygon([(x - 2, 14), (x, 12), (x + 2, 14), (x, 16)], fill=ink)
        img = img.resize((520, 112), Image.NEAREST)
        ImageDraw.Draw(img).text((260, 58), text, ink, font, "mm")
        img.save(OUT / f"{name}.png", optimize=True)


if __name__ == "__main__":
    parts = {"banner": banner, "buttons": buttons, "heroes": heroes, "troops": troops, "forms": forms, "bosses": bosses}
    for part in sys.argv[1:] or parts:
        parts[part]()
