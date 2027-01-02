"""Mười một đòn, mỗi đòn có tiếng lấy đà và tiếng phát lực."""
from spell_sfx import Field, OUT

for move, pitch in enumerate((85, 640, 126, 435, 92, 154, 964, 274, 1380, 63, 102)):
    for release in (0, 1):
        n=move*2+release
        length=(2.6, .44, .65, .48, 1.16, 2.4, .24, 1.8, .45, .79, .92)[move] if release else .61
        f=Field(length+.24, 6100+n)
        if not release:
            f.bend(0,.6,.36,pitch*.55,pitch*1.45,.21,1.3,1)
            f.noise(.02,.56,.31,280+pitch,460,.28,1.6)
            if move in (1,6,8):
                f.fragments(.08,.33,6,2*pitch,.12)
        elif move in (0,5,7):
            for k in (1,1.018,1.5,2.03):
                f.bend(0,length,.25/k,pitch*k*1.4,pitch*k,.11,1.3,2)
            f.noise(0,length,.17,320,215,.15,2)
        elif move in (1,3,6,8):
            for k in (1,1.56,2.31):
                f.bend(0,length,.22/k,pitch*k*2,pitch*k*.57,.003,3,5)
            f.noise(0,length,.58,1320,940,.012,2.2)
            if move==8:
                f.fragments(0,.18,12,2320,.2)
                f.bend(0,.35,.62,186,47)
        else:
            f.bend(0,length,.6,pitch*2.2,38,.007,1.8,4)
            f.noise(.01,length,.81,370 if move==2 else 185,325,.05,1.6)
            f.fragments(.04,length*.7,12,740,.12)
        name=f'blacksun-{n:02}'
        f.save(name,.32,3)
        (OUT/f'spell-{name}.wav').replace(OUT/f'{name}.wav')
