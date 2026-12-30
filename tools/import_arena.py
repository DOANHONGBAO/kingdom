"""Read only named sprite frames from the user's local GameMaker archive (Windows)."""

import bz2
import json
import mmap
import pathlib
import struct
import subprocess
from collections import defaultdict
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / "assets_local/arena"
BUILD = ROOT / "build/arena-art"
TARGET = {
    "thorns": 741,
    "broken": 746,
    "eye": 637,
    "deadwood": 661,
    "rubble": 652,
    "tuft": 920,
    "grass": 916,
    "ruin": 693,
    "fence": 723,
    "oak": 1093,
    "pine": 1097,
    "shrub": 1099,
    "stone": 1073,
    "mill": 1067,
    "house": 1031,
    "palm": 964,
    "grave": 728,
    "basalt": 811,
    "idol": 818,
    "snowpine": 1096,
    "hero": 5344,
    "enemy0": 4995,
    "enemy1": 4529,
    "enemy2": 5002,
    "enemy3": 5573,
    "enemy4": 4768,
    "enemy5": 5502,
    "enemy6": 5167,
    "enemy7": 4679,
    "enemy8": 5486,
    "boss0": 4788,
    "boss1": 4575,
    "boss2": 4615,
    "ally0": 5104,
    "ally1": 5130,
    "ally2": 5222,
    "ally3": 5344,
    "ally4": 4695,
    "ally5": 4541,
    "fireball": 1578,
    "impact": 1334,
    "bolt": 4921,
    "knight": 4862,
    "mage": 5216,
    "saber": 5812,
}


def extract(d):
    def u(p):
        return struct.unpack_from("<I", d, p)[0]

    chunks = {}
    if d[:4] != b"FORM":
        raise ValueError("Expected GameMaker FORM")
    i = 8
    while i < len(d):
        chunks[d[i : i + 4]] = i + 8
        i += 8 + u(i + 4)

    def item(k, n):
        table = chunks[k]
        if not 0 <= n < u(table):
            raise ValueError("Unexpected table size")
        return u(table + 4 + 4 * n)

    sprites = {}
    requests = defaultdict(list)
    for key, index in TARGET.items():
        p = item(b"SPRT", index)
        name = d[u(p) : d.find(b"\0", u(p))].decode()
        if not name.startswith("spr_") or u(p + 56) != 0xFFFFFFFF or u(p + 60) != 3:
            raise ValueError(name)
        frames = u(p + 84)
        if not 0 < frames <= 32:
            raise ValueError(name)
        slots = []
        for n in range(frames):
            ref = u(p + 88 + 4 * n)
            x, y, w, h, l, t, tw, th, fw, fh, page = struct.unpack_from("<11H", d, ref)
            if (w, h) != (tw, th) or not (
                0 < w <= 1280
                and 0 < h <= 720
                and l + w <= fw <= 1280
                and t + h <= fh <= 720
            ):
                raise ValueError(name)
            requests[page].append((key, n, x, y, w, h))
            slots.append([l, t, w, h, None])
        sprites[key] = slots
    for page, indices in requests.items():
        p = item(b"TXTR", page)
        length, width, height, _, pos = struct.unpack_from("<5I", d, p + 8)
        if d[pos : pos + 4] != b"2zoq" or width > 4096 or height > 4096:
            raise ValueError("Unsupported texture page")
        raw = bz2.BZ2Decompressor().decompress(
            d[pos + 12 : pos + length], 128 * 1024 * 1024
        )
        if raw[:4] != b"fioq" or struct.unpack_from("<HH", raw, 4) != (width, height):
            raise ValueError("Page header")
        rgba = subprocess.run(
            [BUILD / "qoi.exe", str(width * height)],
            input=raw[12:],
            stdout=subprocess.PIPE,
            check=True,
        ).stdout
        texture = Image.frombytes("RGBA", (width, height), rgba)
        for key, n, x, y, w, h in indices:
            if x + w > width or y + h > height:
                raise ValueError(key)
            sprites[key][n][4] = texture.crop((x, y, x + w, y + h))
        del texture, rgba, raw
    meta = {}
    for key, frames in sprites.items():
        x = min(a[0] for a in frames)
        y = min(a[1] for a in frames)
        w = max(a[0] + a[2] for a in frames) - x
        h = max(a[1] + a[3] for a in frames) - y
        sheet = Image.new("RGBA", (w * len(frames), h))
        for i, (l, t, _, _, im) in enumerate(frames):
            sheet.paste(im, (i * w + l - x, t - y))
        sheet.save(OUT / (key + ".png"))
        meta[key] = len(frames)
    (OUT / "frames.json").write_text(json.dumps(meta, indent=2))
    print("Imported", len(meta), "local animations and backgrounds")


if __name__ == "__main__":
    BUILD.mkdir(exist_ok=True, parents=True)
    OUT.mkdir(exist_ok=True, parents=True)
    subprocess.run(
        [
            "g++",
            "-std=c++20",
            "-O3",
            ROOT / "tools/arena_qoi.cpp",
            "-o",
            BUILD / "qoi.exe",
        ],
        check=True,
    )
    with next((ROOT / "The-King-Is-Watching-AnkerGames").rglob("data.win")).open(
        "rb"
    ) as f:
        with mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
            extract(data)
