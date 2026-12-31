"""Kingdom spell strips. Python 3 + Pillow. --preview also renders local test scenes.
Original geometry, no input artwork in the exported strips. Concept study: Muse Image 2.0.
"""
from math import cos, sin, tau, pi
from pathlib import Path
from random import Random
import json
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets_custom/spells"
SHOW = ROOT / "out/spells"
INK = "#100e20"
ICE = "#091b43 #12377b #1765b3 #26ade5 #69e9ff #eaffff".split()
FIRE = "#3b1324 #882026 #dc3016 #ff7014 #ffcf38 #fffad1".split()
VOLT = "#170e32 #392475 #6533be #a656ff #ecacff #ffffff".split()
EARTH = "#201423 #45242b #824332 #bd713d #efaa57 #ffe7a3".split()
STONE = "#100e21 #211a35 #352b4b #504367 #837095 #c09cb2".split()
CLOUD = "#11132c #1c2146 #313968 #515f90 #889bcb #dfd9f1".split()
VOID = "#0e071c #260d41 #4a1676 #8125c2 #d655ff #ffcbff".split()


def pt(x,y):
    return round(x),round(y)


def polar(x,y,a,r,s=1):
    return pt(x+cos(a)*r,y+sin(a)*r*s)


def poly(d,col,*p,edge=None):
    d.polygon([pt(*v) for v in p],fill=col,outline=edge)


def line(d,col,w,*p):
    d.line([pt(*v) for v in p],fill=col,width=w)


def oval(d,x,y,w,h,col,edge=None):
    d.ellipse((*pt(x-w,y-h),*pt(x+w,y+h)),fill=col,outline=edge)


def glint(d,x,y,r,p):
    line(d,p[3],3,(x,y-r+1),(x,y+r-1))
    line(d,p[4],1,(x-r*.7,y),(x+r*.7,y))
    line(d,p[5],1,(x,y-r),(x,y+r))
    oval(d,x,y,1,1,p[5])


def stone(d,x,y,r,p,angle=0):
    ring=[polar(x,y,angle+i*tau/7,r*v,.86) for i,v in enumerate((1,.94,.75,1,.93,1,.84))]
    a,b=pt(x-r*.22,y-r*.14),pt(x+r*.5,y-r*.08)
    poly(d,p[1],*ring)
    for j in range(7):
        u,v=ring[j-1],ring[j]
        shade=4 if u[1]+v[1]<2*y-r*.6 else 2 if u[0]<x else 1
        poly(d,p[shade],u,v,a)
    poly(d,p[3],a,b,(x+.08*r,y+.4*r))
    poly(d,None,*ring,edge=p[0])
    if r>=5:
        line(d,p[5],1,(x-r*.38,y-r*.5),(x,y-r*.59))


def shard(d,x,y,tx,ty,w):
    a=pt(tx,ty)
    def at(t,k):
        return pt(x+(tx-x)*t+w*k,y+(ty-y)*t+w*k*(tx-x)/max(1,y-ty))
    l,b,r=at(.71,-1),at(.6,.12),at(.74,.86)
    o,m,n=at(0,-.3),at(.05,.2),at(.11,.64)
    poly(d,ICE[0],o,l,a,r,n,m)
    for col,points in [(2,(o,l,b,m)),(1,(m,b,r,n)),(4,(l,a,b)),(3,(b,a,r))]:
        poly(d,ICE[col],*points)
    line(d,ICE[4],1,o,l,a)
    line(d,ICE[5],1,l,b,a)
    line(d,ICE[3],1,m,b)
    line(d,ICE[0],1,a,r,n)
    if w>5:
        poly(d,ICE[5],l,at(.78,-.68),b)
        line(d,ICE[3],1,at(.25,-.41),at(.55,-.66))


def chips(d,x,y,t,p,count,speed,seed):
    rng=Random(seed)
    for _ in range(count):
        a=rng.uniform(-2.98,-.16)
        v=speed*rng.uniform(.35,1)
        xx,yy=pt(x+v*t*cos(a),y+v*t*sin(a)+speed*.56*t*t)
        r=round(rng.uniform(1,4)*(1-t*.66))
        if r>0:
            poly(d,p[2],(xx-r,yy),(xx+r,yy-r*2),(xx,yy+r))
            line(d,p[4],1,(xx-r,yy),(xx+r,yy-r*2))


def freeze_spike(d,i):
    scale=[.07,.34,.79,1,.94,.62,.27,.05][i]
    if i<6:
        oval(d,48,84,34,5,ICE[0])
        oval(d,48,83,29,3,ICE[3])
    for x,y,tip,top,w in [(40,84,7,35,8),(52,85,88,41,9),(47,85,61,3,13),
                          (39,86,31,25,9),(56,87,72,37,7),(44,87,9,66,7),
                          (55,88,89,63,6),(48,89,45,47,7)]:
        shard(d,x,y,x+(tip-x)*scale,y+(top-y)*scale,max(1,w*scale))
    if i in (2,3,4):
        glint(d,55,83-round(67*scale),6,ICE)
        glint(d,28,85-round(40*scale),4,ICE)
    if i>0:
        chips(d,48,82,i*.12,ICE,33,57,72)
    if i>=4:
        rng=Random(431)
        for k in range(25):
            base=rng.randrange(24,76)
            t=(i-4)/3
            x=48+rng.uniform(-42,42)*(.28+.72*t)
            y=base-55*t+73*t*t
            if i==7 and k%3: continue
            shard(d,x,y,x+rng.randrange(-6,6),y-13+9*t,4-2*t)


def freeze_block(d,i):
    # Only the thin translucent planes overlap the monster.
    rim=[(4,43),(1,23),(9,8),(22,2),(35,5),(46,19),(43,43),(33,51),(13,51)]
    if i in (1,2,3):
        poly(d,(48,176,245,78),*rim,edge=ICE[0])
        for j in range(len(rim)):
            a,b=rim[j-1],rim[j]
            c=pt(24+(a[0]-24)*.55,27+(a[1]-27)*.68)
            poly(d,(136,236,255,138 if j%2 else 100),a,b,c)
            line(d,ICE[4],1,a,b)
            line(d,ICE[3],1,c,b)
        line(d,ICE[5],1,(5,19),(11,9),(22,4),(30,6))
        for j in (0,1,3,4,5,6):
            a,b=rim[j-1],rim[j]
            line(d,ICE[1],3,a,b)
            line(d,ICE[4],1,a,b)
        line(d,(201,255,255,139),2,(8,29),(24,11))
        line(d,(201,255,255,99),1,(11,31),(27,13))
        glint(d,10 if i==2 else 36,11 if i==2 else 9,4 if i!=1 else 2,ICE)
    if i<5:
        for x,y,w in [(7,23,5),(38,17,5),(15,36,4),(30,33,5),(23,38,4)]:
            shard(d,x,52,x+(x-24)*.22,y+(12 if i==0 else 0),w)
    if i>=4:
        chips(d,24,33,.48 if i==4 else .94,ICE,25,27,17)
        for x in (8,39):
            shard(d,x,33,x+(x-23)*.36,12 if i==4 else 25,4 if i==4 else 2)


def meteor_fall(d,i):
    rng=Random(32)
    for layer in range(5):
        for j in range(9):
            s=(j-4)*(4-layer*.68)
            x,y=20+s,75+s*.5
            length=rng.uniform(28,58)+10*sin(i*pi/2+j)-4*layer
            if j==4: length=73-layer*5
            dx=length*.49
            poly(d,FIRE[layer],(x-5,y),(x+dx*.6-3,y-length*.7),(x+dx,y-length),
                 (x+dx*.66+2,y-length*.58),(x+6,y))
    for j in range(32):
        t=(rng.random()+i/4)%1
        x=20+34*t+rng.choice((-1,1))*rng.uniform(12,21)
        y=77-73*t
        line(d,FIRE[rng.randint(1,4)],1,(x,y),(x+2,y-5))
    oval(d,20,76,19,18,FIRE[2])
    oval(d,20,76,17,17,FIRE[4])
    stone(d,20,76,17,STONE,i*.17)
    for j in range(8):
        a=j*tau/8+i*.18
        p=polar(20,76,a,9)
        line(d,FIRE[1],3,p,polar(20,76,a+.2,15))
        line(d,FIRE[3+i%2],1,polar(20,76,a-.38,5),p,polar(20,76,a+.2,15))
    stone(d,19,77,7,STONE,i*.23)


def meteor_mark(d,i):
    rng=Random(274)
    for r in (44,36,27,19):
        ring=[polar(48,32,k*tau/32,r*rng.uniform(.78,1.08),.56) for k in range(32)]
        poly(d,{44:EARTH[1],36:FIRE[0],27:INK,19:"#221422"}[r],*ring)
    for k in range(49):
        a=k*tau/49
        x,y=polar(48,32,a,rng.uniform(26,43),.53)
        stone(d,x,y,rng.randint(2,5),EARTH if k%5==0 else STONE)
        if k%3==0:
            line(d,FIRE[2],1,(x,y),polar(48,32,a+.09,23,.56))
            d.point((x,y),FIRE[4])


def meteor_hit(d,i):
    rng=Random(86)
    r=[9,26,44,54,59,61,62,62,62,62][i]
    if i<5:
        oval(d,64,84,r,r*.46,FIRE[1])
        oval(d,64,84,r*.9,r*.4,FIRE[4])
        oval(d,64,84,r*.69,r*.28,FIRE[0] if i>1 else FIRE[5])
    for j in range(50):
        a=j*tau/50
        x,y=polar(64,84,a,r*.93,.5)
        v=rng.uniform(.45,1)
        h=min(y-2,v*[18,48,51,45,36,30,22,15,10,6][i]*(1-.36*sin(a)))
        if i>5 and j%(i-4): continue
        drift=cos(a)*min(h*.32,62-abs(x-64))
        if i>=4:
            stone(d,x,y-h*.55,round(h*.29),STONE)
        for k in range(4):
            w=max(1,(9-1.7*k)*(1-i*.085))
            top=h*(1-.18*k)
            poly(d,FIRE[min(5,k+1)],(x-w,y),(x-2+drift*.3,y-top*.48),
                 (x+drift,y-top),(x+w,y-top*.21),(x+w*.65,y+2))
    if i<5:
        chips(d,64,82,.17*i+.15,FIRE,40,78,47)
        glint(d,64,72,23-i*4,FIRE)
    for j in range(36):
        t=(i+1)/10
        x=64+rng.uniform(-60,60)*t
        y=77-rng.uniform(100,205)*t+139*t*t
        line(d,FIRE[4 if i<7 else 2],1,(x,y),(x+1,y-3))


def lightning(d,path,w):
    for col,size in ((VOLT[0],w+4),(VOLT[2],w+2),(VOLT[3],w),(VOLT[5],max(1,w-2))):
        line(d,col,size,*path)


def storm_bolt(d,i):
    rng=Random(307+i//2)
    path=[(32,186)]
    for j in range(1,15):
        x=32+rng.randint(-14,14)
        y=186-j*14
        path.extend([(x,y+5),(x+rng.choice((-6,6)),y+rng.randint(2,10))])
    for k,j in enumerate((3,7,10,16,19,24)):
        x,y=path[j]
        side=(-1)**(k+i//2)
        if i<4:
            end=32+side*30
            step=rng.randrange(6,15)
            fork=[(x,y),(x+side*step,y+7),(x+side*(step-5),y+12),
                  ((x+end)//2,y+20),(end,y+rng.randint(24,43))]
            line(d,VOLT[1],3,*fork)
            line(d,VOLT[4],1,*fork)
            line(d,VOLT[3],1,fork[3],(fork[3][0]-side*4,y+28),(fork[3][0],y+36))
    if i<5:
        lightning(d,path,[2,6,3,5,1][i])
        glint(d,32,186,5,VOLT)
    else:
        for j in range(0,26,4):
            line(d,VOLT[4],1,*path[j:j+2])


def storm_hit(d,i):
    rng=Random(101)
    for j in range(11):
        a=tau*j/11
        r=(9,19,24,27,28,29)[i]
        x,y=polar(32,40,a,r,.62)
        if i==5 and j%2: continue
        mid=polar(32,40,a+rng.uniform(-.48,.48),r*.74,.62)
        start=polar(32,40,a,r*(.1+.12*i),.62)
        if i<3: lightning(d,[start,mid,(x,y)],2)
        else: line(d,VOLT[4],1,start,mid,(x,y))
    if i<4: glint(d,32,40,[8,16,13,6][i],VOLT)
    chips(d,32,37,(i+1)/6,VOLT,20,33,55)


def storm_cloud(d,i):
    rng=Random(35)
    for row,count in enumerate((6,9,11)):
        for j in range(count):
            x=15+j*97/(count-1)+2*sin(j+i*pi/2)
            r=min(x-1,126-x,rng.uniform(10,21)-row*2)
            y=21+row*10+3*cos(i*pi/2+j)+6*sin(1.48*j+row)+4*abs(j/count-.5)
            oval(d,x,y,r,r*.72,CLOUD[0])
            for k in range(1,5):
                oval(d,x-r*.065*k,y-r*.07*k,r*(1-k*.15),r*(.69-k*.11),CLOUD[k])
            for k in range(6):
                xx,yy=x+r*rng.uniform(-.8,.8),y+r*rng.uniform(-.12,.4)
                oval(d,xx,yy,r*.32,r*.23,CLOUD[rng.choice((1,1,2))])
    for x in (26,62,91):
        line(d,VOLT[1+i%2],3,(x-14,43),(x-3,49),(x+3,45),(x+14,48))
    if i in (1,3):
        x=36 if i==1 else 82
        lightning(d,[(x-14,37),(x,43),(x-5,46),(x+14,51)],2)


def quake_crack(d,i):
    rng=Random(7)
    t=[.12,.29,.51,.7,.85,.95,1,1][i]
    for j in range(11):
        a=tau*(j+rng.uniform(-.22,.22))/11
        path=[(64,48)]
        for k in range(1,9):
            path.append(polar(64,48,a+rng.uniform(-.12,.12),7*k,.75))
        for k in range(8):
            f=min(1,t*8-k)
            if f<=0: break
            x,y=path[k]
            u,v=path[k+1]
            b=pt(x+(u-x)*f,y+(v-y)*f)
            w=round((8-k)*.97*t)+1
            line(d,EARTH[2],w+4,(x,y),b)
            line(d,EARTH[4],w+2,(x,y),b)
            line(d,INK,w,(x,y+1),(b[0],b[1]+1))
            if k<5: line(d,EARTH[1],max(1,w//3),(x,y),b)
            if k in (3,6):
                ex,ey=polar(x,y,a+.85,11*t,.72)
                line(d,INK,2,(x,y),(ex,ey),(ex+3,ey-4))
                stone(d,x+4,y-4,3,EARTH)
    if i>1:
        points=[polar(64,48,j*tau/16,t*(17 if j%2 else 11),.68) for j in range(16)]
        poly(d,INK,*points)
        for k in range(5):
            x,y=points[3*k]
            line(d,EARTH[2 if i==7 else 3],1,(x,y),(x+3,y+3))
    if 1<=i<=5: chips(d,64,46,i*.17,EARTH,20,43,39)


def quake_rock(d,i):
    t=(i+.35)/8
    rng=Random(419)
    for j in range(20):
        side=(-1)**j
        x=48+side*rng.uniform(10,40)*min(1,t*1.8)
        y=80-rng.uniform(5,21)*t+6*cos(j)
        r=round(rng.uniform(6,14)*sin(t*pi))
        oval(d,x,y,r,r*.54,EARTH[2],EARTH[1])
        oval(d,x-1,y-r*.24,.86*r,.44*r,EARTH[3])
        oval(d,x-2,y-r*.44,.44*r,.18*r,EARTH[4])
    for j in range(17):
        dx=(j%7-3)*11+rng.uniform(-3,3)
        lift=60-15*(j//7)+rng.uniform(-9,8)
        x=48+dx*(.35+t*.68)
        y=80-4*t*(1-t)*lift+4*sin(j)
        r=rng.uniform(3,10)*(.54+.46*sin(pi*t))
        stone(d,x,y,r,EARTH,j+3*t)
    chips(d,48,77,t,EARTH,44,48,95)


def icon(d,name):
    if name=="freeze":
        for x,y in [(2,9),(28,7),(17,1),(8,17),(29,18)]:
            shard(d,15,30,x,y,5)
        glint(d,16,13,4,ICE)
    if name=="meteor":
        for k in range(4):
            x,y=1+k*2,9+k*2
            poly(d,FIRE[k+1],(x,23),(6,y),(10,4),(9,10),(30-k*3,1+k*3),
                 (24,13),(30,10),(20,26),edge=FIRE[k])
        oval(d,11,21,10,10,FIRE[4],FIRE[0])
        stone(d,11,21,10,STONE)
        line(d,FIRE[3],2,(5,18),(10,21),(8,26))
        line(d,FIRE[4],1,(10,21),(15,19),(16,16))
    if name=="storm":
        for x,y,r in [(8,10,7),(23,9,7),(15,7,7)]:
            oval(d,x,y,r,r-1,CLOUD[2],CLOUD[0])
            oval(d,x-1,y-2,r-2,r-4,CLOUD[4])
        for k,col in ((0,VOLT[2]),(2,VOLT[4]),(3,VOLT[5])):
            poly(d,col,(18+k,5),(26-k,5),(19,14),(25-k,14),(7+k,31-k),
                 (13+k,19),(6+k,19))
    if name=="quake":
        for x,y,r in [(6,17,6),(15,7,7),(25,14,6),(9,26,6),(24,24,7)]:
            stone(d,x,y,r,EARTH)
        line(d,FIRE[3],3,(2,23),(12,20),(15,24),(18,17),(30,18))
        line(d,EARTH[5],1,(2,23),(12,20),(15,24),(18,17),(30,18))


def pit_scene(d,i):
    # Vaulted shrine, broken masonry and four silent witnesses.
    rng=Random(837)
    for x in (40,105,170):
        for k,col in enumerate(STONE[:4]):
            w=38-4*k
            poly(d,col,(x-w,150),(x-w,45+k*2),(x,4+k*6),(x+w,45+k*2),(x+w,150))
        poly(d,VOID[0],(x-24,149),(x-24,51),(x,23),(x+24,51),(x+24,149))
        for j in range(5):
            xx=x+(j-2)*9
            y=47+abs(j-2)*8
            line(d,VOID[1],5,(xx,y),(xx,134))
            line(d,VOID[2],1,(xx-2,y),(xx-2,132))
        for k in range(7):
            y=61+k*10
            line(d,STONE[1],1,(x-22,y),(x+22,y))
        for s in (-1,1):
            line(d,STONE[4],1,(x,14),(x+30*s,48),(x+30*s,127))
        poly(d,STONE[1],(x-7,22),(x,2),(x+7,22),(x,32),edge=STONE[4])
        line(d,VOID[4],1,(x,11),(x,22))
    for x in (11,73,137,199):
        for y in range(49,149,12):
            d.rectangle((x-8,y,x+8,y+11),STONE[2],STONE[0])
            line(d,STONE[4],1,(x-5,y+1),(x-5,y+10))
            line(d,STONE[1],3,(x+5,y+1),(x+5,y+10))
        for y in (43,51,114):
            d.rectangle((x-10,y,x+10,y+5),STONE[3],STONE[0])
            line(d,STONE[4],1,(x-8,y+1),(x+8,y+1))
    oval(d,105,170,104,75,STONE[0])
    for layer in range(3):
        for j in range(28):
            a=j*tau/28+.06*(layer%2)
            r=102-11*layer
            pts=[polar(105,165,a+u,v,.72) for u,v in ((0,r),(.213,r),(.213,r-11),(0,r-11))]
            poly(d,STONE[rng.choice((1,2,2,3))],*pts,edge=INK)
            line(d,STONE[4],1,pts[0],pts[1])
    for k in range(15):
        r=69-k*4
        oval(d,105,164+k*1.45,r,r*.70,VOID[max(0,4-k//3)],VOID[max(0,2-k//4)])
        for j in range(4):
            a=j*pi/2+.36*k+i*pi/8
            line(d,VOID[max(1,5-k//3)],2,*[polar(105,164+k*1.45,a+.08*m,r,.7) for m in range(8)])
    for j in range(18):
        a=j*tau/18
        line(d,VOID[3],1,polar(105,164,a,68,.71),polar(105,164,a,82,.71))
        x,y=polar(105,164,a,75,.71)
        line(d,VOID[3],3,(x-2,y-2),(x,y+2),(x+2,y-2))
        d.point((x,y),VOID[5])
    for x,y in ((33,124),(177,124),(42,224),(168,224)):
        for k in range(3):
            d.rectangle((x-20+k*2,y-k*5,x+20-k*2,y-k*5+4),STONE[2],INK)
            line(d,STONE[4],1,(x-18+k*2,y-k*5+1),(x+18-k*2,y-k*5+1))
        poly(d,STONE[2],(x-16,y-10),(x-10,y-40),(x,y-53),(x+10,y-40),(x+16,y-10),edge=INK)
        for k in (-1,0,1):
            line(d,STONE[3],2,(x+k*4,y-36),(x+k*10,y-12))
        poly(d,STONE[3],(x-13,y-36),(x-9,y-54),(x,y-63),(x+9,y-54),(x+13,y-36),
             (x,y-27),edge=INK)
        poly(d,INK,(x-8,y-39),(x,y-53),(x+8,y-39),(x,y-31))
        line(d,STONE[4],1,(x-11,y-40),(x-8,y-53),(x,y-61))
        line(d,VOID[4],1,(x-3,y-41),(x+3,y-41))
        for s in (-1,1):
            line(d,STONE[0],7,(x+10*s,y-32),(x+5*s,y-21))
            line(d,STONE[4],2,(x+10*s,y-34),(x+4*s,y-23))
        oval(d,x,y-22,8,3,STONE[0],STONE[4])
        glint(d,x,y-26,4+i%2,VOID)
    for j in range(56):
        x=rng.randint(52,158)
        y=155-(rng.randrange(86)+i*5)%86
        if j%11==0: glint(d,x,y,3,VOID)
        else: d.point((x,y),VOID[rng.randrange(2,6)])
    y=103+round(3*cos(i*pi/2))
    for r,col in ((26,VOID[2]),(22,VOID[3]),(20,VOID[0])):
        oval(d,105,y,r,r,col)
    for j in range(8):
        x,z=polar(105,y,j*tau/8,24)
        glint(d,x,z,3,VOID)
    for k,col in enumerate(("#470b2b","#ac0932","#f41838","#ff5248")):
        w=14-3*k
        x=105-k
        oval(d,x,y+7,w,w,col)
        poly(d,col,(x-w,y+6),(105,y-23+4*k),(x+w,y+6))
    glint(d,99,y+6,4,FIRE)
    for x in (79,92,116,129):
        for k in range(1+(x%3)):
            z=222-3*k
            oval(d,x,z,7,4,EARTH[2],INK)
            oval(d,x,z-1,6,3,FIRE[4],EARTH[3])
            line(d,EARTH[5],1,(x-3,z-2),(x+1,z-3))


SPECS={
    "freeze_spike": (96,96,8,16,False,48,84),
    "freeze_block": (48,56,6,12,False,24,50),
    "meteor_fall": (64,96,4,14,True,20,76),
    "meteor_hit": (128,128,10,18,False,64,84),
    "meteor_mark": (96,64,1,1,False,48,32),
    "storm_bolt": (64,192,6,20,False,32,186),
    "storm_hit": (64,64,6,18,False,32,40),
    "storm_cloud": (128,64,4,6,True,64,32),
    "quake_crack": (128,96,8,16,False,64,48),
    "quake_rock": (96,96,8,16,False,48,80),
    **{"icon_"+n:(32,32,1,1,False,16,16) for n in ("freeze","meteor","storm","quake")},
    "pit_scene": (210,252,4,6,True,0,0),
}


def export():
    OUT.mkdir(exist_ok=True)
    meta={}
    for name,spec in SPECS.items():
        w,h,n,fps,loop,ax,ay=spec
        meta[name]=dict(w=w,h=h,frames=n,fps=fps,loop=loop,ax=ax,ay=ay)
        strip=Image.new("RGBA",(n*w,h))
        for i in range(n):
            cell=Image.new("RGBA",(w,h))
            d=ImageDraw.Draw(cell)
            if name.startswith("icon_"):
                icon(d,name[5:])
            else:
                globals()[name](d,i)
            assert cell.getbbox() is not None
            strip.paste(cell,(i*w,0))
        strip.save(OUT/(name+".png"),optimize=True)
    (OUT/"frames.json").write_text(json.dumps(meta,indent=2)+"\n",encoding="utf8")
    size=sum(f.stat().st_size for f in OUT.iterdir())
    print(len(meta),"strips,",size,"bytes")
    assert size<1000000


def preview():
    SHOW.mkdir(parents=True,exist_ok=True)
    cells={}
    for key,(w,h,n,*_) in SPECS.items():
        strip=Image.open(OUT/(key+".png"))
        cells[key]=[strip.crop((k*w,0,(k+1)*w,h)) for k in range(n)]
    hero=Image.open(ROOT/"assets_custom/cast/hero1.png")
    monster=Image.open(ROOT/"assets_custom/cast/enemy0.png")
    mw=monster.width//8
    names=["freeze","meteor","storm","quake"]
    width,height=180,190
    def ground(dark):
        rng=Random(812)
        p=["#191a2b","#22223a","#373554","#111526"] if dark else ["#89bc56","#9dcc63","#75a94e","#598549"]
        bg=Image.new("RGBA",(width,height),p[0])
        draw=ImageDraw.Draw(bg)
        for j in range(340):
            x,y=rng.randrange(width),rng.randrange(height)
            col=rng.choice(p[:3])
            line(draw,col,2,(x,y),(x+rng.randint(2,9),y))
            if j%6==0:
                line(draw,p[3],1,(x-2,y-2),(x,y+1),(x+2,y-3))
        return bg
    grounds=[ground(False),ground(True)]
    def render(t,kind,dark):
        tile=grounds[dark].copy()
        def put(key,x,y,start=0,hold=False,index=None):
            w,h,n,fps,loop,ax,ay=SPECS[key]
            i=int((t-start)*fps+1e-6) if index is None else index
            if t<start or (i>=n and not (hold or loop)): return
            tile.alpha_composite(cells[key][i%n if loop else min(i,n-1)],pt(x-ax,y-ay))
        foes=[(48,91),(130,141)]
        if kind=="meteor":
            for x,y,tm in ((51,91,.54),(130,141,1.02),(71,164,1.46)):
                put("meteor_mark",x,y,tm,True)
        if kind=="quake":
            put("quake_crack",87,124,.28,True)
        for x,y in foes:
            oval(ImageDraw.Draw(tile),x,y,12,4,"#202035")
            tile.alpha_composite(monster.crop((0,0,mw,monster.height)),(x-mw//2,y-monster.height))
        if kind=="freeze":
            for x,y,tm in ((111,94,.2),(44,157,.51),(132,100,.82),(58,167,1.13)):
                put("freeze_spike",x,y,tm)
            for x,y in foes:
                put("freeze_block",x,y,.34,index=int((t-.34)*12) if t<.51 else
                    2+int(t*4)%2 if t<1.59 else 4+int((t-1.59)*12))
        if kind=="meteor":
            for x,y,tm in ((51,91,.54),(130,141,1.02),(71,164,1.46)):
                if t<tm: put("meteor_fall",x+(tm-t)*165,y-(tm-t)*330,max(0,tm-.49))
                put("meteor_hit",x,y,tm)
        if kind=="storm":
            for x,y,tm in ((48,91,.34),(130,141,.67),(84,163,1.04),(48,91,1.38)):
                put("storm_bolt",x,y,tm)
                put("storm_hit",x,y,tm)
            put("storm_cloud",44,7)
            put("storm_cloud",136,5,index=int(t*6)+2)
        if kind=="quake":
            for x,y,tm in ((84,133,.28),(50,100,.6),(134,151,.95),(95,155,1.31)):
                put("quake_rock",x,y,tm)
        i=int(t*6)%6
        tile.alpha_composite(hero.crop((i*72,0,i*72+72,60)),(55,60))
        return tile
    def panel(t):
        im=Image.new("RGB",(4*(width+4)+4,2*height+47),"#101324")
        draw=ImageDraw.Draw(im)
        for j,name in enumerate(names):
            x=4+j*(width+4)
            s=cells["icon_"+name][0]
            im.paste(s,(x+8,3),s)
            draw.text((x+49,12),name.upper(),font=ImageFont.truetype(str(ROOT/"assets_custom/fonts/VT323-Regular.ttf"),20),fill="#f2dfa8")
            for k in range(2):
                im.paste(render(t if t is not None else [.92,1.16,.76,.48][j],name,k),(x,39+k*(height+4)))
        return im.resize((im.width*2,im.height*2),0)
    panel(None).save(SHOW/"spells.png")
    def gif(frames,name,ms):
        frames[0].save(SHOW/(name+".gif"),save_all=True,append_images=frames[1:],duration=ms,loop=0,disposal=2)
    gif([panel(k/20) for k in range(44)],"spells",50)
    pit=[]
    for frame in cells["pit_scene"]:
        bg=Image.new("RGBA",frame.size,"#121024")
        bg.alpha_composite(frame)
        pit.append(bg.convert("RGB").resize((420,504),0))
    gif(pit,"pit",[170,160,170,170])
    pit[0].save(SHOW/"pit.png")


if __name__=="__main__":
    export()
    if "--preview" in sys.argv:
        preview()
