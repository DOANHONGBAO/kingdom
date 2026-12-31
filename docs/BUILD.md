# Build, kiểm tra và phát hành

Mã đang chạy trên `main` nằm trong [src/arena/](../src/arena/). Phiên bản thủ thành M1 được lưu tại commit `b266582`. Đọc [AGENTS.md](../AGENTS.md) để tìm mã theo tính năng và hiểu cách lưu tiến trình.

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

Bài kiểm thử `campaign` thử cả các lượt chơi theo chỉ số thật và các ca tăng máu để kiểm tra chuyển phòng. Bài `omens` kiểm tra nhật thực, quái tinh anh, hố tím, sát thương theo thẻ và kỷ lục. Bài `arena_ui` dựng cảnh bằng OpenGL, chạy 300 giây thời gian mô phỏng, kiểm tra lưu rồi nạp lại, chọn thẻ và chuyển ải. Bài `repository` kiểm tra quy tắc Git và cấu hình ải.

## Phát hành bản Windows

Viết ghi chú vào `docs/release/v<số>.md`, sửa số ở `project(Kingdom VERSION …)` trong `CMakeLists.txt`, đẩy lên `main`, rồi đẩy tag `v<số>`. [release.yml](../.github/workflows/release.yml) build, chạy test, đóng gói zip và đăng lên GitHub Releases.

## Bản chơi trên trình duyệt

GitHub Actions build bản WebAssembly ở mỗi lần đẩy mã và đăng `main` lên Cloudflare Pages. Cách bật, cách build trên máy và điểm khác bản Windows nằm trong [docs/WEB.md](WEB.md).

## Hình ảnh cục bộ

Bộ hình nằm trong `assets_local/`, không đưa vào Git hoặc gói cài đặt. Bản chạy trên máy phát triển tìm ảnh ở cạnh chương trình rồi tại gốc dự án khi biên dịch. Thiếu ảnh thì xuất hiện hình thế chỗ đơn giản. Không cần kết nối mạng để chơi. Chi tiết trong [ghi chú tài nguyên](ARENA_ASSETS.md).

## Hình của README

Banner, thẻ anh hùng, thẻ boss và nút trong `docs/media` do [draw_readme.py](../tools/draw_readme.py) ghép từ hình của game. Chạy lại `python tools/draw_readme.py` khi hình tướng hoặc boss chính thay đổi. `demo.webp` và các ảnh `man-*.webp` chụp từ game ở bản v0.2.0.
