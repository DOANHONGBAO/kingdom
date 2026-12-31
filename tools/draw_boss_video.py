"""Draw five original dark fantasy boss studies for the Kingdom video."""
from math import cos, sin
from pathlib import Path
import shutil
import sys

from draw_style_sample import Figure, PALETTE
from PIL import Image

ROOT = Path(__file__).resolve().parents[1] / "assets_custom"
PALETTE.update({
    "deepteal": ("102026", "223d44", "42636a", "729b96"),
    "amethyst": ("181522", "302a41", "534660", "8d718e"),
    "umber": ("261d16", "493727", "795938", "a98451"),
    "cold": ("202a39", "354c66", "6986a3", "a0c0d0"),
    "eclipse": ("10111b", "252436", "47455b", "7a727e"),
})


def abyss(c, f, casting):
    for j in range(7):
        x = 17 + j * 11
        y = 84 + 5 * sin(f + j)
        c.shape([(42, 57), (59, 58), (x + 8, y - 4), (x + 10, y - 12), (x + 13, y - 3),
                 (x + 10, y + 5), (x - 3, y + 4), (x - 7, y - 3)], "deepteal")
        c.seam("4a6b69", (x-1, y+1), (x+6, y-3), 1)
    c.shape([(25, 40), (48, 29), (71, 40), (77, 62), (56, 73), (29, 67)], "deepteal")
    c.shape([(34, 37), (47, 31), (65, 40), (60, 62), (51, 70), (33, 59)], "edge")
    for y in (48, 54, 60):
        c.seam("323a3c", (39, y), (57, y+3))
    c.shape([(21, 34), (20, 20), (30, 7), (45, 12), (50, 18), (61, 8), (74, 15), (79, 35),
             (65, 49), (48, 53), (32, 47)], "deepteal")
    c.mark("729b96", (25, 24), (30, 10), (44, 15), (50, 25), (42, 22), (34, 26))
    c.mark("102026", (29, 32), (41, 26), (51, 32), (65, 28), (71, 34),
           (64, 42), (48, 48), (36, 40))
    glow = "a5f3e1" if casting else "73bfb2"
    c.seam(glow, (34, 34), (44, 35), 1.2)
    c.seam(glow, (55, 35), (65, 32), 1.2)
    c.seam("566368", (71, 77), (88, 20), 2)
    c.shape([(82, 26), (82, 16), (86, 20), (91, 8), (92, 20), (97, 17), (93, 29), (87, 34)], "edge")
    c.seam(glow, (86, 29), (93, 21), 1)


def reaper(c, f, casting):
    lift = 4 * sin(f)
    c.shape([(29, 26), (59, 24), (71, 38), (68, 56), (80, 80 + lift), (68, 87 + lift), (60, 79),
             (51, 95 + lift), (41, 87), (31, 93 + lift), (26, 76), (14, 84 + lift), (21, 57)], "amethyst")
    c.mark("534660", (28, 36), (37, 32), (41, 46), (32, 68), (20, 80), (28, 55))
    c.mark("181522", (45, 46), (54, 40), (59, 64), (57, 83), (50, 93), (43, 71))
    c.shape([(28, 32), (31, 15), (42, 8), (58, 4), (62, 11), (73, 20), (70, 44), (57, 53),
             (44, 50), (37, 44)], "amethyst")
    c.mark("10111b", (37, 28), (49, 20), (61, 20), (68, 28), (61, 43), (50, 49), (42, 43))
    c.mark("939381", (48, 29), (55, 23), (65, 26), (64, 37), (59, 44), (50, 44), (45, 36))
    c.mark("302a41", (49, 33), (56, 34), (62, 31), (62, 37), (54, 38), (49, 36))
    c.seam("f8caff" if casting else "cd87e9", (50, 34), (56, 36), 1)
    c.seam("8d7662", (56, 78), (85, 23), 2)
    c.shape([(70, 23), (83, 7), (93, 12), (98, 21), (95, 39), (92, 28), (84, 24), (77, 28)], "edge")


def scorpion(c, f, casting):
    for j in range(4):
        x = 31+j*10
        for sign in (-1, 1):
            c.shape([(x, 53), (x + 5, 52), (x+10*sign, 68), (x+14*sign, 77+2*sin(f+j)),
                     (x+5*sign, 75), (x+3*sign, 63)], "umber")
    for x, y, w in ((38, 50, 16), (41, 36, 13), (49, 21, 13), (60, 12, 10), (70, 16, 7)):
        c.shape([(x-w, y), (x-5, y-8), (x+8, y-7), (x+w, y), (x+4, y+7), (x-w+4, y+4)], "umber")
    c.shape([(70, 11), (82, 17), (84, 27), (77, 33), (78, 24), (69, 21)], "edge")
    c.shape([(21, 53), (30, 41), (51, 41), (69, 53), (62, 69), (47, 77), (29, 69)], "umber")
    c.mark("a98451", (26, 52), (34, 44), (49, 45), (56, 49), (37, 52))
    c.shape([(48, 47), (63, 44), (72, 57), (70, 67), (61, 73), (51, 68)], "umber")
    c.seam("ffe995" if casting else "d9ad64", (58, 57), (68, 54), 1.3)
    for x, y in ((12, 57), (79, 48)):
        y += -5 if casting else 0
        c.shape([(x-8, y+2), (x-4, y-10), (x+8, y-13), (x+15, y-6), (x+9, y+1), (x+16, y+6),
                 (x+9, y+12), (x-3, y+9)], "umber")
        c.seam("a98451", (x-4, y-4), (x+6, y-8), 1.1)


def dragon(c, f, casting):
    lift = 6 * sin(f)
    c.shape([(17, 69), (9, 57), (5, 61), (11, 76), (28, 81), (45, 74), (49, 58),
             (37, 62), (31, 74)], "cold")
    c.shape([(38, 58), (22, 47), (9, 23+lift), (25, 26+lift), (40, 13+lift), (51, 32), (59, 53)],
            "cold")
    c.shape([(53, 47), (65, 26), (83, 16-lift), (91, 27-lift), (97, 50), (81, 43), (69, 61)], "cold")
    for ax, ay, bx, by in ((13, 27, 43, 50), (37, 20, 47, 51), (85, 21, 66, 51)):
        c.seam("6986a3", (ax, ay), (bx, by), 1)
    c.shape([(31, 55), (47, 44), (64, 44), (76, 62), (67, 77), (44, 78), (31, 70)], "cold")
    c.shape([(42, 68), (54, 65), (56, 81), (63, 88), (49, 89), (42, 82)], "cold")
    c.shape([(62, 68), (73, 65), (78, 82), (86, 86), (72, 89), (66, 83)], "cold")
    c.shape([(51, 47), (55, 34), (63, 22), (71, 19), (70, 9), (84, 15), (88, 22),
             (98, 30), (92, 42), (83, 44), (73, 39), (68, 53)], "cold")
    c.mark("a0c0d0", (64, 23), (70, 20), (83, 18), (88, 25), (78, 24), (71, 31))
    c.seam("f0ffff" if casting else "b5f8ff", (79, 28), (89, 27), 1.5)
    c.seam("202a39", (84, 37), (95, 35), 1)


def black_sun(c, f, casting):
    from math import tau
    for i in range(12):
        a = i * tau / 12 + .07 * sin(f)
        def orbit(r, offset=0):
            return (50 + r * cos(a+offset), 47 + r * sin(a+offset))
        c.shape([orbit(27,-.16), orbit(38,-.12), orbit(45,0), orbit(35,.14), orbit(25,.15)], "eclipse")
        c.seam("806ca5" if casting else "725b7a", orbit(32), orbit(40), .95)
    pts = [(50 + 34 * cos(i*tau/20), 47 + 32 * sin(i*tau/20)) for i in range(20)]
    c.shape(pts, "eclipse")
    c.mark("10111b", (30, 33), (40, 22), (59, 21), (71, 31), (76, 46), (66, 67), (48, 73), (32, 62), (23, 46))
    c.mark("47455b", (32, 43), (43, 32), (59, 31), (71, 42), (64, 53), (51, 62), (39, 55))
    c.mark("10111b", (36, 43), (47, 37), (59, 37), (67, 43), (59, 51), (46, 53))
    c.mark("efb8ff" if casting else "bb87d6", (40, 44), (50, 41), (62, 43), (59, 47), (47, 48))
    c.mark("252436", (50, 41), (54, 41), (56, 47), (52, 49))


def build(out):
    shutil.copytree(ROOT / "cast", out / "cast", dirs_exist_ok=True)
    shutil.copytree(ROOT / "style_sample", out, dirs_exist_ok=True)
    shutil.copytree(ROOT / "items", out / "items", dirs_exist_ok=True)
    for i, design in enumerate((abyss, reaper, scorpion, dragon, black_sun), 1):
        for casting in (False, True):
            key = f"boss{i}{'c' if casting else ''}.png"
            with Image.open(ROOT / "cast" / key) as original:
                strip = Image.new("RGBA", original.size)
            w, h = strip.width // 8, strip.height
            for frame in range(8):
                f = frame * 3.14159265 / 4
                canvas = Figure(w, h, 1.3 * sin(f))
                design(canvas, f, casting)
                strip.alpha_composite(canvas.image(), (frame*w, 0))
            strip.save(out / "cast" / key)


if __name__ == "__main__":
    build(Path(sys.argv[1]))
