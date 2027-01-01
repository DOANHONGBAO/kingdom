"""Original pixel effects for the Eclipse Reaper. Run from the repository root."""
import json
from math import sin, cos, pi
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
from draw_lords import reaper
from lordkit import cell, MOVE, CALL, SOLE

OUT = Path(__file__).resolve().parents[1] / "assets_custom/fx/boss/scythe"
OUT.mkdir(exist_ok=True)
ink, shade, plum, violet, lilac, silver, white = (
    "#100c20", "#251b43", "#57367f", "#a45bde", "#eeafff", "#b2caed", "#fffce6")
frames = {}


def strip(name, cells):
    w,h = cells[0].size
    sheet = Image.new("RGBA",(w*len(cells),h))
    for i,im in enumerate(cells):
        assert im.size == (w,h)
        sheet.paste(im,(w*i,0))
    sheet.save(OUT / (name+".png"),optimize=True)
    frames[name] = len(cells)


def edge(im):
    mask = im.getchannel("A").filter(ImageFilter.MaxFilter(3))
    base = Image.new("RGBA",im.size,ink)
    base.putalpha(mask)
    return Image.alpha_composite(base,im)


def skull(d,x,y,r,eyes):
    d.ellipse((x-r,y-r,x+r,y+r-1),silver,ink)
    d.ellipse((x-r+1,y-r+1,x+r-2,y+1),white)
    d.rectangle((x-r+2,y+1,x+r-2,y+r+1),silver)
    for s in [-1,1]:
        u=x+s*(r//2)
        d.ellipse((u-2,y-1,u+2,y+2),shade)
        d.point((u,y+1),eyes)
        d.line((x+s,y+r-1,x+s,y+r+1),plum)
    d.point((x,y+3),ink)


def blade(i,kind):
    mid=64
    im=Image.new("RGBA",(128,128))
    d=ImageDraw.Draw(im)
    # A bent haft, iron bindings, hooked blade, bone socket and runic inlay.
    for width,col,dx in [(7,ink,0),(4,"#94604b",0),(1,"#efb579",-1)]:
        d.line([(55+dx,116),(62+dx,66),(64+dx,19)],col,width)
    for y in [28,34,52,69,74,96,102,108]:
        x=64-max(0,y-36)//9
        d.line((x-4,y,x+3,y+1),silver,2)
    d.polygon([(49,16),(60,18),(65,9),(71,16),(83,19),(94,25),(105,36),(111,50),(112,67),
               (107,81),(105,62),(100,50),(91,40),(79,34),(65,33),(57,37),(58,30),(46,30),(54,24)],plum)
    d.polygon([(66,17),(81,20),(94,27),(103,36),(109,51),(110,67),(107,76),(106,56),(99,43),(89,34),(68,27)],silver)
    d.line([(65,15),(83,19),(96,27),(105,38),(111,52),(111,69),(107,79)],white,3)
    for x,y in [(77,25),(86,28),(94,33)]:
        d.line([(x-2,y-2),(x+2,y),(x-2,y+2)],violet,2)
    skull(d,64,23,8,"#ff274f")
    d.polygon([(50,113),(60,114),(54,123)],lilac)
    im=edge(im).rotate(-45*i,resample=Image.Resampling.NEAREST)
    trail=Image.new("RGBA",im.size)
    d=ImageDraw.Draw(trail)
    for j in range(5):
        a=i*45-115-j*19
        hue=[violet,"#ff614d","#7e74ee","#cc4776"][kind]
        d.arc((6+j*2,6+j*2,122-j*2,122-j*2),a-55,a+12,hue,3 if j==0 else 1)
    if kind==1:
        for j in range(12):
            a=j*pi/6+i*pi/24
            x,y=64+60*cos(a),64+60*sin(a)
            d.polygon([(x-2,y),(x,y-3),(x+2,y),(x,y+3)],white)
    return Image.alpha_composite(trail,im)


def soul(i):
    im=Image.new("RGBA",(42,32))
    d=ImageDraw.Draw(im)
    for k,col in enumerate([shade,plum,violet,lilac]):
        for j in range(3):
            y=9+7*j
            pts=[(x,y+int((28-x)*.17*sin(x*.23+i*pi/3+j*2))) for x in range(2+k*4+j%2*3,30)]
            d.line(pts,col,9-2*k)
    skull(d,29,15,9,"#ff274f")
    d.ellipse((27,20,31,23+i%3),shade)
    return edge(im)


def moon(i):
    im=Image.new("RGBA",(128,128))
    d=ImageDraw.Draw(im)
    for j,col in enumerate([ink,plum,violet,silver,white]):
        pts=[(64-26*(y/57)**2-(1-y*y/3250)*(17-4*j),64+y) for y in range(-57,58)]
        d.line(pts,col,7 if j<4 else 3)
    for j in range(7):
        y=(j*17+i*3)%108-54
        x=57-26*(y/57)**2
        d.line([(x-2,y+61),(x+1,y+64),(x-2,y+67)],white,2)
    return edge(im)


def veil(i,cloak=False):
    im=Image.new("RGBA",(84,80))
    d=ImageDraw.Draw(im)
    for j in range(14):
        a=i*pi/4+j*7
        x=42+int(17*sin(j*33)+5*cos(a))
        y=66-(j*17+3*i)%55
        d.ellipse((x-9,y-8,x+9,y+10),ink if j%2 else shade)
    d.polygon([(15,69),(24,46),(22,26),(31,15),(39,5),(45,12),(55,16),(61,32),
               (58,46),(71,72),(55,66),(50,74),(40,68),(30,76),(31,65)],plum if cloak else shade,ink,2)
    d.polygon([(27,32),(34,21),(44,16),(56,27),(56,39),(45,50),(35,45)],ink)
    d.line([(24,35),(28,23),(40,8),(45,14),(54,17),(60,31)],violet,2)
    for x in [25,34,50,58]:
        d.line([(x,48),(x+int(4*sin(i*.785+x)),63),(x-3,69)],violet if cloak else plum,2)
    if cloak:
        skull(d,43,32,10,lilac)
        for j in range(7):
            d.line([(35,41+j*4),(20,38+j*5),(2+j%3*4,42+j*4+4*sin(i+j))],violet if j%2 else shade,3)
    return edge(im)


def seal(i,k):
    im=Image.new("RGBA",(96,96))
    d=ImageDraw.Draw(im)
    colors=[lilac,violet,"#ffdf77","#ff7858"]
    for j in range(3+k):
        a=360*j/(3+k)+i*45
        d.arc((7,7,89,89),a,a+310/(3+k),ink,5)
        d.arc((8,8,88,88),a,a+310/(3+k),colors[k],2)
        x,y=48+39*cos(a*pi/180),48+39*sin(a*pi/180)
        d.polygon([(x-5,y),(x,y-8),(x+5,y),(x,y+8)],shade,white)
        d.line((x,y-4,x,y+4),colors[k],2)
    if k==1:
        d.ellipse((22,22,74,74),ink,lilac,2)
        d.arc((20,20,76,76),i*45,i*45+120,white,3)
    return im


for k,name in enumerate(["deathloop","deathmill","deathhunt","deathsweep"]):
    strip(name,[blade(i,k) for i in range(8)])
for k,name in enumerate(["deathcopy","deathnight","deathdoom","deathcut"]):
    strip(name,[seal(i,k) for i in range(8)])
strip("deathsoul",[soul(i) for i in range(6)])
strip("deathmoon",[moon(i) for i in range(8)])
strip("deathmist",[veil(i) for i in range(8)])
strip("deathecho",[veil(i,True) for i in range(8)])
for row,name in [(MOVE,"deathfree"),(CALL,"deathcall")]:
    cells=[]
    for i in range(8):
        im=Image.fromarray(cell((lambda c:reaper(c,False),row,i,1)))
        x,y=im.width//2,im.height-SOLE
        tile=im.crop((x-126,y-220,x+126,y+12))
        assert im.getbbox()[1]>=y-220
        cells.append(tile)
    strip(name,cells)
(OUT/"frames.json").write_text(json.dumps(frames,indent=2)+"\n")
