"""Build assets_custom/foes: enemy, chief and boss sheets that may ship with the game.

The small foes, the chiefs and the parts of the ice dragon come from the Ninja Adventure pack
by Pixel-boy and AAA (CC0). The scorpion and the black sun are drawn here from scratch.
Every sheet is one movement in a row of equal frames, and side views look to the right.
Run with Python and Pillow. The pack is expected in asset/, or pass its path.
"""

import json
import math
import sys
from pathlib import Path
from zipfile import ZipFile

from PIL import Image

from draw_maps import Sprite, ramp

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets_custom/foes"
PACK = "Ninja Adventure - Asset Pack/"

# Key in the game: folder in the pack. The right-hand column of each sheet is its walk to the right.
FOES = {
    "slime": "Slime4", "shroom": "Mushroom", "racoon": "Racoon", "bear": "Bear",
    "ghost": "Spirit", "frostskull": "SkullBlue", "nightowl": "Owl2", "mole": "Mole2",
    "ember": "Flam", "fireskull": "Skull", "cyclops": "Cyclope", "redeye": "Eye2",
    "sandspider": "SpiderYellow", "viper": "Snake4", "scarab": "Lizard2", "trex": "TRex",
    "grub": "Larva", "turtle": "Mollusc", "fireowl": "Owl", "sandbat": "YellowsBat",
    "iceslime": "Slime3", "icelizard": "Reptile", "axolotl": "AxolotBlue", "iceflame": "Flam2",
    "iceshroom": "Mushroom2", "icebat": "BlueBat", "yak": "Beast2",
    "paleeye": "Eye", "redspider": "SpiderRed", "rat": "MouseBlack", "heart": "HeartRed",
    "octopus": "RedOctopus", "greytrex": "Grey Trex", "brute": "Mole",
}
# Key: folder, sheet, frame width.
CHIEFS = {
    "frog": ("GiantFrog", "Idle40x40", 40), "bamboo": ("GiantBamboo", "Walk", 62),
    "wisp": ("GiantSpirit", "Idle", 50), "bluetengu": ("TenguBlue", "Walk", 82),
    "blaze": ("GiantFlam", "Idle", 50), "redsamurai": ("GiantRedSamurai", "Walk", 96),
    "goldracoon": ("GiantRacoonGold", "Idle", 60), "crab": ("DemonCyclop", "Walk", 50),
    "bigslime": ("GiantSlime", "Idle", 62), "bluesamurai": ("GiantBlueSamurai", "Walk", 96),
    "redtengu": ("TenguRed", "Walk", 82), "kraken": ("SquidRed", "Walk", 76),
}


def strip(frames):
    """Trim all frames by one common box, so that nothing jitters, and lay them in a row."""
    boxes = [f.getbbox() for f in frames]
    box = (min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes))
    w, h = box[2] - box[0], box[3] - box[1]
    sheet = Image.new("RGBA", (w * len(frames), h))
    for i, f in enumerate(frames):
        sheet.paste(f.crop(box), (i * w, 0))
    return sheet


def open_png(pack, name):
    with pack.open(name) as f:
        return Image.open(f).convert("RGBA")


def small(pack, folder):
    base = f"{PACK}Actor/Monster/{folder}/"
    (name,) = [n for n in pack.namelist() if n.startswith(base) and n.endswith(".png") and "aceset" not in n]
    sheet = open_png(pack, name)
    return strip([sheet.crop((48, 16 * i, 64, 16 * i + 16)) for i in range(4)])


def chief(pack, folder, action, width):
    sheet = open_png(pack, f"{PACK}Actor/Boss/{folder}/{action}.png")
    return strip([sheet.crop((x, 0, x + width, sheet.height)) for x in range(0, sheet.width, width)])


def dragon(pack):
    """The pack ships the dragon in parts: beat its wings and let the tail sway."""
    part = {n: open_png(pack, f"{PACK}Actor/Boss/DragonBlue/{n}.png") for n in ("Head", "Body1", "Body2", "BodyEnd", "Wing")}
    frames = []
    for i in range(8):
        a = 2 * math.pi * i / 8
        im = Image.new("RGBA", (170, 150))
        wing = part["Wing"]
        # A wing beats by getting shorter, which keeps its pixels upright.
        wing = wing.resize((wing.width, round(wing.height * (0.86 + 0.24 * math.sin(a)))), Image.NEAREST)
        lift = round(5 * math.sin(a))
        im.alpha_composite(wing, (92, 58 - wing.height + 20 + lift))
        im.alpha_composite(wing.transpose(Image.FLIP_LEFT_RIGHT), (21, 58 - wing.height + 20 + lift))
        links = [("BodyEnd", 98), ("Body1", 88), ("Body2", 74), ("Body1", 60)]
        for n, (key, y) in enumerate(links):
            sway = (4 - n) * 2.6 * math.sin(a - 0.8 * (4 - n) / 2)
            p = part[key]
            im.alpha_composite(p, (round(85 + sway - p.width / 2), y + round(1.5 * math.sin(a + n))))
        head = part["Head"]
        im.alpha_composite(head, (85 - head.width // 2, 28 + round(2 * math.sin(a + 1))))
        frames.append(im)
    return strip(frames)


SHELL = ramp("3a1c26 6b2f2a 9c4c2c cf7a34 f2b04a ffe08a")
LEG = ramp("2f1823 58282a 8a4530 bd6a35")
VENOM = ramp("2c5a3a 4f9a48 9be05a e8ffa8")


def scorpion(i):
    """Side view to the right: claws ahead, tail curled over the back."""
    a = 2 * math.pi * i / 6
    s = Sprite(132, 108, 7)
    bob = math.sin(a) * 1.2

    def legs(far):  # Four on each side, stepping in turn. Each rises to a knee, then drops to its foot.
        for n in range(4):
            step = math.sin(a + n * math.pi / 2 + (math.pi if far else 0))
            x, out = 44 + n * 12, (n - 1.4) * 9
            foot, up = x + out * 1.9 + 4 * step, 5 * max(0, step)
            points = [(x, 80 + bob), (x + out * 1.25, 68 + bob - up / 2), (foot, 101 - up - (4 if far else 0))]
            s.limb(points, 6, 2, LEG[:2] if far else LEG, 0.03)

    legs(True)
    sway = 3 * math.sin(a + 0.6)
    tail = [(34, 72 + bob), (18, 60 + bob), (11, 43), (17 + sway * 0.5, 26), (33 + sway, 15), (50 + sway, 15)]
    for n in range(len(tail) - 1):  # Beads along the tail.
        for k in (0, 0.5):
            x = tail[n][0] + (tail[n + 1][0] - tail[n][0]) * k
            y = tail[n][1] + (tail[n + 1][1] - tail[n][1]) * k
            s.blob(x, y, 9 - n, 8.5 - n, SHELL, 0.02)
    s.blob(54 + sway, 18, 8, 7, SHELL, 0.02)
    s.limb([(59 + sway, 20), (67 + sway, 26), (68 + sway, 36)], 5, 1.5, VENOM, 0.05)
    for n, (x, r) in enumerate(((36, 13), (49, 16), (63, 17), (77, 15))):  # Plates of the back.
        s.blob(x, 70 + bob - (1 if n in (1, 2) else 0), r, r * 0.86, SHELL, 0.02)
        s.limb([(x + r * 0.55, 59 + bob), (x + r * 0.75, 70 + bob), (x + r * 0.5, 80 + bob)], 1.5, 1.5, SHELL[:2], 0.05)
    legs(False)
    s.blob(89, 72 + bob, 12, 10, SHELL, 0.03)
    for x, y in ((92, 67), (97, 70)):
        s.blob(x, y + bob, 2.4, 2.4, VENOM[2:], 0.02)
    s.limb([(97, 78 + bob), (101, 83 + bob)], 3, 1.5, LEG)
    snap = 3 * max(0, math.sin(a))
    for y, tone in ((58, SHELL[:4]), (80, SHELL)):  # Far claw, then the near one.
        s.limb([(86, y + 8 + bob), (98, y + 2 + bob), (106, y + 4 + bob)], 6, 6, tone, 0.02)
        s.blob(112, y + 2 + bob, 9, 8, tone, 0.02)
        s.limb([(113, y - 3 + bob), (122, y - 7 - snap + bob), (128, y - 1 - snap + bob)], 6, 1.5, tone, 0.02)
        s.limb([(113, y + 6 + bob), (122, y + 8 + snap + bob), (128, y + 3 + snap + bob)], 5, 1.5, tone, 0.02)
    return s.image("1c0f1a")


CORONA = ramp("5a1f6e 9a3aa8 e0569a ff9a5a ffdc78 fff8d0")
VOID = ramp("07060f 0e0b1c 171230 231b46 34285f")


def black_sun(i):
    """A dark sun with a burning rim, one slit eye and four chained shards around it."""
    a = 2 * math.pi * i / 8
    s = Sprite(128, 128, 11)
    c = 64
    for y in range(128):
        for x in range(128):
            dx, dy = x - c, y - c
            d, t = math.hypot(dx, dy), math.atan2(dy, dx)
            # Tongues of fire. The whole waves in t and i make the loop seamless.
            rim = 41 + 5 * math.sin(7 * t + a) + 4 * math.sin(11 * t - 2 * a) + 3 * math.sin(4 * t + a + 1)
            if d < rim:
                s.tone(x, y, CORONA, 1 - (d - 30) / (rim - 28), 0.08)
            if d < 33:
                s.tone(x, y, VOID, 0.3 + 0.5 * (-dx - dy) / 66 + 0.12 * math.sin(d * 0.5 - a), 0.08)
    lid = 11 + 1.5 * math.sin(a)
    for y in range(c - 14, c + 15):
        for x in range(c - 25, c + 26):
            dx, dy = x - c, y - c
            open_ = lid * (1 - (dx / 25) ** 2)
            if abs(dy) < open_:
                pupil = abs(dx - 2) < 4.2 * (1 - (dy / 13) ** 2)
                s.put(x, y, "150a1c" if pupil else CORONA[max(2, min(5, int(5.6 - math.hypot(dx - 2, dy) / 5)))])
            elif abs(dy) < open_ + 2:
                s.put(x, y, CORONA[1])
    s.blob(c - 4, c - 5, 2, 2, ["ffffff"], 0)
    for n in range(4):
        t = a / 4 + n * math.pi / 2
        x, y = c + 55 * math.cos(t), c + 55 * math.sin(t)
        for k in (0.80, 0.87):
            s.blob(c + 55 * k * math.cos(t), c + 55 * k * math.sin(t), 1.6, 1.6, CORONA[2:5], 0.05)
        s.fill([(x, y - 9), (x + 5, y), (x, y + 9), (x - 5, y)],
               lambda px, py, x=x: VOID[4] if px < x - 1 else CORONA[1] if px < x + 2 else CORONA[0])
    return s.image("0b0714")


def main():
    source = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "asset/Ninja Adventure - Asset Pack.zip"
    OUT.mkdir(parents=True, exist_ok=True)
    sheets = {}
    with ZipFile(source) as pack:
        license_text = pack.read(PACK + "LICENSE.txt")
        if not license_text.startswith(b"CC0 1.0 Universal"):
            raise ValueError("Unexpected license")
        (OUT / "LICENSE.txt").write_bytes(license_text)
        for key, folder in FOES.items():
            sheets[key] = (small(pack, folder), 4)
        for key, (folder, action, width) in CHIEFS.items():
            sheet = chief(pack, folder, action, width)
            sheets[key] = (sheet, open_png(pack, f"{PACK}Actor/Boss/{folder}/{action}.png").width // width)
        sheets["icedragon"] = (dragon(pack), 8)
    sheets["scorpion"] = (strip([scorpion(i) for i in range(6)]), 6)
    sheets["blacksun"] = (strip([black_sun(i) for i in range(8)]), 8)
    for key, (sheet, _) in sheets.items():
        sheet.save(OUT / f"{key}.png")
    text = json.dumps({k: n for k, (_, n) in sheets.items()}, indent=2) + "\n"
    (OUT / "frames.json").write_text(text, encoding="utf-8", newline="\n")
    print(f"Wrote {len(sheets)} sheets to {OUT}")


if __name__ == "__main__":
    main()
