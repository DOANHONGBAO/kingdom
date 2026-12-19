# Kingdom · Khảo sát nguồn tham khảo M0

Khảo sát ngày 18/12/2026 tại thư mục dự án. Chỉ liệt kê đệ quy tên, phần mở rộng, số tệp và dung lượng, kể cả tệp ẩn và bộ cài phụ trợ. Không chạy chương trình hoặc script trong hai thư mục, không giải nén, giải mã, sao chép hay sửa nội dung.

| Thư mục gốc | Tệp | Tổng byte | Dấu hiệu định dạng |
| --- | ---: | ---: | --- |
| `The-King-Is-Watching-AnkerGames/` | 43 | 872.004.648 | `data.win` (618.216.688 byte), 2 tệp `.yytex`, nhóm `audiogroup_*.dat`. Cấu trúc gợi ý GameMaker. |
| `Booster-Pack-Heroes-AnkerGames/` | 47 | 583.471.645 | `UnityPlayer.dll`, `GameAssembly.dll`, `il2cpp_data/`, 4 tệp `.assets`, 4 tệp `.resS`, 2 tệp `.resource`. Riêng `sharedassets1.assets.resS` chiếm 171.331.952 byte. |

### Thống kê phần mở rộng

- **The King Is Watching** · CSV 15, DAT 9, TXT 4, DLL 3, EXE 3, INI 2, RNE 2, YYTEX 2, BAT 1, URL 1, WIN 1.
- **Booster Pack Heroes** · DLL 12, không đuôi 5, DAT 5, ASSETS 4, EXE 4, RESS 4, JSON 3, RESOURCE 2, TXT 2, BAT 1, CONFIG 1, INFO 1, INI 1, RNE 1, URL 1.

Không thấy ảnh PNG, JPG, BMP, TGA, spritesheet ảnh rời hay âm thanh WAV, OGG, MP3, FLAC có thể nạp trực tiếp. Tên tệp cho thấy tài nguyên chuyên biệt hoặc đóng gói, chưa đủ để kết luận có mã hóa. Không đưa tệp từ hai thư mục này vào manifest, lịch sử Git hoặc bản build.

### Hướng thiết kế cho Kingdom

Các quyết định sau dựa trên mô tả trải nghiệm trong yêu cầu. Chưa quan sát giao diện thực tế của hai bản cài.

- **Thủ thành.** Neo hình dáng thành vào đường biên, phân biệt hai phe bằng cờ và cổng sừng. Dùng màu nền trầm và dành màu sáng cho lệnh, quân, hướng wave, cảnh báo phản công. Thanh tài nguyên cố định khi dịch camera. Thành tự sản xuất liên tục, không có Royal Gaze.
- **Thẻ bài.** Đặt gói ở trung tâm trên nền chiến trường tối đi. Tách chuyển động xé, xòe, lật và nhận thưởng để kiểm soát click lặp. Dùng màu kèm số vạch trên khung để phân biệt sáu bậc. Tránh quét sáng qua vùng chữ.

### Quyết định tích hợp

`data/asset_manifest.json` là cấu hình cục bộ được Git bỏ qua. Bản mẫu `data/asset_manifest.example.json` chứa các khóa mặc định. Tệp cục bộ ghi đè theo từng khóa. AssetManager tạo hình dự phòng từ mã khi chưa có ảnh. Chỉ cần đặt đường dẫn PNG tương đối vào khóa tương ứng để thử hình gốc trong `assets_custom/`. Xem [quy chuẩn hình ảnh](ASSET_SPEC.md).

### Hình ảnh M1

Đã tra cứu các mục [mỏ vàng](https://thekingiswatching.wiki.gg/wiki/Gold_Mine), [lâu đài](https://thekingiswatching.wiki.gg/wiki/Castle), [đơn vị](https://thekingiswatching.wiki.gg/wiki/Category%3AImages/Units) và [quái](https://thekingiswatching.wiki.gg/wiki/Enemies) của The King is Watching để tham khảo. Hai thành, lính và mỏ được vẽ riêng cho Kingdom. Bộ Ninja Adventure có ghi nguồn và giấy phép CC0 trong `assets_cc0/`. Hai quái Tiny RPG lấy từ các gói do người chơi cung cấp trong `asset/`, chỉ dùng cục bộ.
