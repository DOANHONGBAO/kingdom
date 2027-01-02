"""Vua slime pha lê. Mỗi ô hiệu ứng hướng sang phải."""
from math import sin, cos, tau
from pathlib import Path
import json
from PIL import Image, ImageDraw

root = Path(__file__).resolve().parents[1] / 'assets_custom'
out = root / 'fx/boss/slime'
out.mkdir(exist_ok=True)
frames = {}
ink, shadow, violet, pink, ice, gold = ('#170c29','#44106b','#9328db','#ff68de','#fff2ff','#ffdf68')


def shard(d,x,y,a,h,w):
    def p(u,v):
        return round(x+u*cos(a)-v*sin(a)),round(y+u*sin(a)+v*cos(a))
    base,l,tip,r=p(0,0),p(.37*h,-w),p(h,0),p(.37*h,w)
    d.polygon([base,l,tip,r],shadow)
    d.polygon([base,l,p(.45*h,0),tip],violet)
    d.polygon([l,p(.45*h,0),tip],pink)
    d.line([base,l,tip,r,base],ink,3)
    d.line([p(.22*h,-.37*w),p(.38*h,-.7*w),p(.78*h,-.21*w)],ice,2)
    d.line([p(.43*h,.2*w),p(.37*h,.78*w)],'#c489ff',2)


def cell(name,i):
    im=Image.new('RGBA',(64,64))
    d=ImageDraw.Draw(im)
    a=tau*i/8
    if name in ('gem','drop'):
        for r in range(32,22,-1):
            d.ellipse((32-r,32-r,32+r,32+r),(255,4,34,20+(32-r)*18))
        if name=='gem':
            shard(d,7,32,0,50,20)
            d.polygon([(23,27),(30,32),(23,38),(19,32)],gold)
        else:
            w,h=round(20+3*cos(a)),round(21-4*cos(a))
            for j,c in [(0,ink),(4,shadow),(7,violet)]:
                d.ellipse((32-w+j,32-h+j,32+w-j,32+h-j),c)
            d.arc((18,32-h+6,46,32+h-5),190,285,pink,5)
            d.ellipse((22,21,28,25),ice)
            d.arc((21,23,43,44),28,88,'#61ecff',2)
        x,y=round(35+11*cos(a)),round(25+9*sin(a))
        d.line((x-5,y,x+5,y),ice,2)
        d.line((x,y-6,x,y+6),ice,2)
    elif name=='mirror':
        for k in (-1,1):
            shard(d,32,59,-tau/4+k*.55,32,10)
        shard(d,32,61,-tau/4,58,17)
        d.line([(23,40),(37,22),(30,34),(41,28)],ice,2)
        d.line((25,20+i*3,38,14+i*3),gold,2)
    elif name=='spike':
        for k in (-1,1):
            shard(d,9,32,k*.6,31,9)
        shard(d,6,32,0,51+4*sin(a),13)
    elif name=='trail':
        for j in range(3):
            d.ellipse((3+3*j,16+3*j,60-3*j,49-3*j),[shadow,violet,'#ba69e9'][j])
        for k in range(4):
            x,y=round(30+17*cos(a+k*2)),round(31+8*sin(a+k))
            d.ellipse((x,y,x+5,y+3),pink)
    elif name=='burst':
        for k in range(12):
            b=k*tau/12
            r=3+2*i
            shard(d,32+r*cos(b),32+r*sin(b),b,12-i*.7,4)
    elif name=='seal':
        for k in range(8):
            b=k*tau/8+a/8
            shard(d,32+29*cos(b),32+29*sin(b),b+tau/2,12,5)
    else:
        for x in (5+i*2,26+i*2):
            for w,c in [(13,ink),(8,'#ff1532'),(3,gold)]:
                d.line([(x,10),(x+15,32),(x,54)],c,w)
    return im


def save(name,cells):
    w,h=cells[0].size
    page=Image.new('RGBA',(len(cells)*w,h))
    for i,im in enumerate(cells):
        page.paste(im,(i*w,0))
    frames['jelly'+name]=len(cells)
    page.save(out/('jelly'+name+'.png'))


for key in ('gem','drop','mirror','spike','trail','burst','seal','arrow'):
    save(key,[cell(key,i) for i in range(8)])

# Keep the original king's eyes, fists and crown. Anchor the new poses at the sole.
sheet=Image.open(root/'bosses/boss8w0.png').convert('RGBA')
for name in ('flat','long','left','right'):
    cells=[]
    for i in range(4):
        body=sheet.crop((198*i+36,26,198*i+162,118))
        if name in ('left','right'):
            d=ImageDraw.Draw(body)
            x,y=[(66,31),(65,36),(63,37),(61,35)][i]
            cut=x if name=='left' else x-18
            d.rectangle((cut,y-24,cut+17,y-1),fill=(0,0,0,0))
            d.line((cut,y,cut+17,y),ink,2)
            w,h=126,92
        else:
            w,h=(137+9*i,83-10*i) if name=='flat' else (144+21*i,87-7*i)
        im=Image.new('RGBA',(216,216))
        im.paste(body.resize((w,h),Image.Resampling.NEAREST),((216-w)//2,144-h))
        cells.append(im)
    save(name,cells)
(out/'frames.json').write_text(json.dumps(frames,indent=2)+'\n')
