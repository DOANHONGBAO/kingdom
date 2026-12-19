"""Create Kingdom's full-length, right-facing infantry animation sheets (Pillow)."""

from pathlib import Path
from math import sin, cos, radians
from PIL import Image, ImageColor, ImageDraw

OUT = Path(__file__).resolve().parents[1] / "assets_custom/units"
PAL = {
    key: ImageColor.getrgb("#" + color) + (255,)
    for key, color in {
        "#": "201b31",
        "a": "4b2b38",
        "b": "875036",
        "d": "b2633a",
        "c": "d07b41",
        "y": "ffad38",
        "Y": "ffe479",
        "W": "fffbd3",
        "f": "eb9264",
        "F": "ffcf91",
        "r": "b13531",
        "h": "e94b24",
        "H": "ff8741",
        "t": "164552",
        "g": "18816d",
        "o": "3dc796",
        "O": "a1efae",
        "K": "323456",
        "k": "425579",
        "s": "748daf",
        "S": "b8d9e3",
        "w": "f2ffff",
        "n": "193776",
        "B": "2674c6",
        "C": "53d6ff",
    }.items()
}


def frame(kind, action, phase):
    image = Image.new("RGBA", (48, 48))
    draw = ImageDraw.Draw(image)

    def stamp(x, y, *rows):
        pts = {
            (x + i, y + j): ch
            for j, line in enumerate(rows)
            for i, ch in enumerate(line)
            if ch != "."
        }
        for i, j in pts:
            draw.line((i - 1, j, i + 1, j), fill=PAL["#"])
            draw.line((i, j - 1, i, j + 1), fill=PAL["#"])
        for at, ch in pts.items():
            draw.point(at, PAL[ch])

    def rod(x, y, X, Y, c, width=1):
        draw.line((x, y, X, Y), fill=PAL["#"], width=width + 2)
        draw.line((x, y, X, Y), fill=PAL[c], width=width)

    knight = kind == "sword"
    ranger = kind == "archer"
    walk = action == 1
    strike = action == 2
    sway = (0, 1, 2, 1, 0, -1, -2, -1)[phase] if walk else 0
    lean = (0, -1, 0, 2, 2, 1)[phase] if strike else 0
    bob = int(walk and phase % 4 in (1, 2)) - int(action == 0 and phase in (2, 3))
    if strike:
        bob = (0, -1, -1, 1, 1, 0)[phase]
    x = 23 + lean
    y = 21 + bob
    # Rear cloth hangs clear of the legs. Each foot lifts independently.
    if knight or ranger:
        shade = ("B", "n", "C") if knight else ("g", "t", "o")
        for i in range(12):
            dx = x - 4 - i // 3 - (int(walk) * i // 5)
            draw.line((dx - 1, y + i, x, y + i), PAL["#"], width=2)
            draw.line((dx, y + i, x - 1, y + i), PAL[shade[1]])
            draw.line((dx, y + i, dx + 1, y + i), PAL[shade[0]])
            if i == 11:
                draw.line((dx, y + i, x - 1, y + i), PAL[shade[2]])
    for side in (1, -1):
        sx = 23 + 2 * side
        fx = sx + side * sway
        fy = 37 - (2 if walk and ((phase + 2 * side) % 8 in (2, 3, 4)) else 0)
        knee = sx + (fx - sx) // 2 + 1
        rod(sx, y + 6, knee, fy - 4, "K", 2)
        rod(knee, fy - 4, fx, fy, "s" if knight else "b", 2)
        stamp(fx - 1, fy - 2, "sSk" if knight else "dbb", "bkK", "aaab")
    if knight:
        stamp(
            x - 4,
            y - 2,
            "kSSSwSSk",
            "SWwSsSss",
            "wSSSsSsk",
            "sSsSsssk",
            "ksssskkK",
            ".kskkkK",
            ".kdYYdk",
            ".kbbybk",
            "BnnkskkK",
            "Bnykkssk",
        )
        stamp(
            x - 4,
            y - 11,
            "..sSSs",
            ".sSwSSsk",
            "sSwSSssk",
            "sSSSsssk",
            "kkkssSSSk",
            "sSk#CC##k",
            "sSsksSSk",
            ".ksksksk",
            "..kkksk",
        )
        stamp(x - 9, y - 13, ".nBBCBBn", "BBnnnBCCBn", "n.....nnBB", ".........n")
        stamp(x - 5, y - 3, ".nBBBCB", "BnBBBnn")
        stamp(x - 6, y - 1, ".wSSs", "SSssk", "skkk")
    elif ranger:
        stamp(x - 7, y - 5, "W.W", ".sW", "byb", "ab", "ab", "ab", "ab", "ab")
        stamp(
            x - 4,
            y - 2,
            ".oooggtt",
            ".googgt",
            ".ggbYgt",
            ".gbYgt",
            ".bbgot",
            ".oggtt",
            ".gbYYb",
            ".tggggt",
            ".tgtggt",
        )
        stamp(
            x - 4,
            y - 11,
            "..ggg",
            "..oOoot",
            ".ooogggo",
            "gooottggot",
            "oggtKktot",
            "ggtK###k",
            "gtK#####",
            "gttK###",
            "tggtttt",
            "tgoogg",
        )
        stamp(x - 8, y - 13, "Ww", ".WWw", "..wStY")
        stamp(x - 5, y - 5, ".Hh", "Hhd", "hd", ".by", "hd", "dh", ".d")
        reach = (0, 1, 2, 3, 2, 1)[phase] if strike else 0
        bx = x + 7 + reach
        rod(x + 2, y, bx, y + 1, "g", 2)
        stamp(bx - 1, y + 1, "FF", "bf")
        rod(bx - 1, y - 6, bx - 1, y + 7, "S")
        stamp(
            bx - 1,
            y - 6,
            "y",
            "dy",
            ".dy",
            "..b",
            "..y",
            "..d",
            "..Y",
            "..Y",
            "..d",
            "..b",
            ".dc",
            ".y",
            "y",
            "y",
        )
        rod(x - 3, y, x + 1 - reach, y + 2, "b", 2)
        if strike and phase <= 3:
            rod(x - 2, y + 1, bx + 4, y + 1, "y")
    else:
        # Leather apron, shoulder straps, turned-down visor and brass pit lamp.
        stamp(
            x - 3,
            y - 3,
            ".BBBCB",
            "BCBBBCC",
            "BdBBBdB",
            "BbyyybB",
            "BdbbbdB",
            ".dcccd",
            ".dbbbd",
            "byYYybb",
            "dbbbdbb",
            "adbdbba",
        )
        stamp(
            x - 3,
            y - 10,
            ".yyYy",
            "yYyycc",
            "Yyyydcc",
            "yycydcc",
            "cbbdbbb",
            "bKK####",
            "bK#####",
            ".aabbbb",
            ".rhhhr",
        )
        stamp(x - 4, y - 7, "cyyyYYYYyc", "bbbbddbbbb")
        stamp(x + 1, y - 10, ".yy", "yWWy", "yWYY", ".cy")
    if not ranger:
        angle = (
            (8, -22, 0, 65, 95, 42)[phase]
            if strike
            else (25 if knight else 14) + sway * 3
        )
        dx, dy = sin(radians(angle)), -cos(radians(angle))
        hx = x + 5 + lean
        hy = y + 3

        def point(n, offset=0):
            return (round(hx + n * dx - offset * dy), round(hy + n * dy + offset * dx))

        rod(x + 2, y, hx, hy, "s" if knight else "B", 2)
        if knight:
            rod(*point(-2), *point(3), "b")
            rod(*point(3), *point(12), "S", 2)
            draw.line((*point(4, -1), *point(12, -1)), PAL["w"])
            rod(*point(3, -2), *point(3, 2), "y")
            stamp(
                x - 7,
                y,
                ".syyyys",
                "syCBBByk",
                "syBBYByk",
                "syBYYYyk",
                "syBBYnyk",
                "kyBnBnyk",
                ".kyBnys",
                "..kysk",
                "...k",
            )
        else:
            rod(*point(-3), *point(10), "c", 2)
            rod(*point(9, -4), *point(10), "S", 2)
            rod(*point(10), *point(9, 4), "s", 2)
            rod(*point(9, 4), *point(7, 5), "S")
            stamp(x - 5, y - 1, "BCB", "BBK", "Kkk", "kKs", "bbd", "bFF", ".fb")
        stamp(hx - 1, hy - 1, "SS" if knight else "FF", "bk")
    return image


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    for kind in ("archer", "miner", "sword"):
        sheet = Image.new("RGBA", (48 * 8, 48 * 3))
        for row, count in enumerate((6, 8, 6)):
            for n in range(count):
                sheet.paste(frame(kind, row, n), (n * 48, row * 48))
        sheet.save(OUT / (kind + ".png"))
