"""Write the sheets of the main bosses drawn by draw_bosses.py to assets_custom/cast.

Monsters and elites are in draw_monsters.py, soldiers and chiefs in draw_warband.py.
"""

import json
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "assets_custom/cast"

if __name__ == "__main__":
    from draw_bosses import BOSSES, frames_of

    for key in BOSSES:
        frames_of(key).save(OUT / f"{key}.png", optimize=True)
    index = json.loads((OUT / "frames.json").read_text())
    (OUT / "frames.json").write_text(json.dumps({**index, **{key: 8 for key in BOSSES}}, indent=1) + "\n")
