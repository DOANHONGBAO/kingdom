"""Effects and sounds of single bosses. python tools/draw_manners.py [style ...] [--sheet out.png]

Each style has a file in tools/manners with two functions:
  atlas()  returns an RGBA PIL image for assets_custom/fx/boss/<style>.png, or None
  sounds() returns {voice: samples} for assets_custom/sfx/boss/<style>_<voice>.ogg
--sheet draws what was made: the wave and the spectrum of every sound, to judge them by eye.
Needs NumPy, Pillow and ffmpeg. Everything is computed, nothing is sampled.
"""

import importlib.util
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / "manners"))
import kit  # noqa: E402


def picture(x, name, note):
    w, h = 300, 150
    img = Image.new("RGB", (w, h + 60), (16, 16, 24))
    n, size = len(x), 1024
    starts = np.linspace(0, max(1, n - 1), w).astype(int)
    padded = np.concatenate([np.zeros(size // 2), x, np.zeros(size)])
    spec = np.abs(np.fft.rfft([padded[i:i + size] * np.hanning(size) for i in starts]))
    rows = np.geomspace(50, 14000, h)[::-1]
    picked = spec[:, np.clip((rows / kit.RATE * size).astype(int), 0, size // 2)].T
    v = np.clip((20 * np.log10(picked + 1e-6) + 30) / 60, 0, 1)
    img.paste(Image.fromarray(np.stack([v ** .8 * 255, v ** 2 * 230, (np.sin(v * 3) * .5 + .1) * 180], -1).clip(0, 255).astype(np.uint8)), (0, 0))
    draw = ImageDraw.Draw(img)
    for i in range(w):
        part = x[int(n * i / w):max(int(n * i / w) + 1, int(n * (i + 1) / w))]
        draw.line((i, h + 38 - 20 * part.max(), i, h + 38 - 20 * part.min()), (120, 220, 200))
    draw.text((4, 2), f"{name}  {note}", (255, 255, 255))
    return img


def main():
    args = sys.argv[1:]
    sheet = args[args.index("--sheet") + 1] if "--sheet" in args else None
    if sheet:
        i = args.index("--sheet")
        del args[i:i + 2]
    pictures = []
    for style in args or sorted(p.stem for p in (HERE / "manners").glob("*.py") if p.stem != "kit"):
        spec = importlib.util.spec_from_file_location(f"manner_{style}", HERE / "manners" / f"{style}.py")
        own = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(own)
        if (img := own.atlas()) is not None:
            file = kit.ROOT / f"assets_custom/fx/boss/{style}.png"
            file.parent.mkdir(parents=True, exist_ok=True)
            img.save(file, optimize=True)
            print(f"{file.name}: {img.width}x{img.height}, {file.stat().st_size // 1024} KB")
        for voice, x in own.sounds().items():
            x, size = kit.save(style, voice, x)
            spectrum = np.abs(np.fft.rfft(x)) ** 2
            middle = float((spectrum * np.fft.rfftfreq(len(x), 1 / kit.RATE)).sum() / spectrum.sum())
            note = f"{len(x) / kit.RATE:.2f} s, {kit.loudness(x):.0f} dB, middle {middle:.0f} Hz"
            print(f"  {style}_{voice}: {note}, {size // 1024} KB")
            pictures.append(picture(x, f"{style} {voice}", note))
    if sheet and pictures:
        out = Image.new("RGB", (4 * 304, (len(pictures) + 3) // 4 * 214))
        for i, p in enumerate(pictures):
            out.paste(p, (i % 4 * 304, i // 4 * 214))
        out.save(sheet)


if __name__ == "__main__":
    main()
