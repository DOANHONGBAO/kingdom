"""Gương ngân, nhớt bật và pha lê dội. Hai âm mỗi đòn rồi ba âm dội."""
from spell_sfx import Field, OUT

for n in range(21):
    move,release=divmod(n,2)
    pitch=[1120,250,165,430,310,1480,205,820,640,1680,2250][move]
    length=.8 if not release and n<18 else (.95 if n==3 else .42)
    f=Field(length+.18,740+n)
    if n in (1,11,15,17,19,20):
        for k in (1,1.49,2.04,2.68):
            f.bend(0,length,.32/k,k*pitch*1.04,k*pitch,.002,2,9)
        f.fragments(.01,.16,14 if n==17 else 6,pitch*2,.21)
    elif n in (3,5,18):
        f.noise(0,length,.67,770 if n==3 else 290,480,.012,1.8)
        f.bend(0,length,.56,260,51,.007,2,3)
        f.fragments(.03,length*.7,9,1100,.1)
    elif release:
        for i in range(4):
            f.bend(.04*i,.23,.4/(i+1),pitch*(1+i*.5),pitch*(.38 if n==13 else 2.2),.01,2,2)
        f.noise(.02,.22,.36,390,280)
    else:
        f.bend(0,length,.27,pitch*.45,pitch*1.45,.18,1.4,1)
        f.noise(0,length,.31,pitch,430,.25,1.4)
        f.fragments(.02,.45,6,pitch*2,.12)
    name=f'slime-{n:02}'
    f.save(name,.32,3)
    (OUT/f'spell-{name}.wav').replace(OUT/f'{name}.wav')
