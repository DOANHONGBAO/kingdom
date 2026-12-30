# Cơ chế địa hình: bản thiết kế, chưa có mã

Trang yêu cầu ngày 30/12/2026: đầm lầy làm chậm, chạm lửa thì cháy, các bản đồ khác có cơ chế riêng. Hai mục đầu là yêu cầu của Trang. Phần còn lại và mọi con số là đề xuất, chưa được chơi thử.

## Cơ chế theo bản đồ

| Bản đồ | Ở đâu | Tác dụng lên người chơi | Lên quái thường |
|---|---|---|---|
| Đồng cỏ | không có | An toàn, để làm quen | không |
| Nghĩa địa | Vòng báo rồi tay ma trồi lên | Sát thương nhỏ, chậm 60% trong 1,5 giây | Cũng bị giữ |
| Đất tro | Vòng báo rồi phun lửa | Sát thương và cháy | Cũng bị thương |
| Đầm lầy | Ao | Tốc chạy còn 60%, lướt không bị chậm | Còn 70% |
| Thiên đàng | Khoảng trời | Gió đẩy theo một hướng, hướng đổi dần | không |
| Địa ngục | Dung nham | Cháy khoảng 5% máu tối đa mỗi giây, kéo dài 2,5 giây sau khi rời | Miễn nhiễm |
| Sa mạc | Vòng cát lún; ốc đảo | Cát kéo vào tâm và làm chậm; ốc đảo hồi máu chậm | Cũng bị cát làm chậm |
| Tuyết | Hồ băng | Trượt theo quán tính | không |
| Nhật thực | Hư không | Mất máu chậm, lướt không hồi | Miễn nhiễm |

Boss miễn nhiễm. Lính đi theo không bị ảnh hưởng. Quái địa ngục và nhật thực miễn nhiễm để dung nham không tự dọn quái giúp người chơi.

## Gắn vào mã

- **Bản đồ, không phải số phòng.** Chọn cơ chế theo `Map` do `mapFor` trả về. Nhánh `claude/project-thread-h0th2r` đang sửa `mapFor` và số phòng, nên không sửa hàm đó ở đây.
- **Dùng chung vùng ao.** Hiện `Art::prepare` tính đường mòn rồi gọi `paint`, và chỉ `Art::pools` biết điểm nào là ao. Tách phần tính cho một điểm ảnh sang `Terrain.cpp`, rồi đưa `Terrain.cpp` vào thư viện `arena_sim`. Như vậy hình và luật luôn khớp. Tệp này không dùng raylib. Mỗi điểm ảnh nền là 4 đơn vị. Xét tại chân nhân vật, khoảng `y + 14`.
- **Tệp mới** `src/arena/Hazards.cpp`, chỉ số ở mục `terrain` của `data/arena.json`. Trong `Run.cpp` chỉ cần móc ở `beginRoom`, `tick`, `move` (hệ số tốc độ, quán tính, lực đẩy) và `updateEnemies` (`stride`).
- **Cháy không đi qua `hurt`.** `hurt` bỏ qua sát thương khi vừa trúng đòn hoặc đang lướt, và mỗi lần trúng lại cho bất tử ngắn. Nếu cháy gọi `hurt`, người chơi đứng trong lửa sẽ né được đòn boss. Tách phần trừ máu và hồi sinh (`evolved(8)`, `revived_`, `fallen_`) thành một hàm chung, để chết cháy vẫn được hồi sinh đúng luật.
- **Hiệu năng.** Có tới 110 quái, nên xét ao cho mỗi quái 8 nhịp một lần, lệch theo `id`.
- **Số ngẫu nhiên.** Vòng báo cần bộ sinh riêng, giống `mapRng_`, để không đổi thứ tự quái và thẻ.
- **Chỗ an toàn.** Không có ao gần điểm bắt đầu (640, 400), bán kính khoảng 130. Không gây hại trong khung pháo đài 260 × 215 quanh `fort`, nơi hình nền có thể vẫn là ao.

## Hình

- Rìa dung nham cần sáng hơn để thấy là nguy hiểm, nhưng vẫn tối hơn đạn địch và vòng báo đòn. Bảng màu ở `palettes` trong `Terrain.cpp`.
- Thêm chuyển động cho ao: bọt đầm lầy, lửa trên dung nham, vệt gió theo hướng đẩy, ánh băng, xoáy hư không. Nhân vật đang cháy có thể dùng sprite `flame` như quái.
- Lần đầu chạm trong mỗi phòng, gọi `announce`, ví dụ "Đầm lầy: đi chậm, lướt để thoát".

## Kiểm tra

- Test mới: đi chậm trong ao và bình thường ngoài ao, cháy cả khi bất tử, cháy còn tiếp sau khi rời, chết cháy vẫn hồi sinh một lần, điểm bắt đầu an toàn, cùng seed cho cùng kết quả.
- Test `balance` dùng bot trong `tests/Pilot.hpp`. Bot chưa biết địa hình, nên cho nó tránh dung nham và hư không trước khi kết luận về độ khó. Không làm boss dễ đi để bù.
- Trước khi thêm cơ chế, cả 10 test đều đạt trên commit `1934051`.
