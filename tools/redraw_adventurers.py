"""The six adventurers beside the Dawn Knight, with two outfits apiece."""
from math import cos, sin, tau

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
    "01": ("pine","leatherGreen","sungold","c7e88d"),
    "02": ("leaf","silver","dawnsteel","bdf5ef"),
    "03": ("navycloth","orchid","dawnsteel","d5e5ff"),
    "04": ("ivorySteel","dawnsteel","sungold","ffe6ad"),
    "21": ("embercloth","firecloth","sungold","ffd985"),
    "22": ("firecloth","rubySteel","sungold","ffda82"),
    "23": ("navycloth","ivorySteel","sungold","ffebac"),
    "24": ("rubySteel","embercloth","sungold","fff3bf"),
    "31": ("scarlet","orchid","rubySteel","ffc6ac"),
    "32": ("navycloth","dawnsteel","silver","c3f6ff"),
    "33": ("starcloth","silver","rubySteel","ffd5eb"),
    "34": ("orchid","ivorySteel","dawnsteel","ead5ff"),
    "41": ("navycloth","silver","dawnsteel","a8efff"),
    "42": ("engine","silver","sungold","ffe3ad"),
    "43": ("navycloth","dawnsteel","sungold","ccfcff"),
    "44": ("starcloth","sungold","ivorySteel","efebff"),
    "51": ("scarlet","linen","rubySteel","ffa7aa"),
    "52": ("embercloth","ivorySteel","rubySteel","ffbec4"),
    "53": ("scarlet","silver","dawnsteel","ffa5be"),
    "54": ("rubySteel","ivorySteel","sungold","ffe5ea"),
    "61": ("engine","silver","sungold","9ff8ef"),
    "62": ("rubySteel","ivorySteel","dawnsteel","b9f8ff"),
    "63": ("sungold","dawnsteel","ivorySteel","e5fffb"),
    "64": ("starcloth","dawnsteel","sungold","ffc0f4"),
}
ADVENTURER_KEYS = tuple(OUTFITS)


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


def halo(c, x, y, radius, color, phase):
    for i in range(16):
        a = i*tau/16 + phase*.12
        start = x+radius*cos(a), y+radius*.56*sin(a)
        end = x+radius*cos(a+.27), y+radius*.56*sin(a+.27)
        lit(c,start,end,color,1.25)


def mantle(c, kind, metal, color, sway):
    for side in (-1,1):
        x = 48 + side*14
        tip = x+side*25
        if kind == "metal":
            points = [(x,52),(x+side*12,26),(tip,20-sway),
                      (tip-side*3,40),(x+side*14,47),(tip-side*7,54),(x,68)]
        elif kind == "cloth":
            points = [(x,39),(x+side*12,24),(tip,26-sway),(tip-side*3,45),
                      (x+side*11,42),(tip-side*5,58),(x,64)]
        else:
            points = [(x,45),(x+side*12,19-sway),(tip,10-sway),(tip-side*3,31),
                      (x+side*12,40),(tip-side*4,40),(x,66)]
        c.shape(points,metal)
        lit(c,points[1],points[2],color,1.1)
        c.seam(color,points[1],(x+side*7,53),1.25)


def evolution_back(c, hero, rank, cloth, plate, trim, light, pose):
    if hero == "0":
        if rank == 2:
            mantle(c,"feather",plate,light,pose.sway)
        elif rank >= 3:
            halo(c,48,17,26,light,pose.phase)
            if rank == 4:
                mantle(c,"feather",cloth,light,pose.sway)
    elif hero == "2":
        if rank in (2,4):
            mantle(c,"feather",cloth,light,pose.sway)
        elif rank == 3:
            halo(c,47,23,24,light,pose.phase)
    elif hero in "35":
        if rank >= 3 or hero == "5" and rank == 2:
            mantle(c,"cloth",cloth,light,pose.sway)
        if rank == 4:
            halo(c,47,17,27,light,pose.phase)
    elif hero == "4" and rank >= 3:
        halo(c,48,23,26,light,pose.phase)
        if rank == 4:
            mantle(c,"cloth",trim,light,pose.sway)
    elif hero == "6" and rank >= 2:
        mantle(c,"metal",cloth if rank != 2 else plate,light,pose.sway)
        if rank == 4:
            halo(c,44,19,28,light,pose.phase)


def evolution_trim(c, hero, rank, plate, trim, light, attack):
    if hero == "0":
        if rank == 1:
            c.shape([(24,25),(17,14),(21,9),(28,18),(30,10),(35,9),(36,17),(30,25)],trim,1)
        elif rank == 3:
            c.shape([(29,22),(31,12),(40,8),(49,10),(42,12),(37,16),(38,21)],plate,1)
        if rank >= 2:
            diamond(c,77,49,trim,light,4+rank*.4)
    elif hero == "2":
        diamond(c,47,24,trim,light,3+rank*.4)
        if rank >= 3:
            lit(c,(31,53),(47,63),light,1.05)
            lit(c,(47,63),(58,54),light,1.05)
    elif hero == "3":
        if rank >= 2:
            lit(c,(50,31),(61,30),light,1.55)
        if rank == 4:
            c.shape([(36,26),(49,24),(61,26),(61,34),(52,42),(46,41),(40,35)],plate,1)
            lit(c,(43,31),(55,29),light,1.2)
            c.seam("443f61",(49,36),(54,36),.9)
    elif hero == "4":
        if rank == 2:
            c.shape([(26,24),(23,12),(32,14),(39,18),(53,15),(62,9),(66,17),
                     (63,27),(51,29),(34,29)],plate,1)
        if rank >= 2:
            diamond(c,76,34+10*attack,trim,light,3+rank*.35)
        if rank >= 3:
            lit(c,(28,52),(41,63),light)
    elif hero == "5":
        if rank == 1:
            c.shape([(22,23),(27,18),(32,9),(51,10),(56,18),(67,22),(60,26),
                     (44,23),(32,25)],trim,1)
        elif rank >= 3:
            c.shape([(30,24),(26,13),(35,15),(42,10),(48,16),(60,9),(59,21),
                     (45,23),(39,20)],trim,1)
            diamond(c,46,48,trim,light,5)
    else:  # Engineer: lamp, rocket nozzles, plating and a reactor.
        if rank == 1:
            diamond(c,42,17,trim,light,4.5)
        elif rank == 2:
            lit(c,(19,48),(18,63),light,2)
        else:
            c.shape([(23,42),(34,38),(40,44),(35,55),(25,60),(19,53)],trim,1)
            diamond(c,65,50-5*attack,trim,light,4 if rank == 3 else 6)


def adventurer_frame(width, height, key, pose):
    cloth, plate, trim, light = OUTFITS[key]
    hero = key[0]
    rank = int(key[1]) if len(key) > 1 and key[1].isdigit() else 0
    walking = 4.5*cos(pose.phase) if pose.action == 1 else 0
    attack = (0,.35,.72,1,.63,.24)[pose.step] if pose.action == 2 else 0
    sway = pose.sway
    c = Figure(width,height,(pose.head-(36.5-pose.big*1.2))*.95)
    if rank:
        evolution_back(c,hero,rank,cloth,plate,trim,light,pose)
    if hero not in "56":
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
    DRAW[hero](c,key.endswith("e") or rank >= 2,attack,sway,cloth,plate,trim,light)
    if rank:
        evolution_trim(c,hero,rank,plate,trim,light,attack)
    return c
