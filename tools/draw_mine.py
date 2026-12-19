"""Original 48 px mines for Kingdom. Run with Python and Pillow."""

from pathlib import Path

from PIL import Image, ImageColor


OUT = Path(__file__).resolve().parents[1] / "assets_custom/buildings"
PALETTE = {
    "#": "211a2c",
    "X": "130f20",
    "s": "303048",
    "b": "40536b",
    "m": "607d94",
    "l": "86a4b6",
    "i": "bfd6d8",
    "w": "fff8d8",
    "u": "4f2c32",
    "r": "773e2b",
    "a": "ad5930",
    "t": "dd8741",
    "h": "ffc779",
    "c": "b45520",
    "o": "f99115",
    "g": "ffce2c",
    "y": "fff47b",
    "v": "ef5a18",
}
COLORS = {k: ImageColor.getrgb("#" + v) + (255,) for k, v in PALETTE.items()}


def mine(ore):
    colors = COLORS.copy()
    # Ore ramps are shared by the seams, the cart and loose ore.
    if ore == "iron":
        ramp = ["504154", "807080", "b5a8b1", "f1dfcf", "fffaf5"]
    elif ore == "diamond":
        ramp = ["4030a0", "2362dd", "11cdfb", "88fcff", "f5ffff"]
    else:
        ramp = ["b45520", "f99115", "ffce2c", "fff47b", "fff8d8"]
    for key, color in zip("cogyw", ramp):
        colors[key] = ImageColor.getrgb("#" + color) + (255,)
    sprite = Image.new("RGBA", (48, 48))

    def stamp(x, y, *rows, outline=True):
        ink = {
            (x + i, y + j): colors[ch]
            for j, line in enumerate(rows)
            for i, ch in enumerate(line)
            if ch != "."
        }
        if outline:
            for i, j in ink:
                for p in ((i - 1, j), (i + 1, j), (i, j - 1), (i, j + 1)):
                    sprite.putpixel(p, COLORS["#"])
        for p, color in ink.items():
            sprite.putpixel(p, color)

    # Broken ground under the entrance, tapering into the approach.
    stamp(
        4,
        27,
        ".....bbbbbbbbbbbbbbbbbbbbbbbbbss",
        "...bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbss",
        "..bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbss",
        "..sssssssssssuuuuuuuuuuuuuuuuuuuuuuuss",
        ".sssssuuuurrrraaaaarrrraarrrruuuuuuuuss",
        "ssssssuuurraaataarrrraaaaaaaarrrruuuuss",
        "sssssuuuarraaaaaarruaaaaaaattaarrruusss",
        "ssssurrrrattaaarrrrraaaaaaaaaaarruuuuss",
        "...urraaraaaarrrratarrrrrraarrrruuuss",
        ".....rruuaarrraataaarrrrraaarrruuus",
        "...........uuurrrarrraaaaaaaarrruu",
        ".............uurraaaaaaaaarrruuu",
        "...............uurrraaarrruuuu",
    )

    # Three planes of slate, lit from upper left.
    stamp(
        8,
        4,
        "........iiiiill",
        "......iiilllllmml",
        ".....iilllllmmmmmbb",
        "....illllllmmmmmbbbb",
        "...illlmmmmmmlmmbbbbs",
        ".illlmmmmmllmmmbbbbsbs",
        "illlmmmbmllmmmbbbbsbbss",
        "llmmmmbmllmmmbbbbsbbbbss",
        "mmmmbbmmmmbbbbbbsbbbbsssss",
        "mmmbbmbbbbsbbbbbbbbssssssss",
        "bbbbbmbbbbsbbbbbbssssssssss",
        "sbbbbbssssbbbbssssssssssssss",
        "ssbbbssssssssssssssssssssssss",
    )
    stamp(
        25,
        9,
        ".....illll",
        "....iillllmm",
        "...illllmmmmm",
        "...lllmmmbbmbb",
        "..llllmmmbbbbbb",
        ".llmmmmmmbbbbbbs",
        "lmmmmmmbbbbsbbbss",
        "mmmmbbbbbbsbbbbss",
        "mbbbbsbbbbbbbbssss",
        "bbbbsbbbbbbbbsssss",
        "bbbsbbbbbbsssssssss",
        "ssbbbbbsssssssssuss",
        "sssssssssssssssssss",
    )
    stamp(
        3,
        13,
        ".....illllm",
        "....illllmmm",
        "...illmmmmmbb",
        "..illmmmbbbbb",
        ".ilmmmbbbbbss",
        ".lmmmbbbbsbss",
        "lmmmbsbbbbsss",
        "mmmbbbbbbssss",
        "mmbbbssssssss",
        "mbbbsssssssss",
        "bbsssssssssss",
        "bssssssssssss",
        "sssssssssssss",
    )
    stamp(
        31,
        19,
        "......illm",
        "....iilllmm",
        "...illlmmmmb",
        "..lllmmmmbbbb",
        ".lllmmmbbbbsb",
        "llmmmmbbbbsbss",
        "mmmbbbbbssssss",
        "mbbbbbsssssuss",
        "bbbsssssbbsss",
        "bssssssbbssus",
        "sssssssssssu",
        "sssssssssss",
    )

    # Exposed gold seams and jagged crystals break the cold stone.
    stamp(
        14,
        7,
        "........yg",
        ".....wyygo",
        ".g...ygocc",
        "..owyoc..o",
        "..gygo..c",
        ".ygoc",
        "ogc",
        outline=False,
    )
    stamp(33, 13, "...y", "..wgo", "..ygc", ".go.y", "og", "c", outline=False)
    stamp(34, 22, ".....wy", "....ygo", ".yyygoc", "yggooc.g", "occ..o", outline=False)

    # Tunnel recedes into darkness. Two heavy shored posts and diagonal braces.
    stamp(
        11,
        17,
        "ssssssssssssssssssss",
        "ssuuuuuuuuuuuuuuuuss",
        "ssuuuXXXXXXXXXuuuuss",
        "ssuuXXXXXXXXXXXXuuss",
        "ssuXXXXXXXXXXXXXXuss",
        "ssuXXXXXXXXXXXXXXuss",
        "ssuXXXXXXXXXXXXXXuss",
        "ssuXXXXXXXXXXXXXXuss",
        "ssuXXXXXXXXXXXXXXuss",
        "ssuuXXXXXXXXXXXXuuss",
        "ssuuuXXXXXXXXXXuuuss",
        "ssruuuXXXXXXXXuuurss",
        "ssrrruuuuuuuuuurruss",
        "ssrraaarrrrrraaarrss",
    )
    for x in (11, 27):
        stamp(
            x,
            18,
            "uaau",
            "raar",
            "ttar",
            "htar",
            "htar",
            "htau",
            "ttau",
            "taar",
            "htar",
            "htar",
            "htau",
            "ttau",
            "taar",
            "raar",
            "llll",
            "mbbs",
            "bbss",
        )
    stamp(14, 19, "...rrr", "..ttau", ".ttau", "ttau", "tau", "au")
    stamp(23, 19, "rrr", "utta", ".utta", "..utta", "...uta", "....ua")
    stamp(
        9,
        14,
        "..hhhhhhhhhhhhhhhhhhhhh",
        ".httatthhtttthhhhtttthtt",
        "htttttttttttttttttttttta",
        "taasaataaaarrttataasaaar",
        "aaarraarrraaaaaarrrraaru",
        "ruuurruurrrrrruuurrruuuu",
    )
    stamp(12, 17, "i", outline=False)
    stamp(28, 17, "i", outline=False)

    # Lantern, warm glass against the shaded mouth.
    saved = colors
    colors = COLORS
    stamp(
        5,
        18,
        "..l",
        "..b",
        "..l",
        ".lmm",
        "bbbbb",
        "royor",
        "vgwyv",
        "vgwyv",
        "rogor",
        "bbbbb",
        ".sss",
    )
    colors = saved
    stamp(2, 27, "..ill", ".ilmmmb", "lmmmbbb", "mmmbbbs", "bbbsss")
    stamp(38, 28, "..illm", ".ilmmmb", "lmmmbbb", "mmmbbbs", "bbbsss")

    # Sleepers and steel rails run diagonally toward the foreground.
    for x, y, span in ((17, 30, 10), (17, 33, 13), (18, 37, 16), (19, 42, 19)):
        stamp(x, y, "t" * span, "r" * span)
    for x, offset in ((19, 4), (25, 10)):
        for j in range(16):
            dx = j * offset // 15
            stamp(x + dx, 29 + j, ("m" if j < 4 else "i") + "b", outline=False)

    # Nuggets spilled beside the track.
    stamp(
        4,
        29,
        "......yy",
        ".....ywyg",
        "....yggocc.yy",
        "..wygoocrywygo",
        ".yggooygcoggocc",
        "ygoocywygrcoyyo",
        "occryggocywygc",
        "ccygoccoggoo",
        "..ccocccocc",
    )
    stamp(15, 38, "yg", "oc")

    # A full ore wagon, with a dark end face, iron rims, bolts and two wheels.
    stamp(
        24,
        33,
        "iiillllllllmmmbb",
        "lmmmbbbbbbbbbbss",
        ".ltataatttmrrrs",
        ".braaaaarrburas",
        "..mtttattmrrrs",
        "..lraaraaburus",
        "..bbbbbbbbsss",
    )
    for x in (26, 33):
        stamp(x, 39, ".lm.", "mibs", "bsbs", ".ss.")
    stamp(
        25,
        28,
        "......yy",
        ".....ywyg",
        "...yyyggocyg",
        ".ywyggyocyygo",
        "yggoyyygggoocc",
        "oocoggooooccc",
        outline=False,
    )
    if ore == "gold":
        # A gilded keystone and a second, wide vein over the tunnel.
        stamp(17, 13, "..hhh..", ".hygyh.", "hywwygh", "tyyggot", ".tggot.", "..tot..")
        stamp(26, 6, ".wy", "yggc", "gooc..yy", ".c..wygo", "...yggo", "...oc")
        stamp(10, 9, "..yy", ".yggoc", "ygoc", "oc")
    elif ore == "iron":
        # Paired brick flues and a riveted lintel with iron straps.
        for x, y in [(30, 2), (37, 6)]:
            stamp(
                x,
                y,
                "iillmm",
                "mbbbbs",
                ".raar.",
                ".auru.",
                ".rrar.",
                ".rrrr.",
                ".aurr.",
                ".rrra.",
                ".llmm.",
                ".mbbs.",
            )
        stamp(
            9,
            14,
            "i" + "l" * 22 + "i",
            "m" + "b" * 22 + "m",
            "bi" + "b" * 20 + "ib",
            "s" + "b" * 22 + "s",
            "s" * 24,
        )
        for x in (10, 27):
            stamp(x, 13, "illm", "lbbm", "mibm", "mbbm", "mibm", "mbbm", "bbbs")
        stamp(13, 6, "..yyy", ".yyggg", "ygggooc", "ggoooooc", "oocccccc")
        stamp(18, 12, ".wwwwy.", "ygggggo", "gggggoo", "ooooocc")
    else:
        # Tall faceted crystals grow above a pitched timber canopy.
        stamp(
            23,
            2,
            "..w",
            "..wy",
            ".ywyg",
            "yywygg",
            "yggwgg",
            "yggwgo",
            "yggoog",
            "yggooo",
            "oggooc",
            "oggooc",
            "cgoocc",
            "cooccc",
        )
        stamp(
            29,
            6,
            "....ww",
            "...wyg",
            "..wygg",
            ".wyggg",
            "yygggo",
            "ygggoo",
            "gggooc",
            "ogooc",
            "cooc",
        )
        stamp(
            10,
            4,
            "w",
            "wy",
            "wyg",
            "ywygg",
            ".ywgg",
            ".ywggo",
            "..yggg",
            "..ogggo",
            "...ogoc",
            "...cooc",
        )
        for i in range(12):
            for side in (-1, 1):
                stamp(20 + i * side, 10 + i // 2, "hhh", "tta", "aar", "rru")
        stamp(18, 11, ".wwwwy.", "ywyyggg", "yggggoo", ".gogoo.", "..ogo..", "...c...")
        stamp(
            4,
            27,
            "..w",
            "w.yg..wy",
            "yyyg.ygg",
            "gygoyggg",
            "ogoooggo",
            "cogoogo",
            "ccoooo",
        )
    for x, y in ((41, 17), (12, 30), (32, 28)):
        stamp(x - 1, y - 2, ".y.", ".w.", "ywy", ".w.", ".y.", outline=False)
    return sprite


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    for ore in ("gold", "iron", "diamond"):
        mine(ore).save(OUT / f"{ore}_mine.png")
