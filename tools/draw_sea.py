"""Draw the Abyss Queen's attack strips at native pixel resolution. Pillow only."""
from math import sin, cos, pi, hypot, atan2, tau
from pathlib import Path
import random
import json
from PIL import Image, ImageDraw

out = Path(__file__).resolve().parents[1] / 'assets_custom/fx/sea'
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
    for j in range(3):
        oval(d,x,y,r-2*j,(r-2*j)*.31,(ink,jade,abyss)[j])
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
    oval(d,120,120,108,108,'#14234970')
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


if __name__=='__main__':
    strip('seaarm',120,90,20,arm)
    strip('seawave',76,64,8,wave)
    strip('seamaelstrom',240,240,8,vortex)
    strip('searock',120,120,9,island)
    strip('seaspear',96,44,4,spear)
    strip('seaspray',64,36,6,lambda d,k,t:spray(d,32,23,t,23))
    (out/'frames.json').write_text(json.dumps(counts,indent=2)+'\n')
