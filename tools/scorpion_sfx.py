"""Dry sand, rattling joints, stone and ringing brass. Order follows Scorpion::Move."""
from spell_sfx import Field, OUT

for m,(hz,wind,span) in enumerate([(1540,.45,.39),(420,.91,.57),(2070,.31,.24),
        (840,.49,1.2),(265,.78,.36),(510,.58,.49),(980,.4,.78),
        (165,.77,.51),(360,.7,.85),(745,.43,.68),(205,1.45,.92)]):
    for release in (0,1):
        n=2*m+release
        length=span if release else wind
        f=Field(length+.1,470+n)
        if not release:
            f.noise(0,length,.68,hz,hz*.67,length*.49,1)
            f.bend(.01,length,.24,hz*.28,hz*.97,.04,1.6,1)
            f.fragments(0,length*.82,9,hz*1.6,.13)
        elif m==3:
            for j in range(18):
                if 7<=j<11:
                    continue
                f.bend(j*.067,.07,.74,1100+j*32,310,.002)
                f.noise(j*.067,.08,.53,2230,1500)
        elif m in (5,6,9):
            for j in range(4):
                t=j*.043
                f.bend(t,.38,.48,hz*(1+j*.52),hz*(.73+j*.51))
                f.noise(t,.15,.65,2170,1800)
            f.bend(.12,.3,.8,215,48)
        else:
            f.noise(0,span,.86,hz*1.52,hz,.009,2)
            f.noise(0,span*.83,.49,3280,1970,.025)
            f.bend(0,span,.83,1620 if m==2 else 245,75 if m!=4 else 41)
            f.fragments(.02,span*.81,17,hz*2,.18)
        name=f'sand-{n:02}'
        f.save(name,.34,3)
        (OUT/f'spell-{name}.wav').replace(OUT/f'{name}.wav')
