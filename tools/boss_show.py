"""Films a boss fight of the dev build with its sounds.

python tools/boss_show.py OUT STAGE ROOM BAR SHOTS ONLY [--exe Kingdom] [--from N] [--music track.ogg] [--mp4]
Room 2 is the sub-boss and room 3 the main boss. BAR counts from 0. SHOTS are pictures at 15 a second. ONLY is the
cast of that bar, -1 for all of them, -2 to stay near, -3 to lose the bar after a second, -4 to die then.
Writes OUT.png, twelve moments with the middle of the screen enlarged, and with --mp4 also OUT.mp4 with the sounds.
Needs a screen (Linux without one: xvfb is used), NumPy, Pillow and ffmpeg.
"""

import argparse
import os
import shutil
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
RATE = 44100


def load(file):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", str(file), "-f", "f32le", "-ar", str(RATE), "-ac", "1", "-"], capture_output=True, check=True).stdout
    return np.frombuffer(raw, "<f4")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("out")
    p.add_argument("scene", nargs=5, type=int)
    p.add_argument("--exe", default=ROOT / "build/dev/Kingdom")
    p.add_argument("--from", dest="first", type=int, default=0)
    p.add_argument("--music")
    p.add_argument("--mp4", action="store_true")
    a = p.parse_args()
    out = Path(a.out).resolve()
    with tempfile.TemporaryDirectory() as folder:
        cmd = [str(Path(a.exe).resolve()), "--duel", *map(str, a.scene)]
        if os.name == "posix" and not os.environ.get("DISPLAY"):
            cmd = ["xvfb-run", "-a", "-s", "-screen 0 1280x720x24", *cmd]
        done = subprocess.run(cmd, cwd=folder, capture_output=True, text=True)
        if done.returncode:
            raise SystemExit(done.stderr[-2000:])
        shots = sorted(Path(folder).glob("duel*.png"))[a.first:]
        sheet = Image.new("RGB", (4 * 480, 3 * 270))
        for i in range(12):
            shot = Image.open(shots[(len(shots) - 1) * i // 11]).convert("RGB").crop((240, 150, 1040, 600))
            sheet.paste(shot.resize((480, 270), Image.LANCZOS), (i % 4 * 480, i // 4 * 270))
        sheet.save(out.with_suffix(".png"))
        sounds = [q.split() for q in (Path(folder) / "sounds.txt").read_text().splitlines()]
        print(f"{len(shots)} pictures;", " ".join(f"{float(s[0]):.1f}:{s[1].rsplit('.', 1)[0]}" for s in sounds))
        if not a.mp4:
            return
        start = a.first / 15
        length = len(shots) / 15
        mix, known = np.zeros((int((length + .5) * RATE), 2), np.float32), {}
        for at, name, volume, pitch, pan in sounds:
            file = ROOT / "assets_custom/sfx" / name
            if not file.exists():
                file = ROOT / "assets_custom/sfx/boss" / name
            x = known.setdefault(name, load(file))
            x = np.interp(np.arange(0, len(x), float(pitch)), np.arange(len(x)), x) * float(volume)
            i = int((float(at) - start) * RATE)
            if i < 0 or i >= len(mix):
                continue
            x = x[:len(mix) - i]
            mix[i:i + len(x), 0] += x * min(1, 2 * float(pan))
            mix[i:i + len(x), 1] += x * min(1, 2 - 2 * float(pan))
        if a.music:
            tune = load(a.music)[:len(mix)] * .5
            mix[:len(tune)] += tune[:, None]
        sound = Path(folder) / "mix.f32"
        np.clip(mix[:int(length * RATE)], -1, 1).astype("<f4").tofile(sound)
        for i, shot in enumerate(shots):
            shutil.move(shot, Path(folder) / f"take{i:04d}.png")
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-framerate", "15", "-i", f"{folder}/take%04d.png", "-f", "f32le", "-ar", str(RATE), "-ac", "2", "-i", sound,
                        "-vf", "scale=960:540:flags=lanczos", "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "24", "-c:a", "aac", "-b:a", "128k",
                        "-movflags", "+faststart", str(out.with_suffix(".mp4"))], check=True)


if __name__ == "__main__":
    main()
