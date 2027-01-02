"""Nhật hoa, vệ tinh và phù hiệu của Mặt trời đen. Mỗi dải có tám ô."""
from math import cos, sin, tau
from pathlib import Path
import json
from PIL import Image, ImageDraw

out = Path(__file__).resolve().parents[1] / 'assets_custom/fx/boss/blacksun'
out.mkdir(exist_ok=True)
ink, coal, red, flame, gold, white = '#16091f', '#391332', '#f20c32', '#ff5821', '#ffb822', '#fff8b4'


def cell(name, i):
    im = Image.new('RGBA', (80, 80))
    d = ImageDraw.Draw(im)
    a = i*tau/8

    def pt(b, r):
        return round(40+r*cos(b)), round(40+r*sin(b))

    def circle(r, color):
        d.ellipse((40-r, 40-r, 40+r, 40+r), color)

    def ray(b, start, end, width, color):
        d.polygon([pt(b,start),pt(b-width,(start+end)/2),pt(b,end),pt(b+width,(start+end)/2)],color)

    if name in ('orb','moon','star','spear'):
        for r in range(39,24,-1):
            circle(r,(255,0,18,16+(39-r)*13))
    if name in ('orb','moon'):
        for j in range(9):
            b=tau*j/9+a
            d.polygon([pt(b-.2,22),pt(b+.1,32),pt(b+.45,35+3*sin(a+j)),pt(b+.24,25)],flame)
        for r,c in [(28,ink),(24,flame),(22,white),(19,gold),(17,ink),(12,coal)]:
            circle(r,c)
        for j in range(3):
            b=j*120+i*45
            d.arc((15,15,65,65),b,b+45,white,3)
        if name=='moon':
            for j in range(4):
                b=j*tau/4+a
                ray(b,8,38,.29,ink)
                ray(b,11,34,.18,gold)
                ray(b,14,30,.07,white)
            circle(10,ink)
            circle(7,red)
            d.polygon([(34,40),(40,36),(46,40),(40,44)],white)
        else:
            d.arc((27,27,53,53),i*45,i*45+115,red,3)
            d.arc((31,31,49,49),i*45+16,i*45+74,flame,2)
    elif name in ('star','seal','crown'):
        n=5 if name=='star' else 16
        for j in range(n):
            b=j*tau/n-tau/4+(a*.125 if n>5 else 0)
            h=38 if n==5 else 35+4*sin(3*b+a)
            for off,col in [(0,ink),(3,red),(6,gold),(9,white)]:
                ray(b,0 if n==5 else 21,h-off*.64,(.31 if n==5 else .14)*(1-off/13),col)
        if n==5:
            for r,col in [(12,ink),(8,gold),(5,white)]: circle(r,col)
        else:
            for r,col,w in [(30,ink,4),(29,flame,2),(26,white,1)]:
                d.ellipse((40-r,40-r,40+r,40+r),outline=col,width=w)
            if name=='crown':
                for j in range(24):
                    b=tau*j/24
                    d.line([pt(b,27),pt(b+.1,32+6*sin(a+j)),pt(b+.22,33)],gold,2)
    elif name=='spear':
        for w,col in [(11,ink),(7,red),(4,gold),(2,white)]:
            d.line([(4,40),(61,40)],col,w)
        for off,col in [(0,ink),(4,flame),(7,white)]:
            d.polygon([(77-off,40),(32+off,19+off),(39+off,40),(32+off,61-off)],col)
        ray(0,0,27,.42,coal)
        ray(0,6,21,.22,gold)
    elif name=='arrow':
        for x in (7+i,36+i):
            for w,c in [(14,ink),(9,red),(4,white)]:
                d.line([(x,15),(x+21,40),(x,65)],c,w)
    else:
        for j in range(7):
            b=tau*j/7+a
            d.polygon([pt(b-.64,13),pt(b,28),pt(b+.63,37),pt(b+.4,18)],ink)
            d.polygon([pt(b-.42,13),pt(b,25),pt(b+.55,33),pt(b+.31,16)],flame)
        for r,col in [(22,ink),(19,red),(15,flame),(11,gold),(6,white)]: circle(r,col)
    return im


frames={}
for name in ('orb','moon','star','seal','crown','spear','arrow','fire'):
    strip=Image.new('RGBA',(640,80))
    for i in range(8):
        strip.paste(cell(name,i),(80*i,0))
    strip.save(out/f'sol{name}.png')
    frames['sol'+name]=8
(out/'frames.json').write_text(json.dumps(frames,indent=2)+'\n')
