# Nghiên cứu boss và quái Soul Knight cho Kingdom

Ngày 30/12/2026. Chỉ mượn ý tưởng cơ chế, không dùng tên, hình hay số liệu của họ trong game.

- **[Nguồn]**: điều trang được dẫn có ghi. Đây là wiki và bài của người chơi, có thể khác nhau theo phiên bản.
- **[Code]**: đọc từ `origin/main` 1934051.
- **[Đề xuất]**: suy luận và thiết kế của Claude. Mọi con số ở đây là điểm bắt đầu để đo, chưa thử trong game.

## 1. Vì sao boss và quái của mình đang dễ đoán [Code]

| Hiện trạng | Hệ quả |
|---|---|
| `bossSkill` chọn chiêu bằng `casts[turn % casts.size()]` | Thứ tự cố định, thuộc sau một vòng |
| Chu kỳ luôn là `period * (1 - 0,12 * wrath)` | Nhịp đều, né theo đếm giây |
| Mỗi lần ra chiêu đều đặt một vòng ngay chân người chơi, báo trước 1,05 giây | Chỉ cần chạy đều một hướng |
| Đạn địch bay 194, đạn đuổi 165, người chơi chạy 238 | Chạy thẳng là đạn từ phía sau không bao giờ tới |
| Mọi đòn vòng và tia đều nhắm chỗ đang đứng, không đón đầu | Chạy vòng tròn né được phần lớn |
| Quái: Walker 82, Runner 130 (nhân đôi trong 0,38 giây mỗi 3,7 giây), Shooter 64 | Tốc độ gốc không loại nào đuổi kịp 238 |
| Tinh anh đi từ 82, chỉ loại Fury lao được (4,2 lần trong 0,55 giây) | Hai loại kia đi bộ theo sau, chưa có cách áp sát |

Bóng tối và phòng sau có tăng tốc quái, nhưng gốc quá thấp. Cần thêm cách áp sát, không chỉ tăng máu hay tốc độ.

## 2. Soul Knight làm boss khó đoán bằng cách nào

1. **Nửa máu thì nổi giận.** Mọi boss đánh dữ hơn ở 50% máu [Nguồn: N4]. Tùy con: giảm thời gian lấy đà, tăng tốc đạn, thêm đạn, dùng hai đòn cùng lúc, hoặc lặp đòn hai lần [N1, N2, C4].
2. **Đòn phụ chen ngẫu nhiên.** Đại Hiệp sĩ giơ khiên bắn đạn chữ thập, ngẫu nhiên sau cú vung hoặc đâm [N1].
3. **Dấu báo giống nhau.** Thế thủ của cua giống dấu báo của đòn khác [T1]. Động tác xoay gậy của Đại pháp sư có thể là tia quét hoặc đạn thường [N2].
4. **Đạn sống tiếp sau khi né.** Đạn lớn vỡ thành 12 khi chạm tường, đạn nảy, đạn để lại vệt bong bóng, đạn lơ lửng [N1, G1, C4].
5. **Sân đấu tự gây áp lực.** Tháp bắn tên bất tử, vũng độc, vùng đảo phím điều khiển [X1].
6. **Hai thân đánh chồng nhịp.** Kỵ sĩ không đầu và ngựa tách ra khi nổi giận. Hai anh em rồng đánh cùng lúc [N2, N3].
7. **Lúc không đánh được.** Chui đất, tàng hình, lao bất tử, thủ thế hồi máu theo số lần bị đánh [N1, N2, N3].
8. **Vẫn có khe để thắng.** Đòn lớn có động tác lấy đà riêng, và boss có lúc dừng lại [W1, G1].

## 3. Bảng cơ chế từng boss [Nguồn]

| Boss | Đòn chính | Khi nổi giận | Khó vì |
|---|---|---|---|
| Hoa ăn thịt (đứng yên) [G1, N1] | Vòng 18 bong bóng kéo dài 4 giây. Bốn dải đạn xoáy. 18 đạn dài có độc, nhanh. | Gai tam giác phóng ra, mỗi gai kéo hai vệt bong bóng. Hút người chơi về phía nó. | Bong bóng lơ lửng bít đường, rồi bị hút vào |
| Tế sư yêu tinh [N1, C4] | Ba thiên thạch nhắm người chơi, lặp hai lần. Hai cầu quay quanh thân. Đạn tách ba. | Mỗi đòn lặp lại hai lần, thiên thạch từ 3 lên 5 | Lửa để lại trên đất |
| Người cây [N1, A1] | Ba sóng chấn. Đạn mẹ đuổi rồi nổ thành vòng. | Sóng tám hướng, năm đạn đuổi, lao bất tử | Đang đứng yên bỗng lao |
| Vua vượn tuyết [N1, G4] | Nhảy, đáp xuống tạo ba vệt nứt băng bám theo người chơi và gây đóng băng. Cầu tuyết lớn vỡ thành 12. Sóng chấn tại chỗ, tường không chặn. | Đòn dày hơn | Đóng băng rồi trúng tiếp |
| Vua người tuyết [N1] | Nhảy xa, nứt băng năm hướng. Gọi người tuyết nhỏ. | Nứt bảy hướng, đạn mắt to hơn | Quái nhỏ che đường né |
| Cua pha lê, cua vàng [N1] | Đập đất bắn mọi hướng. Tinh thể trồi lên, bản vàng mọc 6, 10 rồi 14 cột. Thủ thế: mỗi phát trúng hồi 4 đến 5 máu. | Đạn vòng ra ba hướng | Đánh nhầm lúc thủ thế là hồi máu cho nó |
| Cự nhân đá (đứng yên) [X1, N1, N3] | Bóng đen bay tới đầu, tay hoặc vai, đến đâu thì ra đòn ở đó. Đập hai tay kèm thiên thạch. Gọi tượng đá. Vòng độc nạp khoảng 4 giây rồi đảo phím khoảng 3 giây. | Sóng chấn đuổi theo người chơi, thêm tượng | Hai tháp bất tử bắn suốt trận |
| Cự nhân đền thờ [N1] | Hai tia mắt quét khoảng 60 độ. Đập tay ra sóng. Gầm hút người chơi. Năm bom nảy, ba lượt. | Mốc sát thương bật đèn ở vai | Chỗ nấp mỏng |
| Đại Hiệp sĩ [N1, W1] | Hai lượt vung, mỗi lượt 9 đạn quạt. Đâm: 13 đạn hình mũi tên, rất nhanh. Khiên: 18 đạn chữ thập. Giơ kiếm: 6 cầu lớn, vỡ thành 12. | Hai đòn cùng lúc, nhịp nhanh hơn | Đạn nhanh hơn là dày |
| Đại Hiệp sĩ bóng tối [N2, N3] | Song kiếm, đạn cong, đâm đất bắn sáu đạn vỡ, vòng đạn nảy | Lấy đà ngắn hẳn, đạn nhanh hơn | Đạn nảy đẩy người chơi lùi liên tục |
| Vua xương [N2] | Nhảy đập ra 24 đạn tam giác. Hai lượt 9 đạn. Mũi tên nổ lớn. 8 đạn đuổi. Gọi lính. | Nghỉ và lấy đà ngắn lại | Lính hút mất ngắm tự động |
| Sinh vật máy [N2, C4] | Dấu ngắm theo chân rồi nổ ba nhịp. Hai tia quét vào giữa. Cầu lớn vỡ 6 rồi vỡ 72. | Thêm dấu ngắm, tia quét rộng hơn, nạp ngắn hơn | Đứng yên là trúng |
| Vua bóng ma [N2, X2] | Tàng hình gọi hồn ma. Ba nhịp rung, mỗi nhịp 19 đạn. Hú hút người chơi và bắn mọi hướng. 10 đạn nảy. | Thêm cầu, hút lâu hơn, đạn to hơn | Không biết nó hiện ra ở đâu |
| Kỵ sĩ không đầu [N2, N3] | 13 tia, sóng bảy nhánh, vòng 15 đạn. Ngựa: tia quét, ba cầu độc, lao bất tử. | Người và ngựa tách đôi, mỗi bên hồi một phần máu | Hai chuỗi đòn chồng nhau |
| Sâu băng [N3] | Chui lên tạo băng, chạm đầu vào băng thì hồi 50 máu. Gầm làm nổ mọi khối băng. | Đạn từ 6 lên 12 nhánh | Không phá băng thì nó hồi máu |
| Thủ lĩnh quái độc [C4, G7, N3] | Xúc tu tự bắn, chết để lại độc. Ba vũng độc mỗi lần. Tia lớn, lấy đà rõ. | Xúc tu từ 4 lên 6 | Bất tử khi đứng trong độc của nó |
| Cự nhân máy [C4, G8, N3] | Năm ụ bay: bắn laser lần lượt hoặc cùng lúc, tụ lại bắn quạt, xếp vòng xoay ba lượt | Dừng khoảng 1 giây, đỏ lên, rồi bão đạn đỏ | Phải nhìn cả ụ lẫn thân |
| Sâu núi lửa [D1, N3] | Chui đất, để lộ vệt di chuyển, trồi lên gây sát thương vùng. Đạn nảy, mũi tên nổ. | Thêm vòng đạn rỗng | Mất mục tiêu liên tục |
| Hai anh em rồng [T2, N3] | Bổ nhào để lại đá nổ và lửa. 8 đạn đuổi. Tia lớn. | Từng con nổi giận khi còn nửa máu hoặc khi con kia chết | Hai hướng cùng lúc |

## 4. Quái thường và tinh anh

**[Nguồn]**
- Quái áp lực bằng cách phối vai: con chặn đường, con lao, con bắn tỉa, con phủ đạn [M1, M2].
- Lợn lòi lao tới và dội tường. Xương lớn bất tử trong lúc lao và lúc giơ khiên [M1, M2].
- Tượng đá nhảy tới rồi đáp ra sóng chấn, bất tử khi còn trên không [N4].
- Nhện áp sát nhanh, chết thì nổ hoặc để lại khí độc bít hành lang [M2].
- Phi tiêu độc làm chậm 50% nên phát sau dễ trúng [M3].
- Súng trường ngắm rất thẳng, ai đứng yên thì trúng gần hết. Tháp có vạch đỏ và tiếng báo trước khi bắn tia [M2].
- Bản tinh anh đổi cách đánh, không chỉ thêm máu: bắn hai phát, bắn mọi hướng, bắn đạn nổ [M3, N4].
- Chế độ khó: quái ra và đánh dày hơn, đạn nhanh hơn nhiều, mọi boss đều là bản tinh anh [W2].

**[Đề xuất] để quái chạm được người chơi**
1. Tốc độ đạn thường 260 đến 300, đạn bắn tỉa 420. Đạn đuổi giữ khoảng 200 nhưng sống lâu.
2. Một phần ba số phát bắn đón đầu: ngắm `player + vận tốc * thời gian bay * 0,7`.
3. Quái áp sát phải có một cú vượt 238: nhảy, lao, hoặc chui đất. Báo trước 0,45 đến 0,6 giây.
4. Quái sinh ra ở phía trước hướng chạy nhiều hơn phía sau, và chia hai cánh để chặn vòng tròn.
5. Giới hạn số con được tấn công cùng lúc (khoảng 5, tăng theo ải) để đông mà vẫn né được.
6. Bốn vai mới: **kẻ nhảy** (đáp ra sóng nhỏ), **kẻ ném lưới** (chậm 35% trong 1,2 giây), **bắn tỉa** (vạch đỏ 0,7 giây), **kẻ chết để lại vũng**.
7. Tinh anh: mỗi con có một cú áp sát, một đòn tầm xa và một luật riêng. Gợi ý: Fury lao ba lần đổi hướng, Ember dịch chuyển ra trước mặt rồi thả lửa, Caller kéo người chơi về phía bầy.

## 5. Bộ não chung cho boss [Đề xuất]

1. **Túi chiêu có trọng số.** Rút ngẫu nhiên không trùng hai lần liền. Trọng số theo khoảng cách: người chơi xa thì ưu tiên lao và đạn, gần thì sóng chấn. Dùng bộ sinh số riêng để kiểm thử lặp lại được.
2. **Chuỗi 2 đến 4 chiêu.** Khoảng nghỉ trong chuỗi ngẫu nhiên 0,25 đến 0,7 giây. Hết chuỗi mới có khe đánh trả 1,2 đến 1,8 giây.
3. **Nhánh giữa chuỗi.** Sau một chiêu, 35% đổi sang đòn khác dựa trên việc người chơi vừa lướt, đang chạy vòng hay đứng gần.
4. **Đòn nhử.** Cùng thế lấy đà, hai kết quả. Khác nhau ở một dấu thật xuất hiện 0,35 giây trước đòn, ví dụ mắt lóe hoặc tiếng riêng.
5. **Phạt lối chạy vòng.** Người chơi chạy cùng chiều quá 2 giây thì đòn kế đón đầu hoặc chặn phía trước.
6. **Đổi giai đoạn là đổi luật.** Mỗi giai đoạn thêm một luật sân, không chỉ thêm đạn.
7. **Sân kín.** Bản đồ mở 6400 x 3840 và không có tường gần boss. Khi boss xuất hiện, dựng vòng chắn bán kính khoảng 620. Có vòng chắn thì đạn vỡ, đạn nảy và đòn hút mới có tác dụng, và boss đứng yên mới đáng sợ.

**Giới hạn để vẫn thắng được**
- Mọi đòn mạnh báo trước ít nhất 0,45 giây, kể cả giai đoạn cuối.
- Luôn có ít nhất một lối thoát rộng hơn 2,5 lần thân người chơi. Không chồng hai đòn khóa cùng một lối.
- Mỗi lần chỉ một hiệu ứng mất kiểm soát (đóng băng, đảo phím, hút). Sau đó miễn nhiễm 2 giây.
- Hồi máu của boss phải chặn được bằng hành động của người chơi, và có trần mỗi giai đoạn.
- Bot phản xạ 0,25 giây nên thua gần hết. Bot né gần hoàn hảo vẫn phải thắng được vài lần mỗi boss.

## 6. Mười boss [Đề xuất]

Mỗi con có một **luật riêng** để người chơi nhớ, ba giai đoạn, và một khe hở. "Có sẵn" là chiêu trong `Skill`.

### 1. Lãnh chúa tro tàn (ý tưởng: vua xương, tế sư)
- **Luật:** đất cháy. Mỗi vết nổ để lại lửa 5 giây, sân hẹp dần.
- **GĐ1:** Fissure có sẵn, nhảy đập ra vòng 20 đạn, hai lượt đạn quạt.
- **GĐ2:** ba thiên thạch đón đầu, lặp hai lần. Gọi bốn lính tro làm nhiễu ngắm tự động.
- **GĐ3:** mọi đòn lặp lại sau 0,5 giây từ chỗ khác. Mũi lao lửa lớn nổ khi chạm vòng chắn.
- **Nhử:** giơ kiếm có thể là nhảy đập hoặc mũi lao. Kiếm đỏ là nhảy, kiếm trắng là lao.
- **Khe hở:** 1,5 giây kiếm kẹt trong đất sau cú nhảy thứ ba.

### 2. Nữ vương vực sâu (thủ lĩnh quái độc)
- **Luật:** đứng trong vũng độc của mình thì bất tử. Người chơi phải dụ ra ngoài.
- **GĐ1:** ba vũng độc, bốn xúc tu bắn vòng đạn. Xúc tu chết để lại vũng nhỏ.
- **GĐ2:** Homing có sẵn đi kèm tia lớn quay nhanh dần.
- **GĐ3:** sáu xúc tu, kéo người chơi rồi thả Ring có sẵn.
- **Nhử:** lặn xuống rồi trồi ở một trong ba vũng, chỉ một vũng có bong bóng.
- **Khe hở:** ra khỏi độc để bắn tia, lưng không được che.

### 3. Tử thần nhật thực (vua bóng ma, kỵ sĩ không đầu)
- **Luật:** không ở yên một chỗ. Tàng hình rồi hiện sau lưng hoặc trước hướng chạy.
- **GĐ1:** Cross có sẵn, chém lưỡi hái cong, ba nhịp rung ra 19 đạn.
- **GĐ2:** hai ảnh giả ra đòn cùng lúc, chỉ bản thật có bóng dưới đất.
- **GĐ3:** tách thành thân và lưỡi hái tự bay, hai chuỗi đòn riêng, chung máu.
- **Nhử:** hiện hình rồi khựng 0,2 hoặc 0,7 giây mới chém.
- **Khe hở:** lúc hú hút người chơi nó đứng yên, đánh từ sau lưng.

### 4. Bọ cạp hoàng kim (sâu núi lửa, cua vàng)
- **Luật:** thế thủ. Càng khép và vỏ sáng vàng thì mỗi phát trúng hồi máu cho nó. Ngừng bắn 1,5 giây là phá thế. Lính tự bắn không tính, có trần hồi.
- **GĐ1:** chui đất để vệt cát, trồi lên gây nổ vùng. Đuôi bắn độc ba phát, phát cuối trễ.
- **GĐ2:** cột pha lê mọc 6, 10 rồi 14, để đúng một lối ra.
- **GĐ3:** hai vệt cát, một giả. Hố cát lún hút về giữa.
- **Nhử:** khép càng có thể là thủ thế hoặc Pincer có sẵn.
- **Khe hở:** trồi hụt thì kẹt càng 1,5 giây.

### 5. Rồng băng vĩnh cửu (anh em rồng, sâu băng)
- **Luật:** khối băng. Đòn nào cũng để lại băng. Nó ăn băng để hồi máu, hoặc gầm cho nổ hết. Người chơi phải đập băng.
- **GĐ1:** Spiral có sẵn, bổ nhào để lại vệt băng.
- **GĐ2:** bay khỏi màn, bóng lướt theo người chơi rồi đáp. Tia băng quét, nấp sau khối băng được.
- **GĐ3:** bóng rồng thứ hai bổ ngược chiều. Gầm nổ dây chuyền lan từng khối.
- **Nhử:** há miệng có thể là tia hoặc gầm nổ băng.
- **Khe hở:** đang ăn băng, khối đó bị đập vỡ thì nó choáng 2 giây.

### 6. Mặt trời đen (cự nhân máy, sinh vật máy)
- **Luật:** năm vệ tinh. Chúng tự di chuyển, đánh theo đội hình.
- **GĐ1:** vệ tinh bắn tia lần lượt, xếp vòng rồi xoay ba lượt.
- **GĐ2:** vệ tinh tụ lại bắn quạt, thân bắn cầu vỡ hai tầng. Doom có sẵn, nhưng vùng an toàn di chuyển.
- **GĐ3:** đứng im 1 giây, đỏ rực, rồi bão đạn dày dần có khe xoay. Màn tối, chỉ thấy quanh người chơi và vệ tinh.
- **Nhử:** vệ tinh cùng nhấp nháy nhưng bắn lần lượt hoặc cùng lúc, tùy màu viền.
- **Khe hở:** giữa hai lượt xoay. Phá một vệ tinh thì khe rộng thêm, 12 giây sau nó mọc lại.

### 7. Cây gai cắm rễ (mới, hoa ăn thịt, người cây)
- **Luật:** đứng yên giữa sân, rễ chiếm dần đất. Mỗi giai đoạn vòng chắn hẹp lại.
- **GĐ1:** vòng 18 bong bóng lơ lửng 4 giây, bốn dải xoáy đổi chiều bất ngờ, gai đất chạy theo người chơi.
- **GĐ2:** nụ nở lộ lõi. Hút về giữa trong lúc bong bóng còn lơ lửng. Bốn nụ con ở góc bắn chéo.
- **GĐ3:** nhổ rễ lao ba lần rồi cắm chỗ khác. Đây là cú bất ngờ lớn nhất.
- **Nhử:** rễ rung có thể là gai tại chỗ hoặc gai ở nơi người chơi sắp tới.
- **Khe hở:** lõi mở 2 giây sau mỗi lần hút, nhận gấp đôi sát thương.

### 8. Hiệp sĩ giáp khổng lồ (mới, Đại Hiệp sĩ hai bản)
- **Luật:** phản đòn. Khiên giơ thì sát thương phía trước bị chặn và trả lại bằng vòng 18 đạn. Phải đánh vòng ra sau.
- **GĐ1:** vung hai lượt 9 đạn, lướt đâm với 13 đạn mũi tên. Khiên chen ngẫu nhiên sau mỗi cú.
- **GĐ2:** lướt liên hoàn 2 đến 4 cú, số cú không báo trước. Sáu cầu lớn vỡ 12 khi chạm vòng chắn.
- **GĐ3:** vứt khiên, cầm hai kiếm. Lấy đà còn 0,45 giây, đạn nảy một lần, vết chém trên đất nổ sau 1 giây.
- **Nhử:** giơ kiếm rồi giữ 0,4 đến 1,1 giây mới chém.
- **Khe hở:** cú lướt cuối cắm kiếm 1,6 giây, giáp lưng hở.

### 9. Golem đá (mới, hai cự nhân)
- **Luật:** đốm sáng chạy giữa đầu, tay và ngực. Dừng ở đâu thì ra đòn ở đó. Giai đoạn sau đốm chạy nhanh và đổi hướng phút cuối.
- **GĐ1:** đập hai tay ra sóng kèm đá rơi. Dựng bốn cột đá, vừa làm chỗ nấp vừa chặn đường.
- **GĐ2:** hai tia mắt quét 60 độ, chỉ cột đá chặn được, nhưng tia làm cột nứt rồi nổ. Hai tháp bất tử bắn theo chiều ngược nhau.
- **GĐ3:** hai đốm sáng, hai đòn cùng lúc. Vòng rune nạp 3 giây rồi đảo phím 2 giây ai còn đứng trong.
- **Nhử:** đốm sáng dừng ở tay rồi nhảy lên đầu.
- **Khe hở:** đánh vào chỗ đốm sáng đang đứng thì gấp đôi sát thương, đủ ngưỡng thì gãy đòn.

### 10. Vượn tuyết (mới, vua vượn tuyết, vua người tuyết)
- **Luật:** nhảy liên tục, số lần không cố định. Mỗi lần đáp để lại băng trơn.
- **GĐ1:** nhảy đáp ra ba vệt nứt bám theo người chơi. Cầu tuyết lớn vỡ thành 12.
- **GĐ2:** đấm ngực gọi tuyết lở quét ngang sân, có một khe. Ném lính tuyết, lính lăn thành cầu.
- **GĐ3:** nhảy khỏi màn 2 đến 4 lần, bóng đón đầu hướng chạy. Bão tuyết đẩy người chơi trôi về một phía.
- **Nhử:** vung tay ném thật hoặc giữ cầu rồi đập xuống đất. Cầu lộ vệt xanh là đập.
- **Khe hở:** đáp trúng băng trơn của chính nó thì trượt ngã 1,8 giây.

## 7. Thứ tự nên làm [Đề xuất]

1. Bộ não (mục 5) và tốc độ đạn. Riêng hai thứ này đã đổi cảm giác của cả 6 boss cũ.
2. Vòng chắn sân boss, vì nhiều chiêu dựa vào nó.
3. Khối dùng chung: đạn vỡ, đạn nảy, vũng tồn tại, sóng chấn mở rộng, lực hút, bóng nhảy, thân phụ (xúc tu, vệ tinh, ảnh giả), thế thủ. Mười boss ghép từ tám khối này.
4. Bốn boss mới, rồi luật riêng của sáu boss cũ.

Vũng lửa, độc và băng trơn nên dùng chung hệ với bẫy địa hình mà luồng khác đang làm.

## 8. Nguồn

- N1: [NamuWiki, boss, bản tiếng Anh](https://en.namu.wiki/w/%EC%86%8C%EC%9A%B8%20%EB%82%98%EC%9D%B4%ED%8A%B8/%EB%B3%B4%EC%8A%A4)
- N2: [NamuWiki, boss, bản r848](https://namu.wiki/w/%EC%86%8C%EC%9A%B8%20%EB%82%98%EC%9D%B4%ED%8A%B8/%EB%B3%B4%EC%8A%A4?uuid=7439aefe-ea26-4696-8284-dd4182aba468)
- N3: [NamuWiki, quái, bản r627, có cả boss ải 3](https://namu.wiki/w/%EC%86%8C%EC%9A%B8%20%EB%82%98%EC%9D%B4%ED%8A%B8/%EB%AA%AC%EC%8A%A4%ED%84%B0?uuid=044ce04d-027d-458a-a76b-f806e404ab4a)
- N4: [NamuWiki, quái, bản r892](https://namu.wiki/w/%EC%86%8C%EC%9A%B8%20%EB%82%98%EC%9D%B4%ED%8A%B8/%EB%AA%AC%EC%8A%A4%ED%84%B0?uuid=aea38d0d-275a-4f23-b3b9-2ed6c300555f)
- C4: [4399, tổng hợp boss](https://news.4399.com/lhqs/xinde/m/767233.html)
- G1: [Gameplay.tips, hoa ăn thịt](https://gameplay.tips/guides/soul-knight-how-to-beat-devils-snare-boss.html)
- G4, G7, G8: Gamersky, [vượn tuyết](https://www.gamersky.com/handbook/201808/1086957_4.shtml), [thủ lĩnh quái độc](https://www.gamersky.com/handbook/201808/1086981_7.shtml), [cự nhân máy](https://www.gamersky.com/handbook/201808/1086981_8.shtml)
- A1: [ali213, người cây](https://m.ali213.net/news/gl1910/378025.html)
- X1, X2: Xiaomi, [cự nhân đá](https://game.xiaomi.com/viewpoint/1323059483_1640251303208_13), [vua bóng ma](https://game.xiaomi.com/viewpoint/1323059483_1640257361372_13)
- W1: [wywyx, Đại Hiệp sĩ](https://www.wywyx.com/gonglue/202408/476979.html)
- D1: [3DM, sâu núi lửa](https://shouyou.3dmgame.com/gl/147215.html)
- T1, T2: TV Tropes, [độ khó](https://tvtropes.org/pmwiki/pmwiki.php/YMMV/SoulKnight), [nhân vật](https://tvtropes.org/pmwiki/pmwiki.php/Characters/SoulKnight)
- M1, M2, M3: [quái rừng](https://news.4399.com/lhqs/tougao/m/948340.html), [quái xương](https://www.9game.cn/lhqsdemo/5463937.html), [quái mạnh](https://www.bilibili.com/read/cv4932450/)
- W2: [Wiki Soul Knight, chế độ khó](https://soul-knight.fandom.com/wiki/Badass_Mode)

**Giới hạn:** phần lớn trang boss trên wiki Fandom chặn đọc tự động. Các trang trên được đọc qua bản tóm tắt tự động, một số bị cắt giữa chừng. Nguồn hiếm khi ghi thời gian chính xác. Chưa xem video trận đấu.
