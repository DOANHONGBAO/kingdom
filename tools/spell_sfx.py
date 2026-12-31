"""Original Kingdom one-shot sound design. Run with Python 3 and NumPy."""
from pathlib import Path
import wave

import numpy as np

RATE = 24000
OUT = Path(__file__).resolve().parents[1] / "assets_custom/sfx"


class Field:
    """Layer short noise transients, resonant bodies and their early reflections."""

    def __init__(self, seconds, seed):
        self.samples = np.zeros(round(seconds * RATE))
        self.rng = np.random.default_rng(seed)

    def layer(self, start, length, gain, attack, signal, decay=3):
        first = round(start * RATE)
        out = self.samples[first:first + round(length * RATE)]
        t = np.arange(len(out)) / RATE
        env = -np.expm1(-t / attack) * (1 - t / length) ** decay
        out += gain * env * signal(t)

    def noise(self, start, length, gain, center, width, attack=.003, decay=3):
        def band(t):
            frequencies = np.fft.rfftfreq(len(t), 1 / RATE)
            shape = np.exp(-((frequencies - center) / width)**2)
            shape *= 1 - np.exp(-(frequencies / 39)**4)
            a = np.fft.irfft(np.fft.rfft(self.rng.normal(size=len(t))) * shape, n=len(t))
            return a / a.std()
        self.layer(start, length, gain, attack, band, decay)

    def bend(self, start, length, gain, high, low, attack=.002, decay=3, speed=6):
        def chirp(t):
            k = speed / length
            phase = low*t - (high-low)*np.expm1(-t*k)/k
            return np.sin(2*np.pi*phase)
        self.layer(start, length, gain, attack, chirp, decay)

    def fragments(self, start, spread, count, pitch, gain):
        for _ in range(count):
            at = start + spread*self.rng.random()**1.5
            freq = pitch*self.rng.uniform(.52, 1.8)
            length = self.rng.uniform(.04, .21)
            power = gain*self.rng.uniform(.35, 1)
            self.noise(at, .033, power, freq, freq*.6, .0007)
            self.bend(at, length, power, freq*1.08, freq, .0008)

    def save(self, name, peak, drive=2.4):
        a = self.samples
        a -= a.mean()
        for delay, weight in ((.031, .15), (.074, -.12), (.138, .08)):
            n = round(RATE*delay)
            a[n:] += a[:-n]*weight
        a = np.tanh(a / (drive*a.std()))
        a[:36] *= np.linspace(0, 1, 36)
        a[-600:] *= np.linspace(1, 0, 600)
        a *= peak / np.max(np.abs(a))
        with wave.open(str(OUT / f"spell-{name}.wav"), "wb") as f:
            f.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
            f.writeframes(np.rint(a*32767).astype("<i2").tobytes())


def frost():
    s = Field(1.375, 207)
    s.noise(0, 1.21, .97, 520, 430, .24, 1.7)
    s.noise(.04, .98, .56, 1620, 820, .29, 1.3)
    s.bend(.01, .94, .27, 340, 1060, .2, 1.2, 1.4)
    # Wind first, then successive fans of ice at 16 fps.
    for i, frame in enumerate((5, 8, 11, 14)):
        t = frame/16
        s.noise(t, .22, .33, 2250, 1420, .001)
        s.bend(t, .30, .38, 236, 66)
        for j, freq in enumerate((769, 1321, 2210)):
            f = freq*(1 + .09*i)
            s.bend(t + .005*j, .49, .24/(j+1), f*.89, f, .004, 2, 20)
    s.fragments(.29, .68, 28, 2070, .16)
    s.noise(.58, .75, .23, 690, 520, .12, 1.3)
    s.save("freeze", .36, 3.7)

    s = Field(.73, 15)
    s.noise(0, .35, .65, 960, 770)
    s.noise(.007, .17, .51, 3000, 1300, .001)
    s.fragments(0, .14, 21, 1430, .34)
    s.fragments(1/12, .43, 27, 2400, .17)
    s.save("shatter", .35, 4)


def meteor():
    s = Field(10/14, 401)
    # Accelerating approach. Reverse the whole envelope, not the pitch alone.
    s.noise(0, .71, 1, 510, 430, .06, 1.35)
    s.noise(0, .67, .3, 1900, 980, .08, 1.3)
    s.bend(0, .71, .56, 190, 1360, .06, 1.3, 2.4)
    s.samples = s.samples[::-1].copy()
    s.save("meteor-fall", .06, 2.8)

    s = Field(14/18, 218)
    s.bend(0, .48, 1, 168, 57, .003, 2, 15)
    s.noise(0, .11, .47, 1140, 930, .001)
    s.noise(.008, .69, .82, 146, 125, .012)
    s.noise(2/18, .6, .39, 440, 275, .018)
    s.fragments(4/18, .27, 11, 315, .14)
    s.save("meteor-hit", .089, 2.6)


def storm():
    s = Field(1.5, 311)
    s.noise(0, 1.5, .61, 410, 290, .26, 1.1)
    s.noise(.03, 1.44, .17, 1480, 1030, .25, 1.3)
    # Distant thunder rolling across the cloud, no metallic hammer transients.
    for frame, gain in ((1, .56), (2, .84), (4, .58), (5, .4)):
        s.noise(frame/6, .67, gain, 80+frame*7, 68, .046, 1.9)
        s.noise(frame/6+.05, .58, .24, 245, 137, .04)
    s.save("storm", .24, 3.2)

    s = Field(.58, 614)
    for t, vol in ((0, 1), (.013, .54), (1/20, .77), (3/20, .43)):
        s.noise(t, .082, vol, 1680, 1310, .0006)
        s.noise(t+.003, .24, vol*.94, 350, 202)
    s.noise(.042, .53, .56, 156, 120, .014, 2)
    s.fragments(.035, .1, 8, 2030, .2)
    s.noise(.009, .19, .71, 2600, 1310, .001)
    s.noise(.094, .22, .36, 1020, 560, .001)
    s.save("bolt", .074, 3.2)


def quake():
    s = Field(1.875, 527)
    s.noise(0, 1.85, .83, 82, 53, .08, 1.2)
    s.noise(.021, 1.7, .32, 255, 180, .14, 1.6)
    for frame in (1, 3, 5, 9, 14, 21):
        t = frame/16
        s.noise(t, .166, .37, 790, 580, .001)
        s.bend(t, .38, .58, 126, 49, .006, 2)
        s.fragments(t, .18, 6, 431, .26)
    for frame in (8, 13, 17, 22):
        s.noise(frame/16, .45, .47, 124, 76, .01, 2)
        s.fragments(frame/16, .22, 7, 167, .31)
    s.fragments(.29, 1.28, 53, 917, .145)
    s.noise(.43, 1.38, .31, 112, 92, .24, 1.15)
    s.save("quake", .34, 3.5)


def pit():
    s = Field(7/6, 79)
    s.noise(0, 1.16, .57, 238, 136, .085, 1.55)
    s.noise(.07, 1, .18, 995, 450, .24, 1.6)
    # Unstable formants sink toward a low beating drone.
    for freq, vol in ((64, .56), (68, .37), (128, .32), (310, .14), (537, .13)):
        s.bend(.01, 1.14, vol, freq*1.72, freq, .13, 1.35)
    s.bend(2/6, .7, .24, 490, 153, .025, 2)
    s.save("pit", .29, 3.6)


if __name__ == "__main__":
    for render in (frost, meteor, storm, quake, pit):
        render()
