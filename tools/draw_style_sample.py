"""Draw one original dark fantasy sample, with the original cast sheet geometry."""
from math import sin, tau
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from chibi import Canvas, rgb

ROOT = Path(__file__).resolve().parents[1] / "assets_custom"
OUT = ROOT / "style_sample" / "cast"
INK = "0b1015"
PALETTE = {
    "heroSteel": ("344665", "708aa3", "afc5d7", "f1f2ea"),
    "royalBlue": ("1b2953", "2e4680", "4667a1", "7498c7"),
    "brass": ("60472a", "aa8040", "d8b66a", "f2d797"),
    "gunmetal": ("1b222a", "303b43", "566368", "879394"),
    "edge": ("323a3c", "505959", "77807b", "b0b7a5"),
    "cloth": ("111819", "202b2c", "364444", "566662"),
    "rust": ("281c1b", "42302c", "665048", "8d7662"),
    "scar": ("361911", "71311e", "b8532e", "eb8150"),
    "bone": ("3e3c32", "666655", "939381", "b6b5a0"),
    "hide": ("1d2720", "384438", "57614a", "778263"),
    "teal": ("224947", "347b74", "71bdb0", "c5f2da"),
}


class Figure(Canvas):
    def __init__(self, w, h, motion=0):
        super().__init__(w, h)
        self.motion = motion

    def point(self, x, y, fixed=False):
        return x * (self.w - 1) / 100, (y + (0 if fixed else self.motion)) * (self.h - 1) / 100

    def shape(self, points, material, cut=2):
        mask = self.poly(*(self.point(x, y) for x, y in points))
        shade, base, light, rim = PALETTE[material]
        # Mask shifts are filled with zero at each boundary, so there are no wrapped seams.
        p = np.pad(mask, 3)

        def at(x, y):
            return p[3 + y:3 + y + self.h, 3 + x:3 + x + self.w]

        self.flat((at(1, 0) | at(-1, 0) | at(0, -1) | at(0, 1)) & ~mask, INK)
        self.flat(mask, base)
        self.flat(mask & ~(at(0, cut) & at(1, 1)), shade)
        self.flat(mask & ~at(0, -1) & at(0, 1), light)
        self.flat(mask & ~at(-1, 0) & at(1, 0) & at(0, 1), rim)

    def mark(self, color, *points):
        self.flat(self.poly(*(self.point(x, y) for x, y in points)), color)

    def seam(self, color, start, end, width=1):
        self.flat(self.line(self.point(*start), self.point(*end), width), color)


def knight(c, walk=0, attack=False, weapon=True):
    # The blue cape flares behind the bright steel silhouette.
    sway = walk * .6
    c.shape([(32, 39), (53, 42), (47, 66), (34+sway, 80), (25+sway, 90),
             (12+sway, 88), (18+sway, 73), (22, 57)], "royalBlue")
    c.mark("4667a1", (28, 47), (40, 49), (32, 72), (19+sway, 84), (23, 66))
    c.seam("aa8040", (14+sway, 87), (26+sway, 87), .65)
    c.shape([(28, 68), (43, 68), (43 + walk, 84), (45 + walk, 88), (27 + walk, 88), (27, 79)], "heroSteel")
    c.shape([(51, 68), (62, 68), (62 - walk, 82), (66 - walk, 88), (48 - walk, 88), (48, 77)], "heroSteel")
    c.shape([(24, 46), (53, 45), (68, 65), (61, 80), (47, 75), (36, 83), (20, 79), (27, 65)], "royalBlue")
    c.mark("111819", (25, 75), (38, 57), (37, 77), (30, 80))
    c.shape([(26, 46), (41, 43), (57, 53), (55, 65), (38, 66), (27, 59)], "heroSteel")
    c.mark("afc5d7", (34, 51), (42, 48), (50, 55), (43, 58), (36, 58))
    c.shape([(30, 14), (43, 10), (57, 13), (69, 24), (67, 40), (59, 53),
             (47, 52), (37, 46), (29, 35), (24, 22)], "heroSteel")
    c.shape([(34, 17), (41, 9), (50, 7), (59, 11), (56, 16), (47, 14), (42, 23)], "brass", 1)
    c.mark("afc5d7", (32, 17), (43, 12), (56, 15), (62, 21), (49, 19), (40, 26), (33, 26))
    c.mark("60748c", (39, 30), (53, 24), (68, 27), (66, 42), (57, 49), (48, 42))
    c.mark(INK, (40, 33), (52, 30), (66, 31), (60, 36), (48, 36))
    c.mark("c9f7ff", (49, 32), (64, 32), (60, 34), (51, 34))
    c.seam("b0b7a5", (53, 40), (58, 38), .6)
    c.seam("1b222a", (51, 39), (55, 46), .6)
    c.shape([(25, 51), (34, 53), (38, 64), (32, 68), (21, 62)], "heroSteel")
    c.shape([(19, 52), (26, 50), (35, 58), (32, 69), (26, 77), (17, 70), (14, 59)], "brass")
    c.mark("2e4680", (20, 57), (26, 54), (32, 59), (28, 69), (25, 73), (18, 66))
    c.mark("f2d797", (25, 57), (29, 62), (25, 68), (22, 63))
    c.shape([(56, 54), (64, 55), (72, 57), (69, 65), (61, 65), (55, 61)], "heroSteel")
    if not weapon:
        return
    hand = c.point(69, 61)
    end = c.point(91 if attack else 87, 47 if attack else 29)
    c.flat(c.line(hand, end, 2), INK)
    c.flat(c.line(hand, end, 1.25), "e2edf6")
    c.seam("d8b66a", (64, 57), (72, 65), 1)


def guard(c):
    c.shape([(22, 46), (55, 37), (65, 57), (60, 88), (48, 94), (41, 76), (35, 94), (20, 89)], "cloth")
    c.shape([(26, 14), (43, 7), (60, 12), (72, 30), (60, 49), (47, 57), (32, 46), (23, 30)], "gunmetal")
    c.mark("879394", (29, 19), (42, 9), (57, 14), (65, 23), (50, 19), (45, 28), (27, 28))
    c.mark(INK, (37, 32), (65, 27), (59, 38), (52, 39), (50, 49), (42, 43))
    c.seam("c5f2da", (44, 34), (61, 31), .6)
    c.shape([(22, 45), (39, 46), (40, 65), (31, 82), (17, 76), (13, 57)], "edge")
    c.mark("347b74", (24, 51), (30, 58), (27, 72), (21, 62))
    c.seam("665048", (58, 80), (80, 32), 1)
    c.shape([(76, 33), (91, 13), (91, 32), (80, 43)], "edge")


def goblin(c):
    c.shape([(20, 54), (36, 45), (64, 48), (73, 68), (67, 87), (56, 92), (48, 78), (38, 92), (25, 86)],
            "rust")
    c.mark("281c1b", (26, 72), (63, 62), (67, 69), (30, 80))
    c.shape([(14, 25), (29, 15), (41, 9), (63, 13), (75, 26), (88, 24), (79, 39),
             (72, 42), (70, 56), (57, 62), (46, 53), (33, 51), (27, 40)], "hide")
    c.shape([(26, 24), (30, 13), (47, 7), (66, 17), (70, 24), (48, 19), (39, 28)], "gunmetal")
    c.mark(INK, (37, 31), (49, 34), (61, 32), (70, 24), (67, 37), (51, 41), (37, 36))
    c.seam("eb8150", (40, 34), (48, 36), .7)
    c.seam("eb8150", (57, 34), (65, 29), .7)
    c.mark("1b222a", (49, 48), (64, 46), (63, 51), (54, 55))
    c.seam("665048", (63, 76), (88, 48), 1.4)
    c.shape([(80, 46), (86, 36), (96, 39), (96, 51), (87, 53)], "edge")


def ash_lord(c, wounded):
    # A low, plated neck between massive shoulders. Everything hangs toward the ground.
    c.shape([(18, 44), (43, 38), (74, 40), (86, 61), (91, 84), (77, 90), (64, 86), (52, 94),
             (42, 86), (20, 91), (7, 84)], "cloth")
    c.mark("111819", (32, 55), (27, 83), (43, 75), (50, 60))
    c.mark("364444", (61, 62), (75, 71), (80, 85), (69, 78), (63, 83))
    c.shape([(27, 73), (46, 70), (46, 86), (51, 94), (22, 94), (22, 86)], "gunmetal")
    c.shape([(60, 71), (77, 72), (83, 86), (88, 94), (62, 94), (61, 87)], "gunmetal")
    c.shape([(15, 24), (33, 17), (69, 20), (83, 27), (80, 56), (65, 74), (34, 69), (16, 56)], "gunmetal")
    for i in range(3):
        y = 47 + 6 * i
        c.shape([(33+i*2, y), (49, y+4), (66-i*2, y), (73-i*3, y+3), (57, y+9), (42, y+8),
                 (30+i*2, y+4)], "gunmetal", 1)
    left = [(5, 31), (7, 16), (24, 9), (42, 12), (47, 23), (39, 39), (20, 44), (7, 42)]
    right = [(61, 21), (73, 13), (88, 17), (97, 32), (91, 48), (77, 49), (66, 40)]
    if wounded:
        left[2:4] = [(18, 4), (25, 11), (31, 7), (42, 14)]
        right[1:4] = [(73, 11), (78, 15), (85, 8), (90, 20), (97, 32)]
    c.shape(left, "gunmetal")
    c.shape(right, "gunmetal")
    c.mark("77807b", (9, 18), (24, 12), (39, 14), (34, 20), (21, 24), (9, 25))
    c.mark("566368", (74, 17), (85, 21), (94, 31), (84, 29), (77, 25))
    c.shape([(7, 38), (16, 36), (27, 42), (24, 61), (21, 72), (11, 72), (5, 61)], "gunmetal")
    c.shape([(78, 45), (89, 43), (93, 54), (89, 67), (79, 71), (72, 65)], "gunmetal")
    c.shape([(4, 57), (16, 54), (25, 61), (23, 76), (16, 80), (7, 77), (3, 69)], "edge")
    c.shape([(74, 54), (87, 52), (96, 59), (93, 73), (85, 78), (74, 73), (70, 63)], "edge")
    for x,y in ((10,65),(16,63),(80,60),(86,61),(90,64)):
        c.seam("323a3c", (x,y), (x+1,y+9), .8)
    c.seam("665048", (73, 74), (90, 49), 2.1)
    c.shape([(75, 66), (89, 53), (97, 56), (98, 66), (85, 81), (74, 78)], "gunmetal")
    c.mark("879394", (76, 67), (88, 56), (93, 56), (84, 67), (78, 71))
    # Leant-forward closed slag mask. The slit and fissures serve as the one accent.
    lift = -3 if wounded else 0
    c.shape([(x, y+lift) for x,y in [(35, 21), (44, 14), (57, 14), (66, 19), (69, 32), (64, 49),
                                    (56, 57), (46, 54), (38, 45), (31, 31)]], "gunmetal")
    def face(color, points):
        c.mark(color, *((x, y+lift) for x,y in points))
    face("77807b", [(36, 22), (47, 16), (60, 17), (65, 23), (54, 21), (44, 25)])
    face("0b1015", [(35, 31), (48, 32), (54, 36), (59, 31), (67, 28), (65, 38), (58, 41), (49, 41), (39, 39)])
    face("71311e", [(38, 32), (50, 35), (54, 37), (60, 34), (65, 31), (63, 39), (54, 42), (42, 39)])
    face("ffd1a2" if wounded else "eb8150", [(39, 33), (49, 35), (52, 38), (43, 38)])
    face("ffd1a2" if wounded else "eb8150", [(56, 37), (63, 32), (64, 35), (60, 38)])
    face("1b222a", [(44, 43), (61, 43), (57, 51), (51, 53), (46, 50)])
    for x in (47, 51, 55, 59):
        c.seam("566368", (x, 44+lift), (x-1, 48+lift), .7)
    if wounded:
        for start, end in (((16, 22), (27, 26)), ((27, 26), (22, 33)), ((66, 49), (57, 57)),
                          ((57, 57), (61, 63)), ((83, 27), (78, 34)), ((78, 34), (82, 40)),
                          ((41, 65), (45, 71))):
            c.seam("71311e", start, end, 2.2)
            c.seam("eb8150", start, end, .8)
        for i in range(6):
            x,y = (13+i*13, 14+(i*7)%23)
            c.dot("eb8150", c.point(x, y), c.point(x+3, y-4))


def sheet(key, draw, player=False):
    original = Image.open(ROOT / "cast" / f"{key}.png")
    rows = 3 if player else 1
    w,h = original.width//8, original.height//rows
    combined = Image.new("RGBA", original.size)
    for row in range(rows):
        for i in range(8):
            wave = sin(tau*i/8)
            c = Figure(w,h, wave * (1.6 if row != 1 else 2.4))
            if player:
                draw(c, (4 if row == 1 else 1) * wave, row == 2)
            else:
                draw(c)
            combined.alpha_composite(c.image(), (i*w,row*h))
    combined.save(OUT / f"{key}.png")


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    sheet("hero1", knight, True)
    sheet("hero1e", knight, True)
    sheet("ally5", guard)
    sheet("enemy0", goblin)
    sheet("boss0", lambda c: ash_lord(c, False))
    sheet("boss0c", lambda c: ash_lord(c, True))
    (OUT / "frames.json").write_bytes((ROOT / "cast" / "frames.json").read_bytes())
    floor = Canvas(64, 48)
    for row in range(2):
        for col in range(2):
            x,y = col*32, row*24
            floor.flat(floor.box(x,y,x+31,y+23), "141a21")
            floor.flat(floor.box(x+1,y+1,x+30,y+22), ("222a32","252d35")[(row+col)%2])
            floor.flat(floor.box(x+2,y+1,x+28,y+1), "303943")
            floor.flat(floor.box(x+1,y+22,x+29,y+22), "1a222b")
    floor.flat(floor.poly((38,28),(44,31),(42,34),(48,35),(43,35),(41,34),(42,31)), "2d353c")
    floor.image().save(OUT.parent/"floor.png")
    orb = Canvas(24, 24)
    orb.flat(orb.blob(12,12,8,8),"522132")
    orb.flat(orb.blob(12,12,6,6),"fff2ec")
    orb.flat(orb.blob(12,12,4.5,4.5),"e63743")
    orb.flat(orb.blob(11,11,2.4,2.4),"ff8891")
    orb.image().save(OUT.parent/"bullet.png")


def comparison(directory):
    panel_w, panel_h = 694, 472
    board = Image.new("RGB", (2 * panel_w + 38, 2 * panel_h + 102), "#131820")
    pen = ImageDraw.Draw(board)
    font_path = Path("C:/Windows/Fonts/seguisb.ttf")
    title = ImageFont.truetype(font_path, 27) if font_path.exists() else ImageFont.load_default()
    caption = ImageFont.truetype(font_path, 19) if font_path.exists() else ImageFont.load_default()
    pen.text((14, 11), "KINGDOM  |  Lãnh chúa tro tàn", font=title, fill="#e9decd")
    for y, phase in enumerate((100, 25)):
        for x, (key, label) in enumerate((("current", "Hình hiện tại"), ("sample", "Mẫu dark fantasy"))):
            scene = Image.open(directory / f"{key}-{phase}.png").convert("RGB")
            # Equal crop for both styles. Each subject keeps the game's rendered scale.
            scene = scene.crop((346, 95, 1040, 540))
            dx, dy = 14 + x * (panel_w + 10), 54 + y * (panel_h + 12)
            pen.text((dx, dy), f"{label}   ·   Boss {phase}%", font=caption, fill="#bbc5cd")
            board.paste(scene, (dx, dy+27))
    board.save(directory / "comparison.png")
    close = Image.new("RGB", (1160, 634), "#131820")
    pen = ImageDraw.Draw(close)
    pen.text((16, 10), "Boss ở 25% máu  |  Phóng to 2×", font=title, fill="#e9decd")
    for x, (key, label) in enumerate((("current", "Hình hiện tại"), ("sample", "Mẫu dark fantasy"))):
        scene = Image.open(directory / f"{key}-25.png").convert("RGB")
        detail = scene.crop((638, 100, 910, 380))
        dx = 16 + x * 570
        pen.text((dx, 47), label, font=caption, fill="#bbc5cd")
        close.paste(detail.resize((544, 560), Image.Resampling.NEAREST), (dx, 70))
    close.save(directory / "boss-detail.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compare", type=Path, help="Compose the four screenshots from Kingdom --style-sample")
    args = parser.parse_args()
    if args.compare:
        comparison(args.compare)
    else:
        build()
