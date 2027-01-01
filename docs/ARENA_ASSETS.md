# Tài nguyên của Cổng Nhật Thực

Hai thư mục tham khảo do người dùng cung cấp được mở chỉ đọc. Các công cụ không chạy tệp thực thi trong đó. Chúng đọc các hình đã đóng gói, không lấy mã game, âm thanh hoặc nhạc. Các ảnh chỉ dùng cho bản thử tại máy này. Chưa xác minh quyền phân phối lại ảnh của hai trò chơi.

- **The King Is Watching** cung cấp chuyển động của quái, boss, một số đồng đội và từng vật trang trí rời. Công cụ chọn sprite theo chỉ mục trong bản `data.win` cục bộ. Bộ đọc `2zoq` sử dụng BZip2 và biến thể QOI của GameMaker, đối chiếu [mô tả bộ chuyển đổi QOI](https://github.com/UnderminersTeam/UndertaleModTool/blob/master/UndertaleModLib/Util/QoiConverter.cs). Không nhập bản đồ hoặc toàn cảnh.
- **Booster Pack Heroes** cung cấp các biểu tượng rương, xúc xắc, phép và cổ vật từ ảnh Unity. Vị trí khung và nội dung thẻ được xây dựng trong `Views.cpp`.
- **[Tiny RPG Character Asset Pack 01 của Zerie](https://zerie.itch.io/tiny-rpg-character-asset-pack)** cung cấp chuyển động Soldier từ gói miễn phí trong `asset/`. Mã `Art::champion` thêm chùm lông mũ và áo choàng đỏ hoặc xanh theo khung chuyển động. Bản thử sử dụng khung 100×100.
- **Hình tự vẽ** trong `src/arena/Sprites.cpp` gồm Nữ xạ thủ, Pháp sư lửa, dạng tiến hóa của cả ba loại lính, sáu biểu tượng kỹ năng anh hùng, cánh vàng và ngọn lửa. Chúng được viết bằng mã nên có mặt cả khi thiếu bộ hình cục bộ, và phân phối được cùng game.
- **Sát thủ bóng đêm, Chiến tướng búa sấm, Bá tước máu, Thợ máy** được tự vẽ từ đầu trong `src/arena/HeroSprites.hpp`, gồm thân, chân, vũ khí, dạng tiến hóa, ụ súng, mìn, tên lửa và tám biểu tượng kỹ năng. Khóa sprite là `hero3` đến `hero6`, thêm đuôi `e` cho dạng tiến hóa. Vài cơ chế tham khảo ý tưởng nhân vật của Brotato, không dùng hình của game đó.
- **Tướng, lính, quái, trùm phụ và mười boss** nằm trong `assets_custom/cast`, tự vẽ từ đầu bằng `tools/draw_heroes.py` với bộ cọ `tools/chibi.py`. Riêng quái thường, quái tinh anh (`tools/draw_monsters.py`), lính và trùm phụ (`tools/draw_warband.py`), bốn boss phụ `boss6`–`boss9` (`tools/draw_subbosses.py`) vẽ bằng bộ cọ `tools/grim.py` (có khối, ánh sáng, chất liệu) theo phong cách dark fantasy. Bản tinh anh là tệp cùng tên thêm chữ `x`, game vẽ ở cùng cỡ điểm ảnh. Phong cách đầu to, thân ngắn, mảng màu phẳng, viền đậm lấy cảm hứng từ Soul Knight theo ý chủ dự án. Không chép, dò nét hay dùng tệp hình của game đó. Các hình này được đưa lên Git, đóng gói cùng game và được ưu tiên hơn hình cùng tên ở nơi khác. Hình chữ trong `Sprites.cpp` và `HeroSprites.hpp` chỉ còn là hình dự phòng.
- **Dạng tiến hóa của anh hùng** (`hero<số>1` đến `4`), dạng biến thân (`hero<số>x`) và bảy vật phẩm (`item0` đến `item6`) nằm trong `assets_custom/heroes`, do `tools/draw_heroes.py` tự vẽ. Mỗi dạng là một dòng trong `FORMS`. Mỗi tấm có 8 cột, 3 hàng: đứng, đi, đánh. Ô 72×60, chân ở điểm (34, 52), mặt sang phải.
- **Vật phẩm và biểu tượng** trong `assets_custom/items` do [tools/draw_items.py](../tools/draw_items.py) vẽ mới bằng các khối điểm ảnh, dùng cọ và bảng màu của [tools/chibi.py](../tools/chibi.py). Dùng Pillow và NumPy rồi chạy `python tools/draw_items.py` để xuất PNG cùng `frames.json`. Bộ hình gồm sáu cổ vật, bốn vũ khí phụ, ba thẻ phép, 14 thẻ kỹ năng, phước lành, ba rương, tim, nam châm, ba loại ngọc, xu, vàng và biểu tượng cây kỹ năng. Các nét viền đậm và mảng màu phẳng cùng phong cách với dàn tướng. Không sử dụng ảnh Soul Knight hay thư mục `assets_local/arena/ui`. CMake đóng gói bộ hình cho cả Windows và web.
- **Sáu boss chính** nằm trong `assets_custom/bosses` (`boss0w0.png` đến `boss5w2.png`), tự vẽ bằng [tools/draw_lords.py](../tools/draw_lords.py). Mỗi boss có ba tờ theo mức hư hại: hai thanh máu đầu, hai thanh sau, thanh cuối. Boss ải 1 và 2 có ba thanh, mỗi thanh một tờ. Mỗi tờ có năm hàng tám khung, xem [tools/lordkit.py](../tools/lordkit.py). `cast/boss0.png` đến `cast/boss5.png` là hàng đi của tờ đầu, dùng khi thiếu tờ lớn. Game chỉ giữ tờ của boss đang ở trên sân. Vùng va chạm không đổi theo hình.
- **Dáng của boss phụ** (`boss6w0` đến `boss9w0`, `redsamuraiw0`, `redtenguw0`, `bluetenguw0`) do [tools/draw_subposes.py](../tools/draw_subposes.py) tạo từ hình của `draw_subbosses.py` và `draw_warband.py`.
- **Mẫu boss cũ và đạn:** [tools/draw_boss_video.py](../tools/draw_boss_video.py) còn giữ mẫu boss cũ cho video, không chép vào `cast`. Đạn của địch trong phòng boss dùng `assets_custom/fx/orb.png`.
- **Các dạng Kỵ sĩ và sáu tướng còn lại** dùng bộ cọ của Kỵ sĩ bình minh. [tools/redraw_heroes.py](../tools/redraw_heroes.py) vẽ lại Kỵ sĩ Bình minh bằng mã pixel từ mẫu ý tưởng tạo với Higgsfield Muse Image 2.0. Chạy `python tools/draw_heroes.py --only 1 1e 11 12 13 14 1x` để xuất cả bảy dạng. Mỗi dạng có 6 khung đứng, 8 khung chạy và 6 khung chém. Mẫu trong `style_sample` là bản cũ. [tools/redraw_adventurers.py](../tools/redraw_adventurers.py) vẽ sáu tướng còn lại, dạng `e`, bốn mốc tiến hóa cấp 30, 60, 90, 120 và dạng biến thân `x`. Mẫu ý tưởng sáu tướng do Higgsfield Muse Image 2.0 tạo. Mỗi động tác và vũ khí được dựng lại trên lưới pixel bằng mã. [tools/redraw_soldiers.py](../tools/redraw_soldiers.py) vẽ Xạ thủ, Lính pháo, Vệ binh và ba bản tiến hóa, mỗi tấm tám khung. Màn chọn anh hùng dùng cùng sprite tiến hóa với trong trận. [tools/draw_heroes.py](../tools/draw_heroes.py) xuất cả hai nhóm, giữ ô 72 × 60 và ba hàng đứng, đi, ra đòn.
- **Mẫu dark fantasy ban đầu** nằm trong `assets_custom/style_sample`. [tools/draw_style_sample.py](../tools/draw_style_sample.py) vẽ mới Kỵ sĩ bình minh, Vệ binh, goblin, Lãnh chúa tro tàn ở hai trạng thái máu, đạn đỏ và sàn đá. Kỵ sĩ dùng giáp sáng với vải xanh. Boss trong mẫu được phóng lớn 27% khi vẽ, neo ở chân và giữ nguyên vùng va chạm. Đạn mẫu to hơn 75% so với mẫu đầu, vẫn có viền trắng. Hai loạt đạn chụp ở 100% và 25% máu là bố trí riêng của Kingdom, có hai hàng so le chừa lối giữa và thêm đạn ở hai mép khi boss yếu máu. Đây là bố trí xem thử hình, chưa gắn vào hành vi trong trận. Các PNG nhân vật giữ tên, kích thước, số khung và cùng bản khai `frames.json` của bộ hiện tại. Chạy bản Dev với `--style-sample` từ `out/style-sample` để xuất bốn ảnh. Sau đó chạy `python tools/draw_style_sample.py --compare out/style-sample` từ gốc repo. Mẫu chạy riêng trong chế độ xem thử và không được đóng gói cùng game.
- **Hiệu ứng chiến đấu** nằm trong `assets_custom/fx/fx.png`, do `tools/draw_effects.py` tự vẽ từ nhiễu và hình cơ bản nên phân phối được cùng game. Vị trí khung khai báo lại ở `src/arena/Fx.cpp`.
- **Hiệu ứng riêng của từng boss** nằm trong `assets_custom/fx/bossfx.png`, do `tools/draw_boss_fx.py` tự vẽ bằng nhiễu và hình cơ bản, không lấy từ game nào. Mười ba hàng, mỗi hàng một phong cách: đạn nhỏ, đạn lớn, vụ nổ, ngọn sóng, tia và dấu báo. Hàng đầu có thêm thùng thuốc súng.
- **Cảnh và âm thanh riêng của từng boss** nằm trong `assets_custom/fx/boss` và `assets_custom/sfx/boss`, do `tools/draw_manners.py` tính ra từ hình cơ bản, dao động và nhiễu. Không có mẫu âm thanh hay hình nào lấy từ ngoài.
- **Đấu trường** dùng lưới nhiễu và đường mòn thay đổi theo ải và phòng trong `src/arena/Art.cpp`. Kích thước vùng đi lại và giới hạn camera đọc từ `data/arena.json`.
- **Đồng cỏ, nghĩa địa, đất tro** (phòng 1 của ải 1, 2, 3) dùng 20 hình do `tools/draw_opening.py` tự vẽ. Chạy `tools/draw_maps.py` để tạo lại.
- **Đầm lầy, thiên đàng, địa ngục** dùng 21 hình trong `assets_custom/maps`, do `tools/draw_maps.py` tự vẽ từ đầu. Các hình này được đưa lên Git và đóng gói cùng game. Màu nền và mật độ vật trang trí nằm trong `src/arena/Terrain.cpp`. Giữ dung nham tối hơn đạn địch và vòng báo đòn.
- **Phép và hố tím** trong `assets_custom/spells` do [tools/draw_spells.py](../tools/draw_spells.py) vẽ bằng mã, gồm 15 dải hình cùng `frames.json`. Ý tưởng bố cục tham khảo từ ảnh phác bằng Higgsfield (Muse Image 2.0), ảnh phác không nằm trong game. Không dùng hình trích từ game khác.
- **Hình quái cũ** nằm trong `assets_custom/foes`, do `tools/import_foes.py` tạo từ [Ninja Adventure](https://pixel-boy.itch.io/ninja-adventure-asset-pack) của Pixel-boy và AAA, giấy phép CC0 (kèm `LICENSE.txt`), nên được đưa lên Git và đóng gói. Công cụ chỉ lấy cột nhìn sang phải, bốn khung là một chuyển động. Bọ cạp hoàng kim và Mặt trời đen được tự vẽ trong cùng công cụ. Game chỉ dùng các hình này khi `assets_custom/cast` thiếu khóa cùng tên.
- **Sa mạc, băng nguyên, cung nhật thực** dùng 16 hình do `tools/draw_frontier.py` tự vẽ. Chạy `tools/draw_maps.py` để tạo lại.
- **Khung, thanh máu, nút, chữ số** của giao diện do mã trong `src/arena/Skin.hpp` tự vẽ trên lưới 2 px, không cần tệp ảnh. Kiểu viền chạm và hoa văn góc tham khảo phong cách của [Tiny RPG Mana Soul GUI](https://opengameart.org/content/tiny-rpg-mana-soul-gui) (CC0), không sao chép hình của bộ này. Khi thêm màn mới, dùng `frameBox`, `gauge` và `button` trong `Views.cpp` để giữ cùng chất liệu.
- **Nhạc nền** trong `assets_cc0/music` gồm 16 bản CC0 từ OpenGameArt, được đưa lên Git và đóng gói cùng game. Tác giả và nguồn ở [README](../assets_cc0/music/README.md) của thư mục.
- **Phông VT323** của Peter Hull trong `assets_custom/fonts`, tải từ [kho Google Fonts](https://github.com/google/fonts/tree/main/ofl/vt323), theo giấy phép SIL Open Font License. Giữ `OFL.txt` cạnh tệp phông khi phân phối. Chữ từ cỡ 22 trở lên dùng phông này, chữ nhỏ dùng Segoe UI để dấu tiếng Việt dễ đọc.

## Tạo lại trên máy phát triển

Cần giữ đúng cấu trúc các tệp nguồn cục bộ. Chạy từ thư mục gốc với Python, Pillow, UnityPy và g++. Trình nhập GameMaker phụ thuộc chỉ mục của bản game đã khảo sát. Nếu phiên bản thay đổi, kiểm tra lại danh sách sprite trước khi nhập.

```powershell
uv venv --python 3.12 build/art-tools
uv pip install --python build/art-tools/Scripts/python.exe UnityPy==1.26.2 Pillow
build/art-tools/Scripts/python.exe tools/import_tiny.py
build/art-tools/Scripts/python.exe tools/import_arena.py
build/art-tools/Scripts/python.exe tools/import_arena_ui.py
```

Các lệnh tạo ảnh cục bộ dưới `assets_local/arena` và `assets_local/tiny`. Để thay bộ hình, giữ tên khóa và khai báo số khung nằm ngang ở `frames.json`. Kiểm tra lại màu, tư thế nhân vật, tỷ lệ va chạm và vùng cảnh báo boss trong bản chạy trước khi dùng.

## Vẽ lại tướng, lính, quái, boss

Cần Python có Pillow và NumPy. Ba lệnh đầu lưu bảng xem trước. Các lệnh sau ghi lại toàn bộ hình: `draw_subbosses.py` ghi bốn boss phụ, `draw_monsters.py` ghi quái thường và tinh anh, `redraw_soldiers.py` ghi lính, `draw_warband.py` ghi trùm phụ (thêm chữ `c` là dáng ra chiêu).

```powershell
python tools/draw_heroes.py --preview out/heroes.png 1 14 1x
python tools/draw_monsters.py --preview out/foes.png slime bear bearx
python tools/draw_subbosses.py --preview out/bosses.png boss6 boss6c
python tools/draw_heroes.py
python tools/draw_subbosses.py
python tools/draw_lords.py
python tools/draw_subposes.py
python tools/draw_monsters.py
python tools/redraw_soldiers.py
python tools/draw_warband.py
```

Tờ `hero0` đến `hero6` và bản đuôi `e` có ô 72 × 60, 8 cột, 3 hàng: đứng (6 khung), đi (8), đánh (6). Các khóa khác có một hàng 8 khung, chân chạm đáy. `boss6c` đến `boss9c` là dáng ra đòn dự phòng khi thiếu tờ trong `bosses`, hiện khi trên sân có vùng cảnh báo hoặc boss đang lấy đà. Mỗi điểm ảnh bằng 2 điểm màn hình, tinh anh bằng 3. Mọi nhân vật nhìn sang phải.

## Hoạt ảnh hay biến thể

Số khung trong `frames.json` không cho biết các khung có phải một chuyển động hay không. `propFrame` trong `src/arena/Terrain.cpp` chỉ phát khung cho `meadowmill`, `gravelamp`, `hellbrazier`. Vật khác giữ một khung cố định theo vị trí. Khi thêm vật có chuyển động thật, thêm khóa vào hàm đó.

Sprite quái, boss và lính đều vẽ mặt sang phải. `Enemy::faceLeft` quyết định khi nào lật hình. Cỡ quái đặt theo số điểm màn hình trên mỗi điểm ảnh trong `Art::foeHeight`.

## Video xem mẫu sáu boss

[draw_boss_video.py](../tools/draw_boss_video.py) dùng chung bộ cọ của mẫu dark fantasy để vẽ năm boss mới. Lãnh chúa tro tàn dùng hình đã duyệt. Các khung đứng và niệm chiêu giữ kích thước, tên tệp và số khung của bộ đang dùng trong game.

Chế độ Dev `--boss-video` chọn một chiêu có sẵn cho từng boss rồi quay trực tiếp mô phỏng ở 24 FPS. Cảnh quay dùng sàn tối. Boss và đạn có cùng cỡ như trong game. Mỗi cảnh dài tám giây. Mẫu và video nằm trong `out/`.

Chạy từ thư mục gốc với Python có Pillow, NumPy và imageio-ffmpeg, sau khi build cấu hình `KINGDOM_DEV=ON`. Chỉnh đường dẫn tệp thực thi cho khớp với thư mục build.

```powershell
python tools/draw_boss_video.py out/boss-video/art
.\build\dev\Kingdom.exe --boss-video out/boss-video/art out/boss-video/frames
python tools/encode_boss_video.py out/boss-video/frames out/boss-video
```

Bản kiểm tra đầy đủ dùng `--boss-phases`. Video lấy một chiêu hoặc tổ hợp có sẵn mỗi phase, gồm 30 phase boss cuối ải và 12 phase boss phụ. Từ phase 2, cảnh bắt đầu ở ngưỡng máu kích hoạt chuyển phase của game. Boss phụ trong video dùng hình hiện tại. Bảng ngoại hình cho sáu boss cuối ải là mẫu duyệt độc lập.

```powershell
.\build\dev\Kingdom.exe --boss-phases out/boss-video/art out/boss-video/phase-frames
python tools/encode_boss_phases.py out/boss-video/phase-frames out/boss-video/Kingdom-All-Boss-Phases.mp4
python tools/draw_boss_phase_board.py out/boss-video/art/cast out/boss-video/boss-phase-art.png
```

### Nữ vương vực sâu

`SeaArt.cpp` đọc các dải PNG do `python tools/draw_sea.py` (Pillow và NumPy) tạo ở `assets_custom/fx/boss/abyss`. Xúc tu có 4 khung mọc, 6 khung chờ, 5 khung quật và 5 khung gãy. Trạng thái `Run::sea` điều khiển giờ đánh và điểm neo của cả hai chiêu phối hợp. Các đòn thường, cung trượt và vệt nước dùng `Run::queen`. `LordArt.cpp` chọn thêm bốn khung nằm trượt do bộ cọ của Nữ vương vẽ. Tham khảo ý tưởng màu nước và giác hút từ một lượt miễn phí Higgsfield Muse Image 2.0. Toàn bộ hình trong trận được vẽ bằng mã và bộ hình Kingdom.

### Sáu lính hỗ trợ

Sáu lính mới dùng dải 48 × 32, 8 khung di chuyển, 6 khung hành động và 1 khung nghỉ khiên. Tham khảo bố cục và màu từ một lượt Muse Image 2.0 miễn phí, vẽ lại từng bộ bằng Pillow. Chạy `python tools/draw_recruits.py` để dựng cả hình và tiếng. Bản Dev có `--duel 1 3 0 52 -41` đến `-46` để quay từng lính.
