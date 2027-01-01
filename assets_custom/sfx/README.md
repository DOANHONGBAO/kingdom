# Hiệu ứng âm thanh Kingdom

16 hiệu ứng được tạo bằng AI cho Kingdom, dùng công cụ OpenAI Sound trong Codex ngày 31/12/2026. Không tệp nào lấy từ game khác hay thư viện âm thanh. Theo mục "Ownership of content" trong [điều khoản của OpenAI](https://openai.com/policies/row-terms-of-use/), người tạo sở hữu kết quả. Từng bản được cắt riêng, thêm fade ngắn và cân mức âm lượng. Khoảng lặng đầu tệp đã được cắt để tiếng khớp với đòn đánh. Định dạng WAV PCM 16 bit, mono, 24 kHz. Xem cách gắn tệp với sự kiện trong [Sounds.cpp](../../src/arena/Sounds.cpp).

- Đòn đánh và di chuyển gồm slash, impact, arrow, magic, blast và dash.
- Phản hồi chiến đấu gồm block, hurt, roar và windup.
- Phần thưởng và tương tác gồm gem, chest, level, coin, heal và dice.

Tiến hóa và biến hình dùng level, magic. Hộ vệ pháo đài xuất hiện dùng windup, cửa pháo đài mở khóa dùng block.

Tiếng gầm phát khi boss vào sân, chuyển thanh hoặc sống lại. Sáu ải dùng các cao độ khác nhau từ cùng một mẫu gầm.

## Tiếng riêng của boss

Thư mục `boss` có 96 tệp OGG, mỗi boss 8 tiếng: tell (lấy đà), blow (đòn gần), wave (sóng xung kích), shot (bắn), ray (tia), blast (nổ), roar (gầm) và fall (gục ngã). Tất cả do [tools/draw_manners.py](../../tools/draw_manners.py) tổng hợp bằng NumPy, không dùng mẫu âm thanh nào, nên theo giấy phép của dự án. Song thiên cẩu xanh dùng tiếng của con đỏ với cao độ cao hơn.

## Âm thanh riêng của nhân vật

17 mẫu bổ sung được tổng hợp tại chỗ bằng Python và NumPy. Chạy `python tools/hero_sfx.py` để tạo lại các mẫu này. Các tệp WAV mono 24 kHz dùng cùng thanh âm lượng hiệu ứng của game.

| Nhân vật | Đòn đánh | Lướt |
|---|---|---|
| Nữ xạ thủ | bow | forest-step |
| Kỵ sĩ bình minh | dawn | charge |
| Pháp sư lửa | inferno | flame-step |
| Sát thủ bóng đêm | twin | vanish |
| Chiến tướng búa sấm | thunder | storm-step |
| Bá tước máu | siphon | swarm |
| Thợ máy | cannon | jet |

Ụ súng dùng tiếng pháo của Thợ máy ở mức nhỏ hơn. Xạ thủ, Lính pháo và Vệ binh lần lượt dùng scout, mortar và guard. Mỗi mẫu có thời gian chờ riêng để nhiều lính cùng loại không át tiếng cảnh báo.

Bản Dev chạy `Kingdom.exe --signatures` trong thư mục trống để xuất 504 khung hình ở 30 FPS và tệp `events.txt`. Mỗi dòng ghi chỉ số tướng, nhịp mô phỏng trong cảnh (60 nhịp/giây) và loại âm thanh. Cảnh quay dùng đòn đánh trong mô phỏng với mục tiêu đứng yên và nền thử riêng.

## Phép dùng một lần và hố hiến tế

Chạy `python tools/spell_sfx.py` từ gốc dự án để tái tạo tám WAV PCM 16 bit, mono 24 kHz. Công cụ dùng NumPy để tổng hợp nhiễu lọc theo dải tần, dao động thay đổi cao độ và tiếng dội ngắn. Không đọc mẫu âm thanh bên ngoài. Mỗi tiếng chạy một lần. Các mốc khung bên dưới tính từ 0 theo [frames.json](../spells/frames.json).

| Tệp | Giây | Mốc phát đề xuất |
|---|---:|---|
| spell-freeze.wav | 1,375 | Khi bắt đầu tung phép. Sau luồng gió, bốn đợt gai nổi bật ở nhịp 5, 8, 11 và 14 tính theo 16 fps. |
| spell-shatter.wav | 0,730 | Khi chuyển sang khung 4 của freeze_block. Phát một tiếng cho cả đợt tan băng. |
| spell-meteor-fall.wav | 0,714 | Từng viên, bắt đầu trước va chạm 10 khung ở 14 fps. |
| spell-meteor-hit.wav | 0,778 | Từng viên, khung 0 của meteor_hit. Tiếng đá vụn theo sau quầng lửa ở khung 4. |
| spell-storm.wav | 1,500 | Một lần khi mây xuất hiện. Sấm nền theo nhịp mây 6 fps. |
| spell-bolt.wav | 0,580 | Khi từng tia chạm đất, cùng lúc storm_hit. Hai tiếng nổ phụ cách đầu tia 1 và 3 khung ở 20 fps. |
| spell-quake.wav | 1,875 | Khi đất bắt đầu nứt. Các đợt đá rơi ở nhịp 8, 13, 17 và 22 tính theo 16 fps. |
| spell-pit.wav | 1,167 | Khi mở cảnh hố tím. Không phát lại theo vòng lặp hình. |

Âm lượng và khoảng nghỉ của từng tiếng đặt trong `Sounds.cpp`.

### Nữ vương vực sâu

Chạy `python tools/sea_sfx.py` với NumPy để tạo 16 WAV mono 24 kHz. Nhiễu lọc và dao động trượt tần tạo bọt nước (`sea-arms`), sóng (`sea-tide`), xoáy (`sea-pull`), đinh ba (`sea-spear`), ngập sân (`sea-flood`) và quật gần (`sea-lash`). Năm cặp lấy đà và ra đòn cho lươn, tia, bong bóng, trượt và xúc tu dưới chân lần lượt là `fin/splash`, `inhale/spit`, `gurgle/pop`, `skim/wake` và `boil/breach`, cùng tiền tố `sea-`. Không dùng mẫu thu sẵn.

### Sáu lính hỗ trợ

Chạy `python tools/draw_recruits.py` với Pillow và NumPy để dựng sáu tiếng buckler, drum, howitzer, lance, axes và hammer (mono 24 kHz). Dùng nhiễu lọc, dao động trượt tần và cộng hưởng tổng hợp. Lính pháo cũ vẫn dùng mortar.wav.

### Tử thần nhật thực

Chạy `python tools/reaper_sfx.py` với NumPy để tổng hợp 22 WAV mono 24 kHz từ nhiễu lọc và dao động trượt tần. Các cặp `reap-00`–`reap-21` theo thứ tự `Reaper::Move` gồm ném, dịch chuyển, hồn ma, lướt, trăng khuyết, lưỡi xoay, bản sao, lưỡi tự bay, sân tối, Án tử và đổi thanh. Số chẵn là lúc báo, số lẻ là lúc ra đòn.
