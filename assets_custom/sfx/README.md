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
