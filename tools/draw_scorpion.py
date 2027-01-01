"""Scorpion poses and sand effects. All frames face right."""
from pathlib import Path
import json
from math import sin, cos, tau
from random import Random
from PIL import Image, ImageDraw
from draw_lords import Lord, scorpion, scorpion_tail, sting_pose, pincer

out = Path(__file__).resolve().parents[1] / 'assets_custom/fx/boss/sand'
out.mkdir(exist_ok=True)
frames = {}
ink, deep, clay, ochre, gold, pale, white = ['#'+s for s in
    '210f1f 502127 994124 cc762a fbb737 ffe786 fffff1'.split()]
rng = Random(440)

def strip(name, cells):
    w,h=cells[0].size
    page=Image.new('RGBA',(w*len(cells),h))
    for i,cell in enumerate(cells):
        page.paste(cell,(w*i,0))
    frames[name]=len(cells)
    page.save(out/(name+'.png'))

def poses():
    bodies, tails, claws = [], [], []
    for i in range(8):
        c=Lord(0,i,2)
        scorpion(c,False)
        bodies.append(c.image().crop((4,44,348,250)))
        c=Lord(0,i,2)
        scorpion_tail(c,sting_pose(c),(-8,-40),'ff8e32')
        tails.append(c.image().crop((42,48,254,204)))
        c=Lord(0,i,0)
        pincer(c,(-75,-100),(-8,-100),1.57,.72*(1-i/7),1,'fff18c')
        claws.append(c.image().crop((88,56,264,216)))
    strip('scarabbody',bodies)
    strip('scartail',tails)
    strip('scarclaw',claws)

def effect(name,i,n):
    im=Image.new('RGBA',(80,80))
    d=ImageDraw.Draw(im)
    phase=tau*i/n
    def gem(x,y,r):
        for color,k in zip([ink,deep,'#144376','#228fe7','#99ffff',white],[1,.84,.72,.52,.33,.15]):
            d.ellipse((x-r*k,y-r*k,x+r*k,y+r*k),color)
            x-=.45
            y-=.7
    def sand(x,y,r):
        for color,k in zip([ink,deep,clay,ochre,gold,pale],[1,.93,.8,.63,.4,.2]):
            d.ellipse((x-r*k,y-r*k,x+r*k,y+r*k),color)
            x-=r*.085
            y-=r*.115
    def grains(x,y,w,h,count):
        for j in range(count):
            a=rng.random()*tau
            k=rng.random()**.5
            u,v=x+w*k*cos(a),y+h*k*sin(a)
            z=rng.choice([1,1,2,3])
            d.rectangle((u,v,u+z,v+z),rng.choice([deep,ochre,gold,pale,white]))
    if name in ('mound','dust','burst'):
        for j in range(24):
            a=tau*j/24
            u=(j*.36+i/n)%1
            x=39+(24+u*10)*cos(a)
            y=54+10*sin(a)-u*(38 if name=='burst' else 14)
            sand(x,y,2+4*(1-u))
        if name=='mound':
            for j in range(11):
                x=12+j*5
                sand(x,52-13*sin(j*.31)+4*sin(phase+j),8+3*sin(phase-j))
        grains(39,39,37,30,80)
    elif name in ('needle','sting','ray'):
        y=40+int(sin(phase)*2)
        for j in range(18):
            x=(j*11+i*6)%58
            dy=rng.choice([-1,1])*rng.randint(3,15)
            d.line((x,y+dy,x+rng.randint(3,16),y+dy*.65),rng.choice([gold,pale,clay]),2)
        for h,c in [(13,ink),(10,clay),(7,gold),(4,white)]:
            d.polygon([(3,y),(24,y-h),(76,y),(24,y+h)],c)
        if name=='needle':
            gem(23,y,7)
        if name=='sting':
            d.polygon([(11,y-20),(35,y-10),(19,y-9)],pale,ink)
            d.polygon([(11,y+20),(35,y+10),(19,y+9)],gold,ink)
        if name=='ray':
            grains(39,y,35,16,95)
    elif name=='ball':
        sand(40,40,32)
        for j in range(9):
            a=phase+j*2.4
            sand(40+24*cos(a),40+24*sin(a),6+2*sin(a))
        grains(40,40,31,31,80)
        for j in range(3):
            angle=phase*57+120*j
            d.arc((20,20,60,60),angle,angle+72,pale,3)
    elif name=='rock':
        d.polygon([(11,65),(16,23),(30,5),(55,8),(64,20),(71,68),(46,77),(21,73)],deep,ink,3)
        d.polygon([(16,63),(19,24),(32,9),(53,11),(60,21),(43,68)],ochre)
        d.polygon([(20,22),(31,9),(52,11),(59,21),(42,26)],pale)
        d.polygon([(43,27),(60,22),(64,64),(42,69)],clay)
        d.line([(27,24),(24,60),(36,67)],gold,3)
        for y in [31,44,57]:
            d.line([(32,y),(42,y+6),(55,y-2)],deep,4)
            d.line([(32,y),(42,y+6),(55,y-2)],pale if i%3==y%3 else gold,2)
        grains(39,68,31,7,27)
    elif name=='shell':
        for j in range(6):
            a=tau*j/6
            x,y=39+28*cos(a),39+28*sin(a)
            sand(x,y,9)
            gem(x,y,4+2*sin(phase+a))
    elif name=='whirl':
        for j in range(6):
            for k in range(18):
                a=phase+tau*j/6+k*.074
                r=35-k*1.6
                x,y=39+r*cos(a),39+r*sin(a)
                d.ellipse((x-2,y-2,x+2,y+2),[clay,ochre,gold,pale][k%4])
        grains(40,40,34,34,52)
    return im

for key in ('mound','dust','burst','needle','sting','ray','ball','rock','shell','whirl'):
    n=6 if key=='mound' else 8
    strip('scar'+key,[effect(key,i,n) for i in range(n)])
poses()
(out/'frames.json').write_text(json.dumps(frames,indent=2)+'\n')
