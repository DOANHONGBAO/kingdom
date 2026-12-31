"""Lays out the skill tree, an eclipse with six arms, and writes it into data/arena.json.

python tools/draw_tree.py            writes "nodes" and "links" of the "tree" section
python tools/draw_tree.py look.png   also draws the layout (needs Pillow)

A node is [x, y, what, size]: size 0 small, 1 medium, 2 large. What is a place in "stats", or -1..-6
for one of the six skills of the hero (HeroTrees.cpp). A link is [a, b, bend]: bend is how far the
middle of the arc lies from the straight line, in pixels. Node -1 is the portrait.
Saves keep the number of a node, so raise "layout" in data/arena.json whenever the order changes:
the game then hands the steps back instead of reading them wrong.
"""
import json
import math
import re
import sys
from pathlib import Path

POWER, VITAL, SPEED, DRILL, SPELL, MEND, ARMOR, TEMPO, DASH, PURSE, GREED, RELIC = range(12)
CX, CY, RX, RY = 470, 362, 452, 350
SMALL, MEDIUM, LARGE = range(3)
nodes, links = [], []


def at(angle, r):
    a = math.radians(angle)
    return CX + RX * r * math.cos(a), CY + RY * r * math.sin(a)


def add(p, what, size=SMALL):
    nodes.append((round(p[0]), round(p[1]), what, size))
    return len(nodes) - 1


def link(a, b, bend=0):
    links.append((a, b, round(bend)))


def around(c, r, angle):
    a = math.radians(angle)
    return c[0] + r * math.cos(a), c[1] + r * math.sin(a)


def bend_about(a, b, c):
    """Bend that makes the link a-b follow a circle around c."""
    (ax, ay), (bx, by) = nodes[a][:2], nodes[b][:2]
    r = math.hypot(ax - c[0], ay - c[1])
    half = math.hypot(bx - ax, by - ay) / 2
    sag = r - math.sqrt(max(0, r * r - half * half))
    mx, my = (ax + bx) / 2 - c[0], (ay + by) / 2 - c[1]
    # Positive bends to the left of a->b on the screen.
    left = (by - ay) * mx - (bx - ax) * my
    return sag if left > 0 else -sag


def chain(start, points, what, bend=0, last=None):
    prev = start
    for i, p in enumerate(points):
        end = last is not None and i == len(points) - 1
        n = add(p, last if end else what[i % len(what)], MEDIUM if end else SMALL)
        link(prev, n, bend)
        prev = n
    return prev


def spiral(c, r0, r1, a0, turn, count):
    return [around(c, r0 + (r1 - r0) * i / (count - 1), a0 + turn * i / (count - 1)) for i in range(count)]


# Angle, large node, its ring, medium node on the way, end of the arm.
ARMS = [
    (0, TEMPO, [TEMPO, TEMPO, SPEED], TEMPO, TEMPO),
    (60, SPELL, [SPELL, SPELL, RELIC], SPELL, SPELL),
    (120, ARMOR, [VITAL, ARMOR, VITAL], VITAL, MEND),
    (180, DRILL, [DRILL, DRILL, ARMOR], DRILL, DRILL),
    (240, POWER, [POWER, POWER, TEMPO], POWER, POWER),
    (300, -6, [-2, -3, -2], -1, -4),
]
inner, rings = [], []
for angle, large, ring, medium, end in ARMS:
    wide = angle % 180 == 0
    first = add(at(angle, .2), ring[0])
    link(-1, first)
    gate = add(at(angle, .345), medium, MEDIUM)
    link(first, gate)
    inner.append(gate)
    hub = at(angle, .62 if wide else .645)
    out = math.degrees(math.atan2(hub[1] - CY, hub[0] - CX))
    orbit = [add(around(hub, 46, out + 180 + 60 * i), ring[i % 3]) for i in range(6)]
    link(gate, orbit[0])
    for i in range(6):
        link(orbit[i], orbit[(i + 1) % 6], bend_about(orbit[i], orbit[(i + 1) % 6], hub))
    core = add(hub, large, LARGE)
    link(orbit[1], core)
    link(orbit[5], core)
    rings.append(orbit)
    if wide:  # Two horns, up and down.
        for s in (-1, 1):
            c = around(hub, 100, out + s * 56)
            pts = spiral(c, 42, 16, out + 180 + s * 50 + s * 30, s * 300, 6)
            chain(orbit[3], pts, ring, 4 * s, last=end if s < 0 else (SPEED if angle == 0 else ARMOR))
    else:
        s = 1 if angle in (60, 240) else -1
        c = around(hub, 108, out + s * -14)
        pts = spiral(c, 50, 15, out + 180 + s * 40, s * 330, 7)
        chain(orbit[3], pts, ring, 5 * s, last=end)

# The first loop joins the six medium nodes around the portrait.
SIDE = [DASH, MEND, PURSE, GREED, RELIC, SPEED]
FILL = [(SPEED, SPELL), (SPELL, VITAL), (VITAL, DRILL), (DRILL, POWER), (POWER, -5), (-3, TEMPO)]
for k in range(6):
    a, b = inner[k], inner[(k + 1) % 6]
    lo, hi = ARMS[k][0], ARMS[k][0] + 60
    p = add(at(lo + 20, .345), FILL[k][0])
    q = add(at(lo + 40, .345), FILL[k][1])
    for m, n in ((a, p), (p, q), (q, b)):
        link(m, n, bend_about(m, n, (CX, CY)))
    # Between two arms: a small loop with a medium node, and one more beyond it.
    side = SIDE[k]
    fill = {MEND: VITAL}.get(side, side)
    mid = at(lo + 30, .60 if k in (1, 4) else .66)
    out = math.degrees(math.atan2(mid[1] - CY, mid[0] - CX))
    tri = [add(around(mid, 18, out + 180 + 90 * i), fill) for i in range(4)]
    for i in range(4):
        link(tri[i], tri[(i + 1) % 4], bend_about(tri[i], tri[(i + 1) % 4], mid))
    for start, end, what, bend in ((rings[k][4], tri[1], fill, 5), (rings[(k + 1) % 6][2], tri[3], fill, -5),
                                   (q if k % 2 else p, tri[0], FILL[k][k % 2], 0)):
        (ax, ay), (bx, by) = nodes[start][:2], nodes[end][:2]
        off = 9 * (bend > 0) - 9 * (bend < 0)
        d = math.dist((ax, ay), (bx, by))
        half = add(((ax + bx) / 2 + (by - ay) / d * off, (ay + by) / 2 - (bx - ax) / d * off), what)
        link(start, half, bend / 2)
        link(half, end, bend / 2)
    top = add(around(mid, 62, out), side, MEDIUM)
    link(tri[2], top)

text = Path("data/arena.json").read_text(encoding="utf-8")
rows = lambda name, items, n: f'"{name}": [\n' + ",\n".join(
    "      " + ", ".join(json.dumps(list(i)) for i in items[k:k + n]) for k in range(0, len(items), n)) + "\n    ]"
for name, items in (("nodes", nodes), ("links", links)):
    text, found = re.subn(rf'"{name}": \[\n(?:      \[.*\n)*    \]', lambda _: rows(name, items, 8), text, count=1)
    assert found, name
Path("data/arena.json").write_text(text, encoding="utf-8", newline="\n")
near = min(math.dist(a[:2], b[:2]) for i, a in enumerate(nodes) for b in nodes[:i])
print(len(nodes), "nodes,", len(links), "links, closest pair", round(near, 1),
      "px, x", min(n[0] for n in nodes), max(n[0] for n in nodes), "y", min(n[1] for n in nodes), max(n[1] for n in nodes))

if len(sys.argv) > 1:
    from PIL import Image, ImageDraw
    image = Image.new("RGB", (1280, 720), "#100f1f")
    pen = ImageDraw.Draw(image)
    for a, b, bend in links:
        p = (CX, CY) if a < 0 else nodes[a][:2]
        q = nodes[b][:2]
        dx, dy = q[0] - p[0], q[1] - p[1]
        d = math.hypot(dx, dy) or 1
        ctl = (p[0] + dx / 2 + dy / d * 2 * bend, p[1] + dy / 2 - dx / d * 2 * bend)
        pts = [tuple((1 - t) ** 2 * p[i] + 2 * t * (1 - t) * ctl[i] + t * t * q[i] for i in (0, 1)) for t in [j / 10 for j in range(11)]]
        pen.line(pts, fill="#7a6a50", width=2)
    hue = ["#ff6a5a", "#ff9ab0", "#8fe08a", "#e0c070", "#6fb8ff", "#ff5a80", "#b0b8d0", "#ffd060", "#70e0d0", "#ffcc40", "#d0a030", "#c080ff"]
    for x, y, what, size in nodes:
        r = (5, 11, 20)[size]
        pen.ellipse((x - r, y - r, x + r, y + r), fill=hue[what] if what >= 0 else "#ffffff")
    pen.ellipse((CX - 30, CY - 30, CX + 30, CY + 30), fill="#ffcc67")
    image.save(sys.argv[1])
