"""Shared by the files of this folder: sound synthesis with NumPy, and helpers for the atlases.

Every sound of a boss is computed here from oscillators, noise and filters. Nothing is sampled or downloaded.
A sound is a float array at RATE. Build layers, add() them, and return them from sounds() without fades or
levels: save() trims, fades and levels them all alike.
"""

import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from draw_boss_fx import Cell, TONES, noise as value_noise  # noqa: E402,F401  For the atlases.

RATE = 32000
# What the game asks for, the longest it may be in seconds, and its loudness (RMS of the loudest quarter of a second, in dB).
VOICES = {"tell": (.9, -21), "blow": (.8, -15), "wave": (1.3, -16), "shot": (.45, -19), "ray": (.9, -18),
          "blast": (.8, -17), "roar": (2.0, -14), "fall": (3.0, -14)}


def t(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def curve(seconds, *points):
    """A line through (time, value) points, in seconds."""
    return np.interp(t(seconds), [p[0] for p in points], [p[1] for p in points])


def decay(seconds, half, attack=.003):
    """Rises within attack, then halves every `half` seconds."""
    x = t(seconds)
    return np.minimum(1, x / max(attack, 1e-4)) * .5 ** (x / half)


def osc(freq, seconds=None, shape="sine", phase=0.):
    """freq: a number with seconds, or an array of the pitch at each sample. shape: sine, tri, saw, square."""
    f = np.full(int(seconds * RATE), float(freq)) if np.isscalar(freq) else np.asarray(freq, float)
    p = np.cumsum(f) / RATE + phase
    if shape == "sine":
        return np.sin(2 * np.pi * p)
    if shape == "tri":
        return 4 * np.abs((p % 1) - .5) - 1
    # Harmonics below half the rate only, or it would hiss.
    top, out, k = max(float(f.max()), 1.), np.zeros(len(f)), 1
    while k * top < RATE * .45 and k < 60:
        out += np.sin(2 * np.pi * p * k) / k
        k += 2 if shape == "square" else 1
    return out * (1.27 if shape == "square" else .64)


def noise(seconds, seed=1):
    return np.random.default_rng(seed).uniform(-1, 1, int(seconds * RATE))


def band(x, low=0., high=16000., soft=.25):
    """Keeps the frequencies between low and high, with soft edges measured in octaves."""
    n = len(x)
    f = np.maximum(np.fft.rfftfreq(2 * n, 1 / RATE), 1e-3)
    g = np.ones(len(f))
    if low > 0:
        g /= 1 + (low / f) ** (2 / soft)
    if high < RATE / 2:
        g /= 1 + (f / high) ** (2 / soft)
    return np.fft.irfft(np.fft.rfft(x, 2 * n) * g, 2 * n)[:n]


def sweep(x, points, wide=1.):
    """A band-pass whose middle moves through (time, Hz) points. wide is its width in octaves."""
    n, size, hop = len(x), 1024, 256
    padded = np.concatenate([np.zeros(size), x, np.zeros(size)])
    win, out, total = np.hanning(size), np.zeros(len(padded)), np.zeros(len(padded))
    f = np.maximum(np.fft.rfftfreq(size, 1 / RATE), 1.)
    for i in range(0, len(padded) - size, hop):
        mid = np.exp(np.interp((i - size / 2) / RATE, [p[0] for p in points], np.log([p[1] for p in points])))
        g = np.exp(-.5 * (np.log2(f / mid) / (wide / 2)) ** 2)
        out[i:i + size] += np.fft.irfft(np.fft.rfft(padded[i:i + size] * win) * g, size) * win
        total[i:i + size] += win ** 2
    return (out / np.maximum(total, 1e-3))[size:size + n]


def modes(seconds, partials, strike=.002):
    """A struck body: (Hz, loudness, half-life) for each of its tones. Metal, bone, glass, bells, stone."""
    x = t(seconds)
    out = sum(a * np.sin(2 * np.pi * f * x + i) * .5 ** (x / h) for i, (f, a, h) in enumerate(partials))
    return out * np.minimum(1, x / strike)


def drive(x, amount):
    """Warm distortion. 1 is little, 8 is a lot."""
    return np.tanh(x * amount) / np.tanh(amount)


def space(x, seconds=.5, wet=.25, dark=3000., seed=9):
    """A hall behind the sound, which grows longer by that much."""
    tail = band(noise(seconds, seed), 120, dark) * .5 ** (t(seconds) / (seconds / 5))
    n = len(x) + len(tail)
    room = np.fft.irfft(np.fft.rfft(x, 2 * n) * np.fft.rfft(tail, 2 * n), 2 * n)[:n]
    room *= np.abs(x).max() / max(np.abs(room).max(), 1e-9)
    return np.concatenate([x, np.zeros(n - len(x))]) + wet * room


def grains(seconds, make, times, seed=5):
    """Scatters many small sounds. make(rng) returns one of them, times are their starts in seconds."""
    rng, out = np.random.default_rng(seed), np.zeros(int(seconds * RATE))
    for at in times:
        g, i = make(rng), int(at * RATE)
        if 0 <= i < len(out):
            out[i:i + len(g)] += g[:len(out) - i]
    return out


def add(*layers):
    """Mixes layers. A layer is an array, or (array, gain), or (array, gain, start in seconds)."""
    parts = [(q, 1., 0.) if isinstance(q, np.ndarray) else (*q, 1., 0.)[:3] if len(q) == 1 else (q[0], q[1], q[2] if len(q) > 2 else 0.) for q in layers]
    out = np.zeros(max(int(at * RATE) + len(x) for x, _, at in parts))
    for x, gain, at in parts:
        i = int(at * RATE)
        out[i:i + len(x)] += gain * x
    return out


def loudness(x):
    n = int(.25 * RATE)
    power = np.convolve(np.pad(x, (0, max(0, n - len(x)))) ** 2, np.ones(n) / n, "valid")
    return 10 * np.log10(power.max() + 1e-12)


def level(x, voice):
    longest, loud = VOICES[voice]
    x = band(np.asarray(x, float), 38, 14500)
    heard = np.flatnonzero(np.abs(x) > np.abs(x).max() * .012)
    x = x[heard[0]:min(heard[-1] + 1, heard[0] + int(longest * RATE))].copy()
    out = min(len(x) // 2, int((.25 if voice in ("roar", "fall", "wave") else .06) * RATE))
    x[-out:] *= np.linspace(1, 0, out) ** 1.5
    for _ in range(4):  # A soft ceiling costs a little loudness, so more than once.
        x *= 10 ** ((loud - loudness(x)) / 20)
        x = np.where(np.abs(x) > .6, np.sign(x) * (.6 + .3 * np.tanh((np.abs(x) - .6) / .3)), x)
    return x


def save(style, voice, x):
    x = level(x, voice)
    file = ROOT / f"assets_custom/sfx/boss/{style}_{voice}.ogg"
    file.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "f32le", "-ar", str(RATE), "-ac", "1", "-i", "-", "-map_metadata", "-1", "-fflags", "+bitexact",
                    "-c:a", "libvorbis", "-q:a", "2", str(file)], input=x.astype("<f4").tobytes(), check=True)
    return x, file.stat().st_size
