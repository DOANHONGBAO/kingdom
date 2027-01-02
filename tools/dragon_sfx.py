"""Wind, cracking ice and the dragon's voice, ordered by Dragon::Move."""
from spell_sfx import Field, OUT

for m,(pitch,tell,span) in enumerate([
        (1440,1.3,.46),(530,.63,.45),(2310,.55,.18),(290,.55,1.65),(770,.55,.31),
        (380,1.1,.65),(1090,.8,2.2),(1860,.7,.55),(635,.8,2.9),(450,.8,.91),(165,1.3,.86)]):
    for release in (0,1):
        n=2*m+release
        length=span if release else tell
        f=Field(length+.18,510+n)
        if not release:
            f.noise(0,length,.43,pitch,pitch*.7,length*.6,1)
            f.fragments(.01,length*.75,7,2200+pitch,.12)
            f.bend(.01,length,.19,pitch*.38,pitch*1.3,length*.32,1.3,1)
        elif m in (0,9,10):
            for k in (1,1.5,2.1,3.07):
                f.bend(0,span,.36/k,185*k,52*k,.04,1.7,2)
            f.noise(.01,span,.8,345,310,.04,2)
            f.noise(.04,span,.35,1580,1260,.05)
        elif m in (2,7):
            f.noise(0,span,.82,2860,1900)
            f.fragments(.01,span*.53,12,pitch,.29)
            f.bend(0,span,.72,790,82)
        elif m==3:
            for i in range(13):
                f.noise(i*.115,.2,.6,185+i*10,135,.03)
                f.bend(i*.115,.13,.38,126,54)
        else:
            f.noise(0,span,.9,pitch,pitch*.83,span*.25,1.2)
            f.noise(.01,span,.48,3210,2420,span*.37,1.4)
            f.bend(.01,span,.34,pitch*.88,78,span*.12,2)
            f.fragments(.01,span*.79,15,2950,.18)
        name=f'dragon-{n:02}'
        f.save(name,.32,3)
        (OUT/f'spell-{name}.wav').replace(OUT/f'{name}.wav')
