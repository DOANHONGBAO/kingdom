# Kingdom · Thiết kế trò chơi

**M1 · Bản chơi thử đầu tiên.** Bản đồ 1 đã có 12 đợt thường, thắng khi sạch địch ở đợt cuối. Có 3 kiếm sĩ, 3 cung thủ, 2 thợ mỏ và hai loại địch. Lính khai thác ngay tại ô mỏ. Cờ và sản lượng chờ M2, Boss chờ M3. Các mục dưới đây mô tả cả các tính năng dự kiến. Xem [hướng dẫn bản hiện tại](../README.md) và [bảng cân bằng](BALANCE_MATH.md).

## 1. Quyết định chính của người chơi

Kingdom là game thủ thành thời gian thực 2D nhìn từ trên xuống cho Windows. Người chơi phải chia tối đa **30 quân** giữa bảo vệ thành, giữ các đường hẹp và khai thác mỏ. Một toán cung thủ giấu trong rừng có thể chặn đợt quái tới, nhưng đưa họ ra giữ mỏ Vàng sẽ giúp chiêu mộ sớm hơn.

1. Xem đếm ngược, mũi tên hướng tiến quân và thẻ thành phần đợt kế tiếp. Gọi sớm để nhận thêm Vàng và Danh tiếng.
2. Chọn quân, đặt điểm đóng, gán nhiệm vụ. Dùng tạm dừng chiến thuật khi cần đổi đội hình hoặc sử dụng thẻ.
3. Chặn quái trước khi chúng phá thành. Kiểm soát mỏ, thu phần thưởng và chọn giữa nâng cấp đội hình, đổ xúc xắc hay mua gói bài.
4. Kết thúc đợt, ghi tiến trình và chuẩn bị đợt tiếp theo. Thành Người hết máu thì thua. Hạ Boss cuối để thắng và mở lựa chọn Endless trên cùng bản đồ.

**Đề xuất xử lý đồng thời.** Kết toán sát thương trong cùng bước mô phỏng trước khi xét thắng. Nếu cả thành và Boss cùng mất hết máu, trận đấu kết thúc với thất bại. Khi thắng, dọn quái còn lại trước khi vào Endless, giữ đội hình và kinh tế của trận.

## 2. Chiến trường và thông tin

Bản đồ 1 rộng 100×100 ô, tọa độ tăng sang phải và xuống dưới. Thành Người ở dưới trái trên sân đá 5×4 ô, ngăn với dãy núi phía sau bằng bãi cỏ. Điểm tiếp chiến ở góc đông bắc (7, 93). Chín mỏ có ba kiểu hình là vàng, sắt và kim cương. Bấm Home để nhìn toàn cảnh, dùng phím mũi tên để di chuyển hoặc bấm vào bản đồ nhỏ. Kể cả quái bay cũng bị cấm vượt dải này. Quái chỉ được tấn công thành từ mặt trước hoặc sườn hở.

Thành Quái ở trên phải, có rào và vùng cấm dễ nhận biết. Công trình này **bất khả xâm phạm**. Loại khỏi danh sách mục tiêu, truy vấn sát thương diện rộng, phản đòn, đạn nảy và phép. Cấm quân ta đi vào kể cả khi truy đuổi. Điểm xuất quân của quái phải có lối ra hợp lệ.

| Địa hình | Đường đi | Quan sát và chiến đấu |
| --- | --- | --- |
| Đồng bằng | Bộ binh đi đủ tốc độ | Tầm nhìn thoáng. Bụi, đá và tàn tích có thể tạo chỗ nấp cục bộ ở trung lộ. |
| Rừng | Bộ binh đi 80% tốc độ | Chỉ nhìn sâu một ô từ bìa, giảm phát hiện và độ chính xác. Đòn phục kích đầu tiên tăng 50–100% sát thương theo kỹ năng. |
| Núi | Chặn bộ binh, quái bay đặc biệt có thể vượt núi nội địa | Chặn hoàn toàn tầm nhìn và đạn thẳng. |
| Hồ | Quái bay hoặc lưỡng cư có thể vượt | Thấy và bắn qua được. Có thể bố trí nguồn Nước ở bờ. |

Tách kết quả nhìn thấy của mô phỏng khỏi lớp sương mềm khi vẽ. Vùng khuất sau vách núi và rừng sâu tối đi. Tán cây gần quân ta mờ xuống để luôn đọc được quân mình. Biểu tượng mắt gạch chéo báo đang ẩn. Bắn hoặc tung kỹ năng trong rừng làm lộ vị trí trong 2,5 giây. Hiệu ứng lộ diện vẫn tuân thủ núi chắn.

## 3. Điều quân

Mỗi quân có một lệnh chủ động, điểm đóng quân, mục tiêu tùy chọn và trạng thái phản công tạm thời. Tầm phát hiện khác tầm vũ khí. Hiện vòng mờ quanh quân được chọn theo `x_attack` và `x_gather`. Mọi loại quân, kể cả tướng, đều có khả năng khai thác.

| Lệnh | Khi rảnh | Khi có mục tiêu |
| --- | --- | --- |
| Z · WAIT | Đứng tại điểm đóng, không tìm địch hoặc mỏ | Chỉ rời vị trí khi có lệnh mới hoặc bị đánh |
| X · ATTACK | Quét địch trong `x_attack` có đường nhìn hợp lệ | Ưu tiên địch được chỉ định, truy đuổi trong `leash_range`, đánh khi đủ tầm rồi quay về |
| C · GATHER | Tìm mỏ trong `x_gather`, ưu tiên mỏ an toàn gần nhất. Hiện cuốc mờ nếu chưa tìm thấy | Đến mỏ, khai thác và cắm cờ khi đủ điều kiện |

**AUTO_RETALIATE.** Ngay khi quân WAIT hoặc GATHER nhận sát thương từ địch, lưu nhiệm vụ và điểm trở về, dừng khai thác, hiện `!` và khóa kẻ tấn công. Chỉ đi theo đường hợp lệ trong giới hạn truy đuổi. Khi kẻ đó chết hoặc ra ngoài giới hạn, quân WAIT về vị trí cũ, quân GATHER trở lại mỏ hoặc tìm mỏ khác trong tầm. Lệnh mới của người chơi hủy phản công và thay thế nhiệm vụ đã lưu.

**Đề xuất cho ca biên.** Dùng vị trí bị đánh làm tâm truy đuổi khi khai thác. Giữ mục tiêu phản công đầu tiên khi nhiều địch cùng đánh, tránh đổi đích liên tục. Khi mất dấu, chỉ đến điểm nhìn thấy cuối cùng hợp lệ rồi quay lại nếu vẫn mất dấu. Nếu ngay từ đầu không có đường đi hoặc cách đánh hợp lệ, bỏ truy đuổi. Với lệnh trực tiếp tới mỏ xa, di chuyển đến vị trí làm việc trước rồi bắt đầu khai thác. Điểm đến không hợp lệ phải có phản hồi và giữ nguyên lệnh trước.

### Bàn phím và chuột

| Thao tác | Kết quả |
| --- | --- |
| Nhấp trái hoặc kéo khung | Chọn một quân hoặc nhóm quân |
| Nhấp phải vào đất, mỏ, địch | Di chuyển, giao mỏ hoặc ưu tiên tấn công |
| Z / X / C hoặc thanh lệnh | Đổi nhiệm vụ cho nhóm đã chọn |
| Space, nút 1× / 2× / 3× | Tạm dừng chiến thuật hoặc đổi tốc độ. Vẫn cho phép ra lệnh, nâng cấp và mở gói khi dừng. |
| WASD, phím mũi tên, kéo chuột giữa, con lăn | Di chuyển và thu phóng camera |
| Q / W / E / R / T | Dùng một trong năm lá chiến thuật |
| F1 trong Debug/Dev | FPS, số thực thể, tia nhìn, vùng khuất, đường A*, trạng thái lính và công cụ thử tài nguyên, Boss, Booster theo mốc |

**Đề xuất giải quyết phím W trùng.** Nhấn nhanh W để chọn lá thứ hai, giữ W để cuộn lên. Phím mũi tên luôn hoạt động với camera. Cho phép đổi phím và nhấp trực tiếp lá bài. Lớp mở gói nhận chuột trước bản đồ để tránh vô tình di quân.

## 4. Các đợt tấn công

| Bản đồ | Đợt cuối | Đề xuất tăng độ khó |
| --- | ---: | --- |
| 1 | 12 | Một tuyến chính qua rừng, mỏ gần thành để học phản công |
| 2 | 15 | Hồ chia đường, quái lưỡng cư uy hiếp mỏ ven bờ |
| 3 | 18 | Hẻm núi, quái bay vượt vách nội địa |
| 4 | 20 | Nhiều hướng áp sát và Boss có chiêu phát hiện phục kích |

Mini-Boss mỗi 5 đợt có hai kỹ năng, ví dụ dậm đất gây choáng và gọi xương. Boss cuối bản đồ và mỗi 10 đợt Endless có ba đến bốn kỹ năng, thêm phản sát thương, tăng tốc đồng minh, thiên thạch, lao tới hoặc quét phá ẩn nấp ở cấp cao. Thanh HP lớn trên đỉnh màn hình, vùng đỏ báo trước vị trí và thời điểm tung chiêu.

**Đề xuất lịch Boss.** Boss lớn thay Mini-Boss khi trùng mốc. Đếm riêng từ đợt 1 của Endless cho lịch Boss, tiếp tục số đợt tích lũy để tính sức mạnh. Thưởng gọi sớm chỉ được nhận một lần mỗi đợt.

## 5. Tài nguyên và công trình

Thành Người tự sinh đủ bốn tài nguyên cơ bản theo cấp công trình trong thời gian mô phỏng chạy. Không có Royal Gaze. Con trỏ, camera và trạng thái chọn quân không ảnh hưởng sản lượng. HUD hiển thị cả mười số dư, tốc độ thu và chi phí trước khi xác nhận mua.

| Nguồn | Tài nguyên và mục đích |
| --- | --- |
| Nội thành | Lúa để tuyển và huấn luyện. Gỗ để nâng công trình, dựng bẫy hoặc chòi. Nước để hồi máu và dùng phép. Đá để gia cố thành và chốt. |
| Mỏ, điểm chiếm và phần thưởng | Sắt để nâng vũ khí, giáp. Vàng để chiêu mộ, đổ lại và mua gói. Kim cương để đột phá, nâng thành cấp cao. Đá quý để khảm và nâng Rune. |
| Đền, chốt và phần thưởng | Đức tin để dùng phép, cầu may và phát triển Thần quyền. Danh tiếng để mở bản đồ, tăng bậc gói hoặc mức hiếm tối thiểu của tướng và mua tiến bộ Meta. |

Mỏ đưa thu nhập thẳng về kho theo sức khai thác của quân làm việc. Khi sạch quái và đủ thời gian chiếm, mỏ có cờ và tạo thêm thu nhập nền. Đề xuất tạm ngưng thu nền khi có tranh chấp, cho phép giành lại sau khi dọn quái. Tinh hoa và Mảnh tướng là vật liệu phát triển nhân vật, tách khỏi mười số dư kinh tế.

## 6. Chiêu mộ và đội hình

Nút Chiêu mộ hiển thị chi phí cơ bản và Vàng hoặc Danh tiếng. Khay nảy xúc xắc 2D kèm âm thanh, hiển thị từng mặt, tổng, combo, độ hiếm, giá đổ lại và mức bảo đảm sắp tới. Bắt đầu với 3d6, có thể nâng lên d8, d10, d12 hoặc thêm viên thứ tư. Bệ Rune mở từ ba đến sáu ô. Năm nhóm Rune điều chỉnh trọng số mặt, nổ thêm điểm, đổ lại tự động, cộng hưởng Đôi/Sám và may mắn theo Đức tin hoặc Danh tiếng.

Từ Common đến Mythic, tướng tăng chỉ số, nội tại và có 2–4 ô cổ vật. Cấp tướng không giới hạn. Mỗi bội số 10 cần Kim cương, Đá quý và Danh tiếng để đột phá. Các vai trò gồm kiếm sĩ, cung thủ, pháp sư, kỵ sĩ, giáo sĩ, thợ mỏ chiến đấu và tướng hiếm.

**Ở 30/30 vẫn được chiêu mộ, mở bài và nâng cấp.** Mọi nguồn sinh quân phải dùng cùng kiểm tra sức chứa trước khi thêm quân.

- Dung hợp một hoặc hai quân cấp thấp vào quân chính để nhận XP, tăng sao và hoàn một phần tài nguyên.
- Giải ngũ để nhận lại 50% tài nguyên cơ bản cùng Tinh hoa.
- Khi nhận quân vượt giới hạn, xem trước và xác nhận thay quân yếu nhất hoặc đổi kết quả sang Tinh hoa hay Mảnh tướng theo độ hiếm. Không tự xóa quân.

## 7. Gói bài, cổ vật và kỹ năng

Nhận gói sau các đợt, Boss, mốc Danh tiếng hoặc mua bằng Vàng và Danh tiếng. Nhấp hoặc kéo xé vỏ ở giữa màn hình. Xòe 3–5 lá úp rồi lật riêng lẻ hoặc tất cả. Viền sáng, hiệu ứng foil và nhãn chữ thể hiện độ hiếm.

| Loại bài | Cách nhận hoặc dùng |
| --- | --- |
| Tướng / Mảnh tướng | Thêm quân hoặc chuyển thành vật liệu phát triển |
| Rune | Nhận hoặc nâng cấp Rune trên bệ |
| Cổ vật | Trang bị hoặc tăng sức mạnh toàn đội. Có thể kết hợp tốc đánh tích lũy, băng, sét, độc, né phản đòn, hút máu khi chí mạng, khai thác và ẩn nấp. |
| Chiến thuật | Giữ tối đa năm lá. Chọn vùng mưa tên, bẫy băng, khói, hồi máu, khiên hoặc pháo yểm trợ. Loại Thành Quái khỏi mọi hiệu ứng gây hại. |
| Kiến thiết / Kinh tế | Tăng lâu dài sản lượng thành, mỏ hoặc nhận tài nguyên hiếm ngay |

Đề xuất khi đầy tay cho đổi một lá hoặc quy đổi lá mới. Mỗi phần thưởng chỉ được nhận một lần dù lật tất cả, đóng giao diện hoặc tải lại.

Mỗi nhánh kỹ năng tách nâng cấp trong trận dùng kho hiện tại và nâng cấp Meta xuyên bản đồ dùng Danh tiếng hoặc Kỷ vật.

1. **Quân sự, phục kích và tầm nhìn** tăng sát thương mở màn, tốc độ phản công, phát hiện, giáp, máu, tốc đánh và sức mạnh đội hình.
2. **Kinh tế và khai khoáng** tăng sản lượng, tầm tìm mỏ, tốc độ thu và chiếm mỏ.
3. **Xúc xắc và cổ ngữ** mở ô Rune, cải thiện xúc xắc, cho đổ lại miễn phí, giảm ngưỡng bảo đảm và thêm lá mỗi gói.
4. **Thành trì và thần quyền** tăng độ bền, hồi phục, mở tháp và pháo, tăng Đức tin và uy lực phép.

Tự lưu JSON sau mỗi đợt, gồm tiến trình bản đồ, Meta, kỷ lục Endless và cài đặt. Đề xuất lưu thêm phiên bản dữ liệu, trạng thái bộ sinh số ngẫu nhiên, đội hình, lệnh, kinh tế, bộ đếm bảo đảm và giao dịch chưa nhận để tiếp tục chính xác.

## 8. Kế hoạch triển khai và nghiệm thu

Mỗi mốc phải build, chạy thật, kiểm thử và báo cáo để duyệt trước khi sang mốc kế. Các tệp dưới đây là nguồn dữ liệu dự kiến trong `data/`. [Quy chuẩn hình ảnh](ASSET_SPEC.md) mô tả tài nguyên đồ họa.

| Mốc | Phạm vi và điều kiện nghiệm thu dự kiến |
| --- | --- |
| M1.1 | Vòng lặp 1/60 giây, camera, tải một bản đồ từ `maps/` và `terrain.json`. Kiểm tra hai thành, dải núi hậu phương, vùng cấm và tuyến xuất quân. |
| M1.2 | A* theo trọng số, chỉ mục không gian, tia nhìn có bộ nhớ đệm, đạn và sương. Thử núi, hồ, rừng sâu, lộ diện và tán cây mờ. |
| M1.3 | `units.json`, `monsters_bosses.json`, đợt cơ bản, chọn nhóm, giao lệnh và điểm khai thác thử. Kiểm tra phản công, khôi phục nhiệm vụ, lệnh mới, giới hạn 30 và bất khả xâm phạm. |
| M2 | `resources.json`, kinh tế, cờ, nâng công trình, thanh tài nguyên và lệnh. Thử thu nhập khi camera ở xa thành, mỏ tranh chấp và phản công. |
| M3 | `runes.json`, tuyển quân, nâng cấp, Boss và ba cách xử lý đầy quân. Kiểm tra 100.000 lượt đổ, ngưỡng bảo đảm và đột phá. |
| M4 | `cards_boosters.json`, `relics.json`, `skill_trees.json`, bốn bản đồ, Endless, lưu và tải. Kiểm tra tay bài đầy, cộng hưởng, nhận thưởng một lần và khôi phục trận. |
| M5 | Hoàn tất hình ảnh gốc, âm thanh, tài liệu, build Release sạch. Mô phỏng đợt 1–20, đo 60 FPS tại 1280×720 và 1920×1080 khi có 30 quân, 150 quái, tầm nhìn, đạn và hiệu ứng. |
