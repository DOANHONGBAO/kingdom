"""Import only the three user-provided 100px animation sheets for the local game."""

from pathlib import Path
from zipfile import ZipFile
import struct

ROOT = Path(__file__).resolve().parents[1]
PACKS = [
    (
        "Tiny RPG Character Asset Pack 01 v2.0 -Free Soldier&Orc.zip",
        (("Orc", 800, 600), ("Soldier", 900, 700)),
    ),
    (
        "Tiny RPG Character Asset Pack 02 v1.01-Free Demon_A&Blood Monster_A.zip",
        (("Demon_A", 800, 600),),
    ),
]


def run():
    target = ROOT / "assets_local/tiny"
    for name, actors in PACKS:
        source = ROOT / "asset" / name
        if not source.is_file():
            continue
        with ZipFile(source) as pack:
            for kind, width, height in actors:
                suffix = f"/Characters(100x100 split)/{kind}/{kind}/{kind}.png"
                (member,) = (
                    item for item in pack.infolist() if item.filename.endswith(suffix)
                )
                if member.file_size > 4_000_000:
                    raise ValueError(f"Unexpected size for {kind}")
                png = pack.read(member)
                if not png.startswith(b"\x89PNG\r\n\x1a\n") or struct.unpack(
                    ">II", png[16:24]
                ) != (width, height):
                    raise ValueError(f"Unexpected spritesheet format for {kind}")
                target.mkdir(parents=True, exist_ok=True)
                (target / f"{kind.lower()}.png").write_bytes(png)


if __name__ == "__main__":
    run()
