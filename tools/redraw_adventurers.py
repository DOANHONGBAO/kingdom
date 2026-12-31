"""Pixel art for the six adventurers who fight alongside the Dawn Knight."""
from math import cos, sin

from redraw_heroes import DawnFigure, PALETTE, diamond

PALETTE.update({
    "fern": ("083630","0e7b47","5fc840","c5ff73"),
    "violet": ("24153e","512187","973eda","efaeff"),
    "flame": ("610e25","c81d24","ff5823","ffca58"),
    "copper": ("482439","9c4925","ee8831","ffdb82"),
    "frost": ("14376a","2060b0","51c3ff","d5ffff"),
    "blood": ("3e092c","85092a","ea153c","ff957e"),
    "jet": ("090c20","242039","484263","8d85ba"),
    "jade": ("013546","007d88","12e6cb","b6fffa"),
})
INK = "090c20"
# Mantle, metal, light. The last slot is the relic transformation.
SETS = {
    "0": ("fern","copper","91ff46","frost"),
    "2": ("flame","blood","ffb11b","violet"),
    "3": ("violet","jet","e27aff","violet"),
    "4": ("frost","azure","6dfaff","moon"),
    "5": ("blood","jet","ff3151","blood"),
    "6": ("copper","jade","37ffe8","plume"),
}
ADVENTURER_KEYS = tuple(h+s for h in SETS for s in ("","e","1","2","3","4","x"))


def rod(c, a, b, col, r=1):
    c.seam(INK,a,b,r+1)
    c.seam(col,a,b,r)


def flare(c,x,y,col,r):
    c.seam(col,(x-r,y),(x+r,y),.55)
    c.seam(col,(x,y-r),(x,y+r),.55)
    c.seam("ffffff",(x,y),(x,y),.7)


def mantle(c,h,rank,tone,metal,glow,wave,trail):
    shape,mark = c.shape,c.mark
    if rank==5 and h=="0":
        for i in range(5):
            x,y = -24-abs(i-2)*2, -8+8*i+wave
            shape([(-6,18),(x+4,y+6),(x,y),(x+9,y+1),(-3,12)],"moon",1)
            c.seam(glow,(x+2,y+2),(x+9,y+4),.8)
    elif rank>=3 or h=="5":
        for d in (-1,1):
            t = 19+(rank>=4)*5
            if h in "235":
                shape([(d*3,11),(d*15,3),(d*t,1+wave),(d*(t-2),10),
                       (d*t,21+wave),(d*17,16),(d*15,22),(d*8,15)],"jet",1)
                mark(PALETTE[tone][1],(d*6,12),(d*(t-2),5+wave),(d*16,14),(d*14,18))
            else:
                for k in range(3):
                    x=d*(t-k*2)
                    shape([(d*5,10),(x,-9+wave+k*6),(x-d*2,1+k*6),(d*7,18)],metal,1)
                    c.seam(glow,(x-d*2,-5+wave+k*6),(d*10,10+k),.6)
    if rank==4:
        for i in range(17):
            a=i*.19635
            c.seam("ffda61",(16*cos(a),-16*sin(a)),(16*cos(a+.16),-16*sin(a+.16)),.7)
    x=-21-trail
    shape([(-4,7),(-13,9),(x,15+wave-trail),(x+3,17+wave-trail),
           (x-1,25+wave-trail),(-13,22),(-6,26),(2,10)],tone)
    mark(PALETTE[tone][2],(-5,8),(-13,10),(x,15+wave-trail),(-13,14))
    c.seam("ffbc43",(x+1,23+wave-trail),(-12,20),.6)


def head(c,h,rank,tone,metal,trim,glow,wave):
    shape,mark,line = c.shape,c.mark,c.seam
    hi=PALETTE[tone][2]
    if h in "03":
        shape([(-12,5),(-10,-6),(-14,-10),(-6,-12),(3,-10),(9,-6),
               (12,0),(10,7),(3,11),(-6,8)],tone)
        mark(hi,(-9,-8),(-5,-11),(4,-8),(10,-2),(2,-5),(-4,-3))
        mark(INK,(-4,3),(2,-2),(9,-3),(10,4),(5,9),(-2,7))
        line(hi,(-5,2),(2,-3),1)
        if h=="0":
            for k in range(2):
                shape([(-8,-4),(-17,-6-k*5),(-21,-10-k*5+wave),
                       (-14,-10-k*4),(-8,-7)],"plume",1)
            diamond(c,-7,-3,trim,glow,2)
        else:
            for k in range(2):
                y=wave*(1-k*2)
                shape([(-6,7),(-15,4),(-23,1+k*8+y),(-27,-2+k*11+y),
                       (-21,-3+k*9+y),(-14,0+k*6)],tone,1)
            shape([(-8,4),(3,8),(10,6),(6,11),(-4,10)],tone,1)
    elif h=="2":
        shape([(-9,1),(-4,-6),(8,-4),(11,4),(6,10),(-5,9)],"jet")
        mark(INK,(-6,1),(10,-2),(9,6),(2,9),(-4,7))
        shape([(-17,0),(-9,-4),(-6,-12),(-11,-14),(-18,-12),(-13,-17),
               (-4,-18),(3,-15),(9,-6),(15,-4),(17,-1),(8,0),(-9,4),(-16,3)],tone,1)
        mark(hi,(-13,-16),(-5,-17),(2,-14),(6,-8),(-1,-12))
        line("ffba36",(-8,-4),(7,-7),1)
        line(hi,(-13,1),(11,-3),.8)
        diamond(c,3,-7,trim,glow,3)
    elif h=="4":
        shape([(-12,2),(-9,-7),(-3,-11),(5,-10),(11,-4),(11,5),(4,11),(-6,9)],tone)
        mark(INK,(-4,0),(4,3),(11,0),(9,6),(4,10),(-2,7))
        shape([(-5,-10),(-1,-13),(5,-10),(9,-6),(6,1),(2,-4)],metal,1)
        for d in (-1,1):
            shape([(d*7,-3),(d*14,-7),(d*16,-12),(d*14,-16),(d*19,-12),
                   (d*18,-5),(d*12,0),(d*8,1)],"moon" if rank!=5 else "frost",1)
        diamond(c,5,-4,trim,glow,3)
    elif h=="5":
        shape([(-11,11),(-17,5),(-7,6),(3,12),(15,4),(12,12),(0,16)],tone,1)
        shape([(-10,-3),(2,-10),(11,-3),(10,5),(5,10),(-3,8),(-16,-1),(-7,1)],"ivorySteel",1)
        mark("ffcfbe",(-3,1),(6,-5),(10,1),(8,6),(4,9),(-3,6))
        shape([(-10,6),(-13,-3),(-9,-10),(-2,-13),(7,-11),(12,-5),(11,3),
               (7,-4),(3,0),(4,-6),(-3,2),(-4,9),(-7,3)],"moon",1)
        mark("f1f6ff",(-10,-5),(-4,-11),(4,-11),(-2,-8),(-7,-1))
        line("c3d7fc",(-2,-4),(4,-9),1)
        diamond(c,-6,5,trim,glow,2)
    else:
        shape([(-10,1),(9,-3),(10,6),(6,10),(-5,8)],"jet")
        shape([(-12,4),(-12,-4),(-7,-10),(1,-12),(8,-9),(11,-3),
               (15,-1),(13,1),(-5,1),(-8,6)],tone,1)
        mark(hi,(-9,-5),(-6,-9),(1,-10),(5,-8),(-4,-6))
        rod(c,(-11,-2),(10,-4),"663137",1.5)
        for x in (-2,7):
            shape([(x-4,-6),(x,-8),(x+4,-6),(x+4,-2),(x,0),(x-4,-2)],trim,1)
            line(INK,(x-1,-4),(x+1,-4),2)
            line(glow,(x-1,-4),(x+1,-4),1.2)
            line("ffffff",(x-1,-5),(x,-5),.5)
        shape([(-14,-2),(-9,-2),(-9,6),(-14,5)],metal,1)
    for x in (1,8):
        y=3+(h in "26")+(h=="4")
        rod(c,(x-1,y-1),(x+1,y),glow,.9)
        line("ffffff",(x,y),(x,y),.5)
    if rank in (2,4,5):
        for d in (-1,1):
            u=d*9
            shape([(u,-5),(d*14,-14),(d*14,-7),(u,-1)],trim,1)
    if rank==1:
        shape([(-10,-4),(-15,-12),(-10,-10),(-5,-6)],trim,1)
    if rank==5:
        if h=="0":
            for d in (-1,1):
                shape([(d*4,-6),(d*11,-17),(d*12,-4)],"moon",1)
                line(glow,(d*10,-12),(d*9,-7),.8)
        elif h=="3":
            shape([(-7,4),(3,7),(11,3),(7,10),(3,13),(-4,9)],"moon",1)
            for x in (0,3,6):
                line(INK,(x,8),(x,10),.6)
        elif h=="4":
            for x in (-11,-5,1):
                shape([(x-4,11),(x-1,4),(x+3,11),(x+2,16)],"frost",1)
                line(glow,(x-1,8),(x,13),.65)
        elif h=="5":
            for i in range(14):
                a=i*.24
                line(glow,(16*cos(a),-16*sin(a)),(16*cos(a+.25),-16*sin(a+.25)),1)
        elif h=="6":
            shape([(-13,-5),(-9,-12),(5,-12),(11,-7),(10,-4),(-6,-1)],"moon",1)
            rod(c,(-5,-2),(9,-4),glow,1)
        diamond(c,1,-9,trim,glow,4)
    if rank in (1,3,4):
        diamond(c,-8,-4,trim,glow,3)
        if rank==4:
            flare(c,0,-16,glow,2)


def weapon(c,h,pose,tone,metal,trim,glow,wave):
    shape,mark,line = c.shape,c.mark,c.seam
    hit = pose.action==2
    i = pose.step if hit else 0
    force=(0,-2,2,5,3,1)[i]
    y=15+round(sin(pose.phase))
    if h=="0":
        y-=2
        x=17+force
        pull=(4,7,12,0,1,2)[i]
        rod(c,(4,13),(x,y),"945137",2)
        for d in (-1,1):
            line("ffe4b8",(x-4,y+d*18),(x-4-pull,y),.6)
            shape([(x,y),(x-2,y+d*9),(x-6,y+d*15),(x-4,y+d*20),
                   (x-1,y+d*14),(x+3,y+d*10),(x+4,y+d*4)],trim,1)
            line(glow,(x+2,y+d*4),(x-2,y+d*13),.7)
        if not hit or i<3 or i==5:
            rod(c,(x-7-pull,y),(x+11-pull,y),"f8f4c5",.55)
            mark(glow,(x+7-pull,y-3),(x+13-pull,y),(x+7-pull,y+3))
        else:
            flare(c,x+6,y,glow,4-i+1)
        diamond(c,x-5-pull,y,metal,glow,3)
    elif h in "25":
        x=17+force
        top=-4-force
        rod(c,(6,12),(15,y),PALETTE[tone][2],1.8)
        rod(c,(12,28),(x,top),"b36129",1.5)
        line("ffd371",(14,22),(x+1,top),.65)
        diamond(c,15,y,metal,glow,3)
        if h=="2":
            shape([(x-6,top),(x-4,top-6),(x-2,top-4),(x+wave,top-10),
                   (x+5,top-5),(x+6,top+1),(x,top+5)],tone,1)
            mark(glow,(x-4,top),(x+wave,top-6),(x+3,top-1),(x,top+3))
            flare(c,x,top,"fff695",2)
        else:
            diamond(c,x,top,trim,"ff2948",6)
            diamond(c,x,top,"blood",glow,4)
            flare(c,x-1,top-1,"ff8e9f",1)
        if hit:
            for k in range(4):
                a=pose.phase+k*1.57
                flare(c,x+(7+i)*cos(a),top+(7+i)*sin(a),glow,1)
    elif h in "34":
        a=(-1.04,-1.55,-.87,.05,.59,-.48)[i] + (0 if hit else .05*wave)
        x=5 if i in (3,4) else 9
        if i==4: y-=3
        def p(u,v=0):
            return x+u*cos(a)-v*sin(a),y+u*sin(a)+v*cos(a)
        rod(c,p(-7),p(20),"98532b",1.35)
        if h=="4":
            shape([p(12,-9),p(23,-9),p(25,-6),p(25,7),p(21,10),p(12,10),p(14,4),p(14,-4)],metal,1)
            for d in (-1,1):
                shape([p(11,d*6),p(24,d*6),p(24,d*10),p(18,d*12),p(11,d*10)],"moon",1)
                line(glow,p(13,d*7),p(22,d*7),1)
            diamond(c,*p(19),trim,glow,4)
        else:
            shape([p(3,-2),p(18,-2),p(24,-6),p(20,0),p(10,3),p(4,2)],"moon",1)
            line(glow,p(5,1),p(19,-1),.9)
            rod(c,p(3,-4),p(3,4),"ffb349")
            b=18+force
            shape([(-10,b-2),(-18,b-2),(-27,b-8),(-21,b),(-15,b+2),(-10,b+2)],"moon",1)
            line(glow,(-11,b+1),(-21,b-1),1)
            rod(c,(-12,b-4),(-12,b+4),"ffc265")
        if i in (2,3,4):
            c.flat(c.curve(c.point(13,-11),c.point(36,2),c.point(26,14+3*i),.5,2),glow)
            line("ffffff",(25,2),(27,5),.6)
    else:
        recoil=(0,1,2,-4,-2,-1)[i]
        x=26+recoil
        shape([(-14,1),(-9,1),(-10,17),(-18,15),(-18,4)],tone)
        line(glow,(-16,5),(-14,5),1.2)
        shape([(1,y-5),(x,y-6),(x+3,y+5),(5,y+6)],metal,1)
        for u in (5,x-9,x):
            shape([(u-3,y-6),(u+1,y-7),(u+3,y-4),(u+3,y+5),(u-2,y+6),(u-4,y+3)],tone,1)
        line(glow,(9,y-1),(x-4,y-1),1)
        line(INK,(x+1,y-3),(x+1,y+3),2)
        line(glow,(x+1,y-2),(x+1,y+2),1)
        if i in (3,4):
            mark("fff170",(x+3,y),(x+9,y-6),(x+8,y-1),(31,y),(x+8,y+5))
            flare(c,x+5,y,"ffffff",3)


def adventurer_frame(width,height,key,pose):
    h=key[0]
    rank={"":0,"e":2,"1":1,"2":2,"3":3,"4":4,"x":5}[key[1:]]
    tone,metal,glow,shift=SETS[h]
    trim="sun"
    if key.endswith("e"):
        metal,trim="sun","moon"
    elif rank==2:
        metal="moon"
    elif rank==3:
        tone,metal=metal,tone
    elif rank==4:
        metal="sun"
    elif rank==5:
        tone,metal=shift,("jet" if h in "235" else "moon")
        glow={"0":"77fdff","2":"ff80ff","3":"ff6eff","4":"54edff","5":"ff4c5c","6":"46fffe"}[h]
    c=DawnFigure(width,height)
    run,hit=pose.action==1,pose.action==2
    a=pose.phase
    wave=round(2*sin(a+.4))
    lean=(-1,-2,0,2,1,0)[pose.step] if hit else int(run)
    bob=(0,-1,-1,2,1,0)[pose.step] if hit else -round(2*abs(sin(a))) if run else int(pose.step in (2,3))
    c.x,c.y=34+lean,22+bob
    mantle(c,h,rank,tone,metal,glow,wave,6 if run else 2 if hit else 0)
    for d in (-1,1):
        x=d*(5+(round(8*cos(a)) if run else 3 if hit and pose.step in (2,3,4) else 0))-lean
        y=30-bob-(round(max(0,d*sin(a))*7) if run else 0)
        rod(c,(4*d,16),(x,y-2),"34253a",2.6)
        c.shape([(x-3,y-6),(x+2,y-5),(x+3,y-2),(x+5,y),(x-3,y)],metal,1)
        c.seam("ffd778",(x-2,y-4),(x+1,y-4),.6)
    c.shape([(-8,7),(6,7),(8,18),(11,24),(4,25),(0,21),(-4,25),(-10,22)],tone)
    c.shape([(-6,9),(6,9),(5,16),(-5,17)],metal,1)
    rod(c,(-7,18),(7,17),"773623",1)
    diamond(c,1,17,trim,glow,2)
    if h=="0":
        for k in range(3):
            rod(c,(-10,14),(-18+k*3,1-k),"ffe9ad",.6)
            c.seam("e63543",(-18+k*3,1-k),(-17+k*3,4-k),1)
    if h=="2":
        c.shape([(-6,13),(5,12),(10,25),(1,28),(-2,20),(-6,28),(-15,24)],tone,1)
        c.seam("ffbf44",(1,15),(-4,25),.75)
    c.shape([(-13,10),(-8,7),(-3,10),(-4,15),(-12,16)],metal,1)
    diamond(c,-9,18,metal,glow,3)
    head(c,h,rank,tone,metal,trim,glow,wave)
    weapon(c,h,pose,tone,metal,trim,glow,wave)
    return c
