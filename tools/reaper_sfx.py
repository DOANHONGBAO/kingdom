"""Synthesized breath, spectral voices and metal for the Eclipse Reaper."""
from spell_sfx import Field, OUT

# Order follows Reaper::Move. Each attack has one preparation and one release.
for index,(pitch,band,span) in enumerate([
        (246,720,1.72),(101,1150,.54),(286,550,1.28),(170,1370,.39),
        (84,385,1.81),(137,975,2.98),(329,730,1.43),(203,2010,.56),
        (69,280,2.35),(440,1430,1.7),(109,900,1.12)]):
    for release in (0,1):
        n=2*index+release
        length=span if release else [.5,.75,.45,.5,.55,.8,.7,.6,.45,2.6,.9][index]
        f=Field(length+.12,7700+n)
        if not release:
            f.noise(0,length,.65,band,band*.64,length*.35,1)
            if index!=1:
                f.bend(0,length,.28,pitch*.6,pitch*1.56,.08,1,1.1)
            if index in (0,5,7,10):
                f.fragments(.02,length*.63,9,band*1.6,.12)
            if index==9:
                for j in range(3):
                    f.bend(j*.8,.78,.49,784,570,.015)
        elif index in (0,5,10):
            for j in range(round(span*5)):
                gain=.26+.65*j/(span*5)
                f.noise(.19*j,.29,gain,band+j*55,band*.68,.048,1.8)
                f.bend(.19*j,.3,gain*.58,320,65,.03,2,2)
        elif index in (1,3,7):
            f.noise(0,span,.83,band,band*.81,.023,2)
            f.bend(0,span,.67,pitch*3,52,.01,3,2)
            if index==1:
                f.fragments(.045,.08,15,2770,.22)
        elif index in (2,6,8):
            for j in range(4):
                f.bend(.018*j,span,.42/(1+j),pitch*(j+1)*1.29,pitch*(j+1)*.72,.11,1.5,2)
            f.noise(0,span,.17,band,band*.61,.09,2)
        else:
            f.noise(0,.33,.35,band,band*.7)
            for mul in (1,2.03,2.76,4.19):
                f.bend(0,span,.48/mul,pitch*mul*1.05,pitch*mul,.009,1.7)
        name=f"reap-{n:02}"
        f.save(name,.25 if index==2 else .36,3)
        (OUT/f"spell-{name}.wav").replace(OUT/f"{name}.wav")
