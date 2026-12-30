"""Read selected UI sprites from a local Unity install into ignored PNGs.

Run from the repository root on Windows:
    uv venv --python 3.12 build/art-tools
    uv pip install --python build/art-tools/Scripts/python.exe UnityPy==1.26.2
    build/art-tools/Scripts/python.exe tools/import_arena_ui.py

Keep the PNGs local. No game executable, audio, or script object is needed.
"""

from pathlib import Path

import UnityPy


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (
    ROOT / "Booster-Pack-Heroes-AnkerGames/Booster Pack Heroes/Booster Pack Heroes_Data"
)
TARGET = ROOT / "assets_local/arena/ui"
SPRITES = {
    "Tab_Borders_0": "frame_gold",
    "Tab_Borders_1": "frame_blue",
    "Tab_Borders_2": "frame_gray",
    "Tab_Borders_3": "frame_purple",
    "Tab_Borders_18": "frame_red",
    "UI_Elements_34": "card",
    "UI_Elements_17": "paper",
    "Button_Green": "button",
    "Button_OffWhite": "button_light",
}
# Catalog indices from data/arena.json and zero-based (column, row) in 32px sheets.
CARDS = {
    "sprite sheet ability": {
        6: (24, 20),  # shockwave
        7: (4, 0),  # meteor shower
        8: (13, 2),  # spring
        10: (3, 20),  # stone heart
        11: (9, 20),  # hourglass
        12: (3, 15),  # raven
        13: (21, 16),  # chalice
        14: (14, 14),  # mirror
    },
    "Icons_Colored_32x32": {9: (7, 14)},  # fang
}


def import_ui():
    images = {}
    for filename in ("resources.assets", "sharedassets1.assets"):
        source = SOURCE / filename
        if not source.is_file():
            raise FileNotFoundError(source)
        env = UnityPy.load(str(source))
        for entry in env.objects:
            if entry.type.name not in {"Sprite", "Texture2D"}:
                continue
            obj = entry.read()
            if entry.type.name == "Sprite":
                if filename == "sharedassets1.assets" and obj.m_Name in SPRITES:
                    images[SPRITES[obj.m_Name]] = obj.image
            elif obj.m_Name == "relics" and (obj.m_Width, obj.m_Height) == (320, 320):
                sheet = obj.image
                for i in range(42):
                    y, x = divmod(i, 10)
                    images[f"relic{i}"] = sheet.crop(
                        (x * 32, y * 32, x * 32 + 32, y * 32 + 32)
                    )
            elif obj.m_Name == "Icons_Boardgames" and (obj.m_Width, obj.m_Height) == (
                256,
                128,
            ):
                sheet = obj.image
                for face in range(1, 7):
                    x = (face + 1) * 16
                    images[f"die{face}"] = sheet.crop((x, 32, x + 16, 48))
            elif obj.m_Name in CARDS:
                sheet = obj.image
                for i, (x, y) in CARDS[obj.m_Name].items():
                    images[f"card{i}"] = sheet.crop(
                        (x * 32, y * 32, x * 32 + 32, y * 32 + 32)
                    )

    expected = (
        set(SPRITES.values())
        | {f"die{i}" for i in range(1, 7)}
        | {f"relic{i}" for i in range(42)}
    )
    expected.update(f"card{i}" for i in range(6, 15))
    missing = expected.difference(images)
    if missing:
        raise ValueError(f"Unexpected asset layout, missing {sorted(missing)}")
    if any(not image.getbbox() for image in images.values()):
        raise ValueError("Unexpected empty UI sprite")

    TARGET.mkdir(parents=True, exist_ok=True)
    for name, image in images.items():
        image.convert("RGBA").save(TARGET / f"{name}.png")
    print(f"Wrote {len(images)} local sprites to {TARGET}")


if __name__ == "__main__":
    import_ui()
