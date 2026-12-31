"""Original heroic fantasy sprites in the Dawn Knight's pixel-art style."""
from math import cos, sin

from draw_style_sample import Figure, PALETTE, knight

PALETTE.update({
    "silver": ("27374a", "567188", "a8c0cb", "e2edef"),
    "dawnsteel": ("394261", "7b88a6", "cbd9df", "f8f5e4"),
    "sungold": ("634338", "ad7743", "dfaf63", "ffe2a5"),
    "ivorySteel": ("655663", "ac9b94", "e5dbcb", "fff6dc"),
    "navycloth": ("1d2647", "334d79", "5573a7", "8cafcf"),
    "starcloth": ("302443", "513a69", "80659d", "c2a6c6"),
    "embercloth": ("452833", "883f3e", "ba6250", "ed9970"),
    "rubySteel": ("592f3e", "9a4952", "d07465", "ffae82"),
})

KNIGHT_KEYS = ("11", "12", "13", "14", "1x")
KNIGHT_FORMS = (
    ("silver", "navycloth", "sungold", "aeefff"),
    ("ivorySteel", "embercloth", "sungold", "ffcf87"),
    ("sungold", "ivorySteel", "dawnsteel", "fff4b8"),
    ("dawnsteel", "starcloth", "sungold", "dcdaff"),
    ("rubySteel", "embercloth", "sungold", "ffbd84"),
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
    """Reuse the approved armour and replace material shades for each evolution."""
    def __init__(self, width, height, motion, armour, cloth, trim, glow):
        super().__init__(width, height, motion)
        self.materials = {"heroSteel": armour, "royalBlue": cloth, "brass": trim}
        self.colors = {old: new for original, evolved in self.materials.items()
                       for old, new in zip(PALETTE[original], PALETTE[evolved])}
        self.colors.update({"c9f7ff": glow, "60748c": PALETTE[armour][1]})
        self.evolved_shade = True

    def shape(self, points, material, cut=2):
        key = self.materials.get(material, material) if self.evolved_shade else material
        super().shape(points, key, cut)

    def mark(self, color, *points):
        super().mark(self.colors.get(color, color) if self.evolved_shade else color, *points)

    def seam(self, color, start, end, width=1):
        super().seam(self.colors.get(color, color) if self.evolved_shade else color, start, end, width)


def knight_frame(width, height, key, pose):
    rank = KNIGHT_KEYS.index(key)
    steel, cloth, trim, light = KNIGHT_FORMS[rank]
    swing = pose.sway
    c = DawnFigure(width, height, (pose.head - (36.5 - pose.big*1.2)) * .92,
                   steel, cloth, trim, light)
    c.evolved_shade = False
    if rank == 2:
        for side in (-1, 1):
            x = 47 + side*19
            for j in range(3):
                y = 17+8*j
                c.shape([(x,45+j*4),(x+side*(17-j*3),y-swing),
                         (x+side*(16-j*3),y+18),(x,59+j*3)],"ivorySteel")
    if rank == 3:
        c.shape([(24,41),(17,23),(23,10),(36,3),(51,1),(67,7),(75,20),(71,35),
                 (68,30),(70,20),(63,10),(50,6),(36,8),(28,14),(23,24),(28,38)],"sungold",1)
    if rank == 4:
        for side in (-1,1):
            x = 47+side*15
            c.shape([(x,39),(x+side*13,17-swing),(x+side*27,30-swing),
                     (x+side*24,52),(x+side*17,45),(x+side*10,61),(x,65)],"embercloth")
            c.seam("f49a71",(x,45),(x+side*15,24-swing),1.4)
    c.evolved_shade = True
    walk = 4.6*cos(pose.phase) if pose.action == 1 else 0
    knight(c, walk, pose.action == 2, weapon=False)
    c.evolved_shade = False
    if rank == 0:
        c.shape([(31,17),(43,7),(55,7),(61,13),(51,13),(39,20)],"navycloth",1)
    elif rank == 1:
        c.shape([(29,20),(21,15),(24,10),(36,12),(40,6),(53,6),(61,12),
                 (67,10),(71,14),(65,20),(55,15),(43,15),(36,23)],"sungold",1)
        for a,b in [((24,61),(27,60)),((21,65),(27,65))]:
            lit(c,a,b,"ffe6a4")
    elif rank == 2:
        c.shape([(29,26),(22,15),(27,7),(34,16),(37,25),(31,30)],"ivorySteel",1)
        c.shape([(59,15),(68,6),(72,11),(68,22),(64,24)],"ivorySteel",1)
    elif rank == 3:
        diamond(c,49,18,trim,light,5)
    else:
        c.shape([(28,25),(21,18),(21,8),(33,15),(44,14),(59,13),(67,4),(71,16),
                 (65,24),(55,24),(42,20),(34,27)],"sungold",1)
        c.seam("ffd29a",(43,41),(57,37),1.8)
    angle = (-1.02,-1.55,-.52,.07,.65,-.22)[pose.step] if pose.action == 2 else -1.04
    sword(c,(69,61),angle,steel,trim,light,28 if rank>0 else 26)
    return c
