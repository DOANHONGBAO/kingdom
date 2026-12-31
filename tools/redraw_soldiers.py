"""Draw the three soldiers and their evolved versions in the Dawn Knight's style, eight looping frames each.

Run without arguments to write assets_custom/cast.
"""
from math import cos, pi, sin
from pathlib import Path

from PIL import Image

from chibi import Canvas
from redraw_adventurers import DawnFigure, diamond, rod

OUT = Path(__file__).resolve().parents[1] / "assets_custom/cast"
W, H, X, F = 96, 84, 46, 72  # Cell, middle and the ground line.


class Step:
    def __init__(self, n):
        p = 2 * pi * n / 8
        self.sin, self.cos, self.flap = sin(p), cos(p), sin(2 * p)


def frames(draw):
    out = []
    for n in range(8):
        c = Canvas(W, H)
        draw(c, Step(n))
        out.append(c)
    return out


def trooper(kind, gold):
    def draw(canvas, s):
        c = DawnFigure(W, H)
        c.x, c.y = X, F-15-round(abs(s.sin))
        tone = {3:"fern", 4:"copper", 5:"azure"}[kind]
        metal = "sun" if gold else "moon"
        glow = "fff884" if gold else {3:"adff62",4:"36ffe4",5:"70eaff"}[kind]
        wave = round(s.cos*2)
        shape, line, mark = c.shape, c.seam, c.mark
        shape([(-4,3),(-9,5),(-14,10+wave),(-11,10),(-13,13),(-3,11)],tone,1)
        for side in (-1,1):
            x = side*(3+round(3*s.sin))
            y = F-c.y-round(max(0,side*s.flap)*3)
            rod(c,(side*2,9),(x,y-1),"39293c",1.5)
            line("936348",(x-1,y-1),(x+2,y-1),1)
        shape([(-5,3),(4,3),(6,10),(0,12),(-6,11)],tone,1)
        diamond(c,0,8,metal,glow,2)
        if kind==3:
            for i in range(2):
                rod(c,(-6,6),(-11+i*2,-2-i),"ffcc65",.6)
            shape([(-7,4),(-9,-6),(-4,-8),(4,-6),(8,-2),(6,4),(1,6)],tone,1)
            shape([(-5,-5),(-11,-8+wave),(-12,-10+wave),(-6,-10)],"sun" if gold else "plume",1)
            y=5+round(s.sin)
            line("fff5aa",(9,y-9),(7,y),.6)
            line("fff5aa",(7,y),(9,y+9),.6)
            shape([(8,y-9),(13,y-5),(14,y),(12,y+5),(8,y+9),(11,y)],"sun" if gold else "copper",1)
            line(glow,(5,y),(15,y),.65)
            diamond(c,6,y,metal,glow,2)
        elif kind==4:
            shape([(-8,3),(-7,-4),(-3,-6),(4,-6),(7,-2),(9,0),(6,4)],tone,1)
            for x in (-2,4):
                diamond(c,x,-3,metal,glow,2)
            y=7+round(s.sin)
            shape([(1,y-2),(11,y-4),(13,y+2),(3,y+4)],"jade",1)
            for x in (4,11):
                shape([(x-1,y-3),(x+1,y-4),(x+2,y+2),(x,y+3)],metal,1)
            line(glow,(13,y-2),(13,y+1),.9)
        else:
            shape([(-8,2),(-6,-5),(-1,-7),(5,-5),(8,0),(5,5),(-4,5)],metal,1)
            shape([(0,-6),(-4,-8),(-12,-6+wave),(-8,-9),(-2,-10),(1,-8)],"plume",1)
            shape([(-11,6),(-7,3),(-2,5),(-3,11),(-7,14),(-11,10)],metal,1)
            mark("2556b1",(-10,6),(-7,5),(-4,6),(-7,12))
            line(glow,(-7,6),(-7,10),.6)
            shape([(7,7),(13,-5),(16,-8),(16,-3),(10,8)],"moon",1)
            line(glow,(10,5),(15,-5),.6)
            rod(c,(6,4),(12,8),"ffba31",.8)
        mark("0a1024",(-3,0),(7,0),(5,4),(0,4))
        for x in (0,4):
            line(glow,(x,1),(x,2),.75)
        if gold:
            diamond(c,-5,0,"sun","ffffff",2)
        canvas.px[:] = c.px
    return draw


def soldier_sheet(key):
    # Keep the existing centre and foot anchors for HUD icons and arena shadows.
    w,h = {3:(34,31),4:(32,26),5:(38,29)}[int(key[-1])]
    sheet = Image.new("RGBA",(8*w,h))
    box = (X-w//2,F+2-h,X+w//2,F+2)
    for i,c in enumerate(frames(SOLDIERS[key])):
        im = c.image()
        x,y,r,b = im.getbbox()
        assert x>=box[0] and y>=box[1] and r<=box[2] and b<=box[3], (key,i,im.getbbox(),box)
        sheet.paste(im.crop(box),(i*w,0))
    return sheet


SOLDIERS = {f"{name}{k}": trooper(k, name == "evo") for name in ("ally", "evo") for k in (3, 4, 5)}


if __name__ == "__main__":
    for key in SOLDIERS:
        soldier_sheet(key).save(OUT / f"{key}.png", optimize=True)
