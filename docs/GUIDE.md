# Cẩm nang người chơi

Luật chơi, phím điều khiển và chỉ số của Kingdom · Cổng Nhật Thực. Giới thiệu chung ở [README](../README.md).

## Phím điều khiển

| Phím | Thao tác |
|---|---|
| WASD hoặc phím mũi tên | Di chuyển, camera theo nhân vật |
| Space | Lướt theo hướng đi gần nhất, tránh sát thương trong khi lướt |
| Mũi tên lên / xuống + Enter | Chọn mục ở màn hình khởi đầu, chọn và mua trong cây nâng cấp |
| Enter | Vào ải, thử lại hoặc mở rương khi có lời nhắc |
| 1 / 2 / 3 | Chọn một trong ba thẻ hoặc cổ vật |
| 1 đến 7 hoặc mũi tên trái / phải | Chọn anh hùng |
| Shift + 1 / 2 / 3 | Giữ thẻ đó cho lượt sau (hoặc bấm ổ khóa trên thẻ) |
| 1 / 2 / 3 / 4 trong trận | Tung phép Đóng băng, Thiên thạch, Bão điện, Động đất nếu đang có (hoặc bấm vào ô phép) |
| Q | Nhiệm vụ và thành tựu ở màn hình chính hoặc đại sảnh |
| H | Đổi anh hùng ở đại sảnh |
| V | Mở kho vũ khí phụ ở đại sảnh, dùng 1–4 hoặc ← → rồi Enter để trang bị |
| M | Bật hoặc tắt bản đồ nhỏ trong trận |
| R | Tung lại xúc xắc một lần |
| B | Mở hoặc đóng túi đồ trong trận, ở đại sảnh và lúc nhận thưởng |
| K | Mở cây nâng cấp ở màn hình khởi đầu, đại sảnh hoặc lúc chọn thẻ |
| E | Dùng một đá tiến hóa trong trận, hóa hình 10 giây |
| Tab hoặc nút x1 / x2 / x3 | Đổi tốc độ trận đấu, được nhớ cho lần sau |
| Chuột phải | Chọn chỗ đứng cho lính, bấm lên anh hùng để đặt lại |
| P hoặc Esc | Tạm dừng hoặc tiếp tục trận |
| F11 | Bật hoặc tắt toàn màn hình |
| F1 | Xem thông số chẩn đoán ở bản Dev |

## Màn hình khởi đầu

- **Tiếp tục** trở về trận đang đánh dở, phòng hoặc rương đang chờ. Với bản lưu cũ chưa trang bị vũ khí, game cho chọn trước khi vào phòng. **Bắt đầu mới** chọn anh hùng và vũ khí rồi chơi lại từ ải 1. Nếu lượt cũ chưa xong thì đây là bỏ cuộc: mất bộ thẻ, cây kỹ năng, cổ vật và đá tiến hóa, chỉ giữ xu, anh hùng đã mở và kỷ lục. Thắng cả sáu ải rồi mới bắt đầu thì giữ hết, trừ bộ thẻ.
- **Lịch sử** (phím **L**) liệt kê 60 lượt chơi gần nhất với anh hùng, chỗ đi xa nhất, kết quả và thời gian. Lưu ở `saves/arena-history.json`, trên web thì trong trình duyệt.
- **Cài đặt** gồm toàn màn hình, kích thước cửa sổ, giới hạn khung hình, rung màn hình, tự dừng khi rời cửa sổ, hiện FPS và hai mức âm lượng riêng cho nhạc và hiệu ứng. Có thể mở lúc tạm dừng. Lựa chọn lưu ở `saves/arena-settings.json`.
- **Nhạc nền** đổi theo màn hình đầu, đại sảnh, từng phòng và từng boss, giữ nhịp bình thường ở tốc độ x2, x3. Nhạc nhỏ lại khi tạm dừng hoặc chọn thẻ, tắt dần khi rời cửa sổ nếu bật tự dừng. Danh sách và tác giả ở [assets_cc0/music](../assets_cc0/music/README.md).
- **Hiệu ứng âm thanh** báo đòn đánh, boss lấy đà và đổi phase, trúng đòn, nhặt vật phẩm, lên cấp và tung xúc xắc. Chỉnh trong mục **Âm lượng hiệu ứng**. [Danh sách hiệu ứng](../assets_custom/sfx/README.md)

## Luật chơi

Mỗi ải có ba phòng: phòng 1 sống sót giữa quái thường và ba con tinh anh, phòng 2 đánh boss phụ có hai thanh máu, phòng 3 đánh boss chính có ba thanh máu ở ải 1 và 2, năm thanh ở các ải sau. Đấu trường rộng 6.400 × 3.840. Đường, bãi cỏ và các cụm cây được tạo bằng mã theo từng phòng. Cây và đá là cảnh trang trí có thể đi xuyên qua. Anh hùng và đồng đội tự bắn. Ở phòng 1, sống sót đủ 300 giây để nhận rương. Ở phòng 2 và 3, hạ boss trước khi đồng hồ về 0.

| Ải | Boss phụ (2 thanh máu) | Boss chính (ải 1–2: 3 thanh máu, ải 3–6: 5 thanh) |
|---|---|---|
| 1. Đồng Cỏ Gió | Thụ vương mục rữa: đứng yên ở thanh đầu, thả độc | Lãnh chúa tro tàn: ô cờ nổ, dậm đất, thiên thạch |
| 2. Nghĩa Địa Sương | Nữ hoàng nhện: giăng lồng, hút máu, gọi nhện con | Nữ vương vực sâu — né từng lượt Lao sóng, đổi chiều theo vòi rồng và tìm khe mưa. Xem cách né bên dưới. |
| 3. Khe Nứt Hư Không | Đại tướng hồng giáp: thủ thế rồi phản đòn, lao chém | Tử thần nhật thực — mắt đỏ báo chỗ hiện thân, lưỡi hái có lượt về. |
| 4. Sa Mạc Hoàng Kim | Cỗ máy cổ ngữ: lưới tia, tia quét, giáo | Bọ cạp hoàng kim: càng kẹp, bọc giáp, hút vào rồi đâm |
| 5. Băng Nguyên Vĩnh Cửu | Vua slime pha lê: trượt bi-a, tách đôi, trụ gương | Rồng băng vĩnh cửu: bổ nhào, hơi thở băng, bóng rồng |
| 6. Cung Nhật Thực | Song thiên cẩu: hai con cùng đánh | Mặt trời đen: ba vệ tinh, hai vòng ngược chiều, lõi hút đẩy |

**Nữ vương vực sâu (ải 2)**

- Sau một hoặc hai đòn thường, Nữ vương dùng một chiêu rồi đứng im. Khi đạn tan, áp sát đánh trả. Khoảng nghỉ là 0,75 giây, riêng sau ngập sân là 1,1 giây.
- Đứng xa hơn 420 quá 1,6 giây có thể khiến Nữ vương lao tới. Thấy vây trên dải đỏ cam thì bước ngang. Cô ấy lao 1 / 2 / 3 lượt theo thanh máu rồi hụt hơi 0,5 giây.
- Né ngang tia nước, lách giữa các đợt lươn và bước ra khỏi vòng quật. Đinh ba luôn ngắm trước hướng đang chạy, nên đổi hướng khi thấy vòng đỏ. Khi đinh ba cắm xuống, tránh đường dây và vòng giọt nước lúc Nữ vương tới nơi.
- Đi cùng chiều vòi rồng và đổi hướng theo đoạn xoắn. Tìm khe mưa mới ở mỗi vòng. Khi đổi thanh, né tám dải xoắn rồi tranh thủ 0,8 giây đánh trả.
- Từ thanh hai, phá bong bóng trước khi nó vỡ thành tám giọt. Ba xúc tu quật lần lượt, phá hết để kết thúc chiêu sớm. Qua khe tường sóng rồi nhìn sang phía đối diện. Khi bị hút, chạy ra giữa hai con lươn.
- Thanh cuối, tránh tâm cung trượt. Tường sóng hoặc đinh ba đôi khi đi cùng lươn. Khi ngập, chuyển sang gò còn nổi trước mỗi nhịp 1,7 giây. Nước rút, bạn có 1,1 giây đánh trả.

**Tử thần nhật thực (ải 3)**

- Khi thấy ba đám khói, tìm đôi mắt đỏ rồi bước ngang khỏi góc chém. Đếm 1, 1, 2, 2 rồi 3 nhát theo từng thanh. Nhát cuối tung quạt hồn. Vòng ra sau để đánh trả trong nửa giây Tử thần đứng lại.
- Ở xa hơn 420 trong hơn 1,6 giây mới bị truy đuổi. Hai lưỡi hái quay về đúng chỗ ném. Từ thanh ba, chờ thêm lưỡi thứ ba ném trễ rồi mới đổi hướng.
- Quạt năm hồn mở cách boss 105, có thể bước vào trong để né. Lướt song hồn có hai lượt từ thanh ba và ba lượt ở thanh cuối. Tránh cả bóng lặp đường lướt và hồn bắn ngang. Đi giữa chữ V của hai vầng trăng hoặc vòng qua hai đầu. Khiên chỉ chặn được đạn.
- Đi theo khe giữa hai lưỡi xoay rồi tránh vạch thu lưỡi. Đánh bản có bóng dưới chân để phá nghi lễ. Ba bản sao thay nhau bắn mỗi 0,8 giây. Khi lưỡi hái tự bay, bước ngang khỏi đường báo mỗi 1,3 giây và tranh thủ đánh thân thật.
- Trong Sân tối, mỗi lần dịch chuyển chỉ có một nhát chém. Thanh cuối có thể mở Sân tối cùng lúc ném lưỡi hái. Gặp Án tử, chạy vào vòng sáng trong 2,6 giây.
- Khi đổi thanh, ra ngoài vòng quét bán kính 260 rồi lách qua hai lớp hồn. Tử thần nghỉ 0,75 giây sau đó. Khi đạn biến mất và Tử thần kiệt sức, bạn có 0,75 giây để áp sát đánh trả, riêng sau Án tử là 1,1 giây.

**Bọ cạp hoàng kim · ải 4, phòng 3**

- Bọ cạp bắn kim hai loạt liền, từ thanh ba là ba loạt. Đứng chéo giữa các vạch chữ thập. Ngoài 330 điểm có năm kim, gần hơn có ba. Vạch mờ trong nửa giây đầu rồi đỏ rực nửa giây trước khi nổ. Lúc đổi thanh, tránh tâm sân rồi tìm khe chéo giữa tám kim.
- Nếu bạn ở xa lâu, Bọ cạp có thể lặn xuống đuổi theo. Khi gò cát dừng, bạn có ít nhất 0,7 giây để đi ra khỏi vòng đỏ. Từ thanh thứ ba, coi chừng lần trồi thứ hai. Đợi nó hụt hơi rồi đánh trả.
- Trong tầm 280, né ngang từng nhát chích. Khi Bọ cạp chạy cua, tránh đoạn đầu rồi đổi hướng trong lúc nó khựng lại. Rẽ ngang để né ba cầu cát. Cát đọng làm chậm 30% trong ba giây.
- Đi giữa hai hàng nổ khi càng khép. Ở thanh cuối, xem cả chỗ cầu cát rơi. Chạm vào thân nó không mất máu, trừ lúc nó chạy cua. Khi có giáp, Bọ cạp chỉ tiến tới và chích từng nhát. Phá giáp để nó choáng 1,8 giây.
- Tìm khe giữa các cột đá hoặc đánh ba lần để phá một cột. Khi cát lún hút vào tâm, chạy ra ngoài và né hai vệt cát. Khi đuôi tách ra, chỉ đuôi tấn công. Đánh đuôi cũng làm thân mất máu.
- Sau mỗi chiêu hoặc khi tám kim đổi thanh nổ hết, bạn có 0,75 giây áp sát an toàn. Sau Đuôi rời, khoảng nghỉ dài 1,1 giây.

**Vua slime pha lê · ải 5, phòng 2**

- Tránh vệt nhớt trơn. Khi vua dẹp xuống, lướt ngang vạch Trượt bi-a, vạch gãy ở điểm dội. Vua nhảy đè vào chỗ bạn đang chạy tới, nên đổi hướng khi vòng đỏ hiện. Trượt và nhảy đều có ba lượt liền.
- Pha lê nảy tách đôi ở chỗ lóe. Đi qua cửa xanh hướng vào sân khi Vòng gai khép lại. Khi vua Tách đôi, đứng lệch đường chuyền và đánh nửa nào cũng được.
- Thanh hai thêm Giọt tưng, Dây thun và Trụ gương. Né bóng giọt sắp rơi, bước ngang lúc vua dãn rồi đánh khi nó rung. Ba đòn phá được một trụ. Trong bảy giây có trụ, vua luân phiên bắn và trượt một lượt.
- Lùi xa khi đổi thanh. Áp sát lúc vua nằm nghỉ sau mỗi chiêu.

**Rồng băng vĩnh cửu · ải 5, phòng 3**

- Đợi mắt rồng sáng rồi đổi hướng khi nghe tiếng gầm. Từ thanh hai, nhớ né thêm loạt mảnh thứ hai. Lúc đổi thanh, chạy về cung sáng và tránh tâm sân.
- Ra ngang khỏi dải mũi tên. Rồng có thể bổ tới ba cú hoặc bay ngang hai lượt. Khi rồng lượn sát để quật đuôi, chạy qua phía đầu, ra ngoài quạt đỏ. Băng dưới chân chỉ làm trượt nhẹ.
- Cắt ngang đường gai trước khi nó kịp uốn theo bạn. Đánh cầu tuyết bốn lần hoặc dụ nó lăn vào thành rồi né sáu mảnh vỡ.
- Chạy vòng ra sau lưng rồng khi nó hít vào. Nếu có khối băng, đứng sao cho khối nằm giữa bạn và rồng để chặn mảnh hoặc hơi thở. Khi vòng đỏ hiện dưới khối, ra xa ngay hoặc đập vỡ khối.
- Gió đổi chiều sau ba giây. Khi bóng rồng xuất hiện, nhìn dải báo của con sắp bổ. Đánh con nào cũng trừ cùng thanh máu.
- Sau ba đòn cơ bản và một chiêu, áp sát trong lúc rồng nghỉ. Sau chiêu hai rồng, bạn có 1,1 giây để phản công.

**Mặt trời đen · ải 6, phòng 3**

- Đi xuyên thân và vệ tinh khi chúng đang trôi. Đánh vào vệ tinh gây một nửa sát thương cho boss. Khi một vệ tinh nháy trắng, bước ngang khỏi dải đỏ và nhớ tránh đường về. Thanh cuối có tới ba cú liên tiếp.
- Đi cùng chiều sáu cầu lửa, luồn qua khe khi vòng thu lại. Với hai vòng quay ngược nhau, tìm một trong hai cửa đối diện của từng vòng. Ở thanh cuối, để mắt tới vệ tinh lao xuyên qua khe.
- Khi ở gần, lùi qua cả hai nhịp thở. Mỗi lần mất thanh máu, sân tối đi rồi boss phóng một quầng lửa duy nhất. Lướt ngang roi lửa và chờ cú quất ngược. Khi boss trượt dọc vành sân, tránh tám đốm than bằng cách chạy vào trong.
- Đổi hướng sau mỗi bốn mũi thương. Trong Nhật thực, theo vòng sáng và nhìn mũi tên trước khi vòng rẽ. Nhớ thứ tự năm điểm sáng của Ngôi sao vỡ, rồi rời tâm sao trước tiếng nổ cuối.
- Khi lõi hút, đi ngược lực kéo. Sau khoảng lặng, lần lượt qua ba khe lệch nhau 35°. Áp sát ngay sau vòng cuối để gây gấp đôi sát thương trong hai giây.

Boss rất khó. Mất một thanh máu, boss thường miễn sát thương 1,5 giây rồi đổi sang bộ chiêu mới và mạnh hơn. Thứ tự chiêu là ngẫu nhiên, có đòn nhử. Trận đấu diễn ra trong một vòng lửa, vòng này hẹp lại ở thanh cuối của boss chính. Mọi đòn mạnh đều có dấu hiệu báo trước:

- **Tia quét:** vạch đỏ hiện trước, sau đó tia sáng quay quanh boss. Đi vòng cùng chiều hoặc lướt xuyên qua.
- **Vùng an toàn:** màn hình đỏ dần. Chạy vào vòng sáng xanh trước khi vòng khép lại, mũi tên chỉ hướng.
- **Thông báo giữa màn hình:** nhiều chiêu có cách phá riêng, ví dụ đánh trúng bản thật để phá nghi lễ. Game nhắc ngay khi chiêu bắt đầu.
- **Đạn đuổi:** chậm hơn bạn và chỉ đuổi trong 4 giây.
- **Lao:** vạch đỏ cho biết đường lao. Boss có thể lao nhiều lần liên tiếp.

Trùm phụ chỉ xuất hiện trong chế độ vô tận và thử thách ngày, vào giữa đêm. Hạ được thì nhận rương như khi hạ quái tinh anh.

Quái xuất hiện ngoài màn hình và áp sát nhanh dần. Mỗi 55 giây, 12 con xuất hiện cùng lúc. Tránh đứng lâu ở góc. Mỗi ải có 9 đến 10 loại quái, có loại tách đôi, nổ khi chết, húc, bắn ba tia hoặc dịch chuyển tới sát người rồi chém. Kẻ cầm cờ đỏ làm quái quanh nó nổi điên (đỏ rực, nhanh, mạnh và trâu hơn), hãy hạ nó trước. Quái mang khiên lớn chặn đạn từ phía trước: vòng ra sau lưng, hoặc chém vỡ khiên.

## Bản đồ và pháo đài

Nhấn **M** để ẩn hoặc hiện bản đồ nhỏ. Chấm xanh trắng là bạn, khung trắng là vùng nhìn thấy. Chấm đỏ là quái, vòng tím là cổng. Biểu tượng thành đỏ đánh dấu nơi có kho báu.

- Phòng 1 của mọi ải có một pháo đài ở vị trí ngẫu nhiên. Hộ vệ ở ải 1 yếu hơn để người mới đánh được. Bước vào vòng đỏ để đánh thức ba hộ vệ. Rút khỏi vòng lớn khi chưa thắng sẽ đặt lại trận đánh. Hạ cả ba rồi chạm rương giữa sân để nhận 30 vàng, một phước lành và 5 cấp. Pháo đài không cho đá tiến hóa. Có thể bỏ qua pháo đài.
- Phòng 1 của mỗi ải có **hai** rương gỗ, một hình tim và một nam châm, xuất hiện vào thời điểm ngẫu nhiên từ giây 60 đến 255. Ở vô tận và thử thách ngày, mỗi đêm có 60% cơ hội sinh một rương. Chạm rương hình tim để hồi 25% máu tối đa. Nếu đầy máu, rương vẫn còn. Rương nam châm hút toàn bộ ngọc và vàng rời, để nguyên rương tinh anh.
- Phần thưởng khám phá phải nhặt trước khi hết giờ. Phòng boss không có pháo đài hay rương gỗ.

## Nhiệm vụ và thành tựu

Nhấn **Q** ở màn hình chính hoặc đại sảnh. Bấm một mục hoặc chọn bằng phím mũi tên rồi nhấn Enter để nhận thưởng. Nếu đã có anh hùng hoặc cổ vật, bạn được 2 xu. Nếu túi xu đầy, hãy nâng cấp trước khi nhận. Anh hùng đủ điều kiện cũng có thể mở miễn phí ngay ở màn chọn anh hùng.

| Mục tiêu | Phần thưởng |
|---|---|
| Vượt 3 phòng sinh tồn | Thợ máy |
| Hạ 10 quái tinh anh | Bá tước máu |
| Chiếm 3 pháo đài | Chiến tướng búa sấm |
| Ghé 3 hố tím | Trái tim đá |
| Hạ một boss trong 2 phút | Sát thủ bóng đêm |
| Hạ boss khi đang chịu lời nguyền | Đồng hồ cát |
| Hạ boss ải 1 | Vương miện mặt trời |
| Hạ boss ải 3 | Trăng tím |

Chỉ ghi tiến độ khi thắng phòng. Bạn giữ tiến độ qua các chiến dịch. Hai ngoại hình dùng cho mọi anh hùng, không đổi chỉ số. Chọn lại ở bảng nhiệm vụ để trang bị hoặc tháo.

## Giao ước Nhật thực

Ở ải 1, 2 và 3, hạ boss phụ rồi chọn **Xem giao ước**. Nhấn **Y** để nhận thêm món được giới thiệu cùng lời nguyền hoặc **Esc** để từ chối. Cả hai lựa chọn đều giữ quà vượt phòng. Các lời nguyền đang chịu hiện ở mép phải màn hình và được lưu đến khi bắt đầu chiến dịch mới.

| Ải | Lời nguyền | Thưởng thêm |
|---|---|---|
| 1 | Da nứt, nhận thêm 20% sát thương từ địch | Một lính Vàng cùng hệ với anh hùng |
| 2 | Chân chì, tốc chạy giảm 12% | Cổ vật vĩnh viễn chưa sở hữu, hoặc một lính Vàng nếu đã đủ bộ |
| 3 | Dư ảnh, hồi lướt lâu hơn 30% | Một lính Vàng cùng hệ với anh hùng |

## Đang tạm khóa

Ải 5 và 6, mọi chế độ trong **Thử thách** và bốn anh hùng phải mở bằng xu đang được chỉnh lại nên tạm khóa. Tiến trình, xu và anh hùng đã mở vẫn được giữ. Xem [quy định khóa tạm](GAME_RULES.md#5d-khóa-tạm-nội-dung-chưa-chỉnh).

## Cấp độ Nhật thực và các thử thách

Chọn **Thử thách** ở màn hình đầu, hoặc nhấn C ở đại sảnh.

- **Cấp độ Nhật thực:** thắng cả chiến dịch để mở bậc kế tiếp. Có tám bậc, mỗi bậc giữ các luật cũ và thêm một luật mới. Boss trả thêm xu theo bậc.
- **Đấu boss liên tiếp:** hạ mọi boss nối nhau, tính thời gian đánh.
- **Vô tận:** lặp lại một đêm sinh tồn, một boss phụ rồi một boss chính. Quái mạnh dần mãi.
- **Thử thách hôm nay:** anh hùng, vũ khí, thẻ, cổ vật và luật giống nhau trong cả ngày. Điểm và kỷ lục lưu trên máy này.

Ba thử thách sau không ảnh hưởng tới chiến dịch đang chơi.

## Hiểm họa địa hình

Vùng có vân màu trên nền là vùng nguy hiểm. Dòng ở góc dưới hiển thị hiệu ứng của bản đồ, sáng lên khi bước vào vùng. Đi theo đường mòn để tránh hiểm họa.

- Đồng cỏ có bụi gai làm chậm nhẹ khi đi bộ, nghĩa địa có âm khí làm hồi lướt chậm và vùng tro nóng giảm hồi máu thụ động.
- Đầm lầy cản bước, thiên giới có luồng gió đẩy và dung nham trừ 1 máu mỗi 1,25 giây. Cháy kéo dài tối đa 2,5 giây sau khi rời dung nham.
- Cát nóng rút ngắn lướt, hồ băng làm trượt và khe hư không tăng sát thương nhận vào.

## Nhật thực, quái tinh anh và hố tím

- **Nhật thực** bắt đầu từ khoảng 30% thời gian của phòng sinh tồn rồi tối dần. Quái có thêm máu, tốc độ và sát thương, đồng thời dễ rơi vàng hơn. Phòng boss không có nhật thực.
- **Quái tinh anh** xuất hiện ba lần trong phòng 1. Cuồng Nộ lao thẳng, Hỏa Ấn đánh dấu vùng nổ quanh bạn, Chiêu Hồn gọi thêm lính. Mỗi con rơi một rương hồi 20% máu, cho vàng và một phước lành ngẫu nhiên.
- **Phước lành** cộng dồn đến hết lượt chơi. Ở màn tổng kết sau mỗi phòng, nhấn T để đổi vàng lấy phước lành. Giá tăng 10 vàng theo mỗi phước lành đang có.
- **Hố tím** mở một lần trong phòng 1 của mỗi ải, ngoài tầm nhìn, trong 55 giây. Mũi tên mờ ở mép màn hình chỉ hướng. Trận đấu dừng lại khi bạn đứng ở hố. Chọn một điều: mất 50% máu hiện có để lấy một phép, trả 15 vàng để hồi 50% máu, hoặc rời đi.
- **Phép dùng một lần** đánh mọi quái trên màn hình: Đóng băng giữ quái 4 giây rồi vỡ, Thiên thạch thả 10 viên ngẫu nhiên, Bão điện đánh sét liên tục 4 giây, Động đất làm choáng ba lần. Phép chưa dùng đi theo bạn qua các phòng và các ải. Chỉ số ở mục `spells` của cấu hình.
- **Bảng tổng kết** hiện khi vượt phòng, thua hoặc hạ boss, gồm sát thương theo từng thẻ, số hạ gục và kỷ lục. Kỷ lục lưu ở `saves/arena-records.json`. Thử lại phòng sẽ bỏ vàng và phước lành nhặt được trong lần thua. **Bỏ cuộc** (X) ở bảng thua kết thúc lượt chơi sau khi hỏi lại, ghi vào lịch sử là gục ngã rồi về đại sảnh. Mất bộ thẻ, cây kỹ năng, cổ vật và đá tiến hóa, chỉ giữ xu, anh hùng đã mở và kỷ lục.

## Kinh nghiệm và cấp

Quái chết rơi ngọc kinh nghiệm. Đi lại gần để hút ngọc, thanh dưới HUD cho biết còn bao xa tới cấp sau. Lính thường cho 2–4 điểm, quái tinh anh 45, boss 150. Hết phòng thì mọi ngọc còn trên sân được gom hộ. Mỗi cấp tăng 0,6% sát thương, cứ 15 cấp tăng 1 máu tối đa. Tốc chạy và hồi lướt không đổi theo cấp. Tối đa cấp 120.

Cấp theo bạn đến hết chiến dịch, cùng với thẻ và phước lành. Thử lại phòng thì cấp và thẻ trở về lúc vào phòng. Điểm kỹ năng vẫn nhận riêng khi vượt phòng. Chỉ số nằm ở mục `levels` của [cấu hình](../data/arena.json).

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

## Anh hùng

Ba anh hùng đầu có sẵn. Mở khóa bốn anh hùng còn lại bằng xu ở màn chọn anh hùng: Thợ máy 4 xu, Bá tước máu 5, Chiến tướng búa sấm 6, Sát thủ bóng đêm 8. Giá nằm ở `cost` trong mục `heroes` của [cấu hình](../data/arena.json).

| Anh hùng | Cách đánh |
|---|---|
| Nữ xạ thủ | Bắn tên rất nhanh, chạy nhanh |
| Kỵ sĩ bình minh | Chém xoay cận chiến, máu dày |
| Pháp sư lửa | Cầu lửa chậm, nổ lan |
| Sát thủ bóng đêm | Chỉ có nửa lượng máu, nhát chém rất mạnh, nhát thứ tư chí mạng |
| Chiến tướng búa sấm | Búa chậm và nặng, làm choáng mọi quái trúng đòn |
| Bá tước máu | Tự mất máu, chém trúng thì hút lại, càng ít máu càng mạnh |
| Thợ máy | Súng yếu nhưng dựng ụ súng tự bắn |

Quái choáng đứng yên và không gây sát thương. Mỗi con có một khoảng nghỉ trước khi bị choáng tiếp, boss choáng ngắn hơn. Bá tước tự mất máu tới khoảng một phần ba máu thì dừng, nên không chết vì mất máu. Chỉ số nằm ở mục `heroes` và `traits` của [cấu hình](../data/arena.json).

## Vũ khí phụ

Sau khi chọn anh hùng, chọn một vũ khí phụ. Mỗi loại tự tấn công khi có mục tiêu và có thêm một chiêu khi nhấn Space để lướt. Chiêu lướt được kích hoạt cả khi đòn tự động đang hồi. Biểu tượng cạnh nút túi đồ hiển thị thời gian hồi. Đổi vũ khí tại đại sảnh bằng **V**.

| Vũ khí | Tự động | Khi lướt |
|---|---|---|
| Nguyệt Luân | Quét quanh người mỗi 1,5 giây | Hất lùi quái, trừ boss |
| Thương Sấm | Đâm xuyên hàng địch mỗi 2 giây | Phóng xa theo hướng lướt |
| Đèn Hồn | Đốt cụm địch mỗi 2,5 giây | Bùng lửa quanh người |
| Ấn Băng | Làm chậm cụm địch mỗi 2 giây | Đóng băng địch ở gần |

## Túi đồ

Nhấn B hoặc nút hình túi để xem anh hùng, lính, phép, cổ vật và phước lành đang có. Trận đấu dừng lại khi túi mở. Rê chuột hoặc dùng phím mũi tên để xem hiệu ứng, số bản theo từng sao và các cộng hưởng của từng món. Lính hiện sức mạnh của người nhiều sao nhất.

## Thẻ, cổ vật và điểm kỹ năng

Cứ 5 cấp, trận đấu dừng lại để tung ba xúc xắc rồi chọn một trong ba loại lính khác nhau, rút từ chín loại. Nếu đội còn lính ghép tiếp được, ít nhất một ô là loại đó. Anh hùng không nhận thẻ, chỉ mạnh lên theo cấp và tiến hóa ở cấp 30, 60, 90, 120. Tổ hợp quyết định số sao của cả ba thẻ. Mỗi lượt được tung lại một lần. Nhấp chuột hoặc nhấn Enter để bỏ qua hoạt ảnh lắc.

| Tổ hợp | Sao | Tỷ lệ |
|---|---|---|
| Ba mặt giống nhau, như 6 6 6 | 3, Vàng | 6/216, khoảng 3% |
| Ba số liền nhau, như 1 2 3, thứ tự nào cũng được | 2, Bạc | 24/216, khoảng 11% |
| Còn lại | 1, Đồng | 186/216, khoảng 86% |

Sao Bạch kim chỉ có khi ghép ba bản Vàng.

Vượt một phòng thì chọn thêm một lính sao Bạc, không cần tung xúc xắc.

- **Ghép sao:** ba bản giống nhau, cùng số sao tự ghép thành một bản cao hơn một sao, tối đa Bạch kim. Mỗi thẻ lính gọi đúng một lính.
- **Anh hùng và lính:** người chơi điều khiển một trong bảy anh hùng, chọn ở đại sảnh. Tối đa 10 lính đi theo, ưu tiên lính nhiều sao. Lính còn lại chờ ghép.
- **Lính di chuyển:** lính tự chạy theo anh hùng rồi đứng vào chỗ. Xạ thủ và pháo chỉ bắn khi đứng, vệ binh chạy ra chém quái tới gần rồi quay về.
- **Khiên binh (Băng):** chặn đạn bay tới từ phía trước và đẩy lùi quái. Khiên chịu đủ số đạn thì phải nghỉ vài giây. Khi quái đông, khiên binh cắm khiên hút 5 con gần nhất về phía mình vài giây rồi nện văng chúng ra, trừ boss. Không chặn được tia, sóng, vụ nổ và không đẩy được boss.
- **Trống trận (Hỏa):** không tự đánh, tăng 20% đến 38% sát thương cho tướng và lính đứng trong vòng sáng. Nhiều trống không cộng dồn, phép không được tăng.
- **Pháo thủ súng cối (Hỏa):** bắn cầu vồng vào cụm quái đông ở xa, không bắn được quái đứng sát.
- **Thương binh (Lôi):** đâm xuyên cả hàng quái.
- **Man tộc (Băng):** xoay rìu quanh mình, hạ được quái thì đánh nhanh hơn trong vài giây.
- **Người lùn (Lôi):** nện búa làm choáng quái xung quanh, trừ boss.
- **Thẻ sao Vàng:** thẻ từ sao Vàng trở lên đổi tên, đổi hình và có thêm hiệu ứng.
- **Cộng hưởng:** 8 cặp thẻ và cổ vật mở hiệu ứng riêng, liệt kê trong màn tạm dừng và `synergies` của cấu hình.
- **Hệ:** mỗi anh hùng và loại lính thuộc một hệ. Lính cùng hệ với anh hùng, và chính đòn của anh hùng có hiệu ứng mạnh hơn 50%. Chỉ số ở mục `elements` của cấu hình.

  | Hệ | Thuộc hệ | Hiệu ứng khi đánh trúng |
  |---|---|---|
  | Hỏa | Pháp sư lửa, Bá tước máu, Lính pháo | Đốt cháy 3 giây, mỗi giây 12% sát thương của đòn |
  | Băng | Kỵ sĩ bình minh, Sát thủ bóng đêm, Vệ binh | Làm chậm 25% trong 1,5 giây, boss chỉ chịu 40% mức đó |
  | Lôi | Nữ xạ thủ, Chiến tướng búa sấm, Thợ máy, Xạ thủ | Sét lan sang một quái gần nhất trong 140 điểm ảnh, gây 30% sát thương của đòn |
- **Giữ thẻ:** thẻ được giữ có mặt ở lượt sau với số sao cũ, kể cả khi tung lại. Thưởng hạ boss phụ tối đa 2 sao, nên thẻ giữ từ 3 sao chờ tới lần tung xúc xắc kế tiếp.

Boss rơi xu và một rương cổ vật. Chọn một trong ba cổ vật, giữ được đến khi bỏ cuộc. Chọn cổ vật đã có sẽ đổi thành 2 xu.

**Cây kỹ năng** mở bằng K, là một chòm sao 166 nút quanh chân dung tướng. Hạ một boss phụ hoặc boss chính được một lượt nâng, mỗi nút tốn một lượt. Nút mở khi nó nối với chân dung hoặc với một nút đã nâng. Chọn một nút ở xa thì đường ngắn nhất tới đó sáng lên. Mỗi tướng có cây riêng nhưng dùng chung số lượt nâng. Bỏ cuộc thì mất cả cây.

Mỗi nút cộng một ít điểm, nút lớn cộng nhiều hơn: sức mạnh +3, +4, +6 trên nền 35. Sáu nhánh lớn là tốc đánh, phép, giáp, lính, sức mạnh và một nhánh riêng theo lối chơi của tướng. Giữa các nhánh có hồi lướt, hồi máu, vàng, cổ vật và tốc chạy.

Xu dùng để mở khóa anh hùng. Boss ải 1, 2, 3 trả 3, 4, 5 xu, mỗi phòng vượt lần đầu trong chiến dịch trả 1 xu. Vàng thì khác: chỉ tiêu trong chiến dịch, ở hố tím và lúc đổi phước lành.

Xem chi tiết trong [cấu hình chiến dịch](../data/arena.json).

Tệp `saves/arena.json` v4 nằm cạnh file thực thi và lưu cả vũ khí. Bản cũ v1–v3 vẫn đọc được. Mỗi thẻ lính đã lưu nay gọi một lính nên số quân và sao có thể thay đổi. Trò chơi lưu đầu phòng, thẻ, kỹ năng, cổ vật và phần thưởng đang chờ chọn. Phòng thường còn lưu cả trận đang đánh 5 giây một lần và lúc thoát, nên khi trở lại sẽ đánh tiếp đúng chỗ cũ. Hai phòng boss bắt đầu lại từ đầu phòng. Thua có thể thử lại phòng đó.
