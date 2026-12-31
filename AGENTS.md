# Bàn giao Kingdom · Cổng Nhật Thực

Đọc [README](README.md) để xem luật chơi và phím điều khiển. Nhánh chính là `main`. Phiên bản hiện tại là game sinh tồn qua nhiều phòng, đánh boss cuối ải. Giao diện và tài liệu dùng tiếng Việt UTF-8.

## Bắt đầu từ bản clone mới

Trên Windows, mở PowerShell tại thư mục chứa `CMakeLists.txt`. Cần Git, MinGW-w64 hỗ trợ C++20, CMake 3.24 trở lên và Ninja trong PATH. Lần cấu hình đầu cần mạng để tải raylib 5.5 và nlohmann/json 3.12.0. Có thể build và chạy test mà không cần bộ hình cục bộ.

```powershell
git status --short --branch
cmake -S . -B build/dev -G Ninja -DCMAKE_BUILD_TYPE=Release -DKINGDOM_DEV=ON
cmake --build build/dev --parallel 5
ctest --test-dir build/dev --output-on-failure
.\build\dev\Kingdom.exe
```

Trên máy phát triển ban đầu, nếu CMake và Ninja nằm trong `build/tools/Scripts`, chạy `$env:PATH = "$PWD\build\tools\Scripts;$env:PATH"` trước khi cấu hình. Bật F1 trong bản Dev để xem thông số. Xem [hướng dẫn đóng gói](README.md#build-và-kiểm-tra) cho bản Release.

## Sửa ở đâu

| Việc cần làm | Điểm bắt đầu |
|---|---|
| Khởi động, đường dẫn dữ liệu, chế độ kiểm thử | [Main.cpp](src/arena/Main.cpp) |
| Vòng chơi, sát thương, đợt quái, boss, phần thưởng, camera | [Run.hpp](src/arena/Run.hpp) và [Run.cpp](src/arena/Run.cpp) thuộc thư viện `arena_sim`. Giữ mô phỏng độc lập với raylib và bước thời gian 1/60 giây. |
| Loại quái, trùm phụ | [Foes.cpp](src/arena/Foes.cpp), chỉ số ở `breeds`, `chiefs` trong [data/arena.json](data/arena.json). Hình quái thường và tinh anh (`<tên>x.png`) do [draw_monsters.py](tools/draw_monsters.py) tạo, lính do [redraw_soldiers.py](tools/redraw_soldiers.py), trùm phụ do [draw_warband.py](tools/draw_warband.py). |
| Quái cầm cờ (buff) và quái mang khiên | [Escorts.cpp](src/arena/Escorts.cpp), dấu hiệu ở [EscortArt.cpp](src/arena/EscortArt.cpp), hình ở [draw_escorts.py](tools/draw_escorts.py) (`herald<ải>`, `guard<ải>`, thêm `c` là lúc gọi, `b` là khiên đã vỡ). Chỉ số ở mục `escorts` của JSON. Đòn mới của tướng đánh từ một phía cần gọi `Run::parry` trước `wound`. Xem bằng `--escorts <ải> [tướng]` ở bản Dev. Quái dịch chuyển: `Run::blink`, `Run::lash` trong Foes.cpp. |
| Chiêu của boss phụ và boss chính | [Bosses.cpp](src/arena/Bosses.cpp) chạy chuỗi chiêu ngẫu nhiên, [BossArt.cpp](src/arena/BossArt.cpp) vẽ vòng đấu, vũng, sóng, vật phụ. Máu, sát thương và bộ chiêu từng thanh ở `subs` (boss phụ) và `bosses` (boss chính) của `data/arena.json`, mỗi mục một ải. Mỗi phần tử của `phases` là một thanh máu, mỗi danh sách con là các chiêu ra cùng lúc. |
| Hình chiêu riêng của từng boss | `style` của boss trong `data/arena.json`. [BossFx.cpp](src/arena/BossFx.cpp) vẽ đạn, sóng, tia, dấu báo, vụ nổ và đòn tay từ `assets_custom/fx/bossfx.png`, do [tools/draw_boss_fx.py](tools/draw_boss_fx.py) vẽ (mỗi boss một hàng). Đường bay của đạn ở `Run::flight`, đòn tay ở `blowsOf` trong [Bosses.cpp](src/arena/Bosses.cpp). Đo tỉ lệ thắng từng boss: `build/dev/duel data 112 0`. Xem một chiêu trong game: `--duel <ải> <phòng> <thanh máu> <số ảnh> <thứ tự chiêu>` |
| Âm thanh và cảnh riêng của từng boss | Mỗi phong cách có một tệp trong [manners](src/arena/manners) (hình khi lấy đà, chém, mất thanh máu, gục ngã, xem [Manner.hpp](src/arena/Manner.hpp)) và một tệp trong [tools/manners](tools/manners) (vẽ `assets_custom/fx/boss`, tổng hợp 8 tiếng trong `assets_custom/sfx/boss`). Tạo lại bằng `python tools/draw_manners.py <phong cách>`, quay thử có tiếng bằng `python tools/boss_show.py OUT <ải> <phòng> <thanh máu> <số ảnh> <chiêu> --mp4` (-2 đánh gần, -3 mất thanh máu, -4 gục ngã) |
| Chỉnh chỉ số, kích thước đấu trường, mô tả thẻ | [data/arena.json](data/arena.json). Đối chiếu hiệu ứng thực tế trong `Run.cpp` khi sửa mô tả. |
| Nhiệm vụ và thành tựu | [Goals.cpp](src/arena/Goals.cpp), [GoalBoard.cpp](src/arena/GoalBoard.cpp). `recordGoals` chốt khi thắng phòng. `heroPrice` và `unlockHero` dùng chung danh sách `heroes`. Các trường v4 tùy chọn `goals`, `claimed` và `style` mặc định bằng 0. Giữ thứ tự mảng `goals` khi cập nhật. |
| Giao ước Nhật thực | `Run::pactReward` và `openChest` trong Run.cpp. [Pacts.cpp](src/arena/Pacts.cpp) hiện lựa chọn trước khi mở rương. `Progress::curses` là trường tùy chọn v4, mỗi bit ứng với một ải. `refresh` tính lại mức phạt từ chỉ số gốc. |
| Vũ khí phụ | [Armory.cpp](src/arena/Armory.cpp) chọn trang bị, [Weapons.cpp](src/arena/Weapons.cpp) tính đòn tự động và chiêu lướt, [WeaponArt.cpp](src/arena/WeaponArt.cpp) vẽ biểu tượng và hiệu ứng. Chỉ số thời gian trong giao diện phải khớp `attackFor`. |
| Pháo đài, rương gỗ, minimap | [Exploration.cpp](src/arena/Exploration.cpp), [ExplorationArt.cpp](src/arena/ExplorationArt.cpp) và mục `exploration` của JSON. Ải 1 với tướng bắn xa (`Run::hunted`) dùng `first_attackers`, `first_haste` và `first_crowd`. Hộ vệ ải 1 dùng `first_guard_hp`, mỗi đòn trừ 1 điểm (`Run::menace`). Dùng bộ sinh số ngẫu nhiên riêng để giữ thứ tự tung thẻ. |
| Nhật thực, quái tinh anh, rương, phòng bí mật | [Omens.cpp](src/arena/Omens.cpp), chỉ số ở mục `omens` của `data/arena.json`, hình vẽ bằng mã ở [OmenArt.cpp](src/arena/OmenArt.cpp), màn hình ở [OmenViews.cpp](src/arena/OmenViews.cpp) |
| Kinh nghiệm, ngọc và lên cấp | [Levels.cpp](src/arena/Levels.cpp), chỉ số ở mục `levels` của `data/arena.json`, hình vẽ ở [LevelArt.cpp](src/arena/LevelArt.cpp). Cấp nằm trong `Journal` và lưu ở `saves/arena-records.json`. Tối đa 120 viên ngọc, quá số đó thì gộp giá trị. |
| Tiến hóa anh hùng, vật phẩm hóa hình | [Evolution.cpp](src/arena/Evolution.cpp): `formStrike` (đòn phụ, gọi sau mỗi đòn của anh hùng), `circleGuards`, `eclipse`, `useStone` và `shapeTime`. Hình ở [FormArt.cpp](src/arena/FormArt.cpp), màn biến hình và ô tiến độ ở [Morph.cpp](src/arena/Morph.cpp). Mốc cấp và chỉ số ở `evolution`, tên dạng, chiêu và vật phẩm ở `forms`, `powers`, `shape` của từng dòng `heroes`. Đá tiến hóa là thẻ nối sau `catalog`, lấy bằng `Run::shapeCard`, số viên của từng tướng ở `Progress::stones`. `tick` cộng đá khi boss ải 6 chết, `shifted` là đang hóa hình. |
| Hình các dạng tiến hóa | [draw_heroes.py](tools/draw_heroes.py), mỗi dạng là một dòng trong `FORMS`, tạo ra `assets_custom/heroes/hero<số><dạng>.png` và các vật phẩm `item<số>.png`. Thiếu ảnh thì game dùng hình gốc. |
| Chơi tiếp giữa trận | [Room.cpp](src/arena/Room.cpp): `freeze` ghi trận của phòng thường thành JSON, `thaw` dựng lại. Nằm ở trường tùy chọn `field` của bản lưu v4. Trường mới trong `Enemy` hay `Run` cần nhớ qua lần thoát thì thêm vào cả hai hàm. Kiểm tra bằng `resume_tests`. |
| Bảng tổng kết và kỷ lục | `Views::recap`, [Records.cpp](src/arena/Records.cpp). Đòn đánh mới cần ghi chỉ mục thẻ vào `Shot::card` hoặc tham số `card` của `explode`. |
| Phím, menu, HUD, chọn thẻ và kỹ năng | [Views.cpp](src/arena/Views.cpp) |
| Ba xúc xắc: hình khối, lắc, nảy, dừng | [Dice.cpp](src/arena/Dice.cpp), gọi từ `Views::toss` và `Views::choices`. Kết quả có sẵn trong `Run::dice`, hoạt ảnh chỉ tính từ thời gian nên luôn dừng đúng mặt. |
| Màn hình khởi đầu, cài đặt | [Title.cpp](src/arena/Title.cpp), [Settings.hpp](src/arena/Settings.hpp) |
| Nhạc | [data/music.json](data/music.json) khai báo bản nhạc và bản dùng cho từng phòng, boss. Ải mới: thêm một mục vào `stages`, nếu chưa có thì mượn nhạc từ ải 1 trở đi. `gain` cân độ to giữa các bản. [Score.cpp](src/arena/Score.cpp) chọn bản nhạc và không cần thiết bị âm thanh, [Jukebox.cpp](src/arena/Jukebox.cpp) phát và chuyển nhạc, `Views::loudness` tính âm lượng. Tệp nhạc và giấy phép ở [assets_cc0/music](assets_cc0/music/README.md). Thiếu loa hoặc tệp nhạc thì game vẫn chạy, không có tiếng. |
| Hiệu ứng âm thanh | [Sounds.cpp](src/arena/Sounds.cpp) đọc các sự kiện `Run::cues` trước khi hình ảnh xử lý chúng. Dùng chung thiết bị với Jukebox. Âm lượng `effects` lưu trong cài đặt và độc lập với `music`. WAV và nguồn ở [assets_custom/sfx](assets_custom/sfx/README.md). |
| Cây kỹ năng | Mục `tree` của `data/arena.json`: `stats` theo thứ tự `enum Upgrade`, `gain` là điểm của nút nhỏ, vừa, lớn, `worth` là giá trị một điểm, `boss_steps` và `sub_boss_steps` là lượt nâng mỗi boss cho. `nodes` và `links` do [draw_tree.py](tools/draw_tree.py) ghi, đừng sửa tay. Đổi thứ tự nút thì tăng `layout`, bản lưu cũ sẽ được trả lại lượt nâng. Luật mở nút và sáu kỹ năng riêng của mỗi tướng ở [HeroTrees.cpp](src/arena/HeroTrees.cpp), hiệu ứng trong `Run::refresh`, màn hình ở [Tree.cpp](src/arena/Tree.cpp). |
| Độ khó theo ải | `spawn.stages` trong `data/arena.json`, mỗi số một ải, đọc vào `Run::Climb`. `pressure` và `pressers` của từng tướng làm quái đánh dày, đau và đông hơn từ ải 2. Chỉ áp dụng cho chiến dịch. |
| Chọn anh hùng, cột đội hình, cộng hưởng, giữ và loại thẻ | [Squad.cpp](src/arena/Squad.cpp) |
| Hình tướng, lính, quái, boss | [draw_heroes.py](tools/draw_heroes.py) dùng bộ cọ [chibi.py](tools/chibi.py), ghi vào `assets_custom/cast`. Bốn boss phụ `boss6`–`boss9` do [draw_subbosses.py](tools/draw_subbosses.py) tạo. Sáu boss chính (`boss0`–`boss5`) do [draw_lords.py](tools/draw_lords.py) vẽ. Bảy tướng dùng bộ cọ ở [redraw_heroes.py](tools/redraw_heroes.py) và [redraw_adventurers.py](tools/redraw_adventurers.py). Xem [ghi chú tài nguyên](docs/ARENA_ASSETS.md). Vẽ ở `Art::hero`, `Art::heroIn` (cắt theo khung cho ô nhỏ) và `Art::actors` |
| Dáng của boss | [LordArt.cpp](src/arena/LordArt.cpp) chọn ô trong `assets_custom/bosses/<tên>w<mức hư hại>.png` theo trạng thái của `Enemy`. Năm hàng, tám cột: đi, đòn thân mình, đòn phép, lao, kiệt sức và gầm. `Enemy::bodily` chọn đòn thân mình hay phép (hàm `bodily` ở đầu Bosses.cpp), `Enemy::strike` là lúc chiêu đang ra, cả hai chỉ dùng cho hình vẽ. Khung vẽ và khớp: [lordkit.py](tools/lordkit.py). Sáu boss chính: [draw_lords.py](tools/draw_lords.py). Sáu boss phụ: [draw_subposes.py](tools/draw_subposes.py). Xem trận thật: `Kingdom.exe --duel <ải> <phòng> <thanh máu> [số ảnh]` ở bản Dev. |
| Hình dự phòng bằng chữ, biểu tượng kỹ năng, vũ khí rời | [Sprites.cpp](src/arena/Sprites.cpp), mỗi chữ là một điểm ảnh. Bốn anh hùng sau (3–6), vũ khí, ụ súng, mìn và biểu tượng kỹ năng của họ ở [HeroSprites.hpp](src/arena/HeroSprites.hpp) |
| Nét riêng của anh hùng 3–6: chí mạng, choáng, mất máu, ụ súng | `heroes` và `traits` trong `data/arena.json`, `Run::stun`, `Run::dashSkill`, `Run::tickGadgets`. Test ở `traits()` của [arena_test.cpp](tests/arena_test.cpp) |
| Nền, sprite, hoạt ảnh, vùng báo đòn boss | [Art.cpp](src/arena/Art.cpp) và [ghi chú tài nguyên](docs/ARENA_ASSETS.md) |
| Thang máu của nâng cấp và địa hình | `health_tuning` trong `data/arena.json` chứa nhịp hồi máu của cây, sát thương và nhịp trừ máu địa hình cùng thời gian cháy và hệ số đi bộ qua bụi gai. |
| Hiểm họa | [Hazards.cpp](src/arena/Hazards.cpp) thuộc `arena_sim`. `sampleTerrain` cung cấp cùng ô nền cho va chạm và hình ảnh. `mapFor` quyết định bản đồ trước khi chọn loại hiểm họa. |
| Bản đồ: màu nền, vật trang trí, phòng nào dùng bản đồ nào | [Terrain.hpp](src/arena/Terrain.hpp), [Terrain.cpp](src/arena/Terrain.cpp) và [draw_maps.py](tools/draw_maps.py) |
| Cỡ tướng, lính trong trận | `foeTall`, `heroZoom`, `troopTall` ở [Art.hpp](src/arena/Art.hpp): tướng cao bằng mức trung bình của quái thường, lính bằng 80% tướng, tính theo phần thân thấy được. Chỉ đổi hình, vòng va chạm giữ nguyên. |
| Ô trắng thoáng hiện thay cho hình | Lỗi của raylib 5.5 khi bộ đệm vẽ đầy, được chặn ở [Batch.cpp](src/arena/Batch.cpp). `fullBatch` trong Main.cpp kiểm tra. |
| Hiệu ứng đòn đánh, nổ, rung màn hình | [Fx.cpp](src/arena/Fx.cpp) đọc `Run::cues`, không đổi mô phỏng. Chạy `Kingdom.exe --effects 0..9` ở bản Dev để lưu ảnh từng cảnh và đo thời gian vẽ. Đòn của kỵ sĩ (nhát chém, vết thương, kiếm khí, xoáy kiếm, địa kích, kiếm phán quyết) lấy hình từ `BLADES` trong [draw_effects.py](tools/draw_effects.py), mỗi dạng một dòng, chọn dòng ở `Fx::bladeOf`. Muốn cho tướng khác dùng thì thêm dòng ở cả hai nơi. Xem bằng `--blows 0..6 [tướng]` (0–4 là các dạng, 5 hóa hình, 6 dạng cuối kèm chiêu). |
| Hiệu ứng và tiếng riêng của từng tướng, lính | [Signature.hpp](src/arena/Signature.hpp) chọn sự kiện, hình ở [RangerMagic.cpp](src/arena/RangerMagic.cpp), [MeleeFlair.cpp](src/arena/MeleeFlair.cpp), [BloodTech.cpp](src/arena/BloodTech.cpp), tiếng do [hero_sfx.py](tools/hero_sfx.py) tổng hợp. Xem bằng `--signatures` ở bản Dev. |
| Hệ của anh hùng và lính | `Run::element(card)`, `Run::kindred(card)`, `elementInfo` và hiệu ứng trong `Run::wound`. Hệ gán ở `heroes[].element` (`fire`, `ice`, `storm`) và `squad.elements` của `data/arena.json`, chỉ số ở `elements`. Đòn trực tiếp gọi `wound`, sát thương phụ gọi `strike`. Biểu tượng: `Art::emblem`, màu: `elementColor`. |
| Lính đi theo, đứng bắn, chỗ đứng | `Run::station`, `march`, `guard`, `updateSquad` và `placeSquad` trong `Run.cpp` |
| Mở khóa anh hùng | `cost` trong `heroes` của JSON, `Run::heroOpen`, `Run::unlockHero`, lưu ở `heroes` trong `saves/arena.json`. Test muốn dùng anh hùng 3–6 phải đặt `progress.heroes` trước `setHero`. |
| Tốc độ x1, x2, x3 | `Views::setSpeed`, lưu trong `Settings`. Chỉ đổi số bước mô phỏng mỗi khung hình. |
| Túi đồ | [Bag.cpp](src/arena/Bag.cpp). Hệ của tướng và lính nối vào qua `elementOf` trong [Bag.hpp](src/arena/Bag.hpp). |
| Lịch sử các lượt chơi | [History.cpp](src/arena/History.cpp) tự theo dõi `Run` qua `follow`, màn hình ở [HistoryViews.cpp](src/arena/HistoryViews.cpp), lưu ở `saves/arena-history.json`. Chỉ đọc mô phỏng, không đổi luật. |
| Lưu và khôi phục | [Save.cpp](src/arena/Save.cpp) và các hàm `Run::restore`, `Run::resume` |
| Bản trình duyệt, CI/CD | [docs/WEB.md](docs/WEB.md), [Web.cpp](src/arena/Web.cpp), [web.yml](.github/workflows/web.yml). Tệp hình mới phải nằm trong thư mục được kê ở phần `EMSCRIPTEN` của CMakeLists.txt. |
| Cấp độ Nhật thực, đấu boss, vô tận, thử thách ngày | [Modes.hpp](src/arena/Modes.hpp), [Modes.cpp](src/arena/Modes.cpp), màn hình ở [ModeViews.cpp](src/arena/ModeViews.cpp), chỉ số ở mục `modes` của `data/arena.json`. `Run::enter` cất chiến dịch, `Run::menu` trả lại. Luật mới thêm vào cuối `enum Law`. Kỷ lục ở `saves/arena-trials.json`. Đo độ khó bằng bot: `modes_tests data --bots 2 1` (chế độ 1–3). |

**Bản thủ thành M1** ở commit `b266582`. `src/main.cpp`, các thư mục mã ngoài `src/arena/`, `data/maps/`, `docs/GDD.md`, `ASSET_SPEC.md`, `BALANCE_MATH.md` và `REFERENCE_NOTES.md` thuộc bản cũ. Xem [CMakeLists.txt](CMakeLists.txt) để biết tệp nào thực sự được biên dịch.

## Vòng chơi và tương thích dữ liệu

- Có sáu ải (`stageCount`). Mỗi ải có ba phòng (`lastRoom`): phòng 1 sinh tồn, phòng 2 boss phụ, phòng 3 boss chính (`bossRoom`, `finalRoom`). Sống 300 giây ở phòng 1, hạ boss phụ ở phòng 2 để đi từ `Playing` qua `Chest` và `Cards` rồi sang phòng tiếp theo. Cứ `levels.roll_every` cấp thì `Journal::rolls` tăng một, cuối nhịp mô phỏng `Run::nextDraft` mở `Cards` ngay giữa phòng với ba xúc xắc (`rolled`, `Run::quality`). Vượt phòng cho một phép hoặc kỹ năng sao Bạc. Mỗi lượt được tung lại một lần.
- Phòng 2 và 3 yêu cầu hạ boss trước khi hết 300 giây. `Lost` cho thử lại phòng hiện tại. Sau khi thắng, chọn một cổ vật ở `Artifacts` rồi về `Menu` cho ải kế hoặc tới `Victory`. Thẻ, kỹ năng và cổ vật đi qua các ải.
- `Run::cards` là danh sách `Pick` gồm thẻ và sao 1–4. Mỗi thẻ lính gọi một lính, kể cả với thẻ trong bản lưu cũ. `Run::stock` ghép ba bản cùng sao thành một, không phụ thuộc thứ tự nhận. `Run::might` tính sức mạnh của mọi bản theo `amount` và `growth` ở cuối mỗi dòng trong `cards` của JSON. Từ sao 3 thì `evolved` đúng. `Run::kept` trả về bộ thẻ lúc vào phòng khi phòng chưa xong. `Run::refresh` tính lại chỉ số và đội lính, giới hạn bởi `squad.max_soldiers`. Hiệu ứng cộng hưởng gắn với thứ tự trong `synergies` của JSON. Mọi sát thương lên quái đi qua `Run::strike`.
- `saves/arena.json` nằm cạnh tệp thực thi. Bản lưu v4 ghi thêm `weapon` (0–4). Bản v1–v3 mặc định chưa trang bị. Không đổi thứ tự enum `Weapon`. Game khôi phục đầu phòng hoặc màn thưởng đang chờ, gồm lựa chọn và quyền tung lại. Bản v2 thêm `hero`, `room`, `banned`, `locked`. Bản v3 thêm `stars`, `offerStars`, `lockedStar`, `dice`, `rolled`. `dice` có hai số trong lượt thưởng lưu trước khi đổi sang ba xúc xắc, vẫn đọc được và giữ nguyên sao. Thẻ từ bản cũ được tính sao Bạc. Bản v1 vẫn đọc được: anh hùng đầu tiên trong bộ thẻ trở thành anh hùng chính, lượt chọn thẻ đang mở quay lại lúc mở rương. Không lưu từng vị trí quái. Khi thử trên bản build khác, mỗi thư mục chạy có tệp lưu riêng.
- `eclipse` (bậc của chiến dịch này) và `eclipseOpen` (bậc cao nhất đã mở) là hai trường không bắt buộc trong bản lưu.
- `rooms` ghi số phòng mỗi ải. Bản lưu thiếu trường này thuộc thời bốn phòng, `Save.cpp` chuyển số phòng và `bestRoom` khi đọc.
- `points` là xu, `tree` là các nút đã nâng của từng tướng theo thứ tự nâng. `skills`, `perks`, `trees` là cây trước đây, chỉ còn đọc để trả lại lượt nâng (`readTree` trong Save.cpp). `journal.shards` là vàng trong chiến dịch. `merits` là số lượt nâng cây, mỗi boss phụ và boss chính cho một, và `stones` là số đá tiến hóa của từng tướng. Cả hai không bắt buộc. Bản lưu cũ có `shapes` thì mỗi bit thành một viên đá. `Save::restart` khi lượt cũ chưa xong là bỏ cuộc: `Run::newCampaign(…, true)` xóa cây, lượt nâng, đá và cổ vật, giữ xu.
- Bản lưu ghi số thứ tự của `Phase` và chỉ mục thẻ. Các nhóm hiện tại là anh hùng 0–2, lính 3–5, phép 6–8, cổ vật 9–14, kỹ năng riêng 15–20 (hai thẻ mỗi anh hùng), anh hùng 3–6 ở thẻ 21–24 và kỹ năng của họ ở 25–32. Số anh hùng khác chỉ mục thẻ, nên luôn đổi bằng `Run::heroCard`, `ownerOf` và `kindOf`. Khi đổi thứ tự hoặc mở rộng, kiểm tra cả logic trong `Run.cpp`, giới hạn trong `Save.cpp`, hiển thị và test. Nếu đổi ý nghĩa dữ liệu cũ, thêm chuyển đổi phiên bản và kiểm tra bằng bản lưu v1.

## Bản đồ và tài nguyên

Đấu trường 6.400 × 3.840 có nền sinh bằng mã theo ải và phòng. Camera bám nhân vật, dùng WASD hoặc phím mũi tên để đi. Cây và đá chỉ là hình vẽ, cho phép đi xuyên qua. Ao, dung nham và các ô nền đặc biệt có hiệu ứng, xem `Hazards.cpp`. Ở ải 1–3, phòng 1 dùng đồng cỏ, nghĩa địa, đất tro theo ải, hai phòng boss dùng đầm lầy, thiên đàng, địa ngục. Giữ nền riêng của Kingdom. Nhân vật vẽ kiểu đầu to, thân ngắn, viền đậm, dễ nhận ra qua mũ, trang phục và vũ khí ở tỷ lệ nhỏ.

Hai thư mục `The-King-Is-Watching-AnkerGames/` và `Booster-Pack-Heroes-AnkerGames/` chỉ để đọc trên máy phát triển. Không chạy, sửa, xóa hay đưa nội dung của chúng lên Git. Giữ `asset/`, `assets_local/`, tệp lưu, video và sản phẩm build ở máy cục bộ. Không đóng gói ảnh trích xuất. Trước khi phát hành bản có hình đầy đủ, thay chúng bằng hình tự tạo hoặc có quyền phân phối.

Chương trình ưu tiên `data/arena.json` và `assets_local/arena/` cạnh tệp thực thi rồi tìm tại gốc mã nguồn lúc cấu hình CMake. Khi thiếu ảnh, nhân vật có thể hiện thành hình đơn giản và một số biểu tượng có thể trống. Nếu chỉnh JSON mà bản cài vẫn dùng chỉ số cũ, chạy lại bước cài đặt hoặc chạy trực tiếp từ thư mục build.

## Kiểm tra trước khi bàn giao

- [Quy định nghiệp vụ](docs/GAME_RULES.md) ghi luật cho xúc xắc, sao, phần thưởng, thua và lưu. Khi đổi luật, sửa tệp này cùng [rules](tests/rules_test.cpp).
- [campaign](tests/arena_test.cpp) kiểm tra mô phỏng và tiến trình. Một số ca tăng máu để đi hết chiến dịch, nên kết quả không đo độ khó với người chơi thật.
- [omens](tests/omens_test.cpp) kiểm tra nhật thực, quái tinh anh, phòng bí mật và kỷ lục.
- [music](tests/music_test.cpp) kiểm tra nhạc cho từng phòng và boss, tệp nhạc, dòng ghi công và âm lượng trong cài đặt.
- [weapons](tests/weapons_test.cpp) kiểm tra bốn vũ khí, tầm đánh, hiệu ứng, hồi chiêu và thử lại. Chiến dịch có vũ khí phụ nằm trong test `balance`: lần lượt không vũ khí rồi bốn vũ khí. Ảnh `armory.png`, `weapon1.png` đến `weapon4.png` và `fort1.png` đến `fort3.png` do `--capture` tạo.
- [elements](tests/elements_test.cpp) kiểm tra hệ, gồm sức mạnh khi cùng hệ và giới hạn của sét.
- [modes](tests/modes_test.cpp) kiểm tra cấp độ Nhật thực, các thử thách, kỷ lục và việc chiến dịch không bị ảnh hưởng.
- [history](tests/history_test.cpp) kiểm tra lịch sử chơi: tắt giữa phòng, thua, bỏ dở, thắng và tệp hỏng.
- [balance](tests/balance_test.cpp) chơi trọn chiến dịch bằng máy, né đòn boss theo dấu báo. Người chơi máy phản xạ tức thì phải thắng được mọi boss, người chơi chậm 0,25 giây không được thắng dễ. Thêm số trận bằng tham số thứ hai. Thêm `loot` làm tham số thứ ba để người chơi máy đi nhặt cả rương, cổng và pháo đài.
- [arena_ui](src/arena/Main.cpp) chạy `Kingdom.exe --smoke` với OpenGL và tệp lưu tạm. Test mô phỏng một phòng 300 giây, kiểm tra tung lại, nạp thưởng và chuyển ải. Khi sửa hình, chạy `--capture` trong thư mục riêng dưới `out/` rồi xem ảnh khi né đòn và chọn thưởng.
- [repository](tests/repository.ps1) chạy trên Windows trong bản clone có `.git`. Test kiểm tra quy tắc bỏ qua tệp, Git index và số liệu chiến dịch.
- Trước khi commit, xem `git diff --cached --stat` và chạy `git diff --cached --check`. Khi bàn giao, ghi rõ test đã chạy và đang dùng hình cục bộ hay hình thế chỗ.
