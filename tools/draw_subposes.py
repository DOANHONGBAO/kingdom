"""Act out the six sub-bosses with the drawings of draw_subbosses.py and draw_warband.py.

Each has its own way to walk, wind up, strike, charge, tire and roar, in the rows of lordkit.py.
python tools/draw_subposes.py [KEY...]             writes assets_custom/bosses/KEYw0.png
python tools/draw_subposes.py --preview FILE KEY   a board of one of them
"""

from functools import partial
from pathlib import Path
import sys

from PIL import Image

from draw_monsters import Step
from draw_subbosses import SUBS
from draw_warband import CHIEFS
from grim import Canvas
from lordkit import BLOW, CALL, MOVE, REST, RUSH, Lord, Pose, pi, sheet, sin, swing

# lean, stretch and offset of the whole body, then what each drawing reads.
BODY = dict(lean=0.0, wide=1.0, tall=1.0, dx=0.0, dy=0.0, hot=0.0)
FISTS = Pose(**BODY, fists=(0.0, 0.0), reach=(0.0, 0.0))
LEGS = Pose(**BODY, stab=(0.0, 0.0), sink=0.0, scuttle=1.0, spell=0.0)
MAN = Pose(**BODY, hand=(0.0, 0.0), far=(0.0, 0.0), cut=0.6, wing=0.0)


def golem(c):
    """Slow and heavy: every step lands, every fist is a falling wall."""
    if c.row == MOVE:
        return FISTS.but(lean=0.05 * c.sin, dx=2.5 * c.sin, dy=-1.5 * abs(c.cos), fists=(3 * max(0, c.sin), 3 * max(0, -c.sin)), reach=(5 * c.cos, -5 * c.cos))
    if c.row == BLOW:
        return swing(FISTS, FISTS.but(lean=-0.17, dx=-7.0, tall=1.05, fists=(20.0, 24.0), reach=(12.0, -7.0), hot=1.0),
                     FISTS.but(lean=0.24, dx=12.0, wide=1.05, tall=0.92, fists=(3.0, 5.0), reach=(46.0, 17.0), hot=1.0), c.i)
    if c.row == CALL:  # Beats the ground with both hands until its runes burn.
        return swing(FISTS, FISTS.but(wide=1.05, tall=0.9, fists=(7.0, 7.0), reach=(11.0, -11.0), hot=1.0),
                     FISTS.but(tall=1.07, dy=-5.0, fists=(15.0, 15.0), reach=(-17.0, 17.0), hot=1.0), c.i)
    if c.row == RUSH:
        low = FISTS.but(lean=-0.1, tall=0.88, wide=1.05, fists=(3.0, 3.0), reach=(6.0, -8.0), hot=1.0)
        run = FISTS.but(lean=0.3, dx=9.0, fists=(8 + 5 * c.sin, 8 - 5 * c.sin), reach=(32 + 9 * c.sin, 12 - 9 * c.sin), hot=1.0, dy=-3 * abs(c.sin))
        return FISTS.to(low, (0.5, 0.9, 1.0)[c.i]) if c.i < 3 else run
    if c.tired:
        return FISTS.but(lean=0.2, dx=5.0, tall=0.84 + 0.02 * c.sin, wide=1.04, fists=(1.0, 3.0), reach=(12.0, 9.0))
    return FISTS.but(lean=-0.1, tall=1.05, dx=2.0 * (c.i % 2), fists=(19.0, 19.0), reach=(-13.0, 13.0), hot=1.0)


def tree(c):
    """Rooted: only the trunk bends, and it whips back."""
    if c.row == MOVE:
        return FISTS.but(lean=0.06 * c.sin, tall=1 + 0.015 * c.cos, fists=(3 * c.cos, -3 * c.cos), reach=(4 * c.sin, 4 * c.sin))
    if c.row == BLOW:
        return swing(FISTS, FISTS.but(lean=-0.3, tall=1.05, fists=(9.0, 24.0), reach=(-7.0, -10.0), hot=1.0),
                     FISTS.but(lean=0.36, tall=0.93, fists=(3.0, 1.0), reach=(29.0, 23.0), hot=1.0), c.i)
    if c.row == CALL:
        return swing(FISTS, FISTS.but(tall=0.88, wide=1.07, fists=(-6.0, -6.0), reach=(9.0, -9.0), hot=1.0),
                     FISTS.but(tall=1.12, wide=0.97, fists=(20.0, 20.0), reach=(-9.0, 9.0), hot=1.0), c.i)
    if c.row == RUSH:
        return FISTS.but(lean=0.2 * c.sin, fists=(8.0, 8.0), hot=1.0)
    if c.tired:
        return FISTS.but(lean=0.17 + 0.02 * c.sin, tall=0.82, wide=1.05, fists=(-5.0, -1.0), reach=(5.0, 6.0))
    return FISTS.but(tall=1.1, lean=0.05 * (1 if c.i % 2 else -1), fists=(22.0, 22.0), reach=(-13.0, 13.0), hot=1.0)


def jelly(c):
    """No bones to hold it: it gathers, throws itself up and splashes."""
    if c.row == MOVE:
        return FISTS.but(wide=1 + 0.09 * c.sin, tall=1 - 0.1 * c.sin, lean=0.05 * c.cos, dy=-3.0 * max(0, -c.sin), fists=(4 * c.sin, -4 * c.sin))
    if c.row == BLOW:
        return swing(FISTS, FISTS.but(wide=0.78, tall=1.32, lean=-0.1, dy=-3.0, fists=(15.0, 15.0), hot=1.0),
                     FISTS.but(wide=1.42, tall=0.56, fists=(-3.0, -3.0), hot=1.0), c.i)
    if c.row == CALL:
        return swing(FISTS, FISTS.but(wide=1.16, tall=0.8, fists=(2.0, 2.0), hot=1.0),
                     FISTS.but(wide=0.88, tall=1.2, fists=(17.0, 17.0), hot=1.0), c.i)
    if c.row == RUSH:
        low = FISTS.but(wide=0.86, tall=1.08, lean=-0.24, dx=-7.0, hot=1.0)
        run = FISTS.but(wide=1.26 + 0.06 * c.sin, tall=0.78 - 0.05 * c.sin, lean=0.16, dx=6.0, fists=(6.0, 9.0), hot=1.0)
        return FISTS.to(low, (0.5, 0.9, 1.0)[c.i]) if c.i < 3 else run
    if c.tired:
        return FISTS.but(wide=1.27 + 0.02 * c.sin, tall=0.6 - 0.02 * c.sin, fists=(-5.0, -5.0))
    k = 1 if c.i % 2 else -1
    return FISTS.but(wide=1 + 0.07 * k, tall=1.16 - 0.07 * k, fists=(17.0, 17.0), hot=1.0)


def spider(c):
    """Never still. She rears up on her hind legs and stabs with the rest."""
    if c.row == MOVE:
        return LEGS.but(dx=1.6 * c.sin, dy=-1.2 * abs(c.cos), scuttle=1.9)
    if c.row == BLOW:
        return swing(LEGS, LEGS.but(lean=-0.3, dx=-8.0, dy=-4.0, stab=(-3.0, -38.0), sink=-5.0, hot=1.0),
                     LEGS.but(lean=0.2, dx=13.0, stab=(23.0, 7.0), sink=2.0, hot=1.0), c.i)
    if c.row == CALL:
        return swing(LEGS, LEGS.but(sink=7.0, wide=1.05, spell=0.4, hot=0.4), LEGS.but(sink=-7.0, dy=-2.0, spell=1.0, hot=1.0), c.i)
    if c.row == RUSH:
        low = LEGS.but(sink=9.0, dx=-7.0, lean=-0.06, wide=1.06, hot=1.0)
        run = LEGS.but(sink=6.0, dx=8.0, lean=0.13, scuttle=3.0, stab=(11.0, -5.0), hot=1.0)
        return LEGS.to(low, (0.5, 0.9, 1.0)[c.i]) if c.i < 3 else run
    if c.tired:
        return LEGS.but(sink=12 + c.sin, wide=1.09, lean=0.05, scuttle=0.3)
    return LEGS.but(lean=-0.17, sink=-6.0, dx=2.0 * (c.i % 2), stab=(9.0, -30.0), spell=1.0, hot=1.0)


def warlord(c):
    """A swordsman: a still guard, one clean cut, a dash with the blade behind him."""
    guard = MAN.but(cut=0.75)
    if c.row == MOVE:
        return guard.but(dx=1.2 * c.sin, cut=0.75 + 0.08 * c.sin, hand=(0.0, -1.5 + c.cos))
    if c.row == BLOW:
        return swing(guard, guard.but(lean=-0.17, dx=-5.0, hand=(-7.0, -27.0), far=(7.0, -7.0), cut=-1.0, hot=0.7),
                     guard.but(lean=0.24, dx=12.0, wide=1.04, tall=0.94, hand=(8.0, 1.0), far=(-6.0, -7.0), cut=1.62, hot=1.0), c.i)
    if c.row == CALL:  # Holds the blade level before his eyes, then points.
        return swing(guard, guard.but(tall=0.96, hand=(-1.0, -13.0), far=(6.0, -9.0), cut=0.02, hot=1.0),
                     guard.but(lean=0.12, dx=5.0, hand=(9.0, -9.0), far=(-5.0, -4.0), cut=1.45, hot=1.0), c.i)
    if c.row == RUSH:
        low = guard.but(lean=0.17, dx=-8.0, tall=0.84, wide=1.05, hand=(-15.0, 0.0), far=(5.0, 0.0), cut=-1.75, hot=0.6)
        run = guard.but(lean=0.42, dx=8.0, dy=-2 * abs(c.sin), tall=0.93, hand=(-13.0, -3.0 + c.sin), far=(9.0, -5.0), cut=-1.6, hot=1.0)
        return guard.to(low, (0.5, 0.9, 1.0)[c.i]) if c.i < 3 else run
    if c.tired:
        return guard.but(lean=0.2, tall=0.82 + 0.015 * c.sin, hand=(3.0, -8.0), far=(5.0, 2.0), cut=3.05)
    return guard.but(lean=-0.13, tall=1.04, dx=2.0 * (c.i % 2), hand=(5.0, -17.0), far=(-8.0, -13.0), cut=0.5, hot=1.0)


def raven(c):
    """Rides the air: wings beat, fold for the stoop and drag when it is spent."""
    air = MAN.but(cut=0.35, dy=-9.0)
    if c.row == MOVE:
        return air.but(dy=-10 + 4.5 * c.sin, wing=0.42 * c.cos, lean=0.04 * c.cos, cut=0.35 + 0.07 * c.sin)
    if c.row == BLOW:
        return swing(air, air.but(dy=-20.0, dx=-7.0, lean=-0.24, wing=0.62, hand=(-6.0, -17.0), far=(4.0, -5.0), cut=-0.9, hot=0.8),
                     air.but(dy=-7.0, dx=13.0, lean=0.34, wing=-0.75, hand=(9.0, -4.0), far=(-6.0, -6.0), cut=1.4, hot=1.0), c.i)
    if c.row == CALL:
        return swing(air, air.but(dy=-15.0, wing=0.6, hand=(3.0, -19.0), far=(-6.0, -12.0), cut=0.0, hot=1.0),
                     air.but(dy=-8.0, dx=4.0, lean=0.14, wing=-0.35, hand=(9.0, -11.0), far=(-7.0, -7.0), cut=1.1, hot=1.0), c.i)
    if c.row == RUSH:
        low = air.but(dy=-13.0, dx=-9.0, lean=-0.18, wing=0.7, hand=(-3.0, -7.0), cut=0.2, hot=0.8)
        run = air.but(dy=-9.0, dx=10.0, lean=0.85, wing=-0.6 + 0.12 * c.sin, hand=(5.0, -8.0), far=(-4.0, 0.0), cut=0.55, hot=1.0)
        return air.to(low, (0.5, 0.9, 1.0)[c.i]) if c.i < 3 else run
    if c.tired:
        return air.but(dy=0.0, lean=0.2, tall=0.84 + 0.015 * c.sin, wing=-0.95, hand=(3.0, -4.0), cut=0.0)
    return air.but(dy=-15.0 - (c.i % 2) * 2.0, lean=-0.12, wing=0.68 - 0.12 * (c.i % 2), hand=(6.0, -18.0), far=(-9.0, -15.0), cut=0.5, hot=1.0)


ACTORS = {"boss6": (*SUBS["boss6"], golem), "boss7": (*SUBS["boss7"], tree), "boss8": (*SUBS["boss8"], jelly), "boss9": (*SUBS["boss9"], spider),
          "redsamurai": (*CHIEFS["redsamurai"], warlord), "redtengu": (*CHIEFS["redtengu"], raven), "bluetengu": (*CHIEFS["bluetengu"], raven)}


def perform(key, c):
    draw, scale, pose = ACTORS[key]
    q = c.act = pose(c)
    c.cast = q.hot > 0.5
    c.elite = False
    c.dot = lambda *a, **k: Canvas.dot(c, *a, **k)  # One logical pixel, as in the sheets these drawings were made for.
    if hasattr(q, "spell"):
        q.spell = q.spell > 0.5
    s = Step(c.i % 4 * 2 if c.row == REST else c.i)
    if c.winding or c.striking:  # Feet stay planted.
        s = Step(0)
        s.flap = s.sin = 0.15 * sin(pi * c.i)
        s.cos = 0.4
    with c.around(0, 0, scale, q.lean, wide=q.wide, tall=q.tall, dx=q.dx * scale, dy=q.dy * scale):
        draw(c, s)


if __name__ == "__main__":
    from multiprocessing import Pool
    if "--preview" in sys.argv:
        at = sys.argv.index("--preview")
        file, key = sys.argv[at + 1], sys.argv[at + 2]
        shots = []
        for row, i in ((MOVE, 0), (MOVE, 2), (BLOW, 4), (BLOW, 5), (CALL, 4), (CALL, 5), (RUSH, 2), (RUSH, 4), (REST, 1), (REST, 5)):
            c = Lord(row, i, 0)
            perform(key, c)
            shots.append(c.image().crop((40, 60, 312, 250)))
        page = Image.new("RGBA", (272 * 5, 380), "#4a5040")
        for k, shot in enumerate(shots):
            page.alpha_composite(shot, (k % 5 * 272, k // 5 * 190))
        page.save(file)
    else:
        out = Path(__file__).resolve().parents[1] / "assets_custom/bosses"
        with Pool() as pool:
            for key in sys.argv[1:] or ACTORS:
                page, _ = sheet(partial(perform, key), 0, pool)
                page.save(out / f"{key}w0.png", optimize=True)
                print(key, page.size)
