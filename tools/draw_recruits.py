"""Original 48x32 pixel recruits and combat strips. Run with Pillow and NumPy."""
import json
from math import sin, cos, tau
from pathlib import Path
from PIL import Image, ImageDraw
from spell_sfx import Field, OUT

cast = Path(__file__).resolve().parents[1]/'assets_custom/cast'
frames = json.loads((cast/'frames.json').read_text())
ink='#120f21'
metal='#7189a4'
steel='#bed4df'
white='#fff5cd'
brass='#bd7033'
gold='#ffd16a'
leather='#754037'
shade='#342436'


def unit(id,k,evo):
    im=Image.new('RGBA',(48,32))
    d=ImageDraw.Draw(im)
    a=k*tau/8
    step=round(2*sin(a)) if k<8 else 0
    hit=[0,1,4,6,3,1][k-8] if 8<=k<14 else 0
    bob=int(abs(step)==2)+int(hit>3)
    base,mid,bright=[('#183457','#247ead','#80edfc'),('#611837','#bf3033','#ff8651'),
                     ('#59313a','#b76a32','#ffe384'),('#202254','#3359b6','#79caff'),
                     ('#302641','#666078','#c7c8da'),('#452135','#a02b28','#ff7343')][id-41]
    trim,glint=(gold,white) if evo else (metal,steel)
    def p(c,*pts,border=ink):
        d.polygon([(x,y+bob) for x,y in pts],c,border)
    def l(c,*pts,w=1):
        d.line([(x,y+bob) for x,y in pts],c,w)
    def o(c,x,y,w,h,edge=ink):
        d.ellipse([x-w,y-h+bob,x+w,y+h+bob],c,edge)
    def staff(x,y,u,v):
        l(ink,(x,y),(u,v),w=4)
        l(brass,(x,y),(u,v),w=2)
        l(gold,(x,y),(u,v))
    # Swing the two feet out of phase. Back cloak and mail overlap the greaves.
    for i in [-1,1]:
        x=22+i*(4+step)
        y=29-bob-(2 if i*step<0 else 0)
        p(shade,(x-2,21),(x+2,21),(x+2,y-2),(x+4,y),(x+4,y+1),(x-3,y+1))
        l(leather,(x-1,24),(x+1,24),w=2)
        l(trim,(x-1,26),(x+1,26))
    p(base,(21,10),(12,15),(6+step,25),(12,23),(13,27),(23,22))
    l(mid,(18,13),(12,19),(10+step,22),w=2)
    l(bright,(16,15),(12,18))
    p(base,(17,13),(27,13),(30,24),(25,23),(23,26),(16,24))
    p(mid,(18,14),(26,14),(25,22),(20,22))
    l(brass,(17,21),(27,20),w=2)
    l(gold,(20,21),(22,21))
    o(shade,23,10,7,7)
    p('#a55e41',(21,9),(30,10),(29,15),(23,15))
    l('#ffd298',(24,12),(29,12))
    if id in (41,44):
        p(mid,(17,8),(14,4),(7,5),(3,10),(10,8),(7,12),(14,9))
        l(bright,(5,8),(10,5),(14,5))
    if id==45:
        p('#99533e',(17,13),(22,16),(24,21),(19,22),(14,18))
        l('#f7975b',(16,16),(19,17))
        p(mid,(14,13),(15,5),(18,1),(20,4),(26,4),(30,8),(34,9),(32,12),(26,10),(22,11),(19,16),(18,13),(14,17))
        l(bright,(17,7),(20,5),(25,5),(29,8))
        l(gold,(26,8),(27,8))
        l(white,(27,11),(28,12))
    else:
        p(mid if id!=46 else metal,(15,12),(15,7),(19,3),(25,3),(29,6),(30,10),(32,11),(24,11),(20,14))
        l(bright if id!=46 else steel,(17,8),(20,5),(24,5))
        l(glint,(17,10),(29,9))
        l(trim,(22,4),(23,8))
        if id==42:
            p(mid,(12,10),(30,8),(34,10),(12,12))
            l(bright,(13,10),(29,9))
        if id==44:
            p(steel,(20,9),(11,2),(12,6),(9,5),(13,10),(17,13))
            l(white,(12,4),(17,8))
        if id==41:
            p(metal,(20,10),(31,10),(29,15),(24,17),(20,15))
            l(ink,(21,12),(29,11),w=2)
            l(bright,(24,12),(28,11))
            for x in [24,26,28]: l(ink,(x,14),(x,15))
        if id==46:
            p(mid,(19,11),(25,14),(31,13),(32,19),(29,17),(28,23),(25,21),(23,24),(19,19))
            l(bright,(21,14),(23,18),(23,21))
            l(bright,(26,15),(27,19))
            l('#f7ac5f',(23,13),(26,15),(31,14))
        if evo:
            p(gold,(18,7),(16,1),(21,4),(23,0),(25,4),(29,2),(28,7))
            l(white,(19,5),(26,5))
            o(mid,23,5,1,1,None)
    o(base,17,17,5,4)
    l(trim,(13,17),(15,14),(19,14),(21,16))
    l(glint,(15,15),(18,15))
    if id==41:
        x=29+hit if k!=14 else 14
        y=12 if k!=14 else 17
        p(trim,(x-7,y+2),(x,y-1),(x+7,y+2),(x+5,y+12),(x,y+17),(x-6,y+12))
        p(mid,(x-5,y+3),(x,y+1),(x+5,y+3),(x+4,y+10),(x,y+14),(x-4,y+10))
        l(bright,(x-4,y+4),(x,y+2))
        l(glint,(x,y+4),(x,y+11),w=2)
        l(glint,(x-3,y+7),(x+3,y+7))
    elif id==42:
        p(mid,(23,18),(36,17),(37,25),(33,28),(23,26))
        for x in [24,28,32,35]: l(gold,(x,19),(x+1,25))
        o('#f9bf71',30,18,7,2)
        l(gold,(24,25),(32,27),(36,25))
        for x,y,h in [(19,17,hit),(34,14,6-hit)]:
            staff(x,y,x+6,10+h)
            o(gold,x+6,10+h,2,2)
    elif id==43:
        p(steel,(22,22),(32,7+hit),(40,12+hit),(31,26))
        p(abyss,(24,22),(32,10+hit),(38,14+hit),(31,25))
        for y in [0,5]:
            l(trim,(29-y//2,13+y+hit),(36-y//2,17+y+hit),w=2)
        o(brass,36,10+hit,5,3)
        o(ink,36,10+hit,3,1)
        o(metal,32,25,5,5)
        o(gold,32,25,2,2)
    elif id==44:
        y=12+hit
        staff(6+hit,25,35+hit,y)
        p(glint,(31+hit,y+1),(34+hit,y-3),(41+hit,y-3),(36+hit,y+2))
        l(trim,(33+hit,y),(38+hit,y-2))
        p(mid,(30+hit,y+1),(32+hit,y+7),(29+hit,y+5),(27+hit,y+9))
    elif id==45:
        for x,y in [(12,12+hit),(33,11+6-hit)]:
            staff(x-4,26,x,y)
            p(metal,(x-5,y-2),(x,y),(x+6,y-1),(x+4,y+5),(x-1,y+3),(x-5,y+4))
            l(glint,(x+5,y),(x+4,y+4))
            l(glint,(x-5,y-1),(x-5,y+3))
    else:
        y=10+2*hit
        staff(20,24,35,y)
        p(metal,(29,y-3),(34,y-6),(42,y+1),(37,y+6))
        l(glint,(30,y-3),(34,y-5),(40,y))
        l(ink,(32,y-1),(37,y+4))
        l(trim,(34,y-1),(37,y),(36,y+2))
    if id!=41:
        o(leather,21,20,3,3)
        l(trim,(19,18),(22,18))
    return im


def strip(key,tiles):
    w,h=tiles[0].size
    im=Image.new('RGBA',(len(tiles)*w,h))
    for i,tile in enumerate(tiles): im.paste(tile,(w*i,0))
    im.save(cast/(key+'.png'),optimize=True)
    frames[key]=len(tiles)


def action(key,k):
    im=Image.new('RGBA',(96,96))
    d=ImageDraw.Draw(im)
    if key=='shell':
        d.polygon([(14,9),(50,25),(71,53),(36,59)],'#ff6125')
        d.ellipse((26,26,72,72),'#364361',ink,5)
        d.arc((30,30,67,67),180,275,gold,5)
    elif key=='move44':
        tip=min(95,67+10*k)
        d.polygon([(48,48),(tip-7,44),(tip,48),(tip-7,52)],'#70cbff')
        d.line((51,48,tip,48),white)
    else:
        aura=key in ('beat','sight')
        color={'beat':'#ff9938','sight':'#ffe48d','move41':'#76ecff','move45':'#a0ecff','move46':'#b2a7ff'}[key]
        r=43+k%3 if aura else 19+5*k
        if aura: d.ellipse((48-r,48-r,48+r,48+r),color+'12')
        n=8 if aura else 1 if key=='move41' else 3
        for j in range(n):
            a=j*tau/n+(0 if key=='move41' else k*.23)
            w=.25 if aura else 1
            pts=[(48+r*cos(a+w*(i/9-1)),48+r*sin(a+w*(i/9-1))) for i in range(19)]
            d.line(pts,ink,3)
            d.line(pts,color,2)
            d.line(pts[8:14],white)
            if key=='move46':
                x,y=pts[5]
                d.line((x,y,x-4,y+5,x+3,y+7,x-2,y+11),color,2)
    return im


def sounds():
    for i,name in enumerate(['buckler','drum','howitzer','lance','axes','hammer']):
        s=Field(.75,632+i)
        if i in (0,3,5):
            s.noise(0,.28,.4,1100 if i!=5 else 340,530)
            for freq in [(306,691,1311),(450,914,1580),(117,294,527)][i//3 if i!=5 else 2]:
                s.bend(.065,.42,.25,freq*1.06,freq)
        if i==1:
            for t in [0,.22]:
                s.bend(t,.45,.7,183,74)
                s.noise(t,.25,.21,317,280)
        if i==2 or i==5:
            s.bend(.06,.4,.71,173,55)
            s.noise(.06,.62,.6,292,220)
        if i in (3,4):
            for t in ([0] if i==3 else [0,.2,.39]):
                s.noise(t,.29,.6,900,700,.09)
                s.bend(t,.31,.28,560,153,.06)
        s.save(name,.22)
        (OUT/('spell-'+name+'.wav')).replace(OUT/(name+'.wav'))


if __name__=='__main__':
    abyss='#223751'
    for id in range(41,47):
        for evo in [False,True]:
            strip(('evo' if evo else 'ally')+str(id),[unit(id,k,evo) for k in range(15)])
    for key in ['beat','sight','shell','move41','move44','move45','move46']:
        strip(key,[action(key,k) for k in range(6)])
    (cast/'frames.json').write_text(json.dumps(frames,indent=1)+'\n')
    sounds()
