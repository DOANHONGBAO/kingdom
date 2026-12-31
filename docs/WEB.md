# Bản chơi trên trình duyệt

Game được biên dịch sang WebAssembly và chạy trên máy người chơi, nên nơi lưu trữ chỉ gửi tệp tĩnh. Mỗi lần đẩy lên GitHub, [web.yml](../.github/workflows/web.yml) build và kiểm tra. Khi nhánh `main` qua hết kiểm tra, bản mới được đưa lên Cloudflare Pages.

## Bật đăng tự động, làm một lần

1. Tạo tài khoản miễn phí tại [dash.cloudflare.com](https://dash.cloudflare.com/sign-up).
2. Tạo token ở [API Tokens](https://dash.cloudflare.com/profile/api-tokens): chọn **Create Custom Token**, quyền **Account · Cloudflare Pages · Edit**.
3. Lấy **Account ID** trong trang tổng quan của tài khoản Cloudflare.
4. Trong repo GitHub, mở **Settings → Secrets and variables → Actions**, thêm hai secret `CLOUDFLARE_API_TOKEN` và `CLOUDFLARE_ACCOUNT_ID`. Không ghi token vào mã nguồn.
5. Mở tab **Actions → Web → Run workflow** trên nhánh `main`. Địa chỉ game in ở cuối bước **Publish on Cloudflare Pages**.

Thiếu secret thì workflow vẫn build, chỉ bỏ qua bước đăng. Tên dự án nằm ở `PAGES_PROJECT` trong web.yml. Tên miền riêng thêm trong trang dự án trên Cloudflare.

## Build trên máy

Cần [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) 4.0.23, CMake và Ninja.

```powershell
emcmake cmake -S . -B build/web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/web --parallel 5
cmake --install build/web --component Web --prefix out/site
python -m http.server 8000 --directory out/site
```

Mở `http://localhost:8000`. Mở thẳng tệp `index.html` thì trình duyệt không cho tải game.

## Khác gì bản Windows

- **Hình:** chỉ gồm tệp có trong repo. `CMakeLists.txt` kê từng thư mục được đóng gói và [web_smoke.mjs](../tests/web_smoke.mjs) báo lỗi nếu có tệp lạ. Phông VT323 thay cho phông của Windows.
- **Tiến trình:** lưu trong `localStorage` của trình duyệt ngay khi game ghi tệp. Xóa dữ liệu trang hoặc đổi máy, đổi trình duyệt, đổi tên miền thì không còn tiến trình cũ. Trận trong phòng thường ghi 5 giây một lần và lúc trang bị ẩn hoặc đóng, mở lại thì đánh tiếp. Phòng boss và thử thách không giữ trận, nên trình duyệt hỏi lại trước khi đóng. Không lưu địa chỉ IP của người chơi. Tiến trình nằm ở các khóa `kingdom2/…`, riêng cài đặt ở `kingdom/arena-settings.json`. Ngày 31/12/2026 toàn bộ người chơi được đưa về từ đầu bằng cách đổi từ `kingdom/` sang `kingdom2/`; dữ liệu cũ còn trong trình duyệt nhưng game không đọc. Muốn reset lần nữa thì tăng số này trong `Web.cpp` và `web_smoke.mjs`. Lịch sử chơi ghi 10 giây một lần.
- **Nhạc:** trình duyệt chỉ cho phát sau lần nhấp hoặc nhấn phím đầu tiên. Mỗi bản nhạc được tải khi cần, không nằm trong lần tải đầu. Trong lúc bản mới chưa tải xong thì bản cũ phát tiếp, tải lỗi thì tự thử lại.
- **Hiệu ứng âm thanh** nằm trong `index.data` để phát ngay khi có sự kiện trong trận. Trình duyệt cho phát âm thanh sau lần tương tác đầu tiên.
- **Màn hình:** tốc độ khung hình theo màn hình, kích thước theo cửa sổ, tối đa 2560 × 1440.
- **Phím:** cần bàn phím, chưa có điều khiển cảm ứng. Ctrl + 1 / 2 / 3 bị trình duyệt giữ để đổi tab, nên loại thẻ bằng dấu X trên thẻ.

Phần riêng của trình duyệt nằm ở [Web.cpp](../src/arena/Web.cpp), `Page` trong [Main.cpp](../src/arena/Main.cpp) và trang [shell.html](../web/shell.html). Vòng lặp do trình duyệt gọi, nên không dùng vòng `while` hay chờ trong mã chạy trên web.
