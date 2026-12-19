# Kingdom • Quy chuẩn tài nguyên 2D

**M1 · Bản đồ 100×100.** Hai thành dùng hình 96×96 vẽ bằng mã. Sân đá thành người rộng 5×4 ô. Cây, núi, hoa, hiệu ứng và một số biểu tượng từ bộ [Ninja Adventure](../assets_cc0/ninja_adventure/README.md) (CC0). Hai quái Tiny RPG tùy chọn chỉ nằm ở máy cục bộ, có hình CC0 dự phòng.

- `python tools/draw_allies.py` dùng Pillow xuất ba atlas 384×144 trong `assets_custom/units/`. Mỗi khung 48×48, ba hàng đứng, đi và hành động có 6, 8 và 6 khung. Tỷ lệ vẽ 0,875 cho chiều cao nhân vật khoảng 28 px. Giữ mặt trong bóng mũ. Phân biệt bằng khiên lam, mũ trùm xanh và cung, hoặc đèn mũ và cuốc.
- `python tools/draw_mine.py` dùng Pillow tạo ba PNG trong `assets_custom/buildings/`. Khung 48×48 hiển thị ở 72×72. Vàng có phù hiệu trên xà gỗ, sắt có ống khói và dầm tán đinh, kim cương có mái nhọn và cụm pha lê. Khóa lần lượt là `node.mine`, `node.mine.iron`, `node.mine.diamond`.
- Các bảng bên dưới gồm cả tài nguyên dự kiến cho các mốc sau.

## Ngôn ngữ hình ảnh

Nhìn từ trên xuống, thấy một phần mặt đứng của tháp và vách đá. Ánh sáng tới từ góc trên trái. Dùng mảng tối liền khối, viền ngoài 1 px, mỗi vật liệu có 3–4 sắc độ. Giữ nền ít tương phản để người chơi nhìn rõ vũ khí, cờ hiệu và cảnh báo khi thu nhỏ.

| Nhóm | Màu từ tối đến sáng | Dấu hiệu nhận biết khi mất màu |
|---|---|---|
| Viền, bóng và bảng HUD | `#422E32` · `#27516A` · `#FFEDBD` | Viền trong mảnh, góc vát |
| Đồng bằng, đường mòn | `#74AF5A` · `#A6D05C` · `#F7C579` | Cỏ thưa, đường có hai vệt bánh xe |
| Rừng | `#152E30` · `#215346` · `#44835C` | Tán ba tầng, chân cây tối |
| Núi và tàn tích | `#323347` · `#66627B` · `#ACA6AC` | Đỉnh tam giác, vách thẳng. Tàn tích có đỉnh gãy |
| Nước | `#3198D1` · `#43D4D6` · `#77E8CE` | Gợn ngang ngắn, bờ có bọt |
| Phe Người | `#22487B` · `#61BCE1` · `#F6D48B` | Khiên tròn, cờ đuôi én, tháp vuông |
| Phe Quái và đất tha hóa | `#392039` · `#8145B9` · `#FFCCFE` | Sừng nhọn, nứt hướng tâm, cổng hình hàm răng |
| Chữ và nguy hiểm | `#F6EAD1` · `#FF463E` | Chữ sáng trên nền tối. Vùng sát thương có viền kép và sọc chéo |

## Quy cách xuất

- Vẽ mới toàn bộ. Lưu tệp phát hành trong `assets_custom/`, chia thành `tiles/`, `buildings/`, `units/`, `ui/`, `cards/`, `vfx/` và `audio/`. Dùng tên ASCII chữ thường, phân từ bằng dấu gạch dưới.
- Mã game chỉ yêu cầu khóa logic. `data/asset_manifest.json` ánh xạ khóa sang tài nguyên. Khi thay hình, giữ khóa và kích thước khung ổn định. Chỉ đưa hình tự tạo vào kho mã nguồn. Không trích xuất, chép nét hoặc đóng gói lại nội dung từ thư mục tham khảo.
- Xuất PNG RGBA 8 bit mỗi kênh, sRGB, alpha thẳng. Ảnh động là một hàng khung bằng nhau theo thứ tự phát, không cắt lề trong suốt, không xoay hay nén mất dữ liệu. Chiều rộng tệp bằng chiều rộng khung nhân số khung.
- Mỗi ô thế giới rộng 32 px ở tỷ lệ gốc. Gốc sprite thế giới ở **giữa cạnh dưới** (`w/2, h` tính từ góc trên trái), trùng điểm chân hoặc giữa cạnh trước của nền móng. Giữ cố định qua mọi khung. Hình lớn có thể nhô lên trên ô. Vùng chiếm chỗ lấy từ dữ liệu bản đồ. UI dùng tâm để lật và xoay.
- Lọc nearest-neighbor, không mipmap. Căn tọa độ cuối vào pixel màn hình. Ưu tiên tỷ lệ nguyên ở mức zoom mặc định và khi phóng lớn. Không đưa chữ tài nguyên, chỉ số hoặc tên thẻ vào ảnh.

## Danh mục dự kiến

| Hạng mục | Khung gốc (px) | Khóa mẫu và biến thể |
|---|---|---|
| Mặt đất | 32×32 | Bốn khóa địa hình M0 cùng `tile.path`, `tile.corrupt`. Thêm lớp bờ và mép chuyển tiếp |
| Lớp che | 32×64 hoặc 32×32 | `tile.forest.canopy`, `tile.mountain.cliff`, `cover.bush`, `cover.rock`, `cover.ruin` |
| Thành | 96×96 | `building.keep`, `building.keep.tier_2`, `building.keep.tier_3`, `building.portal`, `building.portal.barrier` |
| Điểm khai thác | 32×32 hoặc 32×64 | `node.iron`, `node.gold`, `node.diamond`, `node.gems`, `node.faith` (đền), `node.renown` (chốt), `node.water`, `building.flag` |
| Quân ta | 32×32, kỵ sĩ và tướng 64×64 | `unit.knight.idle`, cùng họ `archer`, `mage`, `rider`, `cleric`, `miner`, `hero`. Phân biệt bằng dáng vũ khí |
| Quái | 32×32, tinh anh và boss 64×64 | `monster.grunt.walk`, `monster.flier.attack`, `monster.amphibian.idle`, `boss.warden.cast`. Chừa khoảng trống phía trên cho dấu báo kỹ năng |
| Tài nguyên | 24×24 và 48×48 | `ui.resource.gold` và các tên `food`, `wood`, `water`, `stone`, `iron`, `diamond`, `gems`, `faith`, `renown`. Bản lớn nhân đôi nguyên pixel |
| Trạng thái | 24×24 | `ui.state.wait` (khiên), `attack` (kiếm), `gather` (cuốc), `retaliate` (!), `concealed` (mắt gạch chéo). Làm mờ cuốc khi thiếu mỏ |
| Xúc xắc và Rune | 48×48 | `ui.dice.wood`, `iron`, `gold`, `crystal`, `legendary`. Ghép lớp `ui.dice.face_1` đến `face_12` lên thân. `ui.rune.weighted`, `exploding`, `reroll`, `resonance`, `faith` |
| Gói, lưng và khung thẻ | 96×144 | `card.booster_pack.rare`, `card.back`, `card.frame.legendary`, `card.foil`. Tách mép xé và mặt gói để có thể kéo |
| Tranh thẻ | 80×80 | `card.art.hero.knight`, `card.art.rune.weighted`, `card.art.relic.frost`, `card.art.spell.volley`, `card.art.economy.harvest` |

**Nối ô.** Mỗi lớp chuyển tiếp dùng mặt nạ 4 hướng với trọng số Bắc 1, Đông 2, Nam 4, Tây 8. Cộng các hướng có láng giềng cùng loại để chọn một trong 16 khung. Kiểm tra cả ô lẻ, ngõ cụt, góc, ngã ba và khối kín. Tách gợn nước động khỏi bờ tĩnh. Tách nền rừng, thân và tán để chỉ giảm alpha của tán gần quân ta. Sương, vùng cấm, vòng chọn và đường ngắm do renderer phủ riêng.

## Nhịp hoạt ảnh

Đơn vị thời gian là bước mô phỏng 1/60 giây. Số khung tính từ 1. Mốc đồng bộ là gợi ý để ghép hiệu ứng với sự kiện gameplay. Logic chiến đấu quyết định thời điểm gây sát thương.

| Clip | Số khung × số bước mỗi khung | Phát lại và điểm nhấn |
|---|---|---|
| `idle` | 4 × 12 | Lặp, nhịp thở 1 px |
| `walk` | 6 × 5 | Lặp, chân chạm đất ở khung 1 và 4 |
| `attack` | 6 × 4 | Một lần, tiếp xúc hoặc rời dây cung ở khung 4 |
| `gather` | 6 × 8 | Lặp, cuốc chạm mỏ ở khung 5 |
| `cast` | 8 × 5 | Một lần, lóe sáng ở khung 6 |
| `hurt` | 2 × 4 | Một lần, giật vai rồi hồi phục |
| `die` | 6 × 6 | Một lần, giữ khung cuối đến khi gỡ thực thể |
| Gợn nước, cờ, cổng | 4 × 10 | Lặp, lệch pha theo ô |

**Hiếm và hiệu ứng thẻ.** Dùng cùng quy ước cho gói, khung và huy hiệu. Common xám bạc `#A9B2BF`, Uncommon lục `#7DD695`, Rare lam `#64ADFF`, Epic tím `#BF87F2`, Legendary hổ phách `#FFC857`, Mythic đỏ hồng `#FF6584`. Từ thấp đến cao có 1–6 vạch nổi trên đỉnh. Chừa ô tranh tại (8, 16) và vùng chữ bên dưới. Quét sáng theo mặt nạ viền sau khi lật, giữ vùng chữ ổn định. Hiệu ứng mở gói và nảy xúc xắc dùng thời gian UI để vẫn hoạt động trong Tactical Pause.

## Điều kiện nghiệm thu từng đợt

- [ ] Đối chiếu khóa, nguồn gốc và tệp. Không có đường dẫn tuyệt đối hay phụ thuộc vào hai thư mục tham khảo trong bản phát hành.
- [ ] Đọc header PNG và kiểm tra toàn bộ khung theo bảng. Nền ô phải kín. Sprite rời có vùng alpha 0 và phần nhìn thấy. Soi viền trên cả nền trắng và đen để tìm quầng.
- [ ] Phát từng clip trên lưới tại 1×, 2×, 3× và khi lật ngang. Kiểm tra chân không trượt, không cắt vũ khí, không lấy nhầm pixel khung kề.
- [ ] Ghép thử đủ 16 mặt nạ. Đặt lính vào rừng, sát vách núi và sát thành. Kiểm tra dấu phản công, mắt gạch chéo và vùng cấm vẫn dễ đọc khi có sương.
- [ ] Kiểm tra 10 tài nguyên ở cả hai cỡ, sáu bậc thẻ ở chế độ xám, năm lá bài cùng lúc tại 1280×720 và 1920×1080. Chữ tiếng Việt có dấu phải nằm trọn khung.
- [ ] Thử khóa thiếu và tệp lỗi để xác nhận hình dự phòng hoạt động. Khi chuyển sang M5, ghi nhận số khóa còn dùng hình dự phòng trong lượt chạy bình thường và đưa về 0.
