# Kingdom

Game thủ thành 2D cho Windows x64, C++20. **M1** có một bản đồ 100×100 ô. Chỉ huy 8 lính giữ Thành Người qua 12 đợt quái. Thành Quái ở góc trên phải được bảo vệ bởi tường đá có cột pha lê. Chín mỏ gồm vàng, sắt và kim cương cho phép thử lệnh khai thác và phản công. Kho tài nguyên, thu nhập mỏ và thưởng gọi sớm thuộc M2.

## Chơi

Từ thư mục gốc, mở `.\build\release\Kingdom.exe`. Nhấn **Space** để dừng và bố trí quân trước đợt đầu. Đưa chuột lên bản đồ để xem tọa độ ở góc dưới phải. Một vị trí phòng thủ tốt là ô (17, 89) gần lối hẹp giữa núi và hồ.

| Điều khiển | Tác dụng |
|---|---|
| Nhấp trái, kéo khung, Shift, Tab | Chọn một, chọn nhóm, thêm vào nhóm, chọn tất cả. Nhấp lại để chuyển giữa các lính cùng vị trí. |
| Chuột phải | Đi đến đất trống, ưu tiên quái nhìn thấy hoặc khai thác mỏ. Nhóm di chuyển tự tách vị trí. |
| Z / X / C | Chờ đợi, tấn công, khai thác. Lính chờ và khai thác tự phản công khi nhận sát thương rồi trở về nhiệm vụ. |
| Space, 1 / 2 / 3 | Tạm dừng để ra lệnh, chọn tốc độ 1×, 2× hoặc 3× |
| ↑ ↓ ← → hoặc WASD | Di chuyển camera. Nhấn phím hướng từ toàn cảnh để quay lại góc nhìn gần hơn |
| Con lăn, kéo chuột giữa, Home | Zoom quanh con trỏ, kéo bản đồ, xem toàn cảnh |
| Bấm hoặc kéo trong bản đồ nhỏ | Chuyển nhanh đến một vùng |
| H, F11, Enter, Esc | Mở trợ giúp, đổi toàn màn hình, chơi lại sau thắng/thua, thoát |

Biểu tượng mắt gạch chéo báo đang ẩn trong rừng. Dấu ! báo phản công hoặc lộ vị trí. Chỉ số quái ở đầu màn hình bao gồm cả quái đang chờ xuất hiện. Nút gọi sớm đưa thêm một đợt vào hàng đợi.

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
cmake --install build/release --component Game --prefix out/Kingdom-M1
.\build\release\Kingdom.exe
```

- `manifest` kiểm tra đường dẫn, cấu hình hỏng, kích thước và alpha, chạy được không cần cửa sổ.
- `textures` tạo PNG thử và kiểm tra nạp, cache, hủy, xử lý ảnh hỏng qua OpenGL.
- `preview` chạy bản xem thử M0 trong cửa sổ ẩn và đọc lại framebuffer.
- `battle` thử chọn nhóm, lệnh tập kết, thắng trận, trạng thái tạm dừng, tốc độ và vẽ bản đồ. Các bài đồ họa cần một phiên desktop hỗ trợ OpenGL.
- `world` kiểm tra DDA, rừng, hồ, núi, vật che, vùng cấm và đối chiếu A* với Dijkstra.
- `gameplay` chạy headless các ca phản công, đạn, giới hạn 30, phòng thủ và bốn kịch bản chiến dịch.
- `repository` kiểm tra Git index, quy tắc loại trừ và manifest mẫu trên Windows khi có `.git`.

Từ `build/release`, dùng `--overview-capture` để xem toàn bản đồ, `--squad-capture` để xem cận cảnh đội hình, `--battle-capture` hoặc `--combat-capture` để chụp khung đầu hoặc trận đánh. Dùng `--bench720` và `--bench1080` để đo 600 khung sau 60 khung làm nóng. Dùng `--preview` để mở bản xem thử M0.

## Bản Dev

Chỉ cấu hình Debug và Dev dùng Dear ImGui 1.92.5 với rlImGui cho raylib 5.5. F1 mở cửa sổ xem FPS, danh sách lính và trạng thái, vẽ tia từ lính đã chọn tới con trỏ, đường A*, sương và địch bị che. Có thể thêm cung thủ hoặc quái để thử.

```powershell
cmake -S . -B build/dev -G Ninja -DCMAKE_BUILD_TYPE=Release -DKINGDOM_DEV=ON
cmake --build build/dev --parallel 6
ctest --test-dir build/dev --output-on-failure
.\build\dev\Kingdom.exe
```

## Thay hình

Bản clone mới tự dùng `data/asset_manifest.example.json`. Để thử mapping riêng, sao chép bản mẫu thành `data/asset_manifest.json` nếu chưa có. Tệp cục bộ được Git bỏ qua. Đổi giá trị của một khóa, ví dụ `"tile.forest": "assets_custom/tiles/forest.png"`, rồi mở lại ứng dụng. Đường dẫn tương đối tính từ gốc dự án. Manifest cục bộ chỉ ghi đè các khóa có khai báo. Khóa `null` tắt ánh xạ mẫu. Hình dự phòng được dùng khi thiếu ảnh hoặc ảnh lỗi.

Bản M1 dùng ảnh địa hình và biểu tượng từ [Ninja Adventure](assets_cc0/ninja_adventure/README.md) của Pixel-boy và AAA (CC0). Chạy `python tools/import_tiny.py` để nạp hai quái Orc và Demon_A từ các gói Tiny RPG trong `asset/` nếu có. Bản cài cục bộ tự kèm hai ảnh này khi đã nhập. Bản clone không cần các gói này để chạy. Xem [quy chuẩn hình ảnh](docs/ASSET_SPEC.md) để tạo lại lính và mỏ.

Đặt hình gốc trong `assets_custom/`. Không đưa dữ liệu từ hai thư mục tham khảo vào kho mã nguồn hoặc gói phát hành.

## Tài liệu

- [Thiết kế game và kế hoạch M1–M5](docs/GDD.md)
- [Tính toán và kiểm thử cân bằng](docs/BALANCE_MATH.md)
- [Quy chuẩn hình ảnh](docs/ASSET_SPEC.md)
- [Khảo sát tài nguyên tham khảo](docs/REFERENCE_NOTES.md)
