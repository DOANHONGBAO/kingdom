"""Draw the heralds, who drive the others into a red frenzy, and the shield bearers, one pair per stage.

Run without arguments to write assets_custom/cast, or with --preview FILE. Eight looping frames each.
herald<N>c is the pose while calling, guard<N>b the bearer after the shield broke. All shapes are original.
"""

import json
import sys

from PIL import Image

from draw_monsters import (FIRE, OUT, Step, axe, blade, club, hd_bull, hd_goblin, hd_hood, hd_jackal, hd_orc,
                           hd_skeleton, hd_tentacles, hd_troll, hd_visor, man, swing)
from grim import Canvas, cos, sin, strip


def called(c):
    return getattr(c, "cast", False)


def banner(c, s, cloth="red", pole="wood", mark="ffcf5a", finial="bone"):
    """The tall war flag on the back. Every herald carries one, so a player finds them in a crowd."""
    x, y = -9, -51
    c.put(c.limb([(-3, -12), (x, y)], 0.95), pole, 1.4)
    c.put(c.limb([(x - 8, y + 4), (x + 4, y + 2)], 0.8), pole, 1.2)
    wave = 1.3 * s.sin
    c.put(c.ragged(c.poly((x - 8, y + 4.6), (x + 4, y + 2.6), (x + 4.6 + wave * 0.4, y + 14), (x + 3 + wave, y + 23), (x - 9 + wave, y + 24), (x - 8.6 + wave * 0.4, y + 14)), 5, 6),
          cloth, 3, "cloth", bias=0.4)
    q = (x - 2 + wave * 0.5, y + 12)  # The eaten sun.
    c.tint(c.blob(*q, 3.8), mark, 0.95)
    c.tint(c.blob(q[0] + 1.5, q[1] - 0.9, 2.9), "2a0a18", 0.95)
    c.put(c.poly((x - 1.6, y + 1), (x - 0.3, y - 5), (x + 1.4, y + 1)), finial, 1)


def drum(c, s, h):
    """Slung before the belly, beaten by the hand that holds the bone."""
    c.put(c.blob(4, -11 - s.bob, 7.4, 6.4, 2.6), "red", 3, "rough")
    c.put(c.blob(4, -15 - s.bob, 7.2, 2.7), "pale", 1.6)
    for i in range(4):
        c.tint(c.limb([(-2 + 4 * i, -13 - s.bob), (0 + 4 * i, -7 - s.bob)], 0.5), "ffcf5a", 0.9)
    c.put(c.limb([(h[0] + 3, h[1] - 7), h], 1.1), "bone", 1)
    c.put(c.blob(h[0] + 3.4, h[1] - 8, 2.3), "bone", 1.4)


def bell(c, s, h):
    a = 0.22 * s.sin if not called(c) else 0.6 * s.sin
    top = (h[0] + 2, h[1] - 16)
    c.put(c.limb([(h[0] - 1.6, h[1] + 9), top], 0.95), "wood", 1.4)
    c.put(c.limb([top, (top[0] + 6, top[1] + 1)], 1), "iron", 1)
    x, y = top[0] + 6 + 5 * sin(a), top[1] + 3
    c.put(c.poly((x - 1.6, y), (x + 1.6, y), (x + 3 + 3 * a, y + 5), (x + 4.6 + 4 * a, y + 9), (x - 4.6 + 4 * a, y + 9), (x - 3 + 3 * a, y + 5)), "bronze", 2.4, "metal")
    c.dot("ffe88a", (x + 4 * a, y + 10))


def horn(c, s, h):
    """A war horn, at the hip or at the lips."""
    x, y = (h[0] - 1, h[1] + 1)
    c.put(c.limb([(x - 5, y + 1), (x + 4, y + 4), (x + 11, y - 6)], 1.1, 3.6), "oldbone", 2, "rough")
    c.put(c.blob(x + 11.4, y - 7, 3.8, 2.2, turn=0.7), "gold", 1.2, "metal")
    c.flat(c.blob(x + 11.8, y - 7.6, 2.4, 1.1, turn=0.7), "2a0a18")
    c.put(c.blob(x + 3.4, y + 1.8, 2.1), "gold", 1, "metal")


def sistrum(c, s, h):
    top = (h[0] + 2, h[1] - 12)
    c.put(c.limb([(h[0] - 1.4, h[1] + 8), top], 0.95), "gold", 1.2)
    c.put(c.blob(top[0], top[1] - 6, 5.4, 7) & ~c.blob(top[0], top[1] - 6, 3.4, 5), "gold", 1.4, "metal")
    for i in range(3):
        y = top[1] - 9 + 3 * i
        c.put(c.limb([(top[0] - 6 + s.sin, y), (top[0] + 6 + s.sin, y)], 0.55), "bronze", 1)
    c.glow(top[0], top[1] - 6, "ff8a3a", 6, 0.25)


def totem(c, s, h):
    x, y = h[0] + 1, h[1] - 17
    c.put(c.limb([(h[0] - 1.4, h[1] + 10), (x, y)], 1.05), "deadwood", 1.4)
    for side in (-1, 1):
        c.put(c.limb([(x, y + 1), (x + side * 8, y - 1), (x + side * 7, y - 9)], 1.2, 0.5), "bone", 1.2)
    c.put(c.blob(x, y - 1, 3.6, 4), "bone", 2, "rough")
    c.dot("140a18", (x - 1, y - 1), (x + 2, y - 1), (x - 1, y - 2), (x + 2, y - 2))
    c.glow(x, y - 7, "ff4a3a", 5, 0.4)
    c.fire(x, y - 4, 2.4, 8, s.p, FIRE)


def censer(c, s, h):
    a = 0.5 * s.sin if called(c) else 0.25 * s.sin
    x, y = h[0] + 13 * sin(a) + 1, h[1] + 13 * cos(a) - (6 if not called(c) else 0)
    c.put(c.limb([h, (x, y - 3)], 0.5), "gold", 1)
    c.put(c.blob(x, y, 4, 3.6), "gold", 2, "metal")
    c.flat(c.box(x - 3, y - 0.4, x + 3, y + 0.8), "c02a3c")
    c.fire(x, y - 3, 2.6, 9, s.p, ("5a0f2c", "c8283c", "ff7a4a", "ffe0a0"))


# ---- shields, twice as tall as those of the plain foes, held out to the front (right)
def wall(c, x, y, w, h, tone, trim, tex="rough"):
    body = c.poly((x - w, y - h), (x + w * 0.4, y - h - 2.4), (x + w, y - h + 1), (x + w, y + h - 3), (x + w * 0.1, y + h + 1.4), (x - w, y + h - 2))
    c.put(body, trim, 2, "metal")
    c.put(body & c.blob(x, y, w - 1.7, h - 0.8, 6), tone, 3, tex, line=False)
    return body


def door(c, s, x, y):  # A gate torn off its hinges.
    wall(c, x, y, 7, 15, "wood", "iron")
    for i in (-3, 1.4):
        c.tint(c.box(x + i, y - 13, x + i + 0.9, y + 12), "20121a", 0.7)
    for j in (-8, 6):
        c.put(c.box(x - 6.6, y + j, x + 6.8, y + j + 2), "iron", 1, "metal")
    c.put(c.limb([(x - 2, y - 2), (x + 5, y + 3)], 0.8) | c.limb([(x + 5, y - 3), (x - 2, y + 4)], 0.8), "red", 1)


def grave(c, s, x, y):
    m = c.box(x - 7, y - 9, x + 7, y + 14) | c.blob(x, y - 9, 7, 7)
    c.put(m, "stone", 3, "rough")
    c.tint(c.box(x - 0.8, y - 11, x + 1, y + 1) | c.box(x - 4, y - 7.4, x + 4.2, y - 5.6), "1e1a2a", 0.85)
    for i in range(3):
        c.tint(c.box(x - 4 + i, y + 4 + 2.6 * i, x + 4, y + 4.9 + 2.6 * i), "2c2636", 0.7)
    c.tint(c.blob(x - 5, y + 12, 5, 3) | c.blob(x + 6, y - 3, 2, 4), "4c6636", 0.75)


def furnace(c, s, x, y):
    wall(c, x, y, 7.4, 15, "iron", "black", "metal")
    c.flat(c.blob(x, y - 2, 4.2, 5.4, 2.6), "2a0818")
    c.fire(x, y + 2.4, 5, 13, s.p, FIRE)
    for i in (-3, 0, 3):
        c.put(c.box(x + i - 0.5, y - 7, x + i + 0.5, y + 3.4), "black", 1)
    for j in (-12, 9):
        c.dot("d08a5a", (x - 5, y + j), (x + 4, y + j))


def scarab(c, s, x, y):
    wall(c, x, y, 7.4, 15, "teal", "gold", "metal")
    c.put(c.blob(x, y + 1.6, 4.2, 6), "gold", 2.6, "metal")
    c.tint(c.limb([(x, y - 3), (x, y + 7)], 0.5), "4a2320", 0.9)
    c.put(c.blob(x, y - 5.4, 2.6, 2), "gold", 1.4, "metal")
    for side in (-1, 1):
        c.put(c.limb([(x + side * 2, y - 5), (x + side * 6, y - 8), (x + side * 3, y - 11)], 0.9, 0.5), "gold", 1)
    c.flat(c.blob(x, y - 10.4, 2), "d8363c")


def icewall(c, s, x, y):
    c.put(c.poly((x - 8, y + 13), (x - 8.6, y - 6), (x - 4, y - 16), (x - 0.6, y - 9), (x + 3, y - 20), (x + 7, y - 8), (x + 8, y + 12), (x + 1, y + 15)), "ice", 3, bias=0.2)
    c.tint(c.limb([(x - 4, y - 12), (x - 5, y + 9)], 0.9), "f4ffff", 0.8)
    c.tint(c.limb([(x + 3, y - 15), (x + 2, y - 2), (x + 5, y + 9)], 0.7), "f4ffff", 0.8)
    c.tint(c.limb([(x - 1, y - 7), (x - 1, y + 13)], 0.6), "1d3a74", 0.7)


def eclipse(c, s, x, y):
    wall(c, x, y, 7.8, 16, "black", "purple", "metal")
    c.glow(x, y - 2, "e05aff", 9, 0.3)
    c.flat(c.blob(x, y - 2, 5.4), "ffb0f0")
    c.flat(c.blob(x + 0.8, y - 2.6, 4.6), "160a20")
    for a in range(8):
        q = (x + 7.4 * sin(a * 0.785), y - 2 - 7.4 * cos(a * 0.785))
        c.dot("d79aff", q)


def bearer(shield, weapon, *body, **more):
    def drawn(c, s):
        man(c, s, *body, weapon=weapon, **more)
        if not getattr(c, "broken", False):
            shield(c, s, 12 + 0.6 * s.sin, -15.5 - 0.5 * s.bob)
    return drawn


def herald(gear, *body, cloth="red", mark="ffcf5a", **more):
    def drawn(c, s):
        banner(c, s, cloth, mark=mark)
        man(c, s, *body, weapon=gear, **more)
    return drawn


ESCORTS = {
    "herald1": herald(drum, hd_goblin("bone"), "goblin", "rust", "leather", cloak="brownfur"),
    "guard1": bearer(door, lambda c, s, h: club(c, h, swing(s, 26), 16, "wood", "iron", 2.2), hd_orc(True, "goblin", "ffb02a", True), "goblin", "hide", "leather", b=2.6, plate="iron"),
    "herald2": herald(bell, hd_hood("wine", "ff8a5a", "bone", 2), "bone", "wine", "oldbone", cloak="wine", tabard="black"),
    "guard2": bearer(grave, lambda c, s, h: blade(c, h, swing(s, 26), 17, "rust", 2, "iron"), hd_skeleton("helm", "a8f56a"), "bone", "iron", "oldbone", b=2, plate="iron", cloak="moss"),
    "herald3": herald(horn, hd_orc(True, "demon", "ffd23c", True), "demon", "wine", "black", b=0.8, plate="bronze", tabard="red", mark="ffe27a"),
    "guard3": bearer(furnace, lambda c, s, h: axe(c, h, swing(s, 26), 16, "steel", 0.7), hd_visor("iron", "ff8a2a", "red"), "iron", "iron", "black", b=2.8, tex="metal", plate="black", tabard="wine"),
    "herald4": herald(sistrum, hd_jackal("black", "gold", "ff3c3c"), "black", "sand", "black", cloak="wine", tabard="gold"),
    "guard4": bearer(scarab, lambda c, s, h: axe(c, h, swing(s, 26), 16, "bronze", 0.7), hd_bull("hide", "ffb02a"), "hide", "bronze", "hide", b=2.8, tex="fur", plate="gold", tabard="teal"),
    "herald5": herald(totem, hd_troll("fur", "pale", "ff5a3c"), "fur", "brownfur", "fur", b=0.6, tex="fur", cloak="whitefur"),
    "guard5": bearer(icewall, lambda c, s, h: club(c, h, swing(s, 26), 16, "frost", "ice", 2.4), hd_skeleton("helm", "9be4ff", "pale"), "bluescale", "steel", "frost", b=3, plate="frost", cloak="indigo"),
    "herald6": herald(censer, hd_tentacles("wine", "ffd23c"), "purple", "black", "black", cloak="purple", tabard="red", mark="ff9ad0"),
    "guard6": bearer(eclipse, lambda c, s, h: blade(c, h, swing(s, 26), 18, "steel", 2.2, "gold"), hd_visor("black", "ff7ad8", "wine"), "black", "black", "black", b=2.8, tex="metal", plate="purple", cloak="wine"),
}


def frames(key, pose=False):
    out = []
    for n in range(8):
        c = Canvas()
        c.cast = pose and key.startswith("herald")
        c.broken = pose and key.startswith("guard")
        ESCORTS[key](c, Step(n))
        out.append(c)
    return out


def book():
    out = {}
    for key in ESCORTS:
        out[key] = strip(frames(key))
        out[key + ("c" if key.startswith("herald") else "b")] = strip(frames(key, True))
    return out


def preview(file, zoom=4):
    cell = (76, 66)
    page = Image.new("RGBA", (6 * cell[0], 4 * cell[1]), "#5d7a4c")
    for i, key in enumerate(ESCORTS):
        for pose in (False, True):
            c = frames(key, pose)[1]
            layer = Image.new("RGBA", page.size)
            layer.paste(c.image(), (i // 2 * cell[0] + cell[0] // 2 - c.mid, (i % 2 * 2 + pose + 1) * cell[1] - 5 - c.ground))
            page.alpha_composite(layer)
    page.resize((page.width * zoom, page.height * zoom), 0).save(file)


if __name__ == "__main__":
    if "--preview" in sys.argv:
        preview(sys.argv[sys.argv.index("--preview") + 1])
    else:
        sheets = book()
        for key, im in sheets.items():
            im.save(OUT / f"{key}.png", optimize=True)
        index = json.loads((OUT / "frames.json").read_text())
        (OUT / "frames.json").write_text(json.dumps({**index, **{k: 8 for k in sheets}}, indent=1) + "\n")
