<div align="center">

<img src="docs/media/banner.webp" width="100%" alt="Kingdom · Cổng Nhật Thực: bảy anh hùng đứng trước nhật thực, tử thần và rồng băng ở hai bên">

### Mặt trời đã tắt. Bảy anh hùng, sáu vùng đất, mười hai trận boss.

Game sinh tồn đánh boss, đồ họa pixel dark fantasy, viết bằng C++20 và raylib.

<a href="https://kingdom-eclipse.pages.dev"><img src="docs/media/nut-choi.png" width="260" alt="Chơi trên web"></a>
&nbsp;
<a href="https://github.com/DOANHONGBAO/kingdom/releases/latest"><img src="docs/media/nut-tai.png" width="260" alt="Tải bản Windows"></a>

[Demo](#demo) · [Anh hùng](#anh-hùng) · [Boss](#boss) · [Cẩm nang người chơi](docs/GUIDE.md) · [Dành cho lập trình viên](#dành-cho-lập-trình-viên)

</div>

## Demo

Chọn một anh hùng, dẫn theo tối đa mười lính, sống sót qua từng đêm nhật thực rồi hạ con boss đang chờ ở cuối vùng đất.

<div align="center">
<img src="docs/media/demo.webp" width="100%" alt="Cảnh trong trận: mưa thiên thạch, rồi bốn boss chính">
</div>

<br>

<table>
<tr>
<td width="50%"><img src="docs/media/man-chon-anh-hung.webp" alt="Màn chọn anh hùng"></td>
<td width="50%"><img src="docs/media/man-tien-hoa.webp" alt="Kỵ sĩ tiến hóa thành Hiệp sĩ sư tử"></td>
</tr>
<tr>
<td align="center">Chọn anh hùng</td>
<td align="center">Tiến hóa giữa trận</td>
</tr>
<tr>
<td><img src="docs/media/man-cay-ky-nang.webp" alt="Cây kỹ năng hình chòm sao"></td>
<td><img src="docs/media/man-phao-dai.webp" alt="Pháo đài có ba hộ vệ canh rương"></td>
</tr>
<tr>
<td align="center">Cây kỹ năng hình chòm sao</td>
<td align="center">Pháo đài giấu kho báu</td>
</tr>
</table>

## Anh hùng

<table>
<tr>
<td width="25%" align="center" valign="top"><img src="docs/media/hero-ky-si.webp" alt="Kỵ sĩ bình minh"><br><b>Kỵ sĩ bình minh</b><br>Giáp dày, vung kiếm quét ngang trước mặt.</td>
<td width="25%" align="center" valign="top"><img src="docs/media/hero-xa-thu.webp" alt="Nữ xạ thủ"><br><b>Nữ xạ thủ</b><br>Bắn tên liên tục, chạy nhanh.</td>
<td width="25%" align="center" valign="top"><img src="docs/media/hero-phap-su.webp" alt="Pháp sư lửa"><br><b>Pháp sư lửa</b><br>Cầu lửa chậm nhưng nổ lan.</td>
<td width="25%" align="center" valign="top"><img src="docs/media/hero-sat-thu.webp" alt="Sát thủ bóng đêm"><br><b>Sát thủ bóng đêm</b><br>Máu mỏng, nhát chém chí tử.</td>
</tr>
<tr>
<td width="25%" align="center" valign="top"><img src="docs/media/hero-bua-sam.webp" alt="Chiến tướng búa sấm"><br><b>Chiến tướng búa sấm</b><br>Búa nặng, choáng cả bầy quái.</td>
<td width="25%" align="center" valign="top"><img src="docs/media/hero-ba-tuoc.webp" alt="Bá tước máu"><br><b>Bá tước máu</b><br>Càng ít máu càng mạnh, chém để hút lại.</td>
<td width="25%" align="center" valign="top"><img src="docs/media/hero-tho-may.webp" alt="Thợ máy"><br><b>Thợ máy</b><br>Dựng ụ súng tự bắn khắp trận địa.</td>
<td width="25%" align="center" valign="top"><img src="docs/media/hero-doi-linh.webp" alt="Đội lính"><br><b>Đội lính</b><br>Xạ thủ, vệ binh và lính pháo theo chân anh hùng.</td>
</tr>
</table>

Mỗi anh hùng tiến hóa bốn lần trong một lượt chơi. Mỗi lần có hình mới, tên mới và một chiêu mới.

<div align="center">
<img src="docs/media/tien-hoa.webp" width="100%" alt="Năm dạng của Kỵ sĩ bình minh, từ cấp 1 đến cấp 120">
</div>

## Boss

Mỗi vùng đất có một boss phụ canh đường và một boss chính ở cuối. Đây là sáu boss chính.

<table>
<tr>
<td width="33%" align="center" valign="top"><img src="docs/media/boss-lanh-chua-tro-tan.webp" alt="Lãnh chúa tro tàn"><br><b>Lãnh chúa tro tàn</b><br>Đồng Cỏ Gió</td>
<td width="33%" align="center" valign="top"><img src="docs/media/boss-nu-vuong-vuc-sau.webp" alt="Nữ vương vực sâu"><br><b>Nữ vương vực sâu</b><br>Nghĩa Địa Sương</td>
<td width="33%" align="center" valign="top"><img src="docs/media/boss-tu-than-nhat-thuc.webp" alt="Tử thần nhật thực"><br><b>Tử thần nhật thực</b><br>Khe Nứt Hư Không</td>
</tr>
<tr>
<td width="33%" align="center" valign="top"><img src="docs/media/boss-bo-cap-hoang-kim.webp" alt="Bọ cạp hoàng kim"><br><b>Bọ cạp hoàng kim</b><br>Sa Mạc Hoàng Kim</td>
<td width="33%" align="center" valign="top"><img src="docs/media/boss-rong-bang.webp" alt="Rồng băng vĩnh cửu"><br><b>Rồng băng vĩnh cửu</b><br>Băng Nguyên Vĩnh Cửu</td>
<td width="33%" align="center" valign="top"><img src="docs/media/boss-mat-troi-den.webp" alt="Mặt trời đen"><br><b>Mặt trời đen</b><br>Cung Nhật Thực</td>
</tr>
</table>

## Dành cho lập trình viên

| Tài liệu | Nội dung |
|---|---|
| [Cẩm nang người chơi](docs/GUIDE.md) | Phím điều khiển, luật chơi, chỉ số |
| [Build và phát hành](docs/BUILD.md) | Build trên Windows, chạy test, ra bản mới |
| [Bản web](docs/WEB.md) | WebAssembly, Cloudflare Pages, bảng xếp hạng |
| [AGENTS.md](AGENTS.md) | Bản đồ mã nguồn theo tính năng |

## Giấy phép

Copyright 2026 Đoàn Hồng Bảo. Mã nguồn và các hình tự vẽ của dự án được phát hành theo [Apache License 2.0](LICENSE).

Các phần sau giữ giấy phép riêng, không thuộc Apache 2.0:

- Nhạc trong `assets_cc0/music`: [CC0 1.0](assets_cc0/music/LICENSE.txt), nguồn và tác giả ở [README](assets_cc0/music/README.md).
- Hình Ninja Adventure trong `assets_cc0/ninja_adventure` và các hình lấy từ đó trong `assets_custom/foes`: [CC0 1.0](assets_cc0/ninja_adventure/LICENSE.txt).
- Phông VT323: [SIL Open Font License](assets_custom/fonts/OFL.txt).
- raylib và nlohmann/json, được CMake tải lúc build: giấy phép đi kèm từng thư viện.
