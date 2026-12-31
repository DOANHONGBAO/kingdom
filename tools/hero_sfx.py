"""Original Kingdom one-shot effects. Rebuild with Python + NumPy."""
from pathlib import Path
import wave
import numpy as np

OUT = Path(__file__).resolve().parents[1] / "assets_custom/sfx"
RATE = 24000
rng = np.random.default_rng(331)
t = np.arange(RATE // 2) / RATE


def envelope(start, length, attack):
    a = np.clip((t-start)/length, 0, 1)
    return (1-np.exp(-a*length/attack)) * (1-a)**3


def sweep(start, length, high, low, attack=.002):
    x = np.maximum(0,t-start)
    rate = 6/length
    phase = low*x + (high-low)*(1-np.exp(-rate*x))/rate
    return np.sin(2*np.pi*phase)*envelope(start,length,attack)


def air(start, length, center, width, attack=.008):
    # Bandpass a fresh burst of noise, then contour it in time.
    bins = np.fft.rfftfreq(len(t),1/RATE)
    weight = np.exp(-((bins-center)/width)**2)
    weight[0] = 0
    noise = np.fft.irfft(np.fft.rfft(rng.normal(size=len(t)))*weight)
    return noise/noise.std()*envelope(start,length,attack)


def sparks(start, length, n):
    return sum(air(start+rng.uniform(0,length),.014,rng.uniform(1500,5100),900,.0006)
               for _ in range(n))


def steel(start, pitch):
    return sum(sweep(start,.32/k,pitch*k*1.006,pitch*k,.001)/k
               for k in (1,1.69,2.63,3.81))


def rush(start=0):
    return air(start,.26,740,610,.03)+.48*air(start+.034,.19,2300,1400,.02)


def save(name, mix, length):
    a = mix[:round(length*RATE)].copy()
    a -= a.mean()
    a = np.tanh(a * .15 / np.sqrt(np.mean(a*a)))
    a *= .80 / np.max(np.abs(a))
    a[:24] *= np.linspace(0,1,24)
    a[-240:] *= np.linspace(1,0,240)
    with wave.open(str(OUT/(name+'.wav')), 'wb') as f:
        f.setparams((1,2,RATE,0,'NONE','not compressed'))
        f.writeframes((a*32767).astype('<i2').tobytes())


def render():
    # String release, blade singing against a guard, roaring ignition.
    save('bow', sweep(0,.18,520,135)+.6*air(0,.07,3800,1700)+rush(.014)
         +.32*sweep(.025,.16,2250,800,.01),.23)
    save('dawn', 1.6*rush()+.62*steel(.049,1290)+.8*sweep(.045,.19,430,91),.36)
    save('inferno', 1.5*air(0,.4,290,255,.021)+.48*air(.02,.34,1300,980,.016)
         +.76*sweep(.008,.25,236,55)+.32*sparks(.045,.21,16),.39)
    # Two rapid passes, a hammer strike with a delayed electric crack, reverse suction.
    save('twin', rush()+.85*rush(.088)+.52*sweep(0,.11,2350,480)
         +.5*sweep(.089,.13,670,2550),.30)
    save('thunder', sweep(0,.38,205,44)+.7*air(0,.37,160,115)
         +.45*steel(.016,760)+.45*sparks(.018,.125,16)+.43*air(.094,.24,550,440),.42)
    save('siphon', rush()[::-1][np.arange(len(t))-5500]+.64*sweep(.045,.28,90,510,.065)
         +.75*sweep(.202,.22,440,64)+.35*air(.20,.12,1200,720),.43)
    save('cannon', sweep(0,.155,1510,92)+.7*air(0,.086,1990,1390)
         +.66*sweep(.014,.20,285,56)+.24*steel(.076,1910),.23)
    save('forest-step', rush()+.47*air(.05,.31,3530,1050,.04)+.16*sparks(.015,.22,20),.34)
    save('charge', rush()+.42*steel(.024,870)+.34*steel(.117,1092)+.6*sweep(.1,.23,185,64),.39)
    save('flame-step', rush()+1.1*air(0,.39,375,340,.05)+.18*sparks(.09,.22,25),.39)
    save('vanish', rush()+.65*sweep(0,.19,1460,127,.015)+.3*sweep(.15,.22,210,1680,.03),.36)
    save('storm-step', rush()+.5*sparks(0,.19,19)+sweep(.043,.35,138,42)+.44*air(.09,.27,177,100),.39)
    save('swarm', sum(air(j*.074,.14,720+130*j,475,.018) for j in range(4))
         +.28*sweep(.09,.24,2450,830,.04),.37)
    save('jet', air(0,.42,770,660,.012)+.65*sweep(0,.31,97,630,.018)
         +.33*air(.048,.26,3300,1710),.39)
    save('scout', air(0,.16,1880,1250)+sweep(0,.083,750,237),.16)
    save('mortar', sweep(0,.28,243,65)+air(.01,.26,425,295),.28)
    save('guard', rush()+.4*steel(.026,1550),.24)


if __name__ == '__main__':
    render()
