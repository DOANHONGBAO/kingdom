"""Original Kingdom item sprites using the cast palette. Requires Pillow and NumPy."""
import json
from pathlib import Path

from chibi import Canvas, INK

OUT = Path(__file__).resolve().parents[1] / "assets_custom" / "items"
FRAMES = {}


def sprite(name, painter, height=24):
    c = Canvas(24, height)
    painter(c)
    c.image().save(OUT / f"{name}.png")
    FRAMES[name] = 1


def gem(c, tone="sky"):
    c.put(c.poly((12, 2), (20, 7), (21, 15), (12, 22), (3, 16), (4, 7)), tone)
    c.flat(c.poly((12, 4), (18, 8), (12, 12), (6, 8)), "e2eefc")
    c.flat(c.poly((12, 13), (19, 10), (18, 16), (12, 20)), "35314f")
    c.dot("ffffff", (8, 8), (9, 7))


def heart(c, tone="red"):
    c.put(c.blob(7, 9, 5, 5) | c.blob(16, 9, 5, 5) |
          c.poly((2, 9), (4, 15), (12, 21), (19, 15), (21, 9)), tone)
    c.flat(c.box(5, 7, 8, 8), "ffffff")


def compass(c, points=4, tone="gold"):
    if points == 4:
        shape = c.poly((12, 2), (15, 8), (22, 12), (15, 15), (12, 22), (8, 15), (2, 12), (8, 8))
    else:
        shape = c.poly((12, 2), (15, 8), (22, 6), (18, 12), (22, 18), (15, 16), (12, 22),
                       (9, 16), (2, 18), (6, 12), (2, 6), (9, 8))
    c.put(shape, tone, depth=2, shine=2)
    c.flat(c.blob(11, 11, 3, 3, 1.2), "ffffff")


def bolt(c, tone="yellow"):
    c.put(c.poly((12, 2), (20, 2), (15, 9), (21, 9), (7, 22), (9, 14), (3, 14)), tone, shine=2)
    c.flat(c.line((11, 5), (7, 11), 1), "fff49a")


def magnet(c, tone="red"):
    c.put(c.blob(12, 12, 9, 9, 2.6) & ~c.box(8, 2, 16, 12) & ~c.blob(12, 12, 4, 4), tone)
    c.put(c.box(4, 4, 8, 8) | c.box(16, 4, 20, 8), "steel")
    c.dot("fffdf0", (5, 5), (17, 5))


def coffer(c, body, band):
    c.put(c.blob(12, 7, 10, 5, 3) | c.box(2, 7, 22, 12), body, shine=2)
    c.put(c.box(2, 11, 22, 17), body)
    c.put(c.box(4, 6, 6, 17) | c.box(18, 6, 20, 17), band, depth=1)
    c.put(c.box(9, 8, 15, 14), band, depth=1)
    c.flat(c.box(11, 10, 13, 12), INK)


def coin(c, stacked=False):
    if stacked:
        c.put(c.blob(15, 15, 7, 5), "bronze")
        c.put(c.blob(14, 12, 8, 5), "gold")
    c.put(c.blob(10 if stacked else 12, 10 if stacked else 12, 8, 8), "gold", shine=2)
    x, y = (10, 10) if stacked else (12, 12)
    c.put(c.blob(x, y, 4, 4), "yellow", line="b8641e", depth=1)
    c.flat(c.poly((x, y - 3), (x + 3, y), (x, y + 3), (x - 3, y)), "fff49a")


def fang(c):
    c.put(c.poly((3, 6), (8, 3), (16, 4), (20, 8), (18, 15), (12, 21), (5, 22),
                 (9, 15), (8, 10), (3, 9)), "bone", shine=2)
    c.put(c.blob(13, 6, 6, 3, 2.5), "red", depth=1)
    c.dot("ffee90", (11, 5), (12, 5))


def hourglass(c):
    c.put(c.poly((4, 5), (20, 5), (18, 9), (14, 12), (18, 15), (20, 20), (4, 20), (6, 15),
                 (10, 12), (6, 9)), "ice")
    c.put(c.poly((7, 7), (17, 7), (12, 12)), "sand", line=None, depth=1)
    c.put(c.poly((8, 17), (12, 14), (16, 17)), "sand", line=None, depth=1)
    c.put(c.box(3, 3, 21, 5) | c.box(3, 19, 21, 21), "bronze", depth=1)


def wing(c, tone="night"):
    c.put(c.poly((2, 9), (6, 4), (14, 3), (21, 5), (20, 9), (16, 9), (18, 12), (13, 13), (15, 16),
                 (10, 16), (10, 19), (6, 20), (3, 16)), tone, shine=2)
    c.put(c.line((5, 14), (16, 7), 1), tone, line=None, depth=1)
    c.dot("e6def2", (8, 8), (9, 7))


def chalice(c):
    c.put(c.box(10, 12, 14, 19) | c.blob(12, 20, 7, 2), "gold", depth=1)
    c.put(c.blob(7, 9, 5, 4) | c.blob(17, 9, 5, 4), "bronze")
    c.put(c.poly((4, 4), (20, 4), (18, 12), (15, 15), (9, 15), (6, 12)), "gold", shine=2)
    c.put(c.blob(12, 8, 2, 2, 1.3), "pink", depth=1)


def mirrors(c):
    for x, y, tone in ((15, 9, "violet"), (9, 14, "sky")):
        c.put(c.blob(x, y, 6, 8), "gold")
        c.put(c.blob(x, y, 4, 6), tone, line="5a6a96", depth=1)
        c.flat(c.line((x - 2, y + 1), (x + 1, y - 3), .9), "ffffff")


def sword(c, tone="steel"):
    c.put(c.poly((7, 15), (13, 19), (5, 22), (2, 19)), "leather", depth=1)
    c.put(c.poly((6, 14), (16, 4), (22, 2), (21, 9), (11, 19)), tone, shine=2)
    c.put(c.line((5, 13), (13, 20), 1.8), "gold", depth=1)


def shield(c, tone="steel", crest="yellow"):
    c.put(c.poly((3, 5), (12, 2), (21, 5), (20, 14), (17, 18), (12, 22), (6, 19), (3, 14)), tone, shine=2)
    c.put(c.poly((12, 7), (17, 11), (12, 17), (7, 11)), crest, depth=1)
    c.dot("ffffff", (11, 10))


def arrow(c, p, q, tone):
    x, y = q
    c.put(c.line(p, (x - 3, y + 3), 1.6), "wood", depth=1)
    c.put(c.poly((x - 7, y + 1), (x, y), (x - 1, y + 7)), tone, depth=1)


def volley(c):
    arrow(c, (3, 14), (14, 2), "sky")
    arrow(c, (4, 21), (20, 4), "ice")
    arrow(c, (11, 21), (22, 11), "gold")


def pulse(c, tone="sky"):
    c.put(c.blob(12, 12, 9, 8) & ~c.blob(12, 12, 5, 4), tone, shine=2)
    c.put(c.poly((12, 7), (16, 12), (12, 17), (8, 12)), "white", depth=1)
    c.dot("ffffff", (7, 6), (18, 13), (10, 17))


def wind(c, tone="teal"):
    c.put(c.curve((3, 8), (17, 1), (20, 8), 2, 1.5) |
          c.curve((4, 14), (13, 7), (22, 11), 2, 1.5) |
          c.curve((7, 19), (17, 13), (20, 18), 2, 1.5), tone)
    c.dot("ffffff", (8, 6), (8, 12), (11, 17))


def meteor(c):
    c.put(c.poly((5, 10), (11, 7), (12, 2), (15, 5), (21, 2), (19, 10), (22, 12),
                 (14, 17), (9, 20), (3, 17)), "flame", shine=2)
    c.put(c.poly((4, 11), (9, 8), (14, 11), (15, 15), (11, 20), (5, 19), (2, 15)), "stone")
    c.flat(c.poly((9, 10), (7, 13), (10, 14), (10, 17), (12, 14)), "ff9a2a")


def quake(c):
    c.put(c.poly((2, 19), (5, 11), (8, 12), (12, 3), (16, 11), (20, 10), (22, 19), (16, 21), (5, 21)), "stone")
    c.flat(c.poly((12, 9), (9, 15), (13, 15), (11, 20), (16, 14), (12, 13)), "ffd23c")


def flame(c):
    c.put(c.poly((12, 2), (16, 5), (17, 11), (20, 8), (21, 16), (17, 21), (8, 22), (3, 17),
                 (4, 12), (8, 7), (8, 12), (11, 8)), "orange", shine=2)
    c.put(c.poly((12, 11), (17, 16), (15, 20), (9, 20), (7, 17)), "yellow", line=None, depth=1)


def potion(c):
    c.put(c.blob(12, 14, 8, 7) | c.box(9, 5, 15, 10), "ice", shine=2)
    c.put(c.blob(12, 15, 6, 5, cut=19), "teal", line=None, depth=1)
    c.put(c.box(8, 3, 16, 6), "wood", depth=1)
    c.flat(c.box(11, 11, 13, 18) | c.box(8, 14, 16, 16), "fffdf0")


def smoke(c):
    c.put(c.blob(6, 14, 4, 4) | c.blob(12, 11, 6, 6) | c.blob(18, 14, 5, 5),
          "violet", shine=2)
    c.put(c.blob(12, 16, 7, 4), "night")
    c.flat(c.box(8, 14, 10, 15) | c.box(14, 14, 16, 15), "fff49a")


def bat(c):
    c.put(c.poly((2, 5), (8, 8), (9, 5), (12, 8), (15, 5), (16, 8), (22, 5), (21, 16), (17, 14),
                 (15, 19), (12, 16), (9, 19), (7, 14), (3, 16)), "violet", shine=2)
    c.flat(c.box(9, 10, 10, 11) | c.box(13, 10, 14, 11), "ffe3c0")


def rocket(c):
    c.put(c.poly((2, 21), (5, 13), (10, 12), (12, 17)), "flame")
    c.put(c.poly((5, 13), (13, 5), (21, 3), (20, 11), (12, 19), (7, 18)), "steel", shine=2)
    c.put(c.poly((13, 5), (21, 3), (20, 11)), "red", depth=1)
    c.put(c.blob(14, 10, 2, 2), "sky", depth=1)


def mine(c):
    c.put(c.blob(12, 14, 10, 6), "iron")
    c.put(c.blob(12, 11, 7, 5), "teal")
    c.put(c.blob(12, 8, 4, 3), "red", depth=1)
    c.flat(c.box(11, 6, 13, 7), "ffc4d6")
    c.flat(c.box(4, 14, 7, 15) | c.box(17, 14, 20, 15), "ffb830")


def chakram(c):
    c.put(c.blob(12, 12, 10, 10) & ~c.blob(12, 12, 5, 5), "violet", shine=2)
    c.put(c.poly((13, 2), (20, 3), (21, 10), (17, 9), (16, 6)), "steel")
    c.put(c.poly((11, 22), (4, 21), (3, 14), (7, 15), (8, 18)), "steel")
    c.put(c.blob(12, 12, 2, 2), "gold", depth=1)


def spear(c):
    c.put(c.line((3, 21), (17, 7), 2), "bronze", depth=1)
    c.put(c.line((10, 10), (15, 15), 1.4), "gold", depth=1)
    c.put(c.poly((12, 8), (21, 2), (22, 10), (17, 14), (16, 10)), "sky", shine=2)
    c.flat(c.poly((15, 8), (21, 3), (19, 8)), "ffffff")


def lantern(c):
    c.put(c.blob(12, 5, 5, 4) & ~c.blob(12, 5, 2, 2), "bronze")
    c.put(c.blob(12, 14, 8, 8, 3), "gold", shine=2)
    c.put(c.box(7, 9, 17, 17), "crimson", depth=1)
    c.flat(c.poly((12, 9), (15, 13), (14, 16), (10, 16), (9, 13)), "ffe25c")


def moonmark(c):
    c.put(c.blob(12, 12, 9, 10) & ~c.blob(16, 8, 6, 7), "violet", shine=2)
    c.put(c.poly((17, 4), (18, 8), (22, 9), (18, 10), (17, 14), (16, 10), (12, 9), (16, 8)), "gold", depth=1)


def drum(c):
    c.put(c.box(4, 8, 20, 17) | c.blob(12, 16, 8, 4), "red")
    c.put(c.blob(12, 7, 9, 4), "bone", shine=2)
    for x in (6, 11, 16):
        c.flat(c.line((x, 11), (x + 2, 17), .8), "ffb830")


def boot(c):
    c.put(c.poly((10, 3), (20, 4), (18, 13), (18, 18), (12, 20), (3, 20),
                 (2, 17), (6, 14), (10, 13)), "teal", shine=2)
    c.put(c.line((11, 9), (18, 11), 1), "gold", depth=1)


def bloodseal(c):
    c.put(c.poly((12, 2), (16, 7), (20, 13), (19, 18), (15, 21), (8, 21), (4, 18),
                 (3, 13), (8, 6)), "blood", shine=2)
    c.put(c.blob(11, 14, 4, 4, 1), "pink", depth=1)


def bag(c):
    c.put(c.blob(12, 13, 10, 8, 3) | c.box(8, 3, 16, 8), "leather")
    c.put(c.poly((3, 9), (21, 9), (18, 14), (6, 14)), "wood", shine=2)
    c.put(c.box(9, 12, 15, 17), "gold", depth=1)
    c.flat(c.box(11, 13, 13, 15), INK)


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    singles = {
        "chestroom": lambda c: coffer(c, "night", "steel"),
        "chestwood": lambda c: coffer(c, "wood", "iron"),
        "chestgold": lambda c: coffer(c, "bronze", "gold"),
    }
    for name, painter in singles.items():
        sprite(name, painter, 20)
    icons = {
        "dropheart": heart, "dropmagnet": magnet, "dropxp0": lambda c: gem(c, "green"),
        "dropxp1": gem, "dropxp2": lambda c: gem(c, "gold"),
        "coin": coin, "shard": lambda c: coin(c, True),
        "card6": pulse, "card7": compass, "card8": potion,
        "card9": fang, "card10": lambda c: heart(c, "stone"),
        "card11": hourglass, "card12": wing, "card13": chalice, "card14": mirrors,
        "card15": volley, "card16": wind, "card17": lambda c: sword(c, "sky"),
        "card18": quake, "card19": meteor, "card20": flame,
        "card25": smoke, "card26": lambda c: sword(c, "violet"),
        "card27": bolt, "card28": lambda c: magnet(c, "sky"), "card29": lambda c: heart(c, "blood"),
        "card30": bat, "card31": rocket, "card32": mine,
        "weapon1": chakram, "weapon2": spear, "weapon3": lantern,
        "weapon4": lambda c: compass(c, 6, "ice"),
        "boon0": lambda c: sword(c, "violet"), "boon1": drum, "boon2": heart, "boon3": boot, "boon4": bloodseal,
        "treepower": sword, "treevital": heart, "treemove": wind, "treedrill": volley,
        "treespell": lambda c: gem(c, "violet"), "treeheal": potion, "treearmor": shield,
        "treetempo": hourglass, "treedash": bolt, "treepurse": bag, "treegreed": lambda c: coin(c, True),
        "treerelic": chalice, "eclipseseal": moonmark, "bagicon": bag,
        "elementfire": flame, "elementice": lambda c: compass(c, 6, "ice"), "elementstorm": bolt,
    }
    for name, painter in icons.items():
        sprite(name, painter)
    (OUT / "frames.json").write_text(json.dumps(FRAMES, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    build()
