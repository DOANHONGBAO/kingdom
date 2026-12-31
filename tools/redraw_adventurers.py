"""The six adventurers beside the Dawn Knight, with two outfits apiece."""
from math import cos, sin

from draw_style_sample import Figure, PALETTE
from redraw_heroes import diamond, lit, sword

PALETTE.update({
    "pine": ("203e3b", "376858", "63977a", "9dc99c"),
    "leaf": ("284c48", "509674", "8dba80", "c6df9a"),
    "firecloth": ("542a3c", "904150", "c2665d", "efac81"),
    "orchid": ("373657", "555381", "8885ac", "c7badc"),
    "scarlet": ("452540", "7a3e54", "b46676", "eda4a1"),
    "engine": ("373145", "786047", "bc925c", "f0c982"),
    "leatherGreen": ("243432", "485a46", "867d52", "b6a66f"),
    "linen": ("46394f", "837089", "c7adac", "f3dbc8"),
})

ADVENTURER_KEYS = tuple(n+suffix for n in "023456" for suffix in ("","e"))
OUTFITS = {
    "0": ("pine","leatherGreen","sungold","d2e9a0"),
    "0e": ("leaf","silver","sungold","e2ffe0"),
    "2": ("firecloth","embercloth","sungold","ffd180"),
    "2e": ("ivorySteel","firecloth","sungold","ffbd6a"),
    "3": ("orchid","silver","dawnsteel","d9e6ff"),
    "3e": ("starcloth","ivorySteel","sungold","f5d9ff"),
    "4": ("navycloth","silver","sungold","b7f8ff"),
    "4e": ("sungold","dawnsteel","ivorySteel","e2fdff"),
    "5": ("scarlet","linen","sungold","ffb5bf"),
    "5e": ("scarlet","ivorySteel","sungold","fff1dc"),
    "6": ("engine","silver","sungold","95f0ec"),
    "6e": ("sungold","ivorySteel","dawnsteel","acfff0"),
}


def archer(c, k, armed, sw, cloth, plate, trim, light):
    c.shape([(19,31),(25,18),(37,12),(53,15),(64,24),(61,35),(66,45),(53,49),
             (43,45),(30,51),(23,48)],cloth)
    c.mark("21323a",(28,28),(42,21),(55,25),(62,36),(55,42),(45,43),(36,40))
    c.mark("a38472",(44,27),(56,29),(60,35),(53,42),(45,40),(39,35))
    lit(c,(49,32),(56,32),light)
    c.seam("d6ad65",(30,47),(52,68),1.3)
    for offset in (0, 4, 8):
        c.seam("ae7f62",(15+offset,46-offset),(26+offset,63-offset),1.3)
        c.seam("d4bf7c",(14+offset,47-offset),(18+offset,44-offset),1.1)
    if k:
        c.shape([(24,24),(16,17),(19,13),(28,16),(31,8),(37,7),(36,18),(31,24)],trim)
    y = 50 - 3*armed
    c.shape([(64,y-26),(75,y-23),(83,y-14),(87,y),(83,y+13),(76,y+23),
             (64,y+29),(72,y+19),(77,y+10),(79,y),(77,y-11),(72,y-20)],trim,1)
    anchor = 66-10*armed
    c.seam("dbd5b3",(65,y-25),(anchor,y),.9)
    c.seam("dbd5b3",(anchor,y),(65,y+27),.9)
    if armed:
        lit(c,(anchor,y),(92,y+1),light)
        c.mark(light,(87,y-2),(95,y+1),(87,y+4))
    diamond(c,73,y+1,plate,light,4)


def mage(c, k, armed, sw, cloth, plate, trim, light):
    c.shape([(26,46),(48,40),(61,46),(64,63),(69,82),(52,89),(30,86),
             (22,88),(25,72),(20,61)],cloth)
    c.seam("e2aa76",(39,54),(34,80),1.3)
    c.shape([(31,25),(46,20),(59,28),(60,41),(53,48),(42,47),(33,40)],"linen")
    lit(c,(47,37),(54,37),light,1.15)
    c.shape([(18,29),(24,23),(33,21),(34,14),(43,6),(55,3),(62,9),
             (51,12),(56,21),(72,25),(75,30),(62,34),(41,32),(24,34)],cloth)
    c.seam("f0b976",(29,27),(61,28),1.65)
    diamond(c,49,24,trim,light,4)
    y = 23 - 5*armed
    c.seam("25202e",(73,82),(79,y+7),4)
    c.seam("b28b5f",(73,81),(79,y+5),2)
    c.shape([(72,y+11),(71,y+1),(75,y-5),(77,y-12),(83,y-7),(88,y-3),
             (89,y+7),(84,y+12)],"firecloth")
    c.mark(light,(76,y+8),(76,y),(80,y-5),(85,y+3),(83,y+8))
    if k:
        c.shape([(23,47),(33,40),(40,47),(34,59),(25,60),(19,54)],trim)
        c.seam("ffe3b4",(39,56),(57,52),1.6)


def assassin(c, k, armed, sw, cloth, plate, trim, light):
    c.shape([(27,39),(16,37-sw),(5,29-sw),(9,41-sw),(21,51-sw),(34,49)],"scarlet")
    c.shape([(23,31),(24,20),(37,9),(51,12),(65,23),(62,39),(66,46),
             (55,50),(38,47),(30,43)],cloth)
    c.shape([(32,28),(48,22),(62,26),(64,35),(58,47),(49,49),(39,44),(32,36)],plate,1)
    c.mark("212136",(38,30),(61,28),(61,32),(46,35),(39,34))
    lit(c,(47,31),(56,30),light,1)
    if k:
        c.shape([(30,28),(24,19),(24,9),(36,16),(40,10),(51,11),(56,16),
                 (62,9),(64,17),(60,26),(44,26)],trim,1)
        diamond(c,48,21,trim,light,3)
    sword(c,(69,55),-.65+armed*.65,plate,trim,light,21)
    sword(c,(28,64),2.5-armed*.8,plate,trim,light,18)


def hammer(c, k, armed, sw, cloth, plate, trim, light):
    c.shape([(20,43),(34,37),(41,53),(31,64),(20,60),(14,52)],plate)
    c.shape([(53,42),(65,36),(78,43),(77,56),(64,67),(54,60)],plate)
    c.shape([(28,27),(29,17),(39,12),(55,13),(65,23),(64,40),(53,49),(36,44)],plate)
    c.shape([(30,25),(19,19),(14,7),(23,10),(30,17),(39,17),(55,18),
             (65,13),(73,7),(71,18),(64,26)],trim)
    c.mark("232939",(34,30),(52,27),(65,30),(61,35),(41,36))
    c.mark("a88772",(40,36),(59,36),(56,44),(50,46),(42,42))
    lit(c,(45,32),(60,31),light)
    diamond(c,48,20,trim,light,3 if not k else 5)
    y = 34 + 10*armed
    c.seam("29242e",(62,70),(79,y),4.5)
    c.seam("b28562",(62,70),(79,y),2)
    c.shape([(68,y-12),(89,y-10),(95,y-3),(91,y+7),(69,y+8),(64,y)],plate)
    c.seam("807a70",(73,y-6),(88,y-5),1.1)
    lit(c,(74,y+4),(88,y+2),light,1.5)


def count(c, k, armed, sw, cloth, plate, trim, light):
    c.shape([(31,43),(18,31),(20,48),(14,60),(9-sw,80),(30,87),(49,80),
             (71,84),(64,49),(55,43)],cloth)
    c.mark("b76c77",(21,43),(30,52),(29,73),(20,80),(17,77))
    c.shape([(28,27),(32,16),(43,10),(58,16),(66,25),(62,40),(51,48),(39,45),(30,37)],"linen")
    c.shape([(26,30),(26,18),(36,9),(53,9),(64,16),(67,23),
             (55,20),(46,27),(40,36),(30,37)],"ivorySteel" if k else "starcloth")
    c.mark("c7adac",(43,30),(55,24),(63,29),(60,41),(51,46),(44,42))
    lit(c,(51,32),(60,31),light)
    c.shape([(29,49),(22,41),(21,33),(33,41),(44,44),(53,43),(66,36),
             (65,45),(58,53),(45,60),(33,56)],cloth)
    diamond(c,46,48,trim,light,4)
    y=19+22*armed
    c.seam("292034",(63,75),(80,y+13),4)
    c.seam("b5816a",(64,73),(80,y+12),2)
    c.shape([(75,y+14),(68,y+8),(72,y-1),(82,y-5),(93,y-2),(98,y+7),
             (98,y+17),(93,y+23),(94,y+13),(89,y+6),(81,y+4),(80,y+14)],plate)
    c.seam("ff9baf",(79,y-2),(91,y+1),1.4)
    c.seam("f7c6c3",(91,y+1),(97,y+10),1.3)


def engineer(c, k, armed, sw, cloth, plate, trim, light):
    c.shape([(18,39),(29,35),(43,43),(40,69),(23,74),(13,65),(13,52)],plate)
    c.seam("aa8e5f",(19,39),(17,63),2)
    c.seam(light,(24,44),(19,61),1.3)
    c.shape([(24,27),(27,16),(38,12),(51,11),(65,17),(70,29),(63,36),(57,47),
             (39,48),(29,42)],cloth)
    c.shape([(33,28),(44,22),(60,22),(66,26),(64,35),(54,40),(39,36)],plate,1)
    lit(c,(44,29),(60,28),light,2.8)
    diamond(c,35,20,trim,light,3 if not k else 5)
    y = 56 - 5*armed
    c.shape([(41,y-2),(52,y-11),(72,y-12),(77,y-7),(92,y-7),(94,y+2),(87,y+7),
             (68,y+7),(65,y+11),(53,y+9),(44,y+4)],plate)
    c.shape([(52,y-9),(58,y-15),(70,y-11),(70,y+1),(60,y+4),(53,y)],trim,1)
    lit(c,(58,y-7),(66,y-7),light,2)
    if armed:
        c.mark(light,(94,y-3),(98,y-5),(97,y-1),(99,y+2),(94,y+2))
    if k:
        c.seam("f1d68e",(71,y-5),(87,y-5),2)
        c.shape([(18,37),(15,26),(19,20),(23,28),(26,38)],trim,1)


DRAW = {"0":archer, "2":mage, "3":assassin, "4":hammer, "5":count, "6":engineer}


def adventurer_frame(width, height, key, pose):
    cloth, plate, trim, light = OUTFITS[key]
    walking = 4.5*cos(pose.phase) if pose.action == 1 else 0
    attack = (0,.35,.72,1,.63,.24)[pose.step] if pose.action == 2 else 0
    sway = pose.sway
    c = Figure(width,height,(pose.head-(36.5-pose.big*1.2))*.95)
    if key[0] not in "56":
        c.shape([(31,37),(57,37),(56,58),(59,75),(42,85),(23-sway,91),
                 (15-sway,85),(23-sway,72),(22,55)],cloth)
    c.shape([(29,63),(43,64),(43+walking,77),(46+walking,84),(27+walking,86),
             (24+walking,80)],plate)
    c.shape([(47,63),(60,61),(63-walking,77),(68-walking,83),(50-walking,86),
             (46-walking,78)],plate)
    c.shape([(27,43),(44,39),(66,46),(67,59),(55,73),(33,72),(23,63)],cloth)
    c.shape([(31,45),(49,43),(60,53),(56,61),(41,66),(31,60)],plate)
    c.seam("aa8a63",(30,65),(55,65),1.8)
    diamond(c,45,62,trim,light,3.2)
    DRAW[key[0]](c,key.endswith("e"),attack,sway,cloth,plate,trim,light)
    return c
