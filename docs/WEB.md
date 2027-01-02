# Bản chơi trên trình duyệt

Game được biên dịch sang WebAssembly và chạy trên máy người chơi, nên nơi lưu trữ chỉ gửi tệp tĩnh. Mỗi lần đẩy lên GitHub, [web.yml](../.github/workflows/web.yml) build và kiểm tra. Khi nhánh `main` qua hết kiểm tra, bản mới được đưa lên Cloudflare Pages.

## Bật đăng tự động, làm một lần

1. Tạo tài khoản miễn phí tại [dash.cloudflare.com](https://dash.cloudflare.com/sign-up).
2. Tạo token ở [API Tokens](https://dash.cloudflare.com/profile/api-tokens): chọn **Create Custom Token**, quyền **Account · Cloudflare Pages · Edit**.
3. Lấy **Account ID** trong trang tổng quan của tài khoản Cloudflare.
4. Trong repo GitHub, mở **Settings → Secrets and variables → Actions**, thêm hai secret `CLOUDFLARE_API_TOKEN` và `CLOUDFLARE_ACCOUNT_ID`. Không ghi token vào mã nguồn.
5. Mở tab **Actions → Web → Run workflow** trên nhánh `main`. Địa chỉ game in ở cuối bước **Publish on Cloudflare Pages**.

Bảng xếp hạng cần thêm một bước, xem [bên dưới](#bảng-xếp-hạng).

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

## Bảng xếp hạng

Mọi người chơi bản web có chung một bảng, xếp theo số phòng đã vượt trong một lượt chiến dịch, bằng nhau thì theo thời gian. Thời gian đếm theo mô phỏng nên x2, x3 không có lợi, và tính cả những lần gục. Mỗi trình duyệt có một chỗ, giữ kết quả tốt nhất. [board.js](../web/board.js) giữ tên và gửi điểm, [scores.js](../functions/api/scores.js) là hàm chạy trên Cloudflare, màn hình ở [RankViews.cpp](../src/arena/RankViews.cpp).

Bật một lần trên [Cloudflare](https://dash.cloudflare.com), không cần đổi token:

1. **Storage & databases → D1 SQL database → Create Database**, đặt tên `kingdom`, bấm **Create**.
2. **Workers & Pages → kingdom-eclipse → Settings → Bindings → Add → D1 database**. **Variable name** ghi `DB`, **D1 database** chọn `kingdom`, rồi lưu cho môi trường Production.
3. Đăng lại: **Actions → Web → Run workflow** trên nhánh `main`. Bảng dữ liệu tự được tạo.

Khi chưa bật, hoặc mất mạng, game vẫn chơi được. Điểm tốt nhất chờ trong trình duyệt và được gửi sau.

Trong tab **Console** của cơ sở dữ liệu có thể ẩn một người hoặc xóa cả bảng:

```sql
UPDATE players SET hidden = 1 WHERE name = 'Tên cần ẩn';
DELETE FROM players;
```

**Không chặn được:** game tính điểm trên máy người chơi, nên người biết lập trình vẫn gửi được điểm giả nếu số liệu hợp lý. Máy chủ chỉ từ chối điểm vô lý (nhanh hơn 240 giây mỗi ải) và giới hạn số lần gửi mỗi ngày của một mạng. Tên được lọc theo danh sách từ, nên cách viết lạ vẫn lọt. Hai người có thể trùng tên. Xóa dữ liệu trang hoặc đổi máy thì thành người chơi mới.

**Dữ liệu lưu:** tên, kết quả và mã băm của một số ngẫu nhiên do trình duyệt tạo. Địa chỉ IP chỉ được lưu dạng băm để đếm số lần gửi, và bị xóa khi có người gửi điểm vào ngày sau.

Rút ngắn phòng 1 hoặc thêm ải thì sửa `shortest` và `rooms` trong scores.js. Kiểm tra bằng `node tests/scores_test.mjs`.

## Vào thẳng một boss

Thêm `?boss=2` vào địa chỉ game để đưa tiến trình của trình duyệt đó tới cửa boss chính ải 2, dùng khi nhờ người khác đánh thử. Trang hỏi chọn một trong ba tướng, thay lượt đang chơi bằng bộ lính và cấp soạn sẵn, giữ xu, tướng đã mở và nhiệm vụ. Sau đó là bản lưu bình thường, chơi tiếp được các ải sau. Lượt này bỏ qua các phòng trước nên không lên bảng xếp hạng; lượt mới từ đầu thì lên như thường. Bộ lính và cấp nằm ở [boss.js](../web/boss.js); thêm boss khác thì thêm một mục vào `bosses`.

## Khác gì bản Windows

- **Hình:** chỉ gồm tệp có trong repo. `CMakeLists.txt` kê từng thư mục được đóng gói và [web_smoke.mjs](../tests/web_smoke.mjs) báo lỗi nếu có tệp lạ. Phông VT323 thay cho phông của Windows.
- **Tiến trình:** lưu trong `localStorage` của trình duyệt ngay khi game ghi tệp. Xóa dữ liệu trang hoặc đổi máy, đổi trình duyệt, đổi tên miền thì không còn tiến trình cũ. Trận trong phòng thường ghi 5 giây một lần và lúc trang bị ẩn hoặc đóng, mở lại thì đánh tiếp. Phòng boss và thử thách không giữ trận, nên trình duyệt hỏi lại trước khi đóng. Tiến trình nằm ở các khóa `kingdom2/…`, riêng cài đặt ở `kingdom/arena-settings.json`. Ngày 31/12/2026 toàn bộ người chơi được đưa về từ đầu bằng cách đổi từ `kingdom/` sang `kingdom2/`; dữ liệu cũ còn trong trình duyệt nhưng game không đọc. Muốn reset lần nữa thì tăng số này trong `Web.cpp` và `web_smoke.mjs`. Lịch sử chơi ghi 10 giây một lần.
- **Nhạc:** trình duyệt chỉ cho phát sau lần nhấp hoặc nhấn phím đầu tiên. Mỗi bản nhạc được tải khi cần, không nằm trong lần tải đầu. Trong lúc bản mới chưa tải xong thì bản cũ phát tiếp, tải lỗi thì tự thử lại.
- **Hiệu ứng âm thanh** nằm trong `index.data` để phát ngay khi có sự kiện trong trận. Trình duyệt cho phát âm thanh sau lần tương tác đầu tiên.
- **Màn hình:** tốc độ khung hình theo màn hình, kích thước theo cửa sổ, tối đa 2560 × 1440.
- **Phím:** cần bàn phím, chưa có điều khiển cảm ứng. Ctrl + 1 / 2 / 3 bị trình duyệt giữ để đổi tab, nên loại thẻ bằng dấu X trên thẻ.

Phần riêng của trình duyệt nằm ở [Web.cpp](../src/arena/Web.cpp), `Page` trong [Main.cpp](../src/arena/Main.cpp) và trang [shell.html](../web/shell.html). Vòng lặp do trình duyệt gọi, nên không dùng vòng `while` hay chờ trong mã chạy trên web.
