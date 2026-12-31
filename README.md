# Kingdom · Cổng Nhật Thực

Bản thử game sinh tồn đánh boss cho Windows, viết bằng C++20 và raylib. Mã đang chạy trên `main` nằm trong [src/arena/](src/arena/). Phiên bản thủ thành M1 được lưu tại commit `b266582`.

**Tiếp quản dự án** · Đọc [AGENTS.md](AGENTS.md) để tìm mã theo tính năng, kiểm tra bản build và hiểu cách lưu tiến trình. Nếu mới clone, bắt đầu từ [Build và kiểm tra](#build-và-kiểm-tra). Bản clone dùng hình thế chỗ khi thiếu tài nguyên cục bộ.

## Chơi trên máy hiện tại

Sau bước cài đặt bên dưới, mở `out/Kingdom-Eclipse/Kingdom.exe`, chọn **Bắt đầu mới** hoặc **Tiếp tục** ở màn hình khởi đầu. Video minh họa `out/Kingdom-Eclipse.mp4` chỉ có trên máy phát triển.

| Phím | Thao tác |
|---|---|
| WASD hoặc phím mũi tên | Di chuyển, camera theo nhân vật |
| Space | Lướt theo hướng đi gần nhất, tránh sát thương trong khi lướt |
| Mũi tên lên / xuống + Enter | Chọn mục ở màn hình khởi đầu, chọn và mua trong cây nâng cấp |
| Enter | Vào ải, thử lại hoặc mở rương khi có lời nhắc |
| 1 / 2 / 3 | Chọn một trong ba thẻ hoặc cổ vật |
| 1 đến 7 hoặc mũi tên trái / phải | Chọn anh hùng |
| Shift + 1 / 2 / 3 | Giữ thẻ đó cho lượt sau (hoặc bấm ổ khóa trên thẻ) |
| Ctrl + 1 / 2 / 3 | Loại thẻ đó đến hết chiến dịch (hoặc bấm dấu X trên thẻ) |
| Q | Nhiệm vụ và thành tựu ở màn hình chính hoặc đại sảnh |
| H | Đổi anh hùng ở đại sảnh |
| V | Mở kho vũ khí phụ ở đại sảnh, dùng 1–4 hoặc ← → rồi Enter để trang bị |
| M | Bật hoặc tắt bản đồ nhỏ trong trận |
| R | Tung lại một lần khi mở thẻ |
| B | Mở hoặc đóng túi đồ trong trận, ở đại sảnh và lúc nhận thưởng |
| K | Mở cây nâng cấp ở màn hình khởi đầu, đại sảnh hoặc lúc chọn thẻ |
| E | Dùng một đá tiến hóa trong trận, hóa hình 10 giây |
| Tab hoặc nút x1 / x2 / x3 | Đổi tốc độ trận đấu, được nhớ cho lần sau |
| Chuột phải | Chọn chỗ đứng cho lính, bấm lên anh hùng để đặt lại |
| P hoặc Esc | Tạm dừng hoặc tiếp tục trận |
| F11 | Bật hoặc tắt toàn màn hình |
| F1 | Xem thông số chẩn đoán ở bản Dev |

### Màn hình khởi đầu

- **Tiếp tục** trở về trận đang đánh dở, phòng hoặc rương đang chờ. Với bản lưu cũ chưa trang bị vũ khí, game cho chọn trước khi vào phòng. **Bắt đầu mới** chọn anh hùng và vũ khí rồi chơi lại từ ải 1. Nếu lượt cũ chưa xong thì đây là bỏ cuộc: mất bộ thẻ, cây kỹ năng, cổ vật và đá tiến hóa, chỉ giữ xu, anh hùng đã mở và kỷ lục. Thắng cả sáu ải rồi mới bắt đầu thì giữ hết, trừ bộ thẻ.
- **Lịch sử** (phím **L**) liệt kê 60 lượt chơi gần nhất với anh hùng, chỗ đi xa nhất, kết quả và thời gian. Lưu ở `saves/arena-history.json`, trên web thì trong trình duyệt.
- **Cài đặt** gồm toàn màn hình, kích thước cửa sổ, giới hạn khung hình, rung màn hình, tự dừng khi rời cửa sổ, hiện FPS và hai mức âm lượng riêng cho nhạc và hiệu ứng. Có thể mở lúc tạm dừng. Lựa chọn lưu ở `saves/arena-settings.json`.
- **Nhạc nền** đổi theo màn hình đầu, đại sảnh, từng phòng và từng boss, giữ nhịp bình thường ở tốc độ x2, x3. Nhạc nhỏ lại khi tạm dừng hoặc chọn thẻ, tắt dần khi rời cửa sổ nếu bật tự dừng. Danh sách và tác giả ở [assets_cc0/music](assets_cc0/music/README.md).
- **Hiệu ứng âm thanh** báo đòn đánh, boss lấy đà và đổi phase, trúng đòn, nhặt vật phẩm, lên cấp và tung xúc xắc. Chỉnh trong mục **Âm lượng hiệu ứng**. [Danh sách hiệu ứng](assets_custom/sfx/README.md)

### Luật chơi

Mỗi ải có ba phòng: phòng 1 sống sót giữa quái thường và ba con tinh anh, phòng 2 đánh boss phụ có hai thanh máu, phòng 3 đánh boss chính có năm thanh máu. Đấu trường rộng 6.400 × 3.840. Đường, bãi cỏ và các cụm cây được tạo bằng mã theo từng phòng. Cây và đá là cảnh trang trí có thể đi xuyên qua. Anh hùng và đồng đội tự bắn. Ở phòng 1, sống sót đủ 300 giây để nhận rương. Ở phòng 2 và 3, hạ boss trước khi đồng hồ về 0.

| Ải | Boss phụ (2 thanh máu) | Boss chính (5 thanh máu) |
|---|---|---|
| 1. Đồng Cỏ Gió | Thụ vương mục rữa: đứng yên ở thanh đầu, thả độc | Lãnh chúa tro tàn: ô cờ nổ, dậm đất, thiên thạch |
| 2. Nghĩa Địa Sương | Nữ hoàng nhện: giăng lồng, hút máu, gọi nhện con | Nữ vương vực sâu: vùng trong rồi vùng ngoài, bong bóng, tắt đèn |
| 3. Khe Nứt Hư Không | Đại tướng hồng giáp: thủ thế rồi phản đòn, lao chém | Tử thần nhật thực: dịch chuyển, phân thân làm nghi lễ |
| 4. Sa Mạc Hoàng Kim | Cỗ máy cổ ngữ: lưới tia, tia quét, giáo | Bọ cạp hoàng kim: càng kẹp, bọc giáp, hút vào rồi đâm |
| 5. Băng Nguyên Vĩnh Cửu | Vua slime pha lê: nhảy đè, đạn nảy, vũng băng | Rồng băng vĩnh cửu: bổ nhào, gió đẩy, đạn xoáy |
| 6. Cung Nhật Thực | Song thiên cẩu: hai con cùng đánh | Mặt trời đen: lưới tia, vòng sáng di chuyển, tụ lực |

Boss rất khó. Mất một thanh máu, boss miễn sát thương 1,5 giây rồi đổi sang bộ chiêu mới và mạnh hơn. Thứ tự chiêu là ngẫu nhiên, có đòn nhử. Trận đấu diễn ra trong một vòng lửa, vòng này hẹp lại ở thanh cuối của boss chính. Mọi đòn mạnh đều có dấu hiệu báo trước:

- **Tia quét:** vạch đỏ hiện trước, sau đó tia sáng quay quanh boss. Đi vòng cùng chiều hoặc lướt xuyên qua.
- **Vùng an toàn:** màn hình đỏ dần. Chạy vào vòng sáng xanh trước khi vòng khép lại, mũi tên chỉ hướng.
- **Thông báo giữa màn hình:** nhiều chiêu có cách phá riêng, ví dụ đánh trúng bản thật để phá nghi lễ. Game nhắc ngay khi chiêu bắt đầu.
- **Đạn đuổi:** chậm hơn bạn và chỉ đuổi trong 4 giây.
- **Lao:** vạch đỏ cho biết đường lao. Boss có thể lao nhiều lần liên tiếp.

Trùm phụ chỉ xuất hiện trong chế độ vô tận và thử thách ngày, vào giữa đêm. Hạ được thì nhận rương như khi hạ quái tinh anh.

Quái xuất hiện ngoài màn hình và áp sát nhanh dần. Mỗi 55 giây, 12 con xuất hiện cùng lúc. Tránh đứng lâu ở góc. Mỗi ải có 9 đến 10 loại quái, có loại tách đôi, nổ khi chết, húc, bắn ba tia hoặc dịch chuyển tới sát người rồi chém. Kẻ cầm cờ đỏ làm quái quanh nó nổi điên (đỏ rực, nhanh, mạnh và trâu hơn), hãy hạ nó trước. Quái mang khiên lớn chặn đạn từ phía trước: vòng ra sau lưng, hoặc chém vỡ khiên.

### Bản đồ và pháo đài

Nhấn **M** để ẩn hoặc hiện bản đồ nhỏ. Chấm xanh trắng là bạn, khung trắng là vùng nhìn thấy. Chấm đỏ là quái, vòng tím là cổng. Biểu tượng thành đỏ đánh dấu nơi có kho báu.

- Phòng 1 của mọi ải có một pháo đài ở vị trí ngẫu nhiên. Hộ vệ ở ải 1 yếu hơn để người mới đánh được. Bước vào vòng đỏ để đánh thức ba hộ vệ. Rút khỏi vòng lớn khi chưa thắng sẽ đặt lại trận đánh. Hạ cả ba rồi chạm rương giữa sân để nhận 30 vàng, một phước lành và 5 cấp. Pháo đài không cho đá tiến hóa. Có thể bỏ qua pháo đài.
- Phòng 1 của mỗi ải có **hai** rương gỗ, một hình tim và một nam châm, xuất hiện vào thời điểm ngẫu nhiên từ giây 60 đến 255. Ở vô tận và thử thách ngày, mỗi đêm có 60% cơ hội sinh một rương. Chạm rương hình tim để hồi 25% máu tối đa. Nếu đầy máu, rương vẫn còn. Rương nam châm hút toàn bộ ngọc và vàng rời, để nguyên rương tinh anh.
- Phần thưởng khám phá phải nhặt trước khi hết giờ. Phòng boss không có pháo đài hay rương gỗ.

### Nhiệm vụ và thành tựu

Nhấn **Q** ở màn hình chính hoặc đại sảnh. Bấm một mục hoặc chọn bằng phím mũi tên rồi nhấn Enter để nhận thưởng. Nếu đã có anh hùng hoặc cổ vật, bạn được 2 xu. Nếu túi xu đầy, hãy nâng cấp trước khi nhận. Anh hùng đủ điều kiện cũng có thể mở miễn phí ngay ở màn chọn anh hùng.

| Mục tiêu | Phần thưởng |
|---|---|
| Vượt 3 phòng sinh tồn | Thợ máy |
| Hạ 10 quái tinh anh | Bá tước máu |
| Chiếm 3 pháo đài | Chiến tướng búa sấm |
| Ghé 3 phòng bí mật | Trái tim đá |
| Hạ một boss trong 2 phút | Sát thủ bóng đêm |
| Hạ boss khi đang chịu lời nguyền | Đồng hồ cát |
| Hạ boss ải 1 | Vương miện mặt trời |
| Hạ boss ải 3 | Trăng tím |

Chỉ ghi tiến độ khi thắng phòng. Bạn giữ tiến độ qua các chiến dịch. Hai ngoại hình dùng cho mọi anh hùng, không đổi chỉ số. Chọn lại ở bảng nhiệm vụ để trang bị hoặc tháo.

### Giao ước Nhật thực

Ở ải 1, 2 và 3, hạ boss phụ rồi chọn **Xem giao ước**. Nhấn **Y** để nhận thêm món được giới thiệu cùng lời nguyền hoặc **Esc** để từ chối. Cả hai lựa chọn đều giữ quà vượt phòng. Các lời nguyền đang chịu hiện ở mép phải màn hình và được lưu đến khi bắt đầu chiến dịch mới.

| Ải | Lời nguyền | Thưởng thêm |
|---|---|---|
| 1 | Da nứt, nhận thêm 20% sát thương từ địch | Kỹ năng tự động Vàng |
| 2 | Chân chì, tốc chạy giảm 12% | Cổ vật vĩnh viễn chưa sở hữu, hoặc kỹ năng lướt Vàng nếu đã đủ bộ |
| 3 | Dư ảnh, hồi lướt lâu hơn 30% | Kỹ năng lướt Bạch kim |

### Cấp độ Nhật thực và các thử thách

Chọn **Thử thách** ở màn hình đầu, hoặc nhấn C ở đại sảnh.

- **Cấp độ Nhật thực:** thắng cả chiến dịch để mở bậc kế tiếp. Có tám bậc, mỗi bậc giữ các luật cũ và thêm một luật mới. Boss trả thêm xu theo bậc.
- **Đấu boss liên tiếp:** hạ mọi boss nối nhau, tính thời gian đánh.
- **Vô tận:** lặp lại một đêm sinh tồn, một boss phụ rồi một boss chính. Quái mạnh dần mãi.
- **Thử thách hôm nay:** anh hùng, vũ khí, thẻ, cổ vật và luật giống nhau trong cả ngày. Điểm và kỷ lục lưu trên máy này.

Ba thử thách sau không ảnh hưởng tới chiến dịch đang chơi.

### Hiểm họa địa hình

Vùng có vân màu trên nền là vùng nguy hiểm. Dòng ở góc dưới hiển thị hiệu ứng của bản đồ, sáng lên khi bước vào vùng. Đi theo đường mòn để tránh hiểm họa.

- Đồng cỏ có bụi gai làm chậm nhẹ khi đi bộ, nghĩa địa có âm khí làm hồi lướt chậm và vùng tro nóng giảm hồi máu thụ động.
- Đầm lầy cản bước, thiên giới có luồng gió đẩy và dung nham trừ 1 máu mỗi 1,25 giây. Cháy kéo dài tối đa 2,5 giây sau khi rời dung nham.
- Cát nóng rút ngắn lướt, hồ băng làm trượt và khe hư không tăng sát thương nhận vào.

### Nhật thực, quái tinh anh và phòng bí mật

- **Nhật thực** bắt đầu từ khoảng 30% thời gian của phòng sinh tồn rồi tối dần. Quái có thêm máu, tốc độ và sát thương, đồng thời dễ rơi vàng hơn. Phòng boss không có nhật thực.
- **Quái tinh anh** xuất hiện ba lần trong phòng 1. Cuồng Nộ lao thẳng, Hỏa Ấn đánh dấu vùng nổ quanh bạn, Chiêu Hồn gọi thêm lính. Mỗi con rơi một rương hồi 20% máu, cho vàng và một phước lành ngẫu nhiên.
- **Phước lành** cộng dồn đến hết lượt chơi. Ở màn tổng kết sau mỗi phòng, nhấn T để đổi vàng lấy phước lành. Giá tăng 10 vàng theo mỗi phước lành đang có.
- **Phòng bí mật** nằm sau cánh cổng tím. Phòng 1 của mỗi ải luôn mở một cổng ngoài tầm nhìn trong 55 giây. Mũi tên mờ ở mép màn hình chỉ hướng. Trận đấu dừng lại khi bạn ở trong phòng. Có bốn phòng: thương nhân, bàn thờ máu, hầm kho báu và suối ánh trăng.
- **Bảng tổng kết** hiện khi vượt phòng, thua hoặc hạ boss, gồm sát thương theo từng thẻ, số hạ gục và kỷ lục. Kỷ lục lưu ở `saves/arena-records.json`. Thử lại phòng sẽ bỏ vàng và phước lành nhặt được trong lần thua. **Bỏ cuộc** (X) ở bảng thua kết thúc lượt chơi sau khi hỏi lại, ghi vào lịch sử là gục ngã rồi về đại sảnh. Mất bộ thẻ, cây kỹ năng, cổ vật và đá tiến hóa, chỉ giữ xu, anh hùng đã mở và kỷ lục.

### Kinh nghiệm và cấp

Quái chết rơi ngọc kinh nghiệm. Đi lại gần để hút ngọc, thanh dưới HUD cho biết còn bao xa tới cấp sau. Lính thường cho 2–4 điểm, quái tinh anh 45, boss 150. Hết phòng thì mọi ngọc còn trên sân được gom hộ. Mỗi cấp tăng 0,6% sát thương, cứ 15 cấp tăng 1 máu tối đa. Tốc chạy, hồi lướt và hồi phép không đổi theo cấp. Tối đa cấp 120.

Cấp theo bạn đến hết chiến dịch, cùng với thẻ và phước lành. Thử lại phòng thì cấp và thẻ trở về lúc vào phòng. Điểm kỹ năng vẫn nhận riêng khi vượt phòng. Chỉ số nằm ở mục `levels` của [cấu hình](data/arena.json).

**Tiến hóa anh hùng** ở cấp 30, 60, 90 và 120. Trận đấu dừng lại cho màn biến hình, rồi anh hùng có hình mới, tên mới và một chiêu mới: đòn phụ ở mỗi lần đánh, vật hộ vệ bay quanh người, lướt gây nổ, và nhật thực đánh cả màn hình mỗi 15 giây. Ô cạnh thanh máu cho biết còn bao lâu tới lần sau. Trỏ vào từng dạng ở màn chọn anh hùng để đọc chiêu. Chỉ số ở mục `evolution`.

**Đá tiến hóa** nhận được khi thắng boss chính của cả sáu ải trong một lượt, một viên cho anh hùng đang chơi. Nhấn **E** trong trận để hóa hình 10 giây và đánh nhanh hơn hẳn. Mỗi viên dùng một lần. Viên chưa dùng còn nguyên khi thua hoặc chơi lượt mới, nhưng mất khi bỏ cuộc. Mỗi anh hùng có viên đá riêng:

| Anh hùng | Đá tiến hóa | Hình dạng | Lối đánh |
|---|---|---|---|
| Nữ xạ thủ | Mặt nạ Linh Hồ | Linh hồ xạ thủ | Mỗi lần bắn ra ba lửa hồ ly vào ba quái, thiêu cháy. |
| Kỵ sĩ bình minh | Ngọc Rồng Cổ | Long kỵ sĩ | Chém rộng 25%, thiêu cháy, cứ ba nhát phun lửa một lần. |
| Pháp sư lửa | Cổ thư Bóng Đêm | Ma vương hắc ám | Cầu bóng tối nổ rồi hút quái lại một chỗ. |
| Sát thủ bóng đêm | Nanh Ảnh Quỷ | Ảnh quỷ | Mỗi nhát chém nổ bóng tối trước mặt. |
| Chiến tướng búa sấm | Trái tim Titan | Titan bão tố | Mỗi nhát búa nổ sấm trước mặt. |
| Bá tước máu | Huyết Nguyệt Thạch | Chúa dơi huyết nguyệt | Mỗi nhát chém nổ máu trước mặt. |
| Thợ máy | Lõi Cơ Giáp | Cơ giáp chiến thần | Mỗi lần bắn phóng thêm ba tên lửa. |

### Anh hùng

Ba anh hùng đầu có sẵn. Mở khóa bốn anh hùng còn lại bằng xu ở màn chọn anh hùng: Thợ máy 4 xu, Bá tước máu 5, Chiến tướng búa sấm 6, Sát thủ bóng đêm 8. Giá nằm ở `cost` trong mục `heroes` của [cấu hình](data/arena.json).

| Anh hùng | Cách đánh | Kỹ năng tự kích hoạt | Kỹ năng khi lướt |
|---|---|---|---|
| Nữ xạ thủ | Bắn tên rất nhanh, chạy nhanh | Mưa tiễn | Bước gió |
| Kỵ sĩ bình minh | Chém xoay cận chiến, máu dày | Xoáy kiếm | Địa kích |
| Pháp sư lửa | Cầu lửa chậm, nổ lan | Thiên thạch | Hỏa bộ |
| Sát thủ bóng đêm | Chỉ có nửa lượng máu, nhát chém rất mạnh, nhát thứ tư chí mạng | Màn khói: bất tử trong chốc lát | Lướt chém: lướt xuyên quái |
| Chiến tướng búa sấm | Búa chậm và nặng, làm choáng mọi quái trúng đòn | Sấm rền: choáng cả vùng | Nam châm sấm: hút quái lại rồi choáng |
| Bá tước máu | Tự mất máu, chém trúng thì hút lại, càng ít máu càng mạnh | Tế máu | Hóa dơi |
| Thợ máy | Súng yếu nhưng dựng ụ súng tự bắn | Tên lửa: phóng từ ụ súng | Gài mìn |

Quái choáng đứng yên và không gây sát thương. Mỗi con có một khoảng nghỉ trước khi bị choáng tiếp, boss choáng ngắn hơn. Bá tước tự mất máu tới khoảng một phần ba máu thì dừng, nên không chết vì mất máu. Chỉ số nằm ở mục `heroes` và `traits` của [cấu hình](data/arena.json).

### Vũ khí phụ

Sau khi chọn anh hùng, chọn một vũ khí phụ. Mỗi loại tự tấn công khi có mục tiêu và có thêm một chiêu khi nhấn Space để lướt. Chiêu lướt được kích hoạt cả khi đòn tự động đang hồi. Biểu tượng cạnh nút túi đồ hiển thị thời gian hồi. Đổi vũ khí tại đại sảnh bằng **V**.

| Vũ khí | Tự động | Khi lướt |
|---|---|---|
| Nguyệt Luân | Quét quanh người mỗi 1,5 giây | Hất lùi quái, trừ boss |
| Thương Sấm | Đâm xuyên hàng địch mỗi 2 giây | Phóng xa theo hướng lướt |
| Đèn Hồn | Đốt cụm địch mỗi 2,5 giây | Bùng lửa quanh người |
| Ấn Băng | Làm chậm cụm địch mỗi 2 giây | Đóng băng địch ở gần |

### Túi đồ

Nhấn B hoặc nút hình túi để xem anh hùng, kỹ năng, lính, phép, cổ vật và phước lành đang có. Trận đấu dừng lại khi túi mở. Rê chuột hoặc dùng phím mũi tên để xem hiệu ứng, số bản theo từng sao và các cộng hưởng của từng món. Phép và kỹ năng hiện sức mạnh gộp của mọi bản, còn lính hiện sức mạnh của người nhiều sao nhất.

### Thẻ, cổ vật và điểm kỹ năng

Cứ 5 cấp, trận đấu dừng lại để tung ba xúc xắc rồi chọn một trong ba thẻ: một lính, một phép và một kỹ năng của anh hùng đang chơi. Tổ hợp quyết định số sao của cả ba thẻ. Mỗi lượt được tung lại một lần. Nhấp chuột hoặc nhấn Enter để bỏ qua hoạt ảnh lắc.

| Tổ hợp | Sao | Tỷ lệ |
|---|---|---|
| Ba mặt giống nhau, như 6 6 6 | 3, Vàng | 6/216, khoảng 3% |
| Ba số liền nhau, như 1 2 3, thứ tự nào cũng được | 2, Bạc | 24/216, khoảng 11% |
| Còn lại | 1, Đồng | 186/216, khoảng 86% |

Sao Bạch kim chỉ có khi ghép ba bản Vàng.

Vượt một phòng thì chọn thêm một kỹ năng hoặc phép sao Bạc, không cần tung xúc xắc.

- **Ghép sao:** ba bản giống nhau, cùng số sao tự ghép thành một bản cao hơn một sao, tối đa Bạch kim. Quy tắc này dùng cho lính, phép và kỹ năng. Mỗi thẻ lính gọi đúng một lính.
- **Anh hùng và lính:** người chơi điều khiển một trong bảy anh hùng, chọn ở đại sảnh. Mỗi anh hùng có ba kỹ năng, gồm một tăng chỉ số, một tự kích hoạt và một kích hoạt khi lướt. Đổi anh hùng ở đại sảnh sẽ chuyển kỹ năng sang loại tương ứng. Tối đa 10 lính đi theo, ưu tiên lính nhiều sao. Lính còn lại chờ ghép.
- **Lính di chuyển:** lính tự chạy theo anh hùng rồi đứng vào chỗ. Xạ thủ và pháo chỉ bắn khi đứng, vệ binh chạy ra chém quái tới gần rồi quay về.
- **Thẻ sao Vàng:** thẻ từ sao Vàng trở lên đổi tên, đổi hình và có thêm hiệu ứng. Anh hùng mạnh thêm khi có một kỹ năng sao Vàng.
- **Cộng hưởng:** 17 cặp thẻ mở hiệu ứng riêng, liệt kê trong màn tạm dừng và `synergies` của cấu hình.
- **Hệ:** mỗi anh hùng và loại lính thuộc một hệ, kỹ năng riêng theo hệ của anh hùng. Lính cùng hệ với anh hùng, chính đòn của anh hùng và kỹ năng riêng có hiệu ứng mạnh hơn 50%. Chỉ số ở mục `elements` của cấu hình.

  | Hệ | Thuộc hệ | Hiệu ứng khi đánh trúng |
  |---|---|---|
  | Hỏa | Pháp sư lửa, Bá tước máu, Lính pháo | Đốt cháy 3 giây, mỗi giây 12% sát thương của đòn |
  | Băng | Kỵ sĩ bình minh, Sát thủ bóng đêm, Vệ binh | Làm chậm 25% trong 1,5 giây, boss chỉ chịu 40% mức đó |
  | Lôi | Nữ xạ thủ, Chiến tướng búa sấm, Thợ máy, Xạ thủ | Sét lan sang một quái gần nhất trong 140 điểm ảnh, gây 30% sát thương của đòn |
- **Giữ và loại:** thẻ được giữ có mặt ở lượt sau với số sao cũ, kể cả khi tung lại. Thẻ lính đang giữ chờ tới lần tung xúc xắc kế tiếp. Mỗi chiến dịch loại được ba thẻ lính hoặc phép.

Boss rơi xu và một rương cổ vật. Chọn một trong ba cổ vật, giữ được đến khi bỏ cuộc. Chọn cổ vật đã có sẽ đổi thành 2 xu.

**Cây kỹ năng từng tướng** mở bằng K. Chân dung nối bốn nhánh chung và một nhánh riêng theo lối chơi của tướng. Mỗi tướng giữ bậc riêng và dùng chung số lượt nâng. Bản lưu cũ giữ toàn bộ bậc đã mua trên cả bảy tướng.

**Cây nâng cấp:** mỗi lần thắng một boss chính được nâng một ô. Bỏ cuộc thì mất cả cây. Xu dùng để mở khóa anh hùng. Boss ải 1, 2, 3 trả 3, 4, 5 xu, mỗi phòng vượt lần đầu trong chiến dịch trả 1 xu. Vàng thì khác: chỉ tiêu trong chiến dịch, ở phòng bí mật và lúc đổi phước lành. Ô bên dưới mở khi ô bên trên đạt bậc 2.

| Nhánh | Ô 1 | Ô 2 | Ô 3 |
|---|---|---|---|
| Chiến đấu | Sức mạnh: sát thương | Luyện binh: sát thương của lính | Bí pháp: sát thương phép |
| Sinh tồn | Sinh lực: máu tối đa | Hồi sức: hồi máu | Da đồng: giảm sát thương nhận vào |
| Tốc độ | Nhanh nhẹn: tốc chạy | Nhịp chiến: tốc đánh | Gió lốc: giảm hồi lướt |
| Kho báu | Vàng khởi đầu | Thợ săn vàng: thêm vàng | Tinh luyện cổ vật: cổ vật mạnh hơn |

Xem chi tiết trong [cấu hình chiến dịch](data/arena.json).

Tệp `saves/arena.json` v4 nằm cạnh file thực thi và lưu cả vũ khí. Bản cũ v1–v3 vẫn đọc được. Mỗi thẻ lính đã lưu nay gọi một lính nên số quân và sao có thể thay đổi. Trò chơi lưu đầu phòng, thẻ, kỹ năng, cổ vật và phần thưởng đang chờ chọn. Phòng thường còn lưu cả trận đang đánh 5 giây một lần và lúc thoát, nên khi trở lại sẽ đánh tiếp đúng chỗ cũ. Hai phòng boss bắt đầu lại từ đầu phòng. Thua có thể thử lại phòng đó.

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

Bài kiểm thử `campaign` thử cả các lượt chơi theo chỉ số thật và các ca tăng máu để kiểm tra chuyển phòng. Bài `omens` kiểm tra nhật thực, quái tinh anh, phòng bí mật, sát thương theo thẻ và kỷ lục. Bài `arena_ui` dựng cảnh bằng OpenGL, chạy 300 giây thời gian mô phỏng, kiểm tra lưu rồi nạp lại, chọn thẻ và chuyển ải. Bài `repository` kiểm tra quy tắc Git và cấu hình ải.

## Bản chơi trên trình duyệt

GitHub Actions build bản WebAssembly ở mỗi lần đẩy mã và đăng `main` lên Cloudflare Pages. Cách bật, cách build trên máy và điểm khác bản Windows nằm trong [docs/WEB.md](docs/WEB.md).

## Hình ảnh cục bộ

Bộ hình nằm trong `assets_local/`, không đưa vào Git hoặc gói cài đặt. Bản chạy trên máy phát triển tìm ảnh ở cạnh chương trình rồi tại gốc dự án khi biên dịch. Thiếu ảnh thì xuất hiện hình thế chỗ đơn giản. Không cần kết nối mạng để chơi. Chi tiết trong [ghi chú tài nguyên](docs/ARENA_ASSETS.md).

## Giấy phép

Copyright 2026 Đoàn Hồng Bảo. Mã nguồn và các hình tự vẽ của dự án được phát hành theo [Apache License 2.0](LICENSE).

Các phần sau giữ giấy phép riêng, không thuộc Apache 2.0:

- Nhạc trong `assets_cc0/music`: [CC0 1.0](assets_cc0/music/LICENSE.txt), nguồn và tác giả ở [README](assets_cc0/music/README.md).
- Hình Ninja Adventure trong `assets_cc0/ninja_adventure` và các hình lấy từ đó trong `assets_custom/foes`: [CC0 1.0](assets_cc0/ninja_adventure/LICENSE.txt).
- Phông VT323: [SIL Open Font License](assets_custom/fonts/OFL.txt).
- raylib và nlohmann/json, được CMake tải lúc build: giấy phép đi kèm từng thư viện.
