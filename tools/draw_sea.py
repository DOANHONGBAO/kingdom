"""Draw the Abyss Queen's attack strips at native pixel resolution. Pillow only."""
from math import sin, cos, pi, hypot, atan2, tau
from pathlib import Path
import random
import json
from PIL import Image, ImageDraw

out = Path(__file__).resolve().parents[1] / 'assets_custom/fx/boss/abyss'
out.mkdir(exist_ok=True)
counts = {}
ink, indigo, abyss, sea, jade, mint, light, white = (
    '#100f23','#1b223c','#173956','#235b72','#23898b','#4bceb8','#95f6dc','#edfffa')
plum, rose, pink, blush = '#441e42','#8d3657','#d96883','#ffaf9d'
gold, sun, bronze = '#d69648','#ffe18a','#784138'


def strip(name, w, h, n, paint):
    im = Image.new('RGBA', (w*n,h))
    for k in range(n):
        tile = Image.new('RGBA',(w,h))
        paint(ImageDraw.Draw(tile),k,k*tau/n)
        im.paste(tile,(k*w,0))
    im.save(out/(name+'.png'), optimize=True)
    counts[name] = n


def oval(d,x,y,w,h,c):
    d.ellipse((round(x-w),round(y-h),round(x+w),round(y+h)),c)


def spray(d,x,y,t,r):
    for j in range(6):
        pts=[]
        for i in range(92):
            a=i*tau/91
            q=r*(1-.115*j)+2*cos(5*a+t)+2*sin(8*a-t)
            pts.append((x+q*cos(a),y+q*sin(a)*.31))
        d.polygon(pts,[(9,20,46,160),sea,jade,abyss,(25,93,131,150),(36,117,142,95)][j])
    for i in range(26):
        a=i*2.4+t
        px=x+r*.71*cos(a)
        py=y+r*.2*sin(a)
        d.line((px,py,px+3+i%7,py),[sea,mint,jade][i%3])
    for i in range(59):
        a = i*2.4+t
        q = r + 3*sin(8*a+t) + i%4
        px,py=x+cos(a)*q,y+sin(a)*q*.32
        d.line((px,py,px+1+i%5,py),[sea,mint,white,light][i%4])
        if i%6==0:
            oval(d,px,py-5-4*cos(3*t+i),1,1,light)


def arm(d,k,t):
    # Four emerging, six swaying, five striking, five rupturing.
    snap = [0,.29,.83,1,.61,.17][k-9] if 10<=k<15 else 0
    rise = min(1,(k+1)/4)
    fall = max(0,(k-14)/5)
    swing = sin((k-4)*tau/6) if 4<=k<10 else 0
    spray(d,43,75,t,21)
    def spine(u):
        bend = u**3*32-12*sin(4*u)+swing*6*u
        return (43+rise*(bend*(1-snap)+u*67*snap)+fall*13*u,
                74-rise*(u*94-38*u**6)*(1-.81*snap)*(1-fall)+6*fall)
    for edge in (True,False):
        for j in range(121):
            u = j/120
            if fall and (abs(u-.48)<fall*.37 or u>1.1-fall*.6): continue
            x,y=spine(u)
            if u>.48: y+=fall*22
            w=(12*(1-u)**.73+1)*(1-fall*.73)
            dx,dy=spine(u+.002)
            x0,y0=spine(u)
            a=atan2(dy-y0,dx-x0)+pi/2
            if edge:
                oval(d,x,y,w+1,w+1,ink)
                continue
            # Paint transverse scales across the skin, following the curve of the spine.
            for left,right,c in [(-.94,.94,indigo),(-.87,.52,abyss),(-.76,.23,sea),
                                 (-.66,-.04,'#307d77'),(-.57,-.37,'#66baa2'),
                                 (.51,.94,plum),(.63,.8,rose)]:
                def at(v):
                    return (round(x+v*w*cos(a)),round(y+v*w*sin(a)))
                d.line([at(left),at(right)],c,2)
            if j%9==0:
                d.line([at(-.53),at(-.22)],mint)
    for j in (5,16,27,38,48,57,65,72,78,83,87,91,95):
        u=j/100
        if fall and (.45-fall*.4<u<.53+fall*.32 or u>1-fall*.6): continue
        x,y=spine(u)
        dx,dy=spine(u+.003)
        a=atan2(dy-y,dx-x)+pi/2
        if u>.48: y+=fall*22
        w=(12*(1-u)**.73+1)*(1-fall*.73)
        x+=w*.78*cos(a)
        y+=w*.78*sin(a)
        for f,col in [(.46,ink),(.37,pink),(.24,blush),(.16,plum)]:
            oval(d,x,y,w*f,w*f*.88,col)
        if w>5:
            d.line((x-w*.2,y-w*.24,x,y-w*.24),white)
            d.line((x-w*1.4,y-1,x-w*1.12,y-2),mint)
    if fall or k<4 or snap:
        for j in range(30):
            q=fall or snap or rise
            x=43+sin(j*13)*q*39+snap*58
            y=77-abs(sin(q*pi*.82+j*.1))*((j*17)%37)
            oval(d,x,y,1+j%2,1+j%3,rose if fall and j%3==0 else jade)
            oval(d,x,y-1,1,1,blush if fall and j%3==0 else light)


def wave(d,k,t):
    # Repeated vertically. Foam ridge is centered on x=46, wake trails behind.
    for y in range(64):
        a=t+tau*y/64
        x=45+3*sin(a)+3*sin(3*a)
        for offset,col in [(-41,'#215c7660'),(-34,'#163964ae'),(-24,abyss),(-15,sea),
                           (-8,jade),(1,mint),(6,light),(9,white),(12,abyss),(14,ink)]:
            z=x+offset+sin(a*5+offset)*2
            d.line((z,y,z+7 if offset<12 else z+2,y),col)
    for j in range(3):
        cy=10+21*j+3*sin(t+j)
        x=43+4*cos(t+j*2)
        for col,w,shift in [(ink,8,0),(sea,6,0),(mint,4,-1),(light,3,0),(white,1,1)]:
            pts=[]
            for i in range(52):
                a=i*.092
                r=15-i*.24
                pts.append((x+shift+r*sin(a),cy-r*cos(a)*.78))
            d.line([(x-17,cy+1),*pts],col,w,joint='curve')
    for i in range(70):
        y=(i*31+3*k)%64
        x=(i*17+6*k)%72
        if 27<x<55: continue
        d.line((x,y,x+i%5,y),[mint,white,light][i%3])


def vortex(d,k,t):
    # Start with a circular undertow, then curl broad ribbons around the maw.
    for j in range(48):
        a=j*tau/48-t/6
        for i in range(86):
            r=20+i+6*sin(6*a+t)
            b=a+.032*i
            x,y=120+r*cos(b),120+r*sin(b)
            if i>55 and (i+j)%7<2: continue
            col=[(12,32,65,197),(14,51,80,184),(19,92,109,166),(37,152,152,132)][j%4]
            oval(d,x,y,2+i//19,2+i//19,col[:3]+(int(col[3]*(1-i/93)),))
    for j in range(110):
        r=34+(j*17-4*k)%79
        a=2.4*j+.032*r-t/6
        oval(d,120+r*cos(a),120+r*sin(a),1+j%2,1,[mint,light,white][j%3])
    for j in range(6):
        for c,w,offset in [(ink,9,0),(abyss,7,0),(jade,5,1),(mint,3,2),(white,1,3)]:
            pts=[]
            for i in range(91):
                r=24+i+offset
                a=j*pi/3+.031*i-t/6+.026*sin(i*.31)
                pts.append((120+r*cos(a),120+r*sin(a)))
            d.line(pts[:72],c,w,joint='curve')
            d.line(pts[71:],c,max(1,w//3))
    for radius,c in [(33,ink),(31,rose),(30,blush),(28,plum),(25,ink)]:
        oval(d,120,120,radius,radius,c)
    for i in range(28):
        a=i*tau/28-t/7
        def p(r,b=0):
            return (120+r*cos(a+b),120+r*sin(a+b))
        d.polygon([p(28,-.065),p(28,.07),p(20+i%5,.16)],blush if i%2 else white)


def island(d,k,t):
    rng=random.Random(292)
    # Fractured strata with a continuous ledge beneath the top surface.
    def hull(x,y,r):
        return [(x+cos(a*.628)*r*rng.uniform(.74,1.19),y+sin(a*.628)*r*rng.uniform(.63,1)) for a in range(10)]
    for radius,col in [(51,ink),(49,'#4e3940'),(45,'#90644f')]:
        oval(d,60,60,radius,radius,col)
    rocks=[]
    for j in range(64):
        a=j*2.4
        r=44*(j/63)**.5
        rocks.append((60+r*sin(a),60+r*cos(a),rng.randrange(7,15)))
    for x,y,r in sorted(rocks,key=lambda p:p[1]):
        rim=hull(x,y,r)
        d.polygon([(a,b+4) for a,b in rim],ink)
        d.polygon([(a,b+2) for a,b in rim],'#503747')
        d.polygon(rim,rng.choice(['#966458','#b87e59','#78505a','#845458']),ink)
        d.line(rim[5:9],'#efb570',2)
        d.line((x-3,y-2,x+2,y-3),'#d69764')
        d.line((x+2,y+4,x+4,y+2,x+6,y+2),'#61404a')
    for j in range(165):
        a=j*2.4
        r=51+2*sin(5*a+t)+3*cos(j)
        if k>=4:
            r-=(k-3)*(6+4*sin(a*3+t))
            d.line((60+r*cos(a),60+r*sin(a),60+51*cos(a),60+51*sin(a)),[abyss,sea,jade][j%3],4)
        x=60+r*cos(a)
        y=60+r*sin(a)
        oval(d,x,y,1+j%3,1,[white,mint,light][j%3])
        if k>=4 and j%7==0:
            oval(d,x,y-5-j%8,2,2,abyss)
            oval(d,x,y-6-j%8,1,1,white)


def spear(d,k,t):
    for j in range(3):
        y=12+10*j
        pts=[(i,round(y+3*sin(t+.19*i+j))) for i in range(3,51-6*j)]
        d.line(pts,abyss,3)
        d.line(pts[3:],light if j%2 else mint)
        for i in range(4):
            x=5+(i*17-5*k+j*7)%39
            oval(d,x,y-6+2*sin(t+i),1+i%2,1,white)
    for w,c in [(8,ink),(5,sea),(2,mint)]:
        d.line((7,22,69,22),c,w)
    for j in range(10,60,9):
        d.line((j,25,j+3,19),bronze,3)
        d.line((j,24,j+2,20),sun)
    for s in [-1,1]:
        pts=[(54,22),(62,22+14*s),(80,22+17*s),(85,22+21*s),(80,22+11*s),(65,22+9*s),(64,22)]
        d.polygon(pts,bronze,ink)
        d.line(pts[:4],gold,2)
        d.line(pts[1:3],sun)
    d.polygon([(55,22),(72,12),(95,22),(72,32)],gold,ink)
    d.polygon([(60,22),(72,15),(92,22)],sun)
    d.polygon([(60,22),(72,29),(92,22)],bronze)
    for r,c in [(8,ink),(6,jade),(4,mint),(2+k%2,white)]:
        oval(d,59,22,r,r,c)


def eel(d,k,t):
    def spine(i):
        return (4+i, round(14+(8-i*.21)*sin(t+i*.25)))
    for j in range(5):
        x,y=spine(j*2)
        oval(d,x-2,y-4-j%3,1,1,light)
    for dy,c,r in [(0,ink,3),(0,abyss,2),(-1,jade,1),(-2,light,0),(1,mint,0)]:
        for i in range(29):
            x,y=spine(i)
            w=max(0,r+i//11-2)
            oval(d,x,y+dy,w,w,c)
    for i in range(6,28):
        x,y=spine(i)
        d.point((x,y-1),mint)
        if i%4==0: d.line((x,y,x-1,y+1),jade)
    x,y=spine(28)
    d.polygon([(x-5,y),(x-8,y-8),(x+1,y-4),(x+6,y),(x,y+4),(x-5,y+4)],jade,ink)
    d.line((x-3,y+2,x+4,y+1),light,2)
    oval(d,x,y-1,2,2,ink)
    oval(d,x+1,y-1,1,1,sun)
    d.line((x-4,y,x-8,y+5,x-3,y+3),mint)


def dart(d,k,t):
    for j in range(8):
        x=2+(j*11-k*3)%29
        y=10+int((3+j%6)*sin(t+j))
        d.line((x,y,x+4,y),[light,mint,jade][j%3])
    for j,c in enumerate([ink,sea,mint,white]):
        w=6-j*1.6
        d.polygon([(5+j,10),(30,10-w),(54-j,10),(30,10+w)],c)
    d.line((14,10,32,8,46,10),white)
    x=8+5*k
    d.line((x-3,10,x+3,10),white,2)
    d.line((x,6,x,14),light)
    for sign in (-1,1):
        d.line([(i,round(10+sign*(4+2*sin(i*.25+t)))) for i in range(5,31)],mint)


def bubble(d,k,t):
    for r,c in [(19,ink),(17,jade),(16,light),(15,'#17578098')]:
        oval(d,21,21,r,r,c)
    for j in range(3):
        r=14-j
        d.arc((21-r,21-r,21+r,21+r),22+j*9,155-13*j,[sea,jade,mint][j],2)
    d.arc((7,7,35,35),179+16*sin(t),274+14*sin(t),white,3)
    for j in range(6):
        a=t+j*2.4
        r=5+j*1.4
        oval(d,21+r*cos(a),21+r*sin(a),1,1,light)
    x,y=29+2*cos(t),14+2*sin(t)
    d.polygon([(x-4,y),(x,y-5),(x+3,y),(x,y+5)],white)


def slide():
    from draw_lords import Lord, RUSH, QUEEN, abyssqueen
    page=Image.new("RGBA",(320*4,180))
    for i in range(4):
        c=Lord(RUSH,i+3,2,half=180,top=200,low=70)
        t=i*pi/2
        pose=QUEEN.but(x=-21,y=3,lean=34,head=(53,-93),tilt=-.38,
                       fork=(65,-62+6*sin(t)),cut=1.08+.12*cos(t),
                       orb=(50,-103+9*cos(t)),sweep=-1.65,maw=8+4*sin(t),hair=-36+9*cos(t))
        with c.around(0,-60,a=.64+.055*sin(t)):
            abyssqueen(c,pose)
        tile=c.image()
        box=tile.getbbox()
        assert box[0]>0 and box[2]<tile.width and box[3]<tile.height,box
        # Water line cuts across trailing arms at the same height on every beat.
        page.alpha_composite(tile.crop((20,55,340,215)),(320*i,0))
        d=ImageDraw.Draw(page)
        for j in range(3):
            spray(d,320*i+92+j*57,137+j*6,t+j,48-j*6)
    page.save(out/'seaslide.png')
    counts['seaslide']=4


def fin(d,k,t):
    spray(d,64,52,t,50)
    x=51+5*sin(t)
    y=6+4*cos(t)
    for j,col in enumerate([ink,plum,rose,pink]):
        d.polygon([(29+j*5,52),(43+j*4,35),(x+j*3,y+j*4),(72,19+j*3),
                   (86-j*2,35),(94-j*4,52)],col)
    for j in range(4):
        d.line((x+5+j*6,y+8+j*4,44+j*14,49),indigo,3)
        d.line((x+6+j*6,y+8+j*4,46+j*14,49),blush)
    d.line((x,y,72,19,86,35,94,51),ink,3)
    d.line((x+2,y+3,71,21,85,37),sun,2)
    for j in range(3):
        d.line((12,49+j*4,66,57+j*2,99,47-j*2,109,37-j*3),[jade,mint,white][j],3)
    for j in range(19):
        a=(j*13+4*k)%34
        oval(d,103-a,44-(j%5)*4+int(6*sin(t+j)),1+j%2,1,light if j%2 else white)


def plunge():
    from draw_lords import Lord, RUSH, QUEEN, abyssqueen
    for rising in (False,True):
        page=Image.new('RGBA',(300*4,240))
        for k in range(4):
            depth=(3-k if rising else k)/3
            c=Lord(RUSH,k+2,2,half=180,top=240,low=80)
            pose=QUEEN.but(lean=12+20*depth,head=(15+29*depth,-102+26*depth),
                           tilt=(-.25 if rising else .2)*depth,fork=(63,-65+32*depth),
                           cut=(.16 if rising else .46)+depth*.76,maw=5+9*(1-depth),
                           hair=(-33 if rising else 24)*depth)
            abyssqueen(c,pose)
            tile=Image.new('RGBA',(300,240))
            d=ImageDraw.Draw(tile)
            spray(d,150,202,k,102)
            tile.alpha_composite(c.image(),(-30,-39+int(142*depth**1.35)))
            d.rectangle((0,203,299,239),fill=(0,0,0,0))
            for j in range(3):
                spray(d,83+65*j,202+j%2*8,k+j,47)
            for j in range(48):
                x=150+(1 if j%2 else -1)*(42+(j*13+k*9)%77)
                y=199-int((20+j%7*8)*sin((k+1)*.62+j*.13)**2)
                d.line((x,y,x+2,y+4+j%6),[mint,white,jade][j%3],2)
            page.alpha_composite(tile,(300*k,0))
        key='searise' if rising else 'seadive'
        page.save(out/(key+'.png'))
        counts[key]=4


def coil(d,k,t):
    for j,c in enumerate([(231,33,49,72),(255,65,46,152),ink,abyss,jade,light,white]):
        r=11-j*1.4
        oval(d,23,13,r,r,c)
        d.polygon([(2+j*2,13+int(3*sin(t))), (21,13-r),(21,13+r)],c)
    for j in range(2):
        a=180*j+k*45
        d.arc((15,5,31,21),a,a+112,mint,2)
        d.arc((14,4,32,22),a,a+52,white,1)
    d.line((6,12+int(3*sin(t)),16,13,25,11),white,2)


def column(d,k,t):
    spray(d,22,37,t,15)
    for j,c in enumerate([(246,63,48,157),ink,sea,jade,light,white]):
        w=11-j*1.8
        pts=[(22+3*sin(t+y*.18)+sign*w*(.65+.3*cos(t+y*.19)),y)
             for sign in (-1,1) for y in (range(7,39) if sign<0 else range(38,6,-1))]
        d.polygon(pts,c)
    for j in range(6):
        x=22+(1 if j%2 else -1)*(5+j*2)
        y=7+int(4*cos(t+j))+j
        d.line((22,17,x,y,x,y+4),mint,3)
        oval(d,x,y,1,2,white)


def lane(d,k,t):
    for y in (3,51):
        d.line((0,y,95,y),plum,5)
        d.line((0,y,95,y),'#ff6137',3)
        for x in range(-24,96,24):
            a=x+k*3
            d.line((a,y,a+11,y),sun,1)
    for x in (14,46,78):
        d.line((x,16,x+10,27,x,38),(255,122,50,165),3)


if __name__=='__main__':
    plunge()
    strip('seafin',128,80,8,fin)
    strip('seacoil',36,26,8,coil)
    strip('seacolumn',44,48,8,column)
    strip('sealane',96,54,8,lane)
    slide()
    strip('seaeel',40,28,6,eel)
    strip('seajet',56,20,8,dart)
    strip('seabubble',42,42,8,bubble)
    strip('seawake',80,50,8,lambda d,k,t:spray(d,40,30,t,31))
    strip('seaarm',120,90,20,arm)
    strip('sealash',120,90,8,lambda d,k,t:arm(d,[0,1,2,3,10,11,12,13][k],t))
    strip('seawave',76,64,8,wave)
    strip('seamaelstrom',240,240,8,vortex)
    strip('searock',120,120,8,island)
    strip('seaspear',96,44,8,spear)
    strip('seaspray',64,36,6,lambda d,k,t:spray(d,32,23,t,23))
    (out/'frames.json').write_text(json.dumps(counts,indent=2)+'\n')
