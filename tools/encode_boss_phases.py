"""Caption and encode the full main-boss and sub-boss phase review."""
import json
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageDraw

from encode_boss_video import chapters, detail, ffmpeg, name, size, skill, sm

SKILLS = {
    "armor": "Giáp phân mảnh", "blades": "Hai lớp đao hình quạt", "blink": "Dịch chuyển",
    "bubbles": "Vòng đạn chậm", "checker": "Ô sàn luân phiên", "dark": "Màn đêm",
    "dive": "Bổ nhào", "eclipse": "Nhật thực", "fissure": "Khe nứt",
    "frost": "Băng nổ", "gale": "Gió đẩy", "homing": "Đạn truy đuổi",
    "hover": "Đạn dừng rồi lao", "lances": "Tia báo trước", "lattice": "Lưới tia",
    "leech": "Hút sinh lực", "meteors": "Mưa thiên thạch", "moons": "Vệ tinh bắn đạn",
    "pull": "Lực kéo", "quake": "Sóng địa chấn", "ritual": "Nghi thức phân thân",
    "rush": "Lao thẳng", "shatter": "Đạn vỡ tỏa vòng", "slam": "Nhảy nện đất",
    "spears": "Giáo đâm", "spiral": "Đạn xoắn ốc", "storm": "Bão đạn",
    "summon": "Triệu hồi", "sweep": "Tia khép góc", "swirl": "Đạn đổi hướng",
    "twin": "Song thân", "volley": "Loạt đạn nhắm đích", "cage": "Lồng đạn khép",
    "inout": "Nổ trong và ngoài vòng",
}


def phase_overlay(boss, stage, room, phase):
    accent = chapters[stage - 1][3]
    layer = Image.new("RGBA", size)
    draw = ImageDraw.Draw(layer)
    count = len(boss["phases"])
    title = boss["name"]
    width = int(draw.textlength(title, font=name))
    draw.rounded_rectangle((16, 15, max(220, 43 + width), 74),
                           radius=11, fill=(12, 17, 25, 224))
    draw.text((29, 30), title, font=name, fill="#f3f3ef")
    kind = "BOSS PHỤ" if room == 2 else "BOSS CUỐI ẢI"
    draw.text((30, 35), f"ẢI {stage}  ·  {kind}", font=sm, fill=accent, anchor="ls")
    draw.rectangle((0, 472, 960, 540), fill=(12, 17, 25, 239))
    draw.rectangle((0, 472, 960, 473), fill=(74, 77, 89, 239))
    draw.text((24, 481), f"Phase {phase + 1}/{count}", fill=accent, font=skill)
    move = "  +  ".join(SKILLS[key] for key in boss["phases"][phase][0])
    draw.text((24, 508), move, fill="#e8eaf0", font=detail)
    for i in range(count):
        x = 932 - (count - i) * 26
        draw.rounded_rectangle((x, 499, x + 21, 504), 2, fill=accent if i == phase else "#515966")
    return layer


def encode(frames, output):
    data = Path(__file__).resolve().parents[1] / "data" / "arena.json"
    cfg = json.loads(data.read_text(encoding="utf-8"))
    command = [
        ffmpeg, "-hide_banner", "-loglevel", "error", "-y", "-f", "rawvideo",
        "-pix_fmt", "rgb24", "-video_size", "960x540", "-framerate", "12", "-i", "-",
        "-an", "-c:v", "libx264", "-preset", "fast", "-crf", "18", "-pix_fmt", "yuv420p",
        "-movflags", "+faststart", str(output),
    ]
    contact = Image.new("RGB", (1440, 1080))
    with subprocess.Popen(command, stdin=subprocess.PIPE) as encoder:
        for i, (sub, boss) in enumerate(zip(cfg["subs"], cfg["bosses"], strict=True), 1):
            for room, owner in ((2, sub), (3, boss)):
                for phase in range(len(owner["phases"])):
                    folder = frames / f"{i}-{room}-{phase + 1}"
                    overlay = phase_overlay(owner, i, room, phase)
                    for frame in range(54):
                        with Image.open(folder / f"frame-{frame:03d}.png") as art:
                            image = Image.alpha_composite(art.convert("RGBA"), overlay).convert("RGB")
                            encoder.stdin.write(image.tobytes())
                            if phase == 0 and frame == 22:
                                row = 2 * ((i - 1) // 3) + room - 2
                                thumb = image.resize((480, 270), Image.Resampling.LANCZOS)
                                contact.paste(thumb, (480 * ((i - 1) % 3), 270 * row))
        encoder.stdin.close()
        if encoder.wait():
            raise RuntimeError("FFmpeg failed")
    contact.save(output.with_name("12-bosses-preview.jpg"), quality=94)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: encode_boss_phases.py CAPTURE_FOLDER OUTPUT.mp4")
    encode(Path(sys.argv[1]), Path(sys.argv[2]))
