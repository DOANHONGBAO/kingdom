"""Eight-frame ice effects. Local coordinates face east."""
from math import sin, cos, tau
from pathlib import Path
from random import Random
import json
from PIL import Image, ImageDraw

out = Path(__file__).resolve().parents[1] / 'assets_custom/fx/boss/dragon'
out.mkdir(exist_ok=True)
frames = {}
ink, dark, blue, cyan, snow, white = ['#'+s for s in
    '111333 243573 326fc0 53d4ed c0f9ff ffffff'.split()]


def crystal(d,x,y,a,l,w):
    def pt(u,v):
        return round(x+u*cos(a)-v*sin(a)),round(y+u*sin(a)+v*cos(a))
    base,left,right,tip=pt(-3,0),pt(l*.26,-w),pt(l*.3,w),pt(l,0)
    d.polygon([base,left,tip,right],dark)
    d.polygon([base,left,tip],cyan)
    d.polygon([pt(l*.22,0),right,tip],blue)
    d.line([base,left,tip,right,base],ink,2)
    d.line([pt(l*.14,-1),pt(l*.88,0)],white)
    d.line([pt(l*.26,-w+2),pt(l*.63,-w*.4)],snow)


def cell(name,i):
    rng=Random(517+i)
    im=Image.new('RGBA',(64,64))
    d=ImageDraw.Draw(im)
    a=i*tau/8
    if name in ('shard','eye'):
        # A red halo: pale blue shards vanish on the snow.
        glow=(255,52,40) if name=='shard' else (82,223,255)
        for r in range(26,4,-2):
            d.ellipse((32-r,32-r,32+r,32+r),(*glow,170-6*r))
        if name=='shard':
            crystal(d,4,32,0,57,16+3*cos(a))
        else:
            d.line((9,32,55,32),snow,2)
            d.line((32,11,32,53),white,2)
            d.ellipse((26,26,38,38),white)
    elif name in ('spike','wall'):
        d.ellipse((2,44,62,61),ink)
        for j in [-2,2,-1,1,0]:
            l=(55-abs(j)*11)*(min(1,(i+1)/5) if name=='spike' else 1)
            crystal(d,31+j*7,54,-tau/4+j*.15,l,10 if name=='spike' else 15)
        if name=='wall':
            for k in range(i//3):
                x=20+18*k
                d.line([(x,20),(x+5,30),(x-1,35),(x+8,47)],ink,3)
    elif name=='ball':
        for x,y,r,c in [(32,32,31,ink),(32,32,28,blue),(31,29,26,cyan),(29,25,21,snow),(24,21,13,white)]:
            d.ellipse((x-r,y-r,x+r,y+r),c)
        for j in range(17):
            b=j*2.4+a
            r=6+j*1.25
            x,y=32+cos(b)*r,32+sin(b)*r
            d.arc((x-4,y-4,x+4,y+4),i*45,i*45+140,blue if j%3 else white,2)
    elif name=='tail':
        for j in range(10):
            x,y=6+j*5,40-j*2+4*sin(a+j*.5)
            crystal(d,x,y,-1.1,17+j,6)
            d.ellipse((x-6,y-6,x+6,y+6),blue,ink,2)
            d.line((x-3,y-3,x+2,y-4),snow,2)
    elif name in ('mist','burst','ice'):
        for j in range(26):
            b=j*2.4
            r=(j*7+i*3)%28
            x,y=32+r*cos(b),32+r*sin(b)
            if name=='mist':
                d.line((x-9,y,x+7,y),rng.choice([cyan,white,blue,snow]),rng.randrange(1,4))
            elif name=='burst':
                crystal(d,x,y,b,8,3)
            else:
                d.line([(x,y),(x+5,y-5),(x+7,y-3),(x+11,y-7)],snow if j%2 else cyan)
    else:
        for k in range(2):
            x=12+20*k+int(4*sin(a))
            for w,c in [(12,ink),(8,'#fb493b'),(3,'#fff7bc')]:
                d.line([(x,12),(x+16,32),(x,52)],c,w)
    return im


for name in ('eye','shard','spike','wall','ball','mist','burst','ice','tail','arrow'):
    page=Image.new('RGBA',(512,64))
    for i in range(8):
        page.paste(cell(name,i),(64*i,0))
    frames['wyrm'+name]=8
    page.save(out/('wyrm'+name+'.png'))
(out/'frames.json').write_text(json.dumps(frames,indent=2)+'\n')
