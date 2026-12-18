# Kingdom

Game thủ thành 2D cho Windows x64, C++20. **M0** cung cấp bản xem thử tài nguyên và bộ kiểm thử. Phần điều quân và chiến đấu thuộc M1, chờ duyệt.

## Chạy bản xem thử

Từ thư mục gốc, chạy `.\build\release\Kingdom.exe`. Dùng chuột, phím 1–6 hoặc mũi tên trái/phải để chọn hình và xem khóa, kích thước, nguồn ảnh. Nhấn Esc để thoát. Bản M0 dùng nhãn tiếng Anh với font mặc định của raylib.

## Build và kiểm tra

Cần Git, CMake ≥ 3.24, Ninja, GCC/G++ hỗ trợ C++20 và OpenGL 3.3. Lần cấu hình đầu cần Internet để tải raylib 5.5 và nlohmann/json 3.12.0. CMake xác minh SHA-256 của cả hai gói.

Đã dùng MinGW-w64 UCRT64 GCC 16.1.0. Nếu máy đã có CMake và Ninja trong PATH, bỏ qua bước thiết lập công cụ sau. Trên máy hiện tại, môi trường cục bộ đã được tạo trong `build/tools`, chỉ cần dòng cập nhật PATH cho mỗi phiên PowerShell mới.

```powershell
uv venv build/tools
uv pip install --python build/tools/Scripts/python.exe cmake==3.31.10 ninja==1.13.2
$env:PATH = "$PWD\build\tools\Scripts;$env:PATH"
```

Từ thư mục dự án trong PowerShell, chạy các lệnh sau.

```powershell
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 6
ctest --test-dir build/release --output-on-failure
.\build\release\Kingdom.exe
```

- `manifest` kiểm tra đường dẫn, cấu hình hỏng, kích thước và alpha, chạy được không cần cửa sổ.
- `textures` tạo PNG thử và kiểm tra nạp, cache, hủy, xử lý ảnh hỏng qua OpenGL.
- `preview` chạy chính ứng dụng với `--smoke` trong cửa sổ ẩn, vẽ năm khung và đọc lại framebuffer 1280×720. Hai bài thử đồ họa cần phiên desktop có driver OpenGL.
- `repository` kiểm tra Git index, quy tắc loại trừ và sáu khóa mẫu trên Windows khi có `.git`.

Chạy `Kingdom.exe --capture` **từ thư mục build/release** để xuất `preview.png` tại đó. Ảnh này chỉ dùng kiểm tra cục bộ.

## Thay hình

Bản clone mới tự dùng `data/asset_manifest.example.json`. Để thử mapping riêng, sao chép bản mẫu thành `data/asset_manifest.json` nếu chưa có. Tệp cục bộ được Git bỏ qua. Đổi giá trị của một khóa, ví dụ `"tile.forest": "assets_custom/tiles/forest.png"`, rồi mở lại ứng dụng. Đường dẫn tương đối tính từ gốc dự án. Manifest cục bộ hợp lệ thay thế toàn bộ mẫu. Khóa thiếu, giá trị `null`, tệp mất hoặc ảnh lỗi đều có hình dự phòng.

Đặt hình gốc trong `assets_custom/`. Không đưa dữ liệu từ hai thư mục tham khảo vào kho mã nguồn hoặc gói phát hành.

## Tài liệu

- [Thiết kế game và kế hoạch M1–M5](docs/GDD.md)
- [Tính toán và kiểm thử cân bằng](docs/BALANCE_MATH.md)
- [Quy chuẩn hình ảnh](docs/ASSET_SPEC.md)
- [Khảo sát tài nguyên tham khảo](docs/REFERENCE_NOTES.md)
