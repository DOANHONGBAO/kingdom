"""Encode the six clips from Kingdom --boss-video with Vietnamese captions."""
from pathlib import Path
import os
import subprocess
import sys
from PIL import Image, ImageDraw, ImageFont
import imageio_ffmpeg

ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()
chapters = [
    ("Lãnh chúa tro tàn", "Nện đất", "Boss nhảy vào vòng báo đỏ. Khi chạm đất, đạn tỏa ra mọi hướng.", "#f49a70"),
    ("Nữ vương vực sâu", "Lồng vực sâu", "Vòng đạn khép dần. Tìm khoảng hở để thoát trước khi vòng siết lại.", "#6ee2cc"),
    ("Tử thần nhật thực", "Dịch chuyển", "Ba điểm hiện dấu báo. Tử thần xuất hiện ở một điểm rồi bắn đạn hình quạt.", "#d3a7f2"),
    ("Bọ cạp hoàng kim", "Gọng kìm", "Hai dãy vòng nổ ép hai bên. Khe ở giữa là lối thoát.", "#f3c278"),
    ("Rồng băng vĩnh cửu", "Xoắn ốc băng", "Các loạt ba viên xoay quanh boss, nối đuôi thành ba nhánh đạn.", "#9edeee"),
    ("Mặt trời đen", "Lưới tia", "Các tia hiện vạch báo trước rồi quét theo từng hàng đổi hướng.", "#eca4d9"),
]
fontdir = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts"
def font(size, strong=False):
    return ImageFont.truetype(str(fontdir / ("seguisb.ttf" if strong else "segoeui.ttf")), size)

name = font(31, True)
skill = font(20, True)
detail = font(17)
sm = font(14, True)
size = (960, 540)

def overlays(stage, frame):
    title, move, info, accent = chapters[stage-1]
    layer = Image.new("RGBA", size)
    d = ImageDraw.Draw(layer)
    d.rounded_rectangle((16, 15, 40 + int(d.textlength(title, font=name)), 74), radius=11, fill=(12, 17, 25, 224))
    d.text((29, 30), title, font=name, fill="#f3f3ef")
    d.text((30, 35), f"ẢI {stage}", font=sm, fill=accent, anchor="ls")
    d.rectangle((0, 472, 960, 540), fill=(12, 17, 25, 235))
    d.rectangle((0, 472, 960, 473), fill=(74, 77, 89, 235))
    d.text((24, 481), move, font=skill, fill=accent)
    d.text((24, 509), info, font=detail, fill="#e8eaf0")
    for i in range(6):
        x = 798 + i * 24
        d.rounded_rectangle((x, 500, x + 17, 503), 1, fill=accent if i == stage-1 else "#515966")
    d.rectangle((0, 537, round(960*(frame+1)/192), 539), fill=accent)
    return layer

def encode(frames, root):
    root.mkdir(parents=True, exist_ok=True)
    command = [
        ffmpeg, "-hide_banner", "-loglevel", "error", "-y", "-f", "rawvideo",
        "-pix_fmt", "rgb24", "-video_size", "960x540", "-framerate", "24", "-i", "-",
        "-an", "-c:v", "libx264", "-preset", "fast", "-crf", "18", "-pix_fmt", "yuv420p",
        "-movflags", "+faststart", str(root / "Kingdom-Boss-Showcase.mp4"),
    ]
    montage = Image.new("RGB", (1440, 540), "#10141d")
    with subprocess.Popen(command, stdin=subprocess.PIPE) as encoder:
        for stage in range(1, 7):
            folder = frames / str(stage)
            still = (90, 92, 87, 75, 104, 91)[stage - 1]
            for frame in range(192):
                with Image.open(folder / f"frame-{frame:03d}.png") as art:
                    image = Image.alpha_composite(art.convert("RGBA"), overlays(stage, frame))
                    encoder.stdin.write(image.convert("RGB").tobytes())
                    if frame == still:
                        thumb = image.convert("RGB").resize((480, 270), Image.Resampling.LANCZOS)
                        montage.paste(thumb, (((stage - 1) % 3) * 480, ((stage - 1) // 3) * 270))
        encoder.stdin.close()
        if encoder.wait():
            raise RuntimeError("FFmpeg failed")
    montage.save(root / "bosses-preview.jpg", quality=94)



if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: encode_boss_video.py CAPTURE_FOLDER OUTPUT_FOLDER")
    encode(Path(sys.argv[1]), Path(sys.argv[2]))
