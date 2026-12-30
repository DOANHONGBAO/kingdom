# Sổ tay boss của Kingdom

Cập nhật 30/12/2026. Mỗi ải ba vòng: vòng 1 quái thường và tinh anh, vòng 2 boss phụ (2 thanh máu), vòng 3 boss chính (5 thanh máu).

Chỉ mượn ý tưởng cơ chế của Soul Knight và Terraria. Tên và hình trong game là của Kingdom.

**Cách đọc**
- Phần 1 đến 4 là **đề xuất thiết kế**. Mọi con số là điểm bắt đầu, chưa thử trong game.
- **[Video]**: thấy trong video Trang gửi. Claude xem ảnh chụp cách nhau khoảng 1 đến 8 giây, một số đoạn xem kỹ hơn, không xem liền mạch và không nghe tiếng.
- **[Nguồn]**: đọc từ trang được dẫn ở cuối.
- **[Code]**: đọc từ `origin/main` 1934051.

## 1. Luật chung

### Thanh máu của boss
- Hết một thanh là sang giai đoạn mới. Boss chính đổi luật bốn lần, boss phụ một lần.
- Lúc đổi thanh boss miễn sát thương 1,5 giây, đạn cũ biến mất, rồi ra ngay chiêu mới để người chơi thấy nó.
- Sát thương dư không tràn sang thanh sau.
- Mỗi thanh **thêm một thứ mới**, không chỉ thêm đạn. Thanh cuối ghép hai thứ đã học.
- Nên nhắm khoảng 35 đến 45 giây mỗi thanh. Năm thanh mà quá lâu thì thành mệt, không thành khó.

### Máu, giáp và đẩy lùi của người chơi

| | Soul Knight, Terraria | Đề xuất cho Kingdom |
|---|---|---|
| Máu | Hiệp sĩ 6 máu, nâng tối đa 7 [K1]. Trong video thanh máu hiện khoảng 4 đến 14 tùy trận [Video] | Kỵ sĩ tối đa 10 như Trang muốn |
| Giáp | Hiệp sĩ 5, nâng lên 6 [K1]. Phải hết giáp mới mất máu. Không trúng đòn 4 giây thì hồi 1 điểm mỗi giây [K2] | Giáp 5, hồi giống vậy |
| Một đòn | Đạn boss thường 3 đến 5 ở các hướng dẫn [G1, W1, A1] | Quái 1, đạn boss 1, đòn lớn 2, đòn cuối có báo trước dài 3 |
| Đòn phá giáp | Kỵ sĩ có nội tại chặn sát thương dư khi vỡ giáp [K1] | Ai cũng được chặn phần dư, để không chết oan |
| Đẩy lùi | Terraria: văng ngay ra xa nguồn đòn, tốc độ cố định [T9]. Soul Knight: sóng chấn của người cây đẩy lùi [A1], chưa tìm được con số | Đạn 40 điểm ảnh, đòn lớn 90, trong 0,15 giây, ra xa nguồn đòn |

Đẩy lùi không được ném người chơi vào đòn thứ hai: giữ thời gian miễn đòn 0,65 giây sau khi trúng [Code], và không đẩy xuyên vòng chắn.

### Bộ não chung

1. **Túi chiêu có trọng số.** Rút ngẫu nhiên không trùng hai lần liền. Trọng số theo khoảng cách: người chơi xa thì ưu tiên lao và đạn, gần thì sóng chấn. Dùng bộ sinh số riêng để kiểm thử lặp lại được.
2. **Chuỗi 2 đến 4 chiêu.** Khoảng nghỉ trong chuỗi ngẫu nhiên 0,25 đến 0,7 giây. Hết chuỗi mới có khe đánh trả 1,2 đến 1,8 giây.
3. **Nhánh giữa chuỗi.** Sau một chiêu, 35% đổi sang đòn khác dựa trên việc người chơi vừa lướt, đang chạy vòng hay đứng gần.
4. **Đòn nhử.** Cùng thế lấy đà, hai kết quả. Khác nhau ở một dấu thật xuất hiện 0,35 giây trước đòn, ví dụ mắt lóe hoặc tiếng riêng.
5. **Phạt lối chạy vòng.** Người chơi chạy cùng chiều quá 2 giây thì đòn kế đón đầu hoặc chặn phía trước.
6. **Đón đầu có lúc dừng.** Nếu mọi đòn đều đón đầu thì người chơi chỉ cần đổi hướng. Trộn khoảng nửa đón đầu, nửa nhắm chỗ đang đứng.
7. **Sân kín.** Bản đồ mở 6400 x 3840 và không có tường gần boss. Khi boss xuất hiện, dựng vòng chắn bán kính khoảng 620. Có vòng chắn thì đạn vỡ, đạn nảy và đòn hút mới có tác dụng, và boss đứng yên mới đáng sợ.

**Giới hạn để vẫn thắng được**
- Mọi đòn mạnh báo trước ít nhất 0,45 giây, kể cả giai đoạn cuối.
- Luôn có ít nhất một lối thoát rộng hơn 2,5 lần thân người chơi. Không chồng hai đòn khóa cùng một lối.
- Mỗi lần chỉ một hiệu ứng mất kiểm soát (đóng băng, đảo phím, hút). Sau đó miễn nhiễm 2 giây.
- Hồi máu của boss phải chặn được bằng hành động của người chơi, và có trần mỗi giai đoạn.
- Bot phản xạ 0,25 giây nên thua gần hết. Bot né gần hoàn hảo vẫn phải thắng được vài lần mỗi boss.

## 2. Sáu boss chính (5 thanh máu)

### Ải 1. Lãnh chúa tro tàn
**Luật riêng:** đất cháy. Vết nổ để lại lửa 5 giây nên sân hẹp dần.

| Thanh | Thứ mới | Chi tiết |
|---|---|---|
| 1 | Kiếm và nhảy | Vết nứt thẳng, hai lượt đạn quạt, nhảy đập ra vòng 20 đạn |
| 2 | Thiên thạch | Ba quả đón đầu, lặp hai lần, để lại lửa |
| 3 | Ô bàn cờ | Nửa số ô sân sáng cam 1 giây rồi phun lửa, sau đó đảo ô |
| 4 | Lính tro | Bốn lính mang lửa. Lính chết sẽ nổ, nhưng nổ gần boss thì làm nó choáng |
| 5 | Lặp vọng | Mỗi đòn lặp lại sau 0,5 giây từ bóng lửa của nó ở chỗ khác |

- **Dấu báo:** kiếm đỏ là nhảy, kiếm trắng là lao.
- **Đòn nhử:** giơ kiếm rồi giữ 0,4 đến 1 giây.
- **Khe hở:** kiếm kẹt trong đất 1,5 giây sau cú nhảy thứ ba.
- **Lấy ý từ:** vua xương, tế sư yêu tinh, golem tổ tiên (ô bàn cờ).

### Ải 2. Nữ vương vực sâu
**Luật riêng:** đứng trong vũng độc của mình thì bất tử. Phải dụ ra ngoài.

| Thanh | Thứ mới | Chi tiết |
|---|---|---|
| 1 | Vũng và xúc tu | Ba vũng độc, bốn xúc tu bắn vòng đạn, chết để lại vũng nhỏ |
| 2 | Tia lớn | Nạp 1,2 giây, quét 120 độ, bắt đầu lệch 60 độ rồi quét về phía người chơi |
| 3 | Vòng vào vòng ra | Vùng sát thân nổ trước, 0,8 giây sau vùng ngoài nổ. Phải lùi ra rồi chạy vào |
| 4 | Con đỉa | Đỉa bò từ người chơi về phía boss. Con nào tới nơi thì hồi máu cho nó, bắn chết là chặn được |
| 5 | Chìm trong tối | Sân tối, chỉ mắt nó sáng. Nó lặn rồi trồi ở một trong ba vũng |

- **Dấu báo:** mắt sáng dần trước tia. Vũng sủi bọt là chỗ thật.
- **Đòn nhử:** lặn, ba vũng cùng gợn sóng, một vũng có bọt.
- **Khe hở:** lúc bắn tia nó phải ra khỏi độc, lưng không được che.
- **Lấy ý từ:** thủ lĩnh quái độc, chúa tể mặt trăng, vũ khí tối thượng (vòng vào vòng ra).

### Ải 3. Tử thần nhật thực
**Luật riêng:** không ở yên một chỗ, luôn hiện ra ở nơi khó chịu.

| Thanh | Thứ mới | Chi tiết |
|---|---|---|
| 1 | Dịch chuyển | Hiện sau lưng hoặc trước hướng chạy rồi chém cong |
| 2 | Sóng chồng | Ba vòng đạn chữ thập cách nhau 0,7 giây, khe của vòng sau lệch vòng trước |
| 3 | Nghi lễ ảnh giả | Ba bản sao đứng quanh vòng phép. Đánh trúng bản thật thì phá phép, đánh nhầm thì ra hồn ma lớn |
| 4 | Lưỡi hái tự bay | Thân và lưỡi hái đánh hai chuỗi riêng, chung thanh máu |
| 5 | Vô hình | Chỉ thấy mắt. Lao 1, rồi 2, rồi 3 cú, giữa các nhóm thì dịch sang phía đối diện |

- **Dấu báo:** bản thật có bóng dưới đất và không phát sáng.
- **Đòn nhử:** hiện hình rồi khựng 0,2 hoặc 0,7 giây mới chém.
- **Khe hở:** hú hút người chơi thì nó đứng yên, đánh từ sau lưng.
- **Lấy ý từ:** vua bóng ma, kỵ sĩ không đầu, giáo chủ cuồng tín, công tước cá heo (chuỗi 1, 2, 3).

### Ải 4. Bọ cạp hoàng kim
**Luật riêng:** thế thủ. Vỏ sáng vàng thì mỗi phát trúng hồi máu cho nó. Ngừng bắn 1,5 giây là phá thế. Đòn của lính không tính, và có trần hồi máu.

| Thanh | Thứ mới | Chi tiết |
|---|---|---|
| 1 | Chui đất | Vệt cát lộ đường đi, trồi lên gây nổ. Đuôi bắn ba phát, phát cuối trễ |
| 2 | Cột pha lê | Mọc 6, 10 rồi 14 cột, luôn chừa đúng một lối |
| 3 | Lớp giáp | Có thanh giáp riêng. Còn giáp thì sát thương giảm mạnh, vỡ giáp thì choáng 2 giây |
| 4 | Cát lún | Hố hút về giữa trong lúc hai vệt cát chạy, một vệt giả |
| 5 | Đuôi đứt | Đuôi rời ra thành con thứ hai, chích theo nhịp lệch với thân |

- **Dấu báo:** khép càng kèm tiếng kim loại là thủ thế, khép càng im lặng là kẹp.
- **Khe hở:** trồi hụt thì kẹt càng 1,5 giây.
- **Lấy ý từ:** sâu núi lửa, cua vàng, tướng bọ hung canh mộ (thanh giáp).

### Ải 5. Rồng băng vĩnh cửu
**Luật riêng:** đòn nào cũng để lại khối băng. Nó ăn băng để hồi máu, hoặc gầm cho nổ hết. Người chơi phải đập băng.

| Thanh | Thứ mới | Chi tiết |
|---|---|---|
| 1 | Đạn xoáy và bổ nhào | Vệt băng ở nơi nó bay qua |
| 2 | Bay ngang sân | Hàng mũi tên hiện 2 giây trên đường bay, cả thân dài lướt qua |
| 3 | Tia băng quét | Nấp sau khối băng được, nhưng khối đó nứt và vỡ |
| 4 | Gió bão | Gió đẩy người chơi trôi một phía, đổi chiều sau mỗi 4 giây |
| 5 | Bóng rồng thứ hai | Bay ngược chiều với rồng thật. Gầm làm băng nổ dây chuyền |

- **Dấu báo:** họng xanh là tia, họng trắng là gầm.
- **Đòn nhử:** hàng mũi tên hiện hai đường, một đường tắt ở 0,5 giây cuối.
- **Khe hở:** đập vỡ khối băng nó đang ăn thì nó choáng 2 giây.
- **Lấy ý từ:** golem rồng sương (hàng mũi tên), sâu băng, anh em rồng.

### Ải 6. Mặt trời đen
**Luật riêng:** năm vệ tinh tự đánh theo đội hình. Phá một cái thì có khe, 12 giây sau nó mọc lại.

| Thanh | Thứ mới | Chi tiết |
|---|---|---|
| 1 | Vệ tinh | Bắn tia lần lượt, rồi xếp vòng xoay ba lượt |
| 2 | Lưới tia | Vệ tinh nối nhau thành lưới, đứng yên 2 giây rồi cả lưới xoay chậm. Phải đi cùng ô trống |
| 3 | Thương ánh sáng | 16 vệt sáng nhắm từ sau lưng theo hướng chạy. Đổi hướng là né được |
| 4 | Nhật thực | Vùng an toàn hiện ra và di chuyển, ngoài vùng là trúng đòn 3 máu |
| 5 | Lõi lộ ra | Dừng 1 giây, đỏ rực, bão đạn có khe xoay. Sân thu nhỏ hai lần |

- **Dấu báo:** viền vệ tinh vàng là bắn lần lượt, viền trắng là bắn cùng lúc.
- **Đòn nhử:** lưới xoay nửa vòng thì đổi chiều, trước đó nháy một lần.
- **Khe hở:** giữa hai lượt xoay, và 2 giây sau nhật thực lõi nhận gấp đôi sát thương.
- **Lấy ý từ:** cự nhân máy, hiệp sĩ tím (lưới tia xoay), nữ hoàng ánh sáng, chúa tể mặt trăng.

## 3. Sáu boss phụ (2 thanh máu)

Boss phụ dạy trước một ý mà boss chính cùng ải hoặc ải sau dùng khó hơn. Ải 2 đến 5 dùng bốn con mới. Thứ tự xếp ải là đề xuất, luồng làm boss có thể đổi. Ải 1 và 6 đề xuất dùng hình đã có trong game.

### Ải 1. Ếch chúa đầm lầy (đề xuất, hình `frog`)
- **Thanh 1:** nhảy ba lần, lần thứ ba cao hơn, bóng đón đầu. Lưỡi quét thẳng, trúng thì bị kéo lại gần.
- **Thanh 2:** mỗi lần đáp đẻ hai ếch con. Người chơi chạy quá xa thì nó biến mất rồi rơi xuống đầu.
- **Nhử:** phồng má có thể là lưỡi hoặc bong bóng độc. Má đỏ là lưỡi.
- **Khe hở:** lưỡi trượt dính vào đất 1,5 giây.
- **Lấy ý từ:** vua chất nhầy (dịch tới người chơi), slime khổng lồ. Cú nhảy chuẩn bị cho Lãnh chúa tro tàn.

### Ải 2. Cây gai cắm rễ
- **Thanh 1:** đứng yên. Vòng 18 bong bóng lơ lửng 4 giây, bốn dải xoáy đổi chiều, gai đất chạy theo người chơi, thỉnh thoảng hút vào giữa.
- **Thanh 2:** cánh rụng, lộ miệng, **nhổ rễ đuổi theo**. Tám xúc tu quanh thân, bào tử trôi chậm. Càng ít máu bào tử càng dày.
- **Nhử:** rễ rung có thể là gai tại chỗ hoặc gai ở nơi sắp chạy tới.
- **Khe hở:** lõi mở 2 giây sau mỗi lần hút, nhận gấp đôi sát thương.
- **Lấy ý từ:** hoa ăn thịt, Plantera.

### Ải 3. Hiệp sĩ giáp khổng lồ
- **Thanh 1:** hai lượt vung 9 đạn, lướt đâm với đạn hình mũi tên, khiên chen ngẫu nhiên và trả lại bằng vòng 18 đạn. Phải đánh từ sau.
- **Thanh 2:** vứt khiên, cầm hai kiếm. Lướt 2 đến 4 cú, số cú không báo trước. Cầu lớn vỡ 12 khi chạm vòng chắn. Vết chém trên đất nổ sau 1 giây.
- **Nhử:** giơ kiếm rồi giữ 0,4 đến 1,1 giây mới chém.
- **Khe hở:** cú lướt cuối cắm kiếm 1,6 giây, lưng hở.
- **Lấy ý từ:** Đại Hiệp sĩ và bản bóng tối.

### Ải 4. Golem đá
- **Thanh 1:** đốm sáng chạy giữa đầu và hai tay, dừng ở đâu ra đòn ở đó. Đập tay ra sóng. Mưa đá phủ sân theo hàng, chừa một rãnh trống phải tìm.
- **Thanh 2:** đầu tách khỏi thân, bay riêng và bắn hai tia mắt khép dần. Thân nhảy đè. Hai nguồn đòn cùng lúc.
- **Nhử:** đốm sáng dừng ở tay rồi nhảy lên đầu.
- **Khe hở:** đánh đúng chỗ đốm sáng thì gấp đôi, đủ ngưỡng thì gãy đòn.
- **Lấy ý từ:** cự nhân đá, golem tổ tiên, Golem của Terraria.

### Ải 5. Vượn tuyết
- **Thanh 1:** nhảy đáp ra ba vệt nứt băng bám theo. Cầu tuyết lớn vỡ thành 12. Đập đất ra gai băng chạy thẳng, đợt sau dài hơn đợt trước.
- **Thanh 2:** nhảy khỏi màn 2 đến 4 lần, bóng đón đầu. Tuyết lở quét ngang, chừa một khe. Đứng quá xa thì nó phủ băng và miễn sát thương.
- **Nhử:** vung tay ném thật hoặc giữ cầu rồi đập xuống. Cầu lộ vệt xanh là đập.
- **Khe hở:** đáp trúng băng trơn của chính nó thì trượt ngã 1,8 giây.
- **Lấy ý từ:** vua vượn tuyết, Deerclops.

### Ải 6. Song thiên cẩu (đề xuất, hình `redtengu` và `bluetengu`)
- **Thanh 1:** hai con chung thanh máu. Con đỏ lao nhiều cú ngắn, con lam giữ xa và bắn lông vũ đón đầu.
- **Thanh 2:** đổi vai. Con lam bắn loạt nhanh theo hàng ngang, con đỏ phun lửa đuổi theo. Cứ 10 giây chúng lao cắt chéo cùng lúc.
- **Nhử:** cả hai cùng giương cánh, chỉ con có mắt sáng sẽ lao.
- **Khe hở:** dụ hai con lao đâm vào nhau thì cả hai choáng 2 giây.
- **Lấy ý từ:** cặp mắt song sinh, anh em rồng. Chuẩn bị cho vệ tinh của Mặt trời đen.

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

## 5. Từng boss Soul Knight

### Thấy trong video [Video]
Video của kênh Etonymous, bản 6.7.0, chế độ khó, 49 boss. Người chơi dùng vũ khí rất mạnh nên một số boss chết trước khi ra hết chiêu.

| Lúc | Boss | Thấy gì |
|---|---|---|
| 0:00 | Hoa ăn thịt | Vòng bong bóng rộng dần. Dưới nửa máu mọc bốn gai dài chéo sân, gai bắn thêm hai hàng bong bóng |
| 0:42 | Tế sư yêu tinh | Đạn viên dài rơi kín sân, thiên thạch để lại vòng lửa |
| 1:17 | Người cây | Đứng giữa mê cung thùng gỗ, rồi thành mũi tên đỏ lao liên tục khắp phòng |
| 2:01 | Thỏ Phục sinh | Thả trứng: băng, lửa, độc và bầy quái cùng lúc |
| 2:55 | Tế sư bị ám | Cầu quay quanh thân, cụm đạn đỏ, vết chém trăng khuyết |
| 3:38 | Cua pha lê | Vòng đạn khép tròn di chuyển nguyên khối, tinh thể trồi lên |
| 4:43 | Cua vàng | Cột pha lê vàng mọc thành hàng và thành vòng |
| 5:44 | Vua người tuyết | Vết nứt băng chữ X, vòng đạn, đạn viên dài |
| 6:22 | Vua vượn tuyết | Bóng tròn dưới đất trước khi đáp, vệt gai băng, vòng đạn chữ thập |
| 7:04 | Cự nhân đá | Vòng xanh phủ gần kín sân, mặt trên đầu đỏ lên rồi thiên thạch rơi |
| 7:45 | Mặt nạ vàng | Chạy nhanh, bắn súng, vùng tím phủ sân |
| 8:25 | Cự nhân đền thờ | Hai tia mắt khép dần vào giữa, mảnh đá đỏ bắn mọi hướng |
| 8:53 | Cự nhân máy bản yếu | Đạn viên dài, đổi hình đỏ khi còn nửa máu |
| 9:54 | Đại Hiệp sĩ | Cung đạn tam giác khép vòng, đạn hai cánh chữ V |
| 10:34 | Đại Hiệp sĩ bóng tối | Đạn quạt nhiều lớp phủ nửa phòng, đạn lớn tỏa tia |
| 11:21 | Đại pháp sư | Đạn xếp thành hình vuông, tam giác. Tia thẳng quét ngang phòng |
| 12:10 | Slime khổng lồ | Hình thoi và chữ U bằng đạn, vũng độc |
| 13:27 | Vua xương | Vòng tam giác, vòng đạn lớn, khung ngắm cam, mũi tên nổ |
| 14:48 | Sinh vật máy | Khung ngắm cam đóng lại rồi cột lửa, tia thẳng, cầu vỡ kín sân |
| 15:53 | Vua bóng ma | Hai vòng chữ thập cách nhau khoảng 0,7 giây, vòng bóng nối nhau, biến mất |
| 16:58 | Kỵ sĩ không đầu | Cung đạn, vũng độc, tia. Sau đó đầu lửa đánh riêng |
| 18:01 | Nữ hoàng máy | Tên lửa hình chữ V hai cánh. Nửa máu dựng bốn trụ điện nối thành khung quanh sân |
| 18:58 | Vua máy | Chém cong lớn, dãy mũi tên cam báo đường húc |
| 20:40 | Niên thú | Hàng đạn dài đan chéo cả phòng, nảy tường |
| 21:09 | Niên thú biến dị | Pháo và lửa, chết rất nhanh nên thấy ít |
| 21:30 | Tướng bọ hung | Có thanh giáp thứ hai dưới thanh máu, gọi quân, nhảy, bụi đạn |
| 23:13 | Chúa tể bóng tối | Một bóng dáng vàng hiện ở chỗ khác. Người chơi chạy vào đó trước khi màn hình trắng xóa |
| 24:42 | Sâu băng | Thân dài lướt trong phòng nửa nước, đạn xoáy nhiều nhánh |
| 26:21 | Anh em rồng | Tia đỏ và tia tím, đường lửa rộng, ô nền dung nham sáng lên |
| 27:19 | Sâu núi lửa | Đạn viên phủ kín phòng liên tục gần hết trận |
| 28:09 | Thần chó rừng | Bốn dải đạn uốn sóng, cột đá tỏa vùng tím, tia nối giữa các điểm |
| 29:37 | Thủ lĩnh quái độc | Vùng tím, xúc tu, cầu đỏ khổng lồ rồi tia rất dày |
| 30:32 | Đĩa bay | Vòng đạn quanh thân, đạn viên to, tên lửa |
| 31:30 | Cự nhân máy | Đường ngắm mảnh trước, tia sau. Đạn quạt đỏ, trốn được sau thanh chắn |
| 32:20 | Vua hải tặc | Đại bác ngoài sân bắn vào vòng đỏ, khiên quanh thân |
| 33:36 | Tàu chiến | Cả boss là con tàu, chạy đi rồi quay lại từ phía khác |
| 35:25 | Đôi chân tổ tiên | Hai chân nhảy đè luân phiên, vòng đạn, vùng tối |
| 36:09 | Golem tổ tiên | Mưa đá theo hàng lối phủ kín sân, chừa rãnh. Ô bàn cờ sáng cam rồi mọc gai. Hai tia khép dần |
| 37:52 | Golem rồng sương | Dãy mũi tên tím hiện khoảng 2 giây trước khi thân dài lướt qua đúng đường đó. Có súng đặt trên sân để bắn trả |
| 39:47 | Thuyền trưởng Morley | Lao, bom, thú cưỡi, tia dài |
| 41:28 | Lý Giác | Hai vết chém trăng khuyết lớn bay chồng nhau, đạn dày |
| 42:42 | Hoa Hùng | Lốc xoáy quanh thân kéo dài, đập nứt đất |
| 43:45 | Đổng Trác | Ngồi kiệu, sau đổi sang chiến xa. Bia đá gọi hồn, tia chéo |
| 45:57 | Vũ khí tối thượng | Vùng gần thân đỏ, khoảng 1 giây sau đảo lại: ngoài đỏ, trong an toàn |
| 47:41 | Tàu ngầm vực sâu | Vòng sóng đỏ lan khắp sân, thủy lôi, có thanh oxy. Nửa máu biến thành quái vật |
| 48:45 | Hiệp sĩ đỏ | Vòng đạn vàng, tia rất dày, vũng độc, lửa và băng cùng lúc |
| 49:58 | Hiệp sĩ tím | Chín nút sáng hiện ra, nối thành lưới tia, giữ khoảng 2 giây rồi cả lưới xoay |
| 51:22 | Hiệp sĩ lục | Độc phủ nửa sân, vùng tròn lớn nổ, vệt gai |
| 52:48 | Tàu mẹ | Boss lớn hơn màn hình, đánh từng bộ phận |

### Đọc từ hướng dẫn [Nguồn]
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
| Hai anh em rồng [V2, N3] | Bổ nhào để lại đá nổ và lửa. 8 đạn đuổi. Tia lớn. | Từng con nổi giận khi còn nửa máu hoặc khi con kia chết | Hai hướng cùng lúc |

**Vì sao khó đoán**

1. **Nửa máu thì nổi giận.** Mọi boss đánh dữ hơn ở 50% máu [Nguồn: N4]. Tùy con: giảm thời gian lấy đà, tăng tốc đạn, thêm đạn, dùng hai đòn cùng lúc, hoặc lặp đòn hai lần [N1, N2, C4].
2. **Đòn phụ chen ngẫu nhiên.** Đại Hiệp sĩ giơ khiên bắn đạn chữ thập, ngẫu nhiên sau cú vung hoặc đâm [N1].
3. **Dấu báo giống nhau.** Thế thủ của cua giống dấu báo của đòn khác [V1]. Động tác xoay gậy của Đại pháp sư có thể là tia quét hoặc đạn thường [N2].
4. **Đạn sống tiếp sau khi né.** Đạn lớn vỡ thành 12 khi chạm tường, đạn nảy, đạn để lại vệt bong bóng, đạn lơ lửng [N1, G1, C4].
5. **Sân đấu tự gây áp lực.** Tháp bắn tên bất tử, vũng độc, vùng đảo phím điều khiển [X1].
6. **Hai thân đánh chồng nhịp.** Kỵ sĩ không đầu và ngựa tách ra khi nổi giận. Hai anh em rồng đánh cùng lúc [N2, N3].
7. **Lúc không đánh được.** Chui đất, tàng hình, lao bất tử, thủ thế hồi máu theo số lần bị đánh [N1, N2, N3].
8. **Vẫn có khe để thắng.** Đòn lớn có động tác lấy đà riêng, và boss có lúc dừng lại [W1, G1].

## 6. Boss Terraria [Nguồn]

Terraria là game nhìn ngang, nên các đòn nhảy và đứng phía trên được đổi thành khoảng cách và hướng chạy.

| Boss | Cơ chế đáng học | Dùng cho |
|---|---|---|
| Vua chất nhầy [T1] | Người chơi ở ngoài tầm quá lâu thì nó dịch chuyển tới | Ếch chúa |
| Mắt quỷ [T1] | Thanh sau chỉ còn lao, càng ít máu càng lao dày | Tử thần |
| Não quỷ [T8] | Bất tử tới khi diệt hết lính quanh thân. Bản khó có ba ảnh giả, càng ít máu càng giống thật | Tử thần |
| Ong chúa [T10] | Ba kiểu đòn. Số cú lao tăng từ ba lên tối đa sáu | Hiệp sĩ |
| Deerclops [T7] | Đợt gai băng sau dài hơn đợt trước, có đóng băng ngắn. Xa quá thì miễn sát thương | Vượn tuyết |
| Cặp mắt song sinh [T11] | Một con lao 4 cú dài, con kia 10 cú ngắn. Dưới 40% máu thì đổi hình và đổi vai | Song thiên cẩu |
| Bộ xương máy [T12] | Bốn tay đánh bốn kiểu, nhịp khác nhau. Mỗi 10 giây xoay đầu 6,67 giây, mọi tay cùng dữ hơn | Mặt trời đen |
| Plantera [T5] | Nửa máu thì cánh rụng, thôi bắn hạt, thành con đuổi cắn với tám xúc tu. Nhịp đòn rút từ 1,35 xuống 0,28 giây theo máu | Cây gai |
| Golem [T6] | Đầu tách khỏi thân và bay riêng. Tay sáng cam trước khi phóng | Golem đá |
| Công tước cá heo [T4] | Năm cú lao rồi một đòn lớn, sau còn ba cú. Dưới 15% máu thì tàng hình, lao 1, 2, 3 cú rồi dịch sang phía đối diện | Tử thần |
| Nữ hoàng ánh sáng [T2] | Thương ánh sáng bay từ sau lưng theo hướng chạy. Tia xoay 6 cánh. Nửa máu thì nghỉ giữa đòn rút từ 0,75 còn 0,33 giây | Mặt trời đen |
| Giáo chủ cuồng tín [T3] | Nghi lễ ảnh giả: đánh nhầm thì gọi rồng, đánh đúng thì phá phép. Bản thật khác ở mắt và không phát sáng | Tử thần |
| Chúa tể mặt trăng [T13] | Tia nạp 3 giây, quét 120 độ trong 3 giây, bắt đầu lệch 60 độ. Đỉa mang máu về hồi, chặn được. Bộ phận chết vẫn quay lại đánh | Nữ vương, Mặt trời đen |

**Điều khác Soul Knight:**
- Nhiều boss Terraria có thứ tự đòn cố định. Khó đến từ tốc độ, khoảng nghỉ ngắn dần và đòn chồng nhau. Người chơi học được, nên thua mà vẫn muốn thử lại.
- Rời sân thì boss nổi giận. Kingdom đã dùng vòng chắn cho việc này.

**Kết hợp cho Kingdom:** thứ tự chiêu ngẫu nhiên như Soul Knight, nhưng mỗi thanh mở đầu bằng một chuỗi cố định để người chơi học chiêu mới.

## 7. Khối dùng chung cần làm

Các boss trên ghép từ những khối này:
1. Đạn vỡ và đạn nảy khi chạm vòng chắn.
2. Vũng tồn tại: lửa, độc, băng. Dùng chung hệ với bẫy địa hình.
3. Vùng nổ theo hình: ô bàn cờ, vòng trong rồi vòng ngoài, hàng chừa rãnh.
4. Dãy mũi tên báo đường lao.
5. Lưới tia nối các điểm, xoay cả khối.
6. Lực đẩy và hút: gió, hố, tiếng hú.
7. Thân phụ: vệ tinh, xúc tu, ảnh giả, đầu rời, con thứ hai.
8. Thế thủ, thanh giáp, và thứ mang máu về cho boss.

**Khác với bản trước:** boss chính từ ba giai đoạn thành năm thanh. Bốn boss mới thành boss phụ hai thanh. Thêm khối 3, 4 và 5, thêm hai boss phụ cho ải 1 và 6, và thêm luật máu nhỏ kèm giáp.

## 8. Nguồn

**Video:** [Soul Knight, All Bosses (Badass, No Death) 6.7.0, Etonymous](https://www.youtube.com/watch?v=iyFKue-lF9E)

**Soul Knight**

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
- V1, V2: TV Tropes, [độ khó](https://tvtropes.org/pmwiki/pmwiki.php/YMMV/SoulKnight), [nhân vật](https://tvtropes.org/pmwiki/pmwiki.php/Characters/SoulKnight)
- M1, M2, M3: [quái rừng](https://news.4399.com/lhqs/tougao/m/948340.html), [quái xương](https://www.9game.cn/lhqsdemo/5463937.html), [quái mạnh](https://www.bilibili.com/read/cv4932450/)
- W2: [Wiki Soul Knight, chế độ khó](https://soul-knight.fandom.com/wiki/Badass_Mode)

- K1: [NamuWiki, Hiệp sĩ](https://en.namu.wiki/w/%EA%B8%B0%EC%82%AC(%EC%86%8C%EC%9A%B8%20%EB%82%98%EC%9D%B4%ED%8A%B8))
- K2: [Wiki Soul Knight, cơ chế chung](https://soul-knight.fandom.com/wiki/Game_Mechanics)

**Terraria** (terraria.wiki.gg)
- T1: [tổng hợp boss](https://terraria.wiki.gg/wiki/Bosses), T2: [Nữ hoàng ánh sáng](https://terraria.wiki.gg/wiki/Empress_of_Light), T3: [Giáo chủ cuồng tín](https://terraria.wiki.gg/Lunatic_Cultist), T4: [Công tước cá heo](https://terraria.wiki.gg/wiki/Duke_Fishron)
- T5: [Plantera](https://terraria.wiki.gg/wiki/Plantera), T6: [Golem](https://terraria.wiki.gg/wiki/Golem), T7: [Deerclops](https://terraria.wiki.gg/wiki/Deerclops), T8: [Não quỷ](https://terraria.wiki.gg/wiki/Brain_of_Cthulhu)
- T9: [đẩy lùi](https://terraria.wiki.gg/wiki/Knockback), T10: [Ong chúa](https://terraria.wiki.gg/wiki/Queen_Bee), T11: [Cặp mắt song sinh](https://terraria.wiki.gg/wiki/The_Twins), T12: [Bộ xương máy](https://terraria.wiki.gg/wiki/Skeletron_Prime), T13: [Chúa tể mặt trăng](https://terraria.wiki.gg/wiki/Moon_Lord)

**Giới hạn:** nhiều trang wiki Soul Knight chặn đọc tự động. Các trang được đọc qua bản tóm tắt tự động, một số bị cắt giữa chừng. Thời gian lấy từ video là ước lượng theo ảnh chụp. Không tìm được thời gian miễn đòn hay độ đẩy lùi của Soul Knight.
