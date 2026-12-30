# Kingdom · Cổng Nhật Thực

Bản thử game sinh tồn đánh boss cho Windows, viết bằng C++20 và raylib. Mã đang chạy trên `main` nằm trong [src/arena/](src/arena/). Phiên bản thủ thành M1 được lưu tại commit `b266582`.

**Tiếp quản dự án** · Đọc [AGENTS.md](AGENTS.md) để tìm mã theo tính năng, kiểm tra bản build và hiểu cách lưu tiến trình. Nếu mới clone, bắt đầu từ [Build và kiểm tra](#build-và-kiểm-tra). Bản clone dùng hình thế chỗ khi thiếu tài nguyên cục bộ.

## Chơi trên máy hiện tại

Sau bước cài đặt bên dưới, mở `out/Kingdom-Eclipse/Kingdom.exe`, chọn **Bắt đầu mới** hoặc **Tiếp tục** ở màn hình khởi đầu. Video minh họa `out/Kingdom-Eclipse.mp4` chỉ có trên máy phát triển.

| Phím | Thao tác |
|---|---|
| WASD hoặc phím mũi tên | Di chuyển, camera theo nhân vật |
| Space | Lướt theo hướng đi gần nhất, tránh sát thương trong khi lướt |
| Mũi tên lên / xuống + Enter | Chọn mục ở màn hình khởi đầu, chọn và mua trong cây nâng cấp |
| Enter | Vào ải, thử lại hoặc mở rương khi có lời nhắc |
| 1 / 2 / 3 | Chọn một trong ba thẻ hoặc cổ vật, hoặc chọn anh hùng |
| Shift + 1 / 2 / 3 | Giữ thẻ đó cho lượt sau (hoặc bấm ổ khóa trên thẻ) |
| Ctrl + 1 / 2 / 3 | Loại thẻ đó đến hết chiến dịch (hoặc bấm dấu X trên thẻ) |
| H | Đổi anh hùng ở đại sảnh |
| R | Tung lại một lần khi mở thẻ |
| K | Mở cây nâng cấp ở màn hình khởi đầu, đại sảnh hoặc lúc chọn thẻ |
| P hoặc Esc | Tạm dừng hoặc tiếp tục trận |
| F11 | Bật hoặc tắt toàn màn hình |
| F1 | Xem thông số chẩn đoán ở bản Dev |

### Màn hình khởi đầu

- **Tiếp tục** vào thẳng phòng hoặc rương đang chờ. **Bắt đầu mới** chọn anh hùng rồi chơi lại từ ải 1. Bộ thẻ cũ mất khi trận mới bắt đầu, còn xu, cây nâng cấp và cổ vật được giữ.
- **Cài đặt** gồm toàn màn hình, kích thước cửa sổ, giới hạn khung hình, rung màn hình, tự dừng khi rời cửa sổ và hiện FPS. Có thể mở lúc tạm dừng. Lựa chọn lưu ở `saves/arena-settings.json`.

### Luật chơi

Mỗi ải gồm ba phòng sinh tồn, sau đó là một phòng boss. Đấu trường rộng 6.400 × 3.840. Đường, bãi cỏ và các cụm cây được tạo bằng mã theo từng phòng. Cây và đá là cảnh trang trí có thể đi xuyên qua. Anh hùng và đồng đội tự bắn. Sống sót đủ 300 giây để nhận rương. Trong phòng cuối, hạ boss trước khi đồng hồ về 0.

| Ải | Boss | Cách né |
|---|---|---|
| Đồng Cỏ Gió | Lãnh chúa tro tàn | Di chuyển ngang khỏi dãy điểm nổ |
| Nghĩa Địa Sương | Nữ vương vực sâu | Tìm khe giữa các vòng bẫy |
| Khe Nứt Hư Không | Tử thần nhật thực | Tránh hai trục giao nhau, canh thời điểm lướt |

Quái xuất hiện ngoài màn hình và áp sát nhanh dần. Mỗi 55 giây, 12 con xuất hiện cùng lúc. Tránh đứng lâu ở góc. Khi boss còn dưới 45% máu, nhịp ra chiêu nhanh hơn.

### Nhật thực, quái tinh anh và phòng bí mật

- **Nhật thực** bắt đầu từ khoảng 30% thời gian của phòng sinh tồn rồi tối dần. Quái có thêm máu, tốc độ và sát thương, đồng thời dễ rơi vàng hơn. Phòng boss không có nhật thực.
- **Quái tinh anh** xuất hiện hai lần trong mỗi phòng sinh tồn. Cuồng Nộ lao thẳng, Hỏa Ấn đánh dấu vùng nổ quanh bạn, Chiêu Hồn gọi thêm lính. Mỗi con rơi một rương hồi 20% máu, cho vàng và một phước lành ngẫu nhiên.
- **Phước lành** cộng dồn đến hết lượt chơi. Ở màn tổng kết sau mỗi phòng, nhấn T để đổi vàng lấy phước lành. Giá tăng 10 vàng theo mỗi phước lành đang có.
- **Phòng bí mật** nằm sau cánh cổng tím, có thể mở ra ngoài tầm nhìn trong 55 giây. Mũi tên mờ ở mép màn hình chỉ hướng. Trận đấu dừng lại khi bạn ở trong phòng. Có bốn phòng: thương nhân, bàn thờ máu, hầm kho báu và suối ánh trăng.
- **Bảng tổng kết** hiện khi vượt phòng, thua hoặc hạ boss, gồm sát thương theo từng thẻ, số hạ gục và kỷ lục. Kỷ lục lưu ở `saves/arena-records.json`. Thử lại phòng sẽ bỏ vàng và phước lành nhặt được trong lần thua.

### Thẻ, cổ vật và điểm kỹ năng

Mở rương để tung xúc xắc. Mặt 1–2 đảm bảo có thẻ lính, 3–4 có phép, 5–6 có anh hùng. Hai thẻ còn lại lấy ngẫu nhiên. Chọn một thẻ để giữ đến hết chiến dịch, hoặc tung lại một lần.

- **Anh hùng và lính:** người chơi điều khiển một trong ba anh hùng, chọn ở đại sảnh. Rương chỉ đưa thẻ của anh hùng đang chọn. Đổi anh hùng ở đại sảnh sẽ chuyển các bản đã ghép sang anh hùng mới. Mỗi thẻ lính gọi hai lính, tổng cộng tối đa 10. Lính vượt giới hạn tăng sát thương cho cả đội. Kỵ sĩ chỉ đánh cận chiến, chém xoay trúng mọi quái trong bán kính 125.
- **Tiến hóa:** ba bản giống nhau hợp thành dạng mạnh hơn. Anh hùng khởi đầu tính là bản đầu tiên. Ba thẻ lính cùng loại trở thành ba lính tinh nhuệ.
- **Cộng hưởng:** chín cặp thẻ mở hiệu ứng riêng, liệt kê trong màn tạm dừng và `synergies` của cấu hình.
- **Giữ và loại:** thẻ được giữ chắc chắn có mặt ở lượt sau, kể cả khi tung lại. Mỗi chiến dịch loại được ba thẻ lính hoặc phép.

Boss rơi xu và một rương cổ vật. Chọn một trong ba cổ vật để giữ mãi, kể cả khi bắt đầu chiến dịch mới. Chọn cổ vật đã có sẽ đổi thành 2 xu.

**Cây nâng cấp** có hiệu lực mãi và mua bằng xu. Boss ải 1, 2, 3 trả 3, 4, 5 xu, mỗi phòng vượt lần đầu trong chiến dịch trả 1 xu. Vàng thì khác: chỉ tiêu trong chiến dịch, ở phòng bí mật và lúc đổi phước lành. Ô bên dưới mở khi ô bên trên đạt bậc 2.

| Nhánh | Ô 1 | Ô 2 | Ô 3 |
|---|---|---|---|
| Chiến đấu | Sức mạnh: sát thương | Luyện binh: sát thương của lính | Bí pháp: sát thương phép |
| Sinh tồn | Sinh lực: máu tối đa | Hồi sức: hồi máu | Da đồng: giảm sát thương nhận vào |
| Tốc độ | Nhanh nhẹn: tốc chạy | Nhịp chiến: tốc đánh | Gió lốc: giảm hồi lướt |
| Kho báu | Vàng khởi đầu | Thợ săn vàng: thêm vàng | Tinh luyện cổ vật: cổ vật mạnh hơn |

Xem chi tiết trong [cấu hình chiến dịch](data/arena.json).

Tệp `saves/arena.json` nằm cạnh file thực thi. Trò chơi lưu đầu phòng, thẻ, kỹ năng, cổ vật và phần thưởng đang chờ chọn. Thoát giữa trận hoặc về sảnh sẽ bắt đầu lại phòng đang chơi khi trở lại. Thua có thể thử lại phòng đó.

## Build và kiểm tra

Chạy PowerShell từ gốc dự án với MinGW-w64, Ninja và CMake từ 3.24. CMake tải raylib và nlohmann/json trong lần cấu hình đầu.

```powershell
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 5
ctest --test-dir build/release --output-on-failure
cmake --install build/release --component Game --prefix out/Kingdom-Eclipse
.\out\Kingdom-Eclipse\Kingdom.exe
```

Để kiểm tra Dev, dùng thư mục `build/dev` và thêm `-DKINGDOM_DEV=ON` khi cấu hình. Chạy `Kingdom.exe --capture` trong thư mục riêng để xuất ảnh thử nghiệm. Chế độ `--smoke` dùng file lưu tạm, tách khỏi người chơi.

Bài kiểm thử `campaign` thử cả các lượt chơi theo chỉ số thật và các ca tăng máu để kiểm tra chuyển phòng. Bài `omens` kiểm tra nhật thực, quái tinh anh, phòng bí mật, sát thương theo thẻ và kỷ lục. Bài `arena_ui` dựng cảnh bằng OpenGL, chạy 300 giây thời gian mô phỏng, kiểm tra lưu rồi nạp lại, chọn thẻ và chuyển ải. Bài `repository` kiểm tra quy tắc Git và cấu hình ải.

## Hình ảnh cục bộ

Bộ hình nằm trong `assets_local/`, không đưa vào Git hoặc gói cài đặt. Bản chạy trên máy phát triển tìm ảnh ở cạnh chương trình rồi tại gốc dự án khi biên dịch. Thiếu ảnh thì xuất hiện hình thế chỗ đơn giản. Không cần kết nối mạng để chơi. Chi tiết trong [ghi chú tài nguyên](docs/ARENA_ASSETS.md).
