"""Show proposed drawing changes across the five main-boss phases."""
import json
from pathlib import Path
import sys
from textwrap import fill

from PIL import Image, ImageDraw

from encode_boss_video import detail, name, sm


# (Material, edge light, breach, silhouette additions, fracture lines)
STYLES = [
    ("#413648", "#e35e3d", "#ffc779",
     [[(25, 43), (8, 32), (4, 6), (15, 14), (22, 27)],
      [(74, 39), (85, 14), (96, 5), (94, 28), (87, 45)]],
     [[(33, 36), (37, 48), (30, 55), (39, 64)], [(66, 33), (62, 46), (71, 55)]]),
    ("#253e49", "#52b8a9", "#b7ffe1",
     [[(28, 43), (7, 39), (9, 24), (18, 36), (24, 16), (32, 34)],
      [(66, 46), (70, 29), (81, 12), (79, 35), (92, 29), (81, 46)]],
     [[(27, 30), (40, 38), (37, 51), (48, 61)], [(70, 29), (61, 40), (65, 48)]]),
    ("#302340", "#a36cce", "#eecfff",
     [[(29, 45), (14, 29), (12, 13), (21, 27), (36, 26)],
      [(67, 46), (86, 34), (96, 19), (97, 43), (75, 62)]],
     [[(42, 21), (46, 31), (40, 42), (49, 58)], [(77, 20), (87, 20), (92, 31)]]),
    ("#45352f", "#d17c4e", "#ffe38d",
     [[(27, 54), (15, 36), (11, 19), (25, 32), (34, 53)],
      [(53, 28), (57, 9), (74, 4), (79, 13), (66, 17), (62, 30)]],
     [[(27, 51), (37, 55), (42, 48), (52, 62)], [(62, 49), (64, 54), (70, 61)]]),
    ("#354a69", "#68a9db", "#daffff",
     [[(24, 49), (8, 31), (4, 10), (20, 22), (29, 13), (38, 42)],
      [(69, 46), (71, 25), (86, 7), (91, 19), (98, 13), (92, 35), (78, 48)]],
     [[(26, 33), (35, 42), (42, 38), (56, 51)], [(80, 25), (83, 32), (92, 37)]]),
    ("#343045", "#b578b7", "#fdd7fb",
     [[(28, 31), (11, 27), (8, 7), (27, 14), (38, 27)],
      [(62, 27), (78, 14), (95, 7), (91, 28), (74, 39)]],
     [[(35, 22), (41, 30), (37, 36), (43, 42)], [(67, 25), (61, 33), (63, 41)]]),
]


def design(base, look, phase):
    width, height = base.size

    def coords(points):
        return [(round(x * width / 100), round(y * height / 100)) for x, y in points]

    fill, edge, glow, crests, cracks = look
    image = Image.new("RGBA", base.size)
    draw = ImageDraw.Draw(image)
    if phase >= 2:
        crest_color = edge if phase == 5 else fill
        inset = 8 if phase == 2 else 1
        for crest in crests[:1] if phase == 2 else crests:
            points = coords([(x, y + inset) for x, y in crest])
            draw.polygon(points, fill=crest_color, outline="#0b1015", width=2)
            draw.line(points[1:4], fill=glow if phase == 5 else edge, width=1)
    image.alpha_composite(base)
    if phase >= 3:
        draw = ImageDraw.Draw(image)
        for crack in cracks[:1] if phase == 3 else cracks:
            path = coords(crack)
            draw.line(path, fill="#0b1015", width=4)
            draw.line(path, fill=glow if phase >= 4 else edge, width=1 if phase < 5 else 2)
    return image


def board(cast, output):
    data = Path(__file__).resolve().parents[1] / "data" / "arena.json"
    cfg = json.loads(data.read_text(encoding="utf-8"))
    sheet = Image.new("RGB", (1392, 1128), "#10151f")
    draw = ImageDraw.Draw(sheet)
    draw.text((24, 14), "Kingdom  ·  Mẫu ngoại hình qua năm phase", font=name, fill="#f4f1eb")
    for phase in range(1, 6):
        draw.text((156 + (phase - 1) * 252, 76), f"PHASE {phase}", font=sm, fill="#bdc7d5")
    for i, boss in enumerate(cfg["bosses"]):
        with Image.open(cast / f"{boss['sprite']}.png") as strip:
            sprite = strip.convert("RGBA").crop((0, 0, strip.width // 8, strip.height))
        y = 102 + 169 * i
        for phase in range(1, 6):
            x = 136 + (phase - 1) * 252
            draw.rounded_rectangle((x, y, x + 240, y + 158), 9, fill="#1c2532", outline="#344357")
            variant = design(sprite, STYLES[i], phase)
            variant.thumbnail((212, 125), Image.Resampling.NEAREST)
            variant = variant.resize((round(variant.width * 125 / variant.height), 125),
                                     Image.Resampling.NEAREST)
            sheet.paste(variant, (x + (241 - variant.width) // 2, y + 6), variant)
        label = fill(boss["name"], width=12)
        draw.multiline_text((24, y + 46), label, font=detail, fill="#e5e9f0", spacing=2)
    sheet.save(output)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: draw_boss_phase_board.py ART_CAST_FOLDER OUTPUT.png")
    board(Path(sys.argv[1]), Path(sys.argv[2]))
