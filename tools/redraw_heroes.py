"""Original heroic fantasy sprites in the Dawn Knight's pixel-art style."""
from math import cos, sin

from draw_style_sample import Figure, PALETTE

PALETTE.update({
    "silver": ("27374a", "567188", "a8c0cb", "e2edef"),
    "dawnsteel": ("394261", "7b88a6", "cbd9df", "f8f5e4"),
    "sungold": ("634338", "ad7743", "dfaf63", "ffe2a5"),
    "ivorySteel": ("655663", "ac9b94", "e5dbcb", "fff6dc"),
    "navycloth": ("1d2647", "334d79", "5573a7", "8cafcf"),
    "starcloth": ("302443", "513a69", "80659d", "c2a6c6"),
    "azure": ("101d56", "18449c", "2875dd", "68ceff"),
    "plume": ("580e31", "aa1536", "ee2d40", "ff7954"),
    "moon": ("35405e", "788bab", "c7ddf4", "ffffff"),
    "sun": ("884126", "e69124", "ffcf48", "fff8aa"),
    "embercloth": ("452833", "883f3e", "ba6250", "ed9970"),
    "rubySteel": ("592f3e", "9a4952", "d07465", "ffae82"),
})

KNIGHT_KEYS = ("11", "12", "13", "14", "1x", "1", "1e")
KNIGHT_FORMS = (
    ("silver", "navycloth", "sungold", "aeefff"),
    ("ivorySteel", "embercloth", "sungold", "ffcf87"),
    ("sungold", "ivorySteel", "dawnsteel", "fff4b8"),
    ("dawnsteel", "starcloth", "sungold", "dcdaff"),
    ("rubySteel", "embercloth", "sungold", "ffbd84"),
    ("moon", "azure", "sun", "53f5ff"),
    ("sun", "plume", "moon", "fff199"),
)


def lit(c, a, b, color, width=1.25):
    c.seam("121a2b", a, b, width + 1.35)
    c.seam(color, a, b, width)


def diamond(c, x, y, tone, glow, size=4):
    c.shape([(x, y-size), (x+size, y), (x, y+size), (x-size, y)], tone, 1)
    c.mark(glow, (x, y-size+1), (x+size-1, y), (x, y+size-1), (x-1, y))


def sword(c, hand, direction, metal, trim, light, length):
    x, y = hand
    ux, uy = cos(direction), sin(direction)
    def at(distance, side=0):
        return x + distance*ux - side*uy, y + distance*uy + side*ux
    c.shape([at(3,-3), at(length-6,-3.5), at(length,0), at(length-6,3.5),
             at(3,3)], metal, 1)
    c.seam(light, at(5,-1), at(length-3,-.6), 1)
    c.shape([at(2,-6), at(5,-6), at(7,0), at(5,6), at(2,6), at(3,0)], trim, 1)
    c.seam("4d3340", at(-5), at(2), 2)



class DawnFigure(Figure):
    # Local pixel coordinates relative to the helmet pivot.
    def point(self, x, y):
        return self.x + x, self.y + y


def knight_frame(width, height, key, pose):
    steel, cloth, trim, light = KNIGHT_FORMS[KNIGHT_KEYS.index(key)]
    c = DawnFigure(width, height)
    i, phase = pose.step, pose.phase
    run, hit = pose.action == 1, pose.action == 2
    surge = (-2, -3, 1, 2, 2, 1)[i] if hit else int(run)
    bob = (0, -1, 0, 2, 2, 1)[i] if hit else -round(abs(sin(phase))*2) if run else int(i in (2, 3))
    c.x, c.y = 34 + surge, 22 + bob
    shape, mark, line = c.shape, c.mark, c.seam
    dark, mid, bright, white = PALETTE[steel]
    gold = PALETTE[trim][2]
    ink = "0a1024"
    wave = round(2*sin(phase+.4))
    drag = 7 if run else 4 if hit else 0
    tail = -22-drag
    # Cloth trails the stride while the planted foot stays at ground level.
    shape([(-5,7),(-14,8),(tail,13+wave-drag),(tail+3,16+wave-drag),
           (tail-2,26+wave-drag),(-14,23-wave),(-7,26),(-1,13)], cloth)
    mark(PALETTE[cloth][2],(-5,9),(-14,10),(tail+1,15+wave-drag),(-15,12),(-10,14))
    line(gold,(tail,24+wave-drag),(-15,21-wave),.55)
    for side in (1,-1):
        step = round(8*cos(phase)) if run else 3 if hit and i in (2,3,4) else 0
        x = side*(5+step)-surge
        y = 30-bob-round(max(0,side*sin(phase))*7 if run else 0)
        line(ink,(side*4,18),(x,y-2),3.7)
        line(mid,(side*4,18),(x,y-2),2.5)
        shape([(x-3,y-5),(x+2,y-5),(x+3,y-2),(x+5,y),(x-3,y)],steel,1)
        line(bright,(x-2,y-3),(x+1,y-3),.6)
    shape([(-8,10),(5,7),(9,19),(12,23),(3,25),(1,20),(-2,25),(-11,23)],cloth)
    shape([(-9,8),(6,8),(8,14),(3,17),(-7,16)],steel,1)
    line(ink,(-6,18),(7,17),1.7)
    diamond(c,3,17,trim,white,2)
    # The higher forms keep their individual crests, wings and halo.
    if key in ("13","1e","1x"):
        for d in (-1,1):
            for k in range(3):
                a = 16-k*2
                shape([(d*6,9),(d*a,-8+6*k+wave),(d*(a-1),1+6*k),(d*7,15)],
                      "embercloth" if key=="1x" else "moon",1)
    if key=="14":
        for r,col in ((15,gold),(14,white)):
            for t in range(16):
                a,b=t*.2,(t+1)*.2
                line(col,(r*cos(a),-r*sin(a)),(r*cos(b),-r*sin(b)),.55)
    plume = "plume" if key in ("1","11","14") else "moon" if key!="1x" else "sun"
    tip = -23-drag
    shape([(0,-9),(-3,-15),(-10,-18),(-17,-17),(-13,-15),(tip,-11+wave),
           (-17,-10),(tip+1,-4+wave),(-15,-5),(-20,0+wave),(-10,-3),(-6,-9)],plume,1)
    mark(PALETTE[plume][2],(-2,-12),(-9,-16),(-14,-17),(-10,-14),(tip+4,-9+wave),(-10,-11))
    line(PALETTE[plume][2],(-8,-10),(-17,-6+wave),.85)
    shape([(-5,-9),(-4,-12),(1,-12),(3,-9)],trim,1)
    shape([(-11,-3),(-8,-8),(-3,-10),(4,-10),(9,-7),(12,-2),(10,6),
           (6,10),(-3,9),(-9,5)],steel)
    mark(bright,(-8,-5),(-3,-9),(3,-9),(8,-6),(10,-3),(0,0),(-5,-2))
    mark(white,(-6,-6),(-3,-8),(0,-8),(-2,-5),(-5,-4))
    line(white,(3,-8),(7,-4),.75)
    shape([(-4,-2),(2,-1),(11,-4),(12,1),(9,8),(5,10),(-3,6)],steel,1)
    mark(ink,(-4,-1),(4,1),(12,-2),(11,2),(4,5),(-3,2))
    line(light,(0,1),(5,3),.8)
    line(light,(7,2),(10,0),.7)
    for x in (0,3,6):
        line(ink,(x,4+(x>0)),(x,6+(x>0)),.55)
    diamond(c,-6,-1,trim,white,2)
    if key in ("12","1x","11"):
        for d in (-1,1):
            shape([(d*6,-4),(d*11,-13),(d*12,-6),(d*8,-1)],trim,1)
    # Kite shield and four-point dawn star.
    sx = -9 - (3 if hit else round(2*cos(phase)) if run else 0)
    sy = 16 + (1 if run and wave>0 else 0)
    shape([(sx-7,sy-6),(sx,sy-9),(sx+7,sy-6),(sx+6,sy+3),(sx,sy+10),(sx-6,sy+4)],trim,1)
    mark(PALETTE[cloth][1],(sx-5,sy-5),(sx,sy-7),(sx+5,sy-5),(sx+4,sy+3),(sx,sy+7),(sx-5,sy+2))
    mark(gold,(sx,sy-6),(sx+1,sy-1),(sx+5,sy),(sx+1,sy+1),(sx,sy+6),
         (sx-1,sy+1),(sx-5,sy),(sx-1,sy-1))
    line("fffddd",(sx,sy-2),(sx,sy+1),.65)
    greatsword(c, pose, steel, trim, light)
    return c


def greatsword(c, pose, steel, trim, light):
    # Lift, wind-up, cut, impact, follow-through and recovery.
    i, phase = pose.step, pose.phase
    if pose.action == 2:
        x,y,a = [(14,14,-1.48),(14,15,-1.74),(12,13,-.91),
                 (0,15,.14),(5,14,.62),(9,15,-.71)][i]
        if i in (2,3,4):
            for k,col in enumerate(("2481e7",light,"ffffff")):
                c.flat(c.curve(c.point(15,-19),c.point(36-k*2,1),
                               c.point(24-k*2,8 if i==2 else 25),.5,2.6-k),col)
    elif pose.action == 1:
        x,y,a = 11,15,-.92+.14*cos(phase)
    else:
        x,y,a = 13,15,-1.24+.05*sin(phase)
    def at(u,v=0):
        return x+u*cos(a)-v*sin(a), y+u*sin(a)+v*cos(a)
    c.seam("0a1024",(6,11),(x,y),3.6)
    c.seam(PALETTE[steel][1],(6,11),(x,y),2.5)
    c.seam("171127",at(-6),at(4),1.6)
    c.shape([at(3,-2),at(7,-3),at(28,-2),at(33),at(28,2),at(7,3),at(3,2)],"moon",1)
    c.mark("ffffff",at(6,-2),at(28,-2),at(32),at(7))
    c.seam(light,at(6),at(29),.94)
    c.shape([at(5,-6),at(3,-5),at(2,0),at(3,5),at(5,6),at(5,2),at(7,0),at(5,-2)],trim,1)
    diamond(c,*at(4),trim,light,2)
    diamond(c,*at(-6),trim,"ffffff",1.5)
    c.shape([(x-3,y-2),(x+1,y-2),(x+2,y+1),(x-1,y+3),(x-3,y+2)],steel,1)
