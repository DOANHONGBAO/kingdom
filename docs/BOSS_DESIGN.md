# Cơ chế từng boss theo từng thanh máu

Dựa trên sổ tay nghiên cứu boss Soul Knight và Terraria. Chỉ mượn ý tưởng cơ chế. Tên và hình là của Kingdom. Mỗi thanh mở đầu bằng chiêu mới của thanh đó, sau đó boss rút chiêu ngẫu nhiên theo chuỗi 2 đến 5 chiêu, có đòn nhử và có lúc kiệt sức.

Chữ trong ngoặc là tên chiêu trong `data/arena.json`. **Mới** là chiêu chưa có trước ngày 31/12/2026. Con số nằm trong `src/arena/Bosses.cpp`.

## Luật chung

- Mọi đòn mạnh có dấu báo. Luôn có một lối thoát hoặc lướt qua được.
- Mất một thanh máu: boss miễn sát thương 1,5 giây, đạn cũ biến mất, rồi ra ngay chiêu mới.
- Boss kiệt sức thì đứng yên và nhận thêm 50% sát thương. Mỗi boss có ít nhất một cách để người chơi tự tạo khe này.

## Boss chính, năm thanh

### Ải 1. Lãnh chúa tro tàn (`boss0`)
Luật riêng: đòn đánh để lại lửa nên sân hẹp dần. Từ thanh thứ ba trở đi, cú nhảy thứ ba liên tiếp làm kiếm kẹt đất 1,5 giây.

| Thanh | Cơ chế chính | Cách phá | Hình của boss | Vật cần vẽ riêng |
|---|---|---|---|---|
| 1 | Nhảy nện, vết nứt lửa, hai lớp đao (`slam`, `fissure`, `blades`) | Đi ngang vết nứt, luồn khe đao | Giáp cháy nguyên vẹn, kiếm sẫm màu | Kiếm cắm đất |
| 2 | Thiên thạch đón đầu (`meteors`) | Đổi hướng chạy | Khe giáp rực cam, tay trái cầm lửa | Thiên thạch |
| 3 | Nửa số ô sân phun lửa rồi đảo ô (`checker`) | Bước sang ô kề bên | Vỡ giáp vai, sừng cháy | Ô nền sáng cam |
| 4 | **Mới:** lính tro ôm lửa đuổi theo, chết thì nổ (`embers`) | Dụ lính nổ sát boss để làm nó choáng | Áo choàng cháy, thân lộ than hồng | Lính tro nhỏ |
| 5 | **Mới:** bóng lửa lặp lại mọi đòn từ chỗ khác sau 0,5 giây (`echo`), bão đạn (`storm`) | Nhớ chỗ bóng lửa đứng, né hai nhịp | Gần như toàn lửa, to hơn khoảng 10%, kiếm trắng sáng | Bóng lửa mờ của boss |

### Ải 2. Nữ vương vực sâu (`boss1`)
Luật riêng: đứng trong vũng độc của mình thì chỉ nhận 40% sát thương. Phải dụ ra ngoài.

| Thanh | Cơ chế chính | Cách phá | Hình của boss | Vật cần vẽ riêng |
|---|---|---|---|---|
| 1 | **Mới:** xúc tu mọc lên bắn vòng đạn (`tentacles`), đạn đuổi, bong bóng | Diệt xúc tu, tránh vũng nó để lại | Tóc tối, vương miện san hô | Xúc tu |
| 2 | **Mới:** tia lớn quét 120 độ (`ray`) | Chạy cùng chiều quét hoặc lướt xuyên. Lúc này nó không còn vũng độc che chở | Con mắt giữa ngực mở, sáng tím | Mắt tụ sáng |
| 3 | Vùng sát thân nổ rồi vùng ngoài nổ, hoặc ngược lại (`inout`) | Chạy ra rồi chạy vào | Hai xúc tu lớn dang rộng | Không |
| 4 | Đỉa bò về hồi máu cho boss (`leech`), lồng đạn (`cage`) | Bắn chết đỉa trước khi tới nơi | Miệng mở, bụng đỏ | Đỉa |
| 5 | **Mới:** lặn rồi trồi lên ở một trong ba vũng, sân tối (`sink`, `dark`) | Vũng có bọt là chỗ thật | Chỉ mắt và viền thân phát sáng | Vũng có bọt và vũng lặng |

### Ải 3. Tử thần nhật thực (`boss2`)
Luật riêng: không ở yên một chỗ.

| Thanh | Cơ chế chính | Cách phá | Hình của boss | Vật cần vẽ riêng |
|---|---|---|---|---|
| 1 | Hiện ra ở một trong ba điểm rồi chém (`blink`) | Chờ cú chém, vì nó có thể khựng lại | Áo choàng kín, lưỡi hái trên vai | Khói dịch chuyển |
| 2 | **Mới:** ba vòng đạn lệch khe (`toll`), đạn treo rồi lao | Lách khe vòng một, đổi khe ở vòng hai | Chuông vỡ treo bên hông, áo rách | Không |
| 3 | Nghi lễ bản sao (`ritual`). **Mới:** đánh vỡ bản giả thì hồn ma đuổi theo | Đánh bản thật, là bản có bóng dưới đất | Quầng nhật thực sau đầu | Hồn ma lớn |
| 4 | **Mới:** lưỡi hái tự bay, đánh riêng với thân (`scythe`) | Nhìn vạch báo của lưỡi hái, đánh lúc nó còn bay | Tay không, móng xương dài | Lưỡi hái xoay |
| 5 | **Mới:** tàng hình, lao 1, 2 rồi 3 cú (`hunt`) | Lướt ngang vạch đỏ. Hết cú thứ sáu nó kiệt sức | Chỉ còn bộ xương sáng và đôi mắt | Đôi mắt |

### Ải 4. Bọ cạp hoàng kim (`boss3`)
Luật riêng: lúc thủ thế, vỏ sáng vàng, mỗi đòn của anh hùng hồi chút máu cho nó. Có trần hồi máu.

| Thanh | Cơ chế chính | Cách phá | Hình của boss | Vật cần vẽ riêng |
|---|---|---|---|---|
| 1 | **Mới:** chui đất, trồi lên dưới chân (`burrow`), càng kẹp | Chạy khỏi vệt cát. Trồi hụt thì nó kẹt càng | Vỏ vàng nguyên, đuôi cao | Vệt cát |
| 2 | **Mới:** ba vòng cột pha lê 6, 10 và 14 cột, mỗi vòng chừa một lối (`pillars`), thủ thế | Tìm lối trống, ngừng đánh khi vỏ sáng | Pha lê mọc trên lưng | Cột pha lê |
| 3 | Lớp giáp riêng (`armor`) | Phá giáp để làm nó choáng 2 giây | Giáp dày, mắt đỏ | Mảnh giáp vỡ |
| 4 | **Mới:** hố cát lún hút vào giữa, hai vệt cát chạy tới, một vệt giả (`pit`) | Chạy ngược lực hút, lướt khi vệt tới | Vỏ nứt, sáng vàng bên trong | Hố cát |
| 5 | Đuôi rời ra đánh riêng (`twin`) | Đánh đuôi cũng làm boss mất máu | Mất đuôi, hai càng cháy vàng | Cái đuôi biết bò |

### Ải 5. Rồng băng vĩnh cửu (`boss4`)
Luật riêng: khối băng không bị đập kịp thì nổ và hồi chút máu cho rồng. Đập hết thì rồng choáng.

| Thanh | Cơ chế chính | Cách phá | Hình của boss | Vật cần vẽ riêng |
|---|---|---|---|---|
| 1 | Đạn xoáy, nhảy đè (`spiral`, `slam`) | Đi vòng theo nhánh đạn | Cánh gập, vảy xanh | Vũng băng |
| 2 | **Mới:** bay ngang sân theo đường mũi tên, có đường giả tắt lúc cuối (`flyby`) | Chờ đường giả tắt rồi mới né | Cánh dang rộng, thân duỗi | Mũi tên băng trên đất |
| 3 | **Mới:** hơi thở quét, nấp được sau khối băng (`breath`) | Đứng sau khối băng, nhưng khối đó sẽ vỡ | Họng sáng xanh, gai băng dọc lưng | Khối băng nguyên và nứt |
| 4 | Gió đẩy rồi đổi chiều (`gale`) | Chạy ngược gió, chừa chỗ sau lưng | Cánh đập, tuyết quanh thân | Không |
| 5 | Rồng bóng thứ hai (`twin`) | Đứng để cả hai ở cùng một phía | Nửa thân thành băng trong suốt | Rồng bóng xanh đậm |

### Ải 6. Mặt trời đen (`boss5`)
Luật riêng: vệ tinh tự bắn. Phá hết vệ tinh thì lõi hở 1,5 giây.

| Thanh | Cơ chế chính | Cách phá | Hình của boss | Vật cần vẽ riêng |
|---|---|---|---|---|
| 1 | Vệ tinh (`moons`), đạn đổi chiều | Phá hết vệ tinh | Quả cầu đen, viền lửa mỏng | Vệ tinh |
| 2 | **Mới:** lưới tia dựng lên, đứng yên rồi xoay (`loom`) | Đứng trong ô trống và đi theo nó | Các vòng kim loại quanh thân | Nút sáng của lưới |
| 3 | **Mới:** 16 mũi thương sáng bay tới từ sau lưng (`pursuit`) | Đổi hướng chạy | Thương sáng xếp thành vành | Thương ánh sáng |
| 4 | Nhật thực, vòng an toàn biết đi (`eclipse`) | Đi theo vòng sáng. **Mới:** sau đó lõi hở 2 giây | Bị che đen, chỉ còn vành sáng | Không |
| 5 | Bão đạn có khe (`storm`). **Mới:** sân thu nhỏ thêm lần nữa khi còn nửa thanh | Đi theo khe hở | Vỏ vỡ, lõi đỏ lộ ra | Mảnh vỏ bay |

## Boss phụ, hai thanh

| Ải | Boss | Thanh 1 | Thanh 2 | Hình khi đổi thanh | Vật cần vẽ riêng |
|---|---|---|---|---|---|
| 1 | Thụ vương mục rữa (`boss7`) | Đứng yên. Bong bóng, đạn đổi chiều. **Mới:** rễ gai đuổi theo chân (`roots`) | Nhổ rễ đi lại, xúc tu. Hút vào rồi lõi hở 2 giây | Vỏ thân toác ra, lõi xanh, chân rễ | Gai rễ |
| 2 | Nữ hoàng nhện (`boss9`) | Hiện ra bất ngờ, lồng đạn. **Mới:** trứng nở thành quái nếu không đập kịp (`eggs`) | **Mới:** ba sợi tơ vây quanh (`web`), đỉa hồi máu | Bụng nứt đỏ, chân dài hơn | Trứng, sợi tơ |
| 3 | Đại tướng hồng giáp (`redsamurai`) | Đao quạt, thủ thế. **Mới:** nhiều vết chém nằm trên đất rồi nổ cùng lúc (`cuts`) | Lao nhiều cú, đạn vỡ, sóng đất | Mất mũ, cầm hai kiếm | Vết chém sáng |
| 4 | Cỗ máy cổ ngữ (`boss6`) | Tia, sóng đất. **Mới:** đá rơi theo hàng, chừa một rãnh (`rows`) | Đầu rời khỏi thân đánh riêng (`twin`) | Thân không đầu, lõi ngực sáng | Đầu bay, đá rơi |
| 5 | Vua slime pha lê (`boss8`) | Nhảy đè, đạn nảy. **Mới:** tách slime con đuổi theo rồi quay về hồi máu (`blobs`) | Khối băng, sóng đất, đạn nảy và vỡ | Nhỏ lại, pha lê nhọn nhô ra | Slime con |
| 6 | Song thiên cẩu (`redtengu`, `bluetengu`) | Hai con chung máu, lao và bắn | **Mới:** hai con lao cắt chéo (`clash`). Dụ chúng đâm vào nhau thì cả hai choáng 2 giây | Cánh cháy đỏ và xanh | Không |
