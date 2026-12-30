# Thiết kế đề xuất: cây kỹ năng riêng cho từng tướng

Trạng thái: chỉ là bản thiết kế, chưa có mã nào được viết hay chạy thử. Viết theo `origin/main` ở `1934051`.

Yêu cầu của Trang: "cây kỹ năng tôi muốn nó giống 1 root nối ra nhiều kỹ năng khác cho mỗi tướng sẽ hay hơn". Bản lưu cũ, kể cả của người chơi trên web, vẫn phải đọc được. Những con số và lựa chọn dưới đây là đề xuất, chưa được Trang duyệt.

## Hiện trạng

- 12 nâng cấp dùng chung (`enum Upgrade` trong `Run.hpp`), xếp thành bốn cột ba nút ở `Views::abilities` (`Tree.cpp`).
- Ba nút đầu nằm ở `Progress::skills`, chín nút sau ở `Progress::perks`. Nút con mở khi nút cha đạt bậc 2 (`unlock_level`).
- Hàm khởi tạo `Run` bắt buộc đủ 12 nút, nút cha đứng trước nút con, và giới hạn tổng của `Plating`, `Gale`, `Refining`.
- Hiệu ứng đọc qua `bonus(node)` hoặc trực tiếp từ `progress.skills` trong `refresh`, `might`, `beginRoom`, `updateSquad`, `fire`, `cut` và `Omens.cpp`.

## Cấu trúc đề xuất

- Gốc là chân dung tướng, luôn mở và không tốn xu. Mỗi tướng có 18 nút mua được quanh gốc.
- Bốn nhánh chung giữ nguyên 12 nút và quan hệ cha con hiện tại, nhưng mỗi tướng có bậc riêng.
- Một nhánh riêng sáu nút `A0`..`A5`: `A0` nối gốc, `A0` tách ra `A1`, `A2` và `A5`; `A1` tới `A3`, `A2` tới `A4`. `A5` là tuyệt kỹ, một bậc, giá cao.
- Dữ liệu: giữ `tree.nodes`, thêm `tree.arts` gồm bảy danh sách, mỗi dòng có `name`, `text`, `effect`, `value`, `levels`, `cost`, `parent`.
- Lưu: thêm `Progress::trees[7][18]`. `level(node)` và `upgrade(node)` dùng cây của `hero`. Tính sẵn tổng hiệu ứng riêng trong `refresh`.

## Hiệu ứng riêng gợi ý

Dùng chung các loại hiệu ứng: sức đòn đánh, tầm đánh, xuyên, hồi chiêu nhanh, sức chiêu lướt, săn boss và tinh anh, kết liễu quái yếu máu, phản đòn, khiên chặn một đòn, tăng hệ, hồi máu khi hạ quái, choáng lâu, chí mạng, cuồng nộ, ụ súng.

| Tướng | Tuyệt kỹ gợi ý |
|---|---|
| 0 Nữ xạ thủ | Cứ năm lần bắn thì bắn thêm một quạt tên |
| 1 Kỵ sĩ | Cứ ba nhát chém thì phóng một luồng kiếm khí xuyên quái |
| 2 Pháp sư lửa | Cứ bốn lần bắn thì bắn cầu lửa theo ba hướng |
| 3 Sát thủ | Nhát chí mạng tung sáu phi đao quanh mình |
| 4 Chiến tướng búa sấm | Cứ ba nhát búa thì có dư chấn rộng hơn |
| 5 Bá tước máu | Cứ bốn nhát thì nổ máu và hồi máu |
| 6 Thợ máy | Dựng thêm được một ụ súng |

## Bản lưu

- `trees` là trường không bắt buộc. Khi thiếu, kiểm tra `skills` và `perks` như hiện nay rồi chép bậc cũ vào 12 nút chung của cả bảy tướng, để không ai mất nâng cấp đã mua. Xu giữ nguyên, tránh việc hoàn xu vượt mức 99.
- `Save::parse` hiện bắt buộc có `skills`, nên phải cho phép thiếu nếu bản lưu mới không ghi trường này.

## Chỗ cần sửa cùng

- Test đọc `skills` và `perks`: `arena_test.cpp`, `rules_test.cpp`, `modes_test.cpp`. `balance_test.cpp` và `modes_test.cpp` lặp qua các nút bằng `upgrade`. Phần `--smoke` trong `Main.cpp` cũng đặt hai trường này.
- Thêm test: chuyển bản lưu cũ, hai tướng có cây độc lập, từng hiệu ứng riêng.
- Cập nhật `docs/GAME_RULES.md`, `README.md`, `AGENTS.md`.
- Phần cân bằng đang sửa nhát chém của kỵ sĩ trong `Run::cut` và `Run::slash`, nên đặt hiệu ứng riêng thành hàm nhỏ gọi từ đó.
- Không đẩy thẳng lên `main`, vì mỗi lần đẩy sẽ phát hành bản web. Giao nhánh cho phần ghép chung.
