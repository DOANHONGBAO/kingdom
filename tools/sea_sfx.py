"""Original filtered surf and resonances for Kingdom, 24 kHz mono."""
from spell_sfx import Field, OUT


def sea():
    for index, name in enumerate(("arms", "tide", "pull", "spear", "flood", "lash")):
        wet = Field((1.2, 2.1, 2.4, 1.93, 3.6, 1.05)[index], 751 + index)
        wet.noise(0, .73, .48, 650, 580, .08)
        wet.bend(0, .58, .44, 125 + index * 39, 61, .04, 2)
        if name == "arms":
            for t in (.14, .37, .68):
                wet.bend(t, .27, .47, 164, 543, .01)
                wet.noise(t, .43, .48, 810, 620)
                wet.fragments(t, .24, 13, 866, .18)
        elif name == "tide":
            wet.noise(.04, 2.05, .91, 262, 180, .65, 1.2)
            wet.noise(.54, 1.45, .74, 1260, 795, .2, 1.6)
            wet.fragments(.65, 1.03, 44, 1310, .17)
        elif name == "pull":
            for k in range(5):
                wet.noise(.38*k, .86, .53, 300+38*k, 266, .17)
                wet.bend(.38*k, .8, .34, 476-48*k, 81, .06, 2, 3)
        elif name == "spear":
            for t in (0, .68, 1.61):
                wet.bend(t, .33, .53, 810, 88)
                wet.noise(t, .34, .37, 1170, 900)
                for freq in (522, 827, 1299):
                    wet.bend(t, .63, .22, freq*1.04, freq)
        elif name == "flood":
            wet.noise(0, 3.58, .97, 144, 114, .68, 1)
            for t in (.2, 1.15, 2.7):
                wet.noise(t, .87, .46, 750, 650, .16)
                wet.fragments(t, .69, 27, 535, .21)
        else:
            wet.bend(.07, .64, .32, 70, 315, .17, 1)
            wet.noise(.47, .49, .75, 580, 540, .15)
            wet.bend(.72, .32, .72, 260, 56)
        wet.save("sea-"+name, .36, 3.5)
        (OUT / f"spell-sea-{name}.wav").replace(OUT / f"sea-{name}.wav")


def currents():
    # Duration, resonant sweep, spray band and onset for each movement.
    for i,(name,span,start,end,band,rise) in enumerate([
        ("fin",.44,124,377,670,.12), ("splash",.55,320,72,1420,.01),
        ("inhale",.49,152,650,890,.16), ("spit",.26,870,125,2680,.003),
        ("gurgle",.44,162,481,455,.04), ("pop",.33,932,84,1840,.002),
        ("skim",.54,92,306,425,.18), ("wake",.94,227,62,1210,.08),
        ("boil",.69,118,360,344,.12), ("breach",.63,260,45,935,.01)]):
        wet=Field(span+.22,1253+i)
        wet.noise(0,span,.52,band,band*.69,rise,1.45)
        wet.bend(0,span,.65,start,end,rise,2,4)
        if name in ("fin","splash","wake","breach"):
            for j in range(3):
                wet.noise(j*span*.21,span*.54,.45,band*(1+.4*j),band*.6,.024)
                wet.fragments(j*span*.21,span*.24,11,962,.16)
        elif name in ("boil","gurgle","pop"):
            for j in range(5):
                wet.bend(span*j*.15,.13,.38,start+j*67,end+j*108,.004,2)
        else:
            wet.noise(.02,span*.87,.46,band*1.8,band*.35,rise,1)
        wet.save("sea-"+name,.36,3.5)
        (OUT / f"spell-sea-{name}.wav").replace(OUT / f"sea-{name}.wav")


def breakers():
    for i,(name,span) in enumerate([("surge",.78),("rise",.64),("coil",4.2),("rain",.58)]):
        wet=Field(span+.2,3811+i)
        if name=="coil":
            wet.noise(0,span,.44,320,190,.24,1)
            for j in range(14):
                f=340+(j%5 if j//5%2==0 else 4-j%5)*155
                wet.noise(.28*j,.47,.48,f,f*.64,.12,1.7)
                wet.bend(.28*j,.45,.16,f*.75,f*1.2,.08,2)
        elif name=="surge":
            wet.bend(0,.72,.64,365,57,.025,2)
            for j in range(5):
                wet.noise(.09*j,.36,.55,460+j*410,380+j*230,.04,2)
                wet.fragments(.09*j,.21,11,845,.12)
        elif name=="rise":
            wet.bend(0,.4,.8,182,42)
            wet.noise(0,.6,.9,790,750,.01,2)
            wet.fragments(.02,.43,45,1340,.21)
        else:
            for j in range(9):
                wet.bend(j*.045,.18,.27,990+j*120,262+j*34,.004,3)
            wet.noise(.14,.44,.65,1640,1100,.17,1.2)
        wet.save("sea-"+name,.36,3.5)
        (OUT / f"spell-sea-{name}.wav").replace(OUT / f"sea-{name}.wav")


if __name__ == "__main__":
    breakers()
    currents()
    sea()
