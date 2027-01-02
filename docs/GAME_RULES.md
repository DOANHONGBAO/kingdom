# Quy định nghiệp vụ Kingdom

Tệp này ghi cách game phải hoạt động, kể cả ở các tình huống dễ lỗi. Khi mã và tệp này khác nhau, một trong hai đang sai: sửa mã, hoặc sửa quy định rồi mới sửa mã. Mỗi quy định có mã số để nhắc tới trong test và commit.

Các ca rủi ro nằm trong [rules_test.cpp](../tests/rules_test.cpp), chạy cùng bộ kiểm tra chung bằng `ctest`.

Cột **Nguồn**: *Trang* là yêu cầu trực tiếp. *Đang có* là cách game đang chạy. *Đề xuất* là lựa chọn của Claude để lấp chỗ chưa ai quy định, Trang có thể đổi.

## 1. Trạng thái và thứ tự xử lý

| Mã | Quy định | Nguồn |
|---|---|---|
| T1 | Mỗi ải có ba phòng: phòng 1 sống sót 300 giây giữa quái thường và ba con tinh anh, phòng 2 hạ boss phụ, phòng 3 hạ boss chính. Mỗi phòng boss có 300 giây. Có sáu ải. | Trang, số ải và thời gian là đề xuất |
| T2 | Mỗi thao tác chỉ được nhận ở đúng màn của nó. Thao tác sai màn hoặc sai ô bị từ chối và không thay đổi gì. | Đang có |
| T3 | Hero chết cùng lúc hạ boss hoặc hết giờ thì tính là thua. Đã chết thì mọi nguồn hồi máu, lên cấp, rương hay hố tím trong cùng khoảnh khắc đều không cứu được. Không có cách hồi sinh. | Đang có, phần sau là đề xuất |
| T4 | Boss chết đúng lúc hết giờ thì tính là thắng. | Đang có |
| T5 | Trận đấu dừng hẳn khi đang chọn thẻ, đứng ở hố tím, mở túi đồ hoặc tạm dừng. | Đang có |
| T6 | Sau khi chọn thẻ giữa trận, hero bất tử 1 giây. Rời hố tím thì 2 giây. | Đang có |
| T7 | Quái đã chết không đánh, không bắn và không được tính là quái trúng đòn. | Đề xuất |

## 2. Lên cấp và xúc xắc

| Mã | Quy định | Nguồn |
|---|---|---|
| X1 | Cứ 5 cấp hero được tung ba xúc xắc một lần, rồi chọn một trong ba loại khác nhau rút từ chín loại lính. Nếu đang có lính dưới bạch kim, ít nhất một ô là loại có thể ghép tiếp. Thưởng vượt phòng cũng dùng cách này. Xúc xắc không ra phép và không ra thẻ cho hero. Hero giữ bộ kỹ năng mặc định và chỉ mạnh lên theo cấp, tiến hóa, cây kỹ năng, cổ vật và phước lành. Một chiến dịch có tối đa 24 lượt. | Trang, số 5 là đề xuất |
| X2 | Ba mặt giống nhau ra 3 sao (vàng). Ba số liền nhau, thứ tự nào cũng được, ra 2 sao (bạc). Còn lại ra 1 sao (đồng). Tỉ lệ lần lượt là 6/216, 24/216 và 186/216. Bạch kim chỉ có khi ghép. | Trang |
| X3 | Lên nhiều cấp cùng lúc thì được đủ mọi lượt tung đã kiếm, lần lượt từng lượt. Không lượt nào bị mất, kể cả khi lên cấp đúng lúc hết phòng hoặc hạ boss. | Đề xuất |
| X4 | Mỗi lượt chọn được tung lại một lần. | Đang có |
| X5 | Tối đa cấp 120 trong một chiến dịch. Chiến dịch mới bắt đầu lại từ cấp 1. Ở cấp tối đa không nhận thêm kinh nghiệm hay lượt tung. | Trang |
| X6 | Hero tiến hóa ở các cấp 30, 60, 90 và 120. Trận đấu dừng lại cho màn biến hình (nhấp chuột hoặc Enter để bỏ qua): hình mới, tên mới và chiêu mới. Sau đó hero hồi đầy máu, bất tử 2,6 giây và tung một vụ nổ quanh mình. | Trang muốn thấy rõ hơn, cách làm là đề xuất |
| X7 | Lên cấp chỉ tăng sát thương và máu: mỗi cấp cộng 0,6% sát thương, cứ 15 cấp cộng 1 máu tối đa, mỗi lần tiến hóa cộng thêm 15% sát thương. Tốc chạy, hồi lướt và tầm đánh không đổi theo cấp, chỉ đổi theo thẻ, cây kỹ năng, cổ vật và phước lành. Cứ hai lần tiến hóa thì tên của xạ thủ xuyên thêm một quái và thợ máy dựng thêm một ụ súng. | Trang, các con số là đề xuất |
| X8 | Mỗi lần tiến hóa mở một chiêu và giữ các chiêu trước. Lần 1: mọi đòn đánh kèm đòn phụ riêng của hero. Lần 2: vật hộ vệ bay quanh người. Lần 3: lướt gây nổ ở hai đầu, đòn phụ nhiều hơn. Lần 4: cứ 15 giây nhật thực đánh mọi quái trên màn hình. | Đề xuất |
| X9 | Bấm **E** trong trận để dùng một đá tiến hóa: hero hóa hình 10 giây, đánh nhanh hơn và có đòn mạnh hơn, rồi trở lại dạng tiến hóa. Viên đá mất ngay khi bấm. | Trang, phím là đề xuất |
| X10 | Các nguồn tăng tốc đánh cộng vào nhau, không nhân chồng: mười phước lành +10% là gấp đôi. Nhịp đánh gốc là 0,36 giây, nhân với hệ số riêng của từng hero. | Trang muốn đánh chậm lại, con số là đề xuất |

## 2a. Đá tiến hóa

| Mã | Quy định | Nguồn |
|---|---|---|
| B1 | Mỗi hero có đá tiến hóa riêng. Thắng boss chính của cả sáu ải trong một lượt thì được một viên cho hero đang chơi, trả ngay khi boss ải 6 chết. Các boss khác và pháo đài không cho đá. | Trang |
| B2 | Đá chưa dùng được giữ qua thua, thử lại và lượt chơi mới sau khi thắng cả sáu ải. Bỏ cuộc thì mất (S10). Có thể cộng dồn, tối đa chín viên mỗi hero. Bản lưu cũ: mỗi vật phẩm đã có thành một viên. | Trang, cộng dồn và bản lưu cũ là đề xuất |
| B3 | Đá đã dùng thì không lấy lại được, kể cả khi thua, thoát game hay vào lại phòng. Thoát giữa phòng 1 lúc đang hóa hình thì vào lại hóa hình tiếp phần còn lại. Đang hóa hình thì không dùng được viên nữa. Thử thách ngoài chiến dịch không dùng được đá. | Đề xuất |
| B4 | Đang hóa hình thì hero vẫn lên cấp và giữ mọi chiêu tiến hóa. | Đề xuất |

## 3. Lính, sao và thẻ

| Mã | Quy định | Nguồn |
|---|---|---|
| L1 | Ba lính cùng loại, cùng sao ghép thành một lính cao hơn một sao. Bốn bậc: đồng, bạc, vàng, bạch kim. Bạch kim không ghép tiếp. | Trang |
| L2 | Chỉ có thẻ lính. Phép không phải là thẻ, không có sao và không ghép. | Trang |
| L3 | Mỗi thẻ lính cho đúng một lính, kể cả khi nạp lại bộ thẻ cũ. | Trang |
| L4 | Chỉ có một hero và tối đa 10 lính ra trận. Lính nhiều sao ra trước. Lính dư vẫn được giữ để ghép. | Đề xuất, Trang đã được báo |
| L5 | Ghép sao không bao giờ làm đội yếu đi. | Đề xuất |
| L6 | Thẻ hero và thẻ phép trong bản lưu cũ được đổi khi mở: mỗi bản thẻ phép thành một lần dùng (Suối bất tử cũ thành Đóng băng), mỗi thẻ hero thành một lính cùng số sao, chia lần lượt Xạ thủ, Lính pháo, Vệ binh. | Đề xuất |
| L7 | Giữ được một thẻ lính, kèm số sao của nó. Thẻ này luôn trở lại khi tung lại hoặc nhận lượt thưởng sau, cho tới khi chọn hoặc bỏ giữ. Thẻ giữ trên 2 sao không ra ở thưởng hạ boss phụ mà chờ lần tung xúc xắc kế tiếp. | Trang (thưởng boss tối đa 2 sao), phần còn lại là đề xuất |
| L8 | Khiên binh Băng hướng về nguy hiểm gần nhất, chặn đạn từ phía trước, không chặn tia, sóng, nổ hay cận chiến. Bốn bậc chặn 3, 10, 32, 99 viên rồi nghỉ 3,85 đến 2,2 giây. Đẩy lùi quái phía trước, tinh anh chỉ bị đẩy nửa quãng, boss không bị đẩy. | Đề xuất |
| L8a | Khi có từ 5 quái trong tầm 280, khiên binh cắm khiên và hút tối đa 5 con gần nhất về phía mình trong 3/3,4/3,8/4,2 giây, tinh anh chỉ bị nửa thời gian. Quái bị hút quên tướng: không tấn công và chạm vào tướng không gây sát thương. Hết giờ thì khiên nện đẩy văng quái quanh mình, gây 2,5 lần sát thương, rồi nghỉ 8 đến 6,5 giây. Quái vừa thoát không bị hút lại trong 3 giây. Không hút boss chính, boss phụ và vật phụ của boss. | Trang, con số là đề xuất |
| L9 | Trống trận Hỏa không tự đánh. Trống mạnh nhất trong tầm tăng 20/26/32/38% sát thương đòn đánh cho tướng và lính, bán kính 150/178/206/234. Phép không hưởng. | Đề xuất |
| L10 | Pháo thủ súng cối Hỏa nhắm cụm đông ở khoảng 160–610, đạn bay 0,76 giây rồi nổ. Thương binh Lôi xuyên hàng, tầm tăng từ 151 đến 217. Man tộc Băng xoay rìu, hạ quái được cuồng nộ 1,8–3,9 giây. Người lùn Lôi nện búa choáng quái thường và tinh anh. Bán kính nổ và nện tăng từ 90 đến 132. | Đề xuất |

## 3a. Lính di chuyển

| Mã | Quy định | Nguồn |
|---|---|---|
| D1 | Lính không xoay quanh hero. Hero đi thì lính tự chạy theo, hero đứng thì lính về chỗ và đứng yên. | Trang |
| D2 | Xạ thủ và pháo chỉ bắn khi đang đứng. Hero nhích nhẹ, trong khoảng 80 đến 136 điểm ảnh tùy lính, thì họ vẫn đứng bắn. Hero chạy lâu thì họ chạy, dừng bắn, rồi chạy tiếp. | Trang, khoảng cách là đề xuất |
| D3 | Vệ binh rời chỗ để chém quái tới gần chỗ đứng của mình (190 điểm ảnh), rồi quay về. Vệ binh chỉ đánh gần, và chém tới được cả quái tinh anh lẫn boss thân lớn. | Trang, khoảng cách là đề xuất |
| D4 | Bấm chuột phải để chọn chỗ đứng của đội, xa hero nhiều nhất 260 điểm ảnh. Chỗ này đi theo hero. Bấm lên hero để đội đứng quanh hero như cũ. | Trang, khoảng cách và phím là đề xuất |
| D5 | Lính chạy luôn nhanh hơn hero. Nhận thẻ mới không kéo lính đang đứng về chỗ hero. | Đề xuất |

## 3b. Hệ

| Mã | Quy định | Nguồn |
|---|---|---|
| H1 | Mỗi anh hùng và mỗi loại lính thuộc một hệ, hệ thêm hiệu ứng khi đánh trúng. | Trang |
| H2 | Có ba hệ. Hỏa đốt cháy, Băng làm chậm, Lôi lan sét. Phép và cổ vật không có hệ của hero. | Đề xuất |
| H3 | Chiêu của hero theo hệ của hero. Gương song sinh cũng vậy. | Đề xuất |
| H4 | Đòn cùng hệ với anh hùng đang chọn có hiệu ứng mạnh hơn 50%. | Đề xuất |
| H5 | Lửa không cộng dồn, lửa mạnh hơn thắng. Lửa yếu không kéo dài lửa mạnh. Sát thương cháy không kích hoạt hệ. | Đề xuất |
| H6 | Mỗi đòn trúng chỉ lan sét một lần, và tia sét không lan tiếp hay kích hoạt hệ. | Đề xuất |
| H7 | Boss chỉ chịu 40% mức làm chậm. Không làm chậm chồng nhau. | Đề xuất |

## 3b2. Phép dùng một lần

| Mã | Quy định | Nguồn |
|---|---|---|
| V1 | Có bốn phép: Đóng băng, Thiên thạch, Bão điện, Động đất (phím 1 đến 4, hoặc bấm vào ô phép). Mỗi lần tung tốn một phép. Phải chờ phép trước xong mới tung được phép sau. | Trang, phím là đề xuất |
| V2 | Màn hình không có quái thì không tung được và không mất phép. | Đề xuất |
| V3 | Phép đánh mọi quái trong màn hình, không đánh quái ngoài màn hình. Sát thương tính theo sức mạnh của hero cộng một phần máu tối đa của quái. Boss chịu phần nhỏ hơn nhiều. Bốn phép được cân để hạ số quái và trừ máu boss gần ngang nhau. | Trang, các con số là đề xuất |
| V4 | Đóng băng giữ mọi quái đứng yên 4 giây, boss 1,5 giây, rồi băng vỡ gây sát thương. | Trang, các con số là đề xuất |
| V5 | Thiên thạch thả 10 viên xuống các điểm ngẫu nhiên trong màn hình, báo trước 0,8 giây, quái trúng đòn bị cháy. Bão điện đánh sét liên tục 4 giây. Động đất có ba cơn chấn động, làm choáng và chậm. | Trang, chi tiết là đề xuất |
| V6 | Thử lại khôi phục đúng số phép từng loại lúc vào phòng, kể cả phép đã dùng. Mất phép nhặt trong lần thua. Bỏ cuộc mất hết phép. | Trang |
| V7 | Hố tím: mất 50% máu hiện có để lấy một phép. Hố cho biết trước là phép nào. Hero còn đúng 1 máu thì không đổi được. Giữ tối đa 9 phép mỗi loại. | Trang, tính theo máu hiện có và số 9 là đề xuất |
| V8 | Hố tím: trả 15 vàng để hồi 50% máu tối đa. Máu đầy hoặc thiếu vàng thì không chọn được. Mỗi hố chỉ chọn một lần, hoặc rời đi mà không mất gì. | Trang, giá là đề xuất |
| V9 | Số phép được lưu cùng chiến dịch. Bản lưu cũ vẫn mở được, xem L6. | Đề xuất |

## 3c. Nét riêng của anh hùng

| Mã | Quy định | Nguồn |
|---|---|---|
| A1 | Sát thủ bóng đêm siêu mỏng nhưng sát thương lớn. Máu tính bằng 50% mức chung, kể cả phần máu tăng theo cấp. | Trang, con số là đề xuất |
| A2 | Chiến tướng búa sấm làm choáng. Quái choáng đứng yên, không gây sát thương, và có khoảng nghỉ trước lần choáng sau. | Trang, khoảng nghỉ là đề xuất |
| A3 | Bá tước tự mất máu nhưng dừng ở khoảng một phần ba máu tối đa. | Đề xuất |
| A4 | Ụ súng chỉ tồn tại trong phòng hiện tại. | Đề xuất |
| A5 | Không tướng nào bất tử mãi nhờ lướt nhanh. Hai lần lướt cách nhau ít nhất 0,5 giây. Màn khói che tối đa nửa thời gian hồi của nó. | Đề xuất |

## 3d. Vũ khí phụ

| Mã | Quy định | Nguồn |
|---|---|---|
| V1 | Trang bị một vũ khí phụ khi bắt đầu mới, đổi trong đại sảnh. Lưu v4 giữ lựa chọn. Dữ liệu cũ khởi đầu chưa trang bị. | Đề xuất |
| V2 | Chỉ bắt đầu hồi khi tìm được mục tiêu. Mỗi lần lướt thành công kích hoạt chiêu riêng, độc lập với hồi đòn tự động. Sát thương tính cho anh hùng. | Đề xuất |
| V3 | Đổi phòng hoặc thử lại xóa hiệu ứng và thời gian hồi, giữ vũ khí. | Đề xuất |

## 3e. Mở khóa anh hùng

| Mã | Quy định | Nguồn |
|---|---|---|
| M1 | Lúc đầu chỉ có Nữ xạ thủ, Kỵ sĩ bình minh và Pháp sư lửa. Các anh hùng khác bị khóa. | Trang, ba người nào là đề xuất |
| M2 | Mở khóa bằng xu ở màn chọn anh hùng: Thợ máy 4, Bá tước máu 5, Chiến tướng búa sấm 6, Sát thủ bóng đêm 8. Đã mở thì giữ mãi, kể cả khi bắt đầu chiến dịch mới. | Đề xuất |
| M3 | Xem được chỉ số và kỹ năng của anh hùng đang khóa, nhưng không chọn được. | Đề xuất |
| M4 | Bản lưu có từ trước khi có khóa giữ anh hùng đang chơi dở. Các anh hùng còn lại phải mở khóa. | Đề xuất |

## 3e. Quái, trùm và boss

| Mã | Quy định | Nguồn |
|---|---|---|
| Q1 | Mỗi ải có 9 đến 10 loại quái riêng. Vài loại chỉ xuất hiện sau 30% thời gian của phòng 1 và trong các phòng boss. Danh sách nằm ở mục `breeds` của `data/arena.json`. | Trang, số lượng là đề xuất |
| Q2 | Quái tách đôi sinh hai con nhỏ khi chết. Con nhỏ không tách tiếp và không rơi ngọc hay vàng. | Đề xuất |
| Q3 | Quái nổ để lại một vòng báo đòn 0,8 giây rồi mới nổ. Quái húc dừng 0,6 giây, vạch đường đỏ rồi mới lao. | Đề xuất |
| Q4 | Quái cầm cờ (mỗi ải một loại) không tự đánh, chỉ chạy giữ khoảng cách. Nó đứng lại 0,9 giây để gọi, vòng vàng báo tầm. Quái thường trong tầm nổi điên 5 giây: đỏ rực, nhanh hơn 30%, đánh đau gấp 1,5 lần và chỉ nhận 60% sát thương. Hạ kẻ cầm cờ thì cả bầy hết điên ngay. Không tác động lên tinh anh, hộ vệ pháo đài và boss. | Trang, con số là đề xuất |
| Q5 | Quái mang khiên (mỗi ải một loại) đứng chắn giữa tướng và kẻ cầm cờ hoặc quái bắn xa. Cung xanh nhạt là phía được che, số mảnh còn lại là độ bền. Khiên chặn mọi viên đạn từ phía trước, kể cả đạn xuyên. Đòn chém phá khiên mạnh gấp 3 lần đạn. Khiên xoay chậm nên có thể vòng ra sau. Khiên vỡ thì quái choáng 1,8 giây. Đang choáng thì không chặn được. | Trang, con số là đề xuất |
| Q6 | Kẻ cầm cờ và quái mang khiên chỉ ra ở phòng 1, đi thành cặp và thay chỗ quái thường nên tổng số quái không tăng. Ải 1 từ giây 75, ải 2 từ giây 40, mỗi lúc tối đa một cặp. Ải 3 đến 6 từ giây 25, tối đa hai cặp. Chỉ số ở `escorts` của `data/arena.json`. | Đề xuất |
| Q7 | Quái dịch chuyển biến mất 0,5 giây (bóng trên đất báo chỗ hiện), hiện sát người, vạch đường đỏ 0,45 giây rồi chém dọc đường đó. Chém xong nó khựng 0,5 giây. Tinh anh hệ lửa cũng vậy, đường chém dài hơn. | Trang, con số là đề xuất |
| Q8 | Ở phòng 1 ải 2, không gọi thêm quái bắn xa nếu số quái bắn xa còn sống sẽ vượt một nửa số quái cận chiến. Lượt đó ra quái cận chiến. Không tính tinh anh và kẻ cầm cờ. | Trang |
| Q9 | Nữ vương vực sâu có 200.000 máu, ba thanh, đòn nặng 3, đạn nhẹ 1. Sau 1–2 đòn thường cách nhau 0,35–0,55 giây là một chiêu. Lúc chờ và lúc ra chiêu, trừ vòi rồng, đinh ba, xoáy hút và ngập sân, cô ấy vẫn vòng quanh tướng. Hết chiêu, xóa đạn, đứng yên và không gây sát thương tiếp xúc trong 0,75 giây. | Nhịp đánh trả |
| Q9a | Chỉ đuổi khi cách trên 420 liên tục hơn 1,6 giây và đã qua ít nhất 5 giây từ lần đuổi trước. Lao 1 / 2 / 3 lượt, báo lượt đầu 0,95 giây ở thanh đầu hoặc 0,8 ở thanh sau, lượt kế 0,55. Mỗi bên 3 giọt, cuối chuỗi 12 giọt rồi hụt hơi 0,5 giây. Đón đầu 60% số lần ngắm. | Lao sóng |
| Q9b | Lươn 7 / 5 / 6 con mỗi đợt, 3 / 3 / 4 đợt. Tia 5 / 5 / 7 lần. Quật tỏa hai vòng 12 giọt. Từ thanh hai có 4 bong bóng, mỗi quả tự vỡ thành 8 giọt, phá sớm không có giọt. Thanh cuối thêm Trượt nước. Đòn thường báo ít nhất 0,6 giây, quật, trượt và chiêu ít nhất 0,8 giây, thanh đầu cộng 0,15. | Đòn thường |
| Q9c | Vòi rồng 5 / 5 / 6 dải, đảo chiều hai lần, không chen tia. Mưa có 4 / 4 / 6 vòng, 19 cột mỗi vòng. Đinh ba 1 / 2 / 2 lần, luôn ngắm chỗ tướng sẽ tới, cắm sau 0,6 giây (thanh đầu 0,75, lần hai 0,55), báo dây 0,35 giây rồi kéo thân tới với tốc độ 1.100 và tỏa 12 giọt. | Chiêu thanh đầu |
| Q9d | Thanh hai thêm ba xúc tu quật lần lượt, tường sóng và xoáy hút. Phá cả ba xúc tu kết thúc chiêu ngay. Hai tường cách nhau 1,3 giây, khe rộng 156. Xoáy gọi 8 lươn mỗi 0,6 giây. Ngập sân ở thanh cuối có 6 lươn mỗi nhịp, chìm một gò mỗi 1,7 giây, không lao giữa các gò, mắc cạn 1,1 giây. | Chiêu thanh sau |
| Q9e | Chỉ thanh cuối được ghép tường sóng hoặc đinh ba với lươn, tối đa một cặp trong bốn chiêu, báo thêm 0,3 giây. Đổi thanh xóa đạn cũ, phun 8 dải xoắn trong một giây rồi nghỉ 0,75 giây, không lao ngay. | Ghép chiêu và đổi thanh |
| Q10 | Tử thần nhật thực có 500.000 máu, 5 thanh, đòn nặng 3, nhẹ 1. Luôn vòng quanh tướng ở khoảng 310. Đánh 1–2 đòn cách nhau 0,3–0,5 giây rồi dùng một chiêu. Đón đầu 75%. Hết chiêu dọn đạn, đứng im, chạm không đau 0,75 giây (Án tử 1,1). Chỉ truy đuổi khi xa hơn 420 quá 1,6 giây và đã qua 5 giây từ lần trước. | Bộ chiêu |
| Q10a | Hai lưỡi ném quay về chỗ đứng, từ thanh 3 thêm lưỡi trễ 0,35 giây. Dịch chuyển chém ở mọi khoảng cách, ba bóng báo 0,8 giây, mắt đỏ sáng trước 0,45. Chém 1 / 1 / 2 / 2 / 3 nhát, báo chém và khói nối nhát 0,55 giây, cuối chuỗi tung 5 hồn rồi hụt hơi 0,5 giây. Thanh 2 mở hai quạt 5 hồn, từ thanh 3 có ba quạt. Lướt song hồn từ thanh 3 có hai lượt, thanh cuối ba lượt, báo 0,7 rồi 0,55, bóng lặp bắn 3 hồn mỗi bên. Thanh 4 mở hai vầng trăng. Thanh đầu cộng 0,15 giây báo đòn. Đổi thanh quét bán kính 260 sau 0,9 giây, hai lớp 8 hồn rồi nghỉ 0,75 giây. | Đòn và đổi thanh |
| Q10b | Hai lưỡi xoay trôi 55/giây, chừa lối 90. Ba bản sao thay nhau bắn 3 hồn cách nhau 0,8 giây, đánh bản thật để ngắt nghi lễ. Từ thanh 2, lưỡi tự bay mỗi 1,3 giây trong 8 giây, thân chỉ trôi. Thanh 3 mở Sân tối 7 giây, đòn cách nhau 0,75 giây, dịch chuyển chỉ chém một nhát. Thanh 4 mở Án tử tối đa một lần mỗi thanh, có 2,6 giây vào vòng sáng. Chỉ thanh cuối ghép Sân tối với lưỡi hái quay về, báo thêm 0,3 giây, cách hai lần ghép ít nhất ba chiêu đơn. | Chiêu |
| Q11 | Bọ cạp hoàng kim có 560.000 máu, 5 thanh, nặng 4, nhẹ 2. Vòng quanh tướng ở khoảng 230. Chạm thân không mất máu, trừ lúc Chạy cua. Sau ba đòn thường cách nhau 0,2 giây là một chiêu. Không bắn kim xen. Chờ kim nổ hết trước khi dùng chiêu, giữa hai đòn thường có thể còn vạch kim cuối. Nghỉ an toàn 0,75 giây sau chiêu và đổi thanh, riêng Đuôi rời 1,1 giây và vỡ giáp 1,8 giây. Thanh 1 có Kim cắm đất, Trồi cát, Càng khép và Lớp giáp. Thanh 2 thêm Chích ba nhịp và Rừng cột đá. Thanh 3 thêm Chạy cua và Cát lún. Thanh 4 thêm Cầu cát và Đuôi rời. Nhịp Chạy cua 1,2, thanh 5 là 1,3, chỉ ghép càng + cầu sau ít nhất ba chiêu đơn và báo thêm 0,3 giây. | Bộ chiêu |
| Q11a | Đón đầu 60%. Thanh đầu cộng 0,1 giây báo đòn. Kim cắm đất ra 2 loạt, từ thanh 3 là 3 loạt, cách nhau 0,6 giây. Ba kim nhẹ (năm nếu xa hơn 330) bay 480, cắm đều quanh mục tiêu ở bán kính 110–170. Vạch mờ 0,5 giây rồi đỏ rực 0,5 giây, nổ bốn tia nặng dài 190 rộng 36. Xa hơn 420 quá 1,6 giây và cách lần đuổi trước ít nhất 5 giây mới Trồi cát, lần lượt 1/1/2/2/2 lượt. Gò chạy 500 tối đa 1,6 giây, dừng 0,7 giây rồi trồi bán kính 105. Hết chuỗi nghỉ 0,5 giây. Trong tầm 280, ba chích dài 260 rộng 50, báo 0,5 / 0,4 / 0,5 giây. Chạy cua báo 0,55 giây, hai đoạn 360 cách nhau 0,3 giây. Ba cầu nhẹ báo ít nhất 0,8 giây, rơi cách nhau 0,25 giây, bán kính 75, làm chậm 30% trong 3 giây. Đổi thanh xóa đòn cũ, trồi ở tâm sau 1,5 giây và cắm tám kim cách tâm 300. | Hình học và đổi thanh |
| Q11b | Hai hàng càng báo từ 0,85 giây, chừa lối giữa. Còn giáp chỉ tiến tới và chích từng nhát. Bốn hàng cột cách nhau 150, mọc cách nhau 0,35 giây, khe rộng 110, lệch tối đa 160. Cột tồn tại 2,5 giây hoặc vỡ sau ba đòn. Cát lún hút về tâm 120 mỗi giây trong 3 giây, hai vệt từ mép sân rồi nổ tâm bán kính 130. Đuôi rời 10 giây, nhận đòn thay thân và chích hoặc bắn kim mỗi 1,5 giây. Thân chỉ vòng quanh tướng. | Chiêu |
| Q12 | Rồng băng vĩnh cửu ở phòng 3 ải 5 có 800.000 máu, 5 thanh. Đòn nặng trừ 4, mảnh băng trừ 2. Sau ba đòn cơ bản là một chiêu rồi nghỉ 0,75 giây, riêng Rồng thứ hai nghỉ 1,1 giây. Khi lượn hoặc nghỉ, chạm thân không đau. Khi đổi thanh, khối băng tan, 10 mảnh cách tâm 320 lao vào giữa, chừa cung 80°. | Nhịp |
| Q12a | Thanh đầu cộng 0,1 giây báo. Sáu mảnh bay ra trong 0,4 giây, treo 0,9 rồi lao khi rồng gầm. Từ thanh hai có hai loạt. Bổ nhào rộng 116, dài 600, báo 0,6 giây, từ thanh hai bổ hai cú, từ thanh bốn ba cú, cú sau báo 0,5 giây. Bổ xong nghỉ 0,5 giây. Quật đuôi khi cách dưới 280. Thanh hai thêm chín gai, thanh ba thêm cầu tuyết chịu bốn đòn. | Đòn |
| Q12b | Bay ngang báo 1 giây, từ thanh hai có dải thứ hai báo 0,85 giây. Hơi thở báo 0,7 giây, quét 130° trong 2 giây. Thanh hai thêm bốn khối băng, mỗi khối vỡ sau ba lần chắn hoặc hết máu. Khối còn lại báo nổ một giây. Thanh ba thêm gió sáu giây, thanh bốn thêm bóng dùng chung máu, thay phiên bổ trong mười giây. Chỉ thanh cuối sau ba chiêu đơn mới được ghép khối với hơi thở, báo thêm 0,3 giây. | Chiêu |
| Q13 | Vua slime pha lê ở ải 5 phòng 2 có 330.000 máu, hai thanh, sát thương gốc 3. Trườn để lại nhớt trơn, chạm thường không đau. Ba đòn cơ bản rồi một chiêu đơn. Hết chiêu nghỉ 0,75 giây, riêng Tách đôi nghỉ 1,1 giây. Đổi thanh báo 0,7 giây, vỡ trong bán kính 200 rồi nghỉ. |
| Q13a | Pha lê nảy bắn ba viên 380/giây, mỗi lần dội tách đôi, tối đa hai lần và ba giây, vua ra đòn tiếp khi pha lê còn bay. Trượt bi-a gồm ba lượt dài tối đa 800, tốc độ 1.900, bán kính 115, mỗi lượt dội một lần. Nhảy đè khi cách dưới 420: ba cú liền vào chỗ tướng đang chạy tới, bán kính 185. Trượt và nhảy báo 0,5 giây, lượt nối 0,4 giây. Thanh đầu cộng 0,1 giây báo. Thanh hai thêm Giọt tưng năm hàng chỉ gây đau khi rơi và Dây thun dài 380, bán kính 75, dừng 0,8 giây. |
| Q13b | Vòng gai khép từ 330 về 70 trong 1,5 giây, lối 48° hướng vào sân. Tách đôi chung máu trong 8 giây, hai nửa cách 400, chuyền pha lê mỗi 1,6 giây. Thanh hai thêm bốn Trụ gương, mỗi trụ chịu ba đòn. Trong 7 giây chỉ luân phiên Pha lê nảy và một lượt Trượt bi-a, hết giờ trụ tự vỡ vô hại. |
| Q14 | Mặt trời đen ở ải 6 phòng 3 có 1.250.000 máu, năm thanh, sát thương gốc 5. Ba vệ tinh quay cách thân 130, chuyển một nửa sát thương nhận được cho boss. Chạm khi trôi không đau. Ba đòn cơ bản rồi một chiêu, nghỉ 0,75 giây, riêng hai vòng nghỉ 1,1 giây. Khi mất thanh, xóa đòn cũ, tối 0,5 giây, miễn sát thương và báo 0,9 giây rồi nổ một lần bán kính 300. | Q14 |
| Q14a | Sáu cầu lửa quay 55°/giây từ 90 ra 560 trong 3,2 giây rồi thu hết trong 2,4 giây. Vệ tinh lao 1/1/2/2/3 lượt theo thanh, báo 0,55 giây, tốc độ 1.900/giây, cắm 0,8 giây, báo về 0,4 giây. Nửa rộng đi/về là 74/65 khi cách dưới 175, còn lại 120/120. Trong 260 có Nhịp thở 210 rồi 300, cách nhau 0,75 giây. Từ thanh ba có roi 480 quét 110° hai lượt. Từ thanh bốn có trượt cung 120° bán kính 430, tám tàn lửa cháy 2,5 giây. | Q14 |
| Q14b | Hai vòng 230 và 400 dao động 40 trong năm giây, mỗi vòng 16 cầu và hai cửa 48°. Chỉ thanh năm sau ba chiêu đơn mới ghép với vệ tinh lao mỗi 1,6 giây, thêm 0,3 giây báo. Thương sáng bay 900/giây, ba nhóm bốn mũi. Từ thanh hai, Nhật thực có vòng an toàn chạy 3,4 giây, báo rẽ trước 0,6 giây. Thanh ba thêm năm vụ nổ hình sao cách 0,35 giây rồi nổ tâm. Thanh bốn thêm hút một giây, lặng nửa giây, đẩy ba vòng 20 cầu cách 0,45 giây, cửa 60° lệch nhau 35°, lõi hở hai giây chịu sát thương gấp đôi. | Q14 |
| B1 | Boss phụ có hai thanh máu, boss chính có ba ở ải 1 và 2, năm ở ải 3–6. Ở ải 1 và 2, thanh đầu gộp mọi chiêu của ba thanh đầu trước đây. Mỗi thanh thêm chiêu mới. Khi mất một thanh, boss miễn sát thương 1,5 giây trừ khi có quy định riêng. Một đòn không thể bỏ qua cả thanh. | Trang, thời gian miễn sát thương là đề xuất |
| B2 | Phòng boss là một vòng tròn bán kính 620, không ra ngoài được. Vòng hẹp lại 90 ở thanh cuối của boss chính. | Đề xuất |
| B3 | Chiêu ra theo thứ tự ngẫu nhiên và có đòn nhử, nhưng mọi đòn mạnh đều báo trước: vòng đỏ, đường lao, vạch của tia quét, vòng sáng an toàn. `balance_test` cho một người chơi máy né đòn để chắc boss nào cũng thắng được với máu thường. | Đề xuất |
| B4 | Trùm phụ chỉ xuất hiện ở giữa đêm của vô tận và thử thách ngày. Hạ được thì rơi rương. Hết giờ mà chưa hạ thì vẫn qua đêm. | Đề xuất |
| B5 | Lượt chơi đã thắng từ thời game có ba ải vẫn tính là đã thắng. Lượt đang chơi dở đi tiếp sang ải 4 sau boss thứ ba. | Đề xuất |
| B6 | Qua mỗi ải, quái có thêm máu, tốc độ, số lượng và nhịp bắn. Sát thương tính theo thang máu nhỏ: quái thường 1, tinh anh 2, boss phụ 2–3, boss chính 2–7. | Trang, con số là đề xuất |
| B7 | Từ ải 2, chiến dịch khó hơn hẳn: boss phụ nhiều máu gấp 2,3 đến 5,4 lần, boss chính gấp 1,25 đến 2,7 lần, cả hai nghỉ giữa các chuỗi chiêu ngắn hơn. Quái thường và tinh anh dai hơn, ra đòn dày hơn. Tướng cận chiến bị nhiều quái đánh cùng lúc hơn, mỗi đòn ở phòng 1 đau hơn và sức đánh lên quái thường thấp hơn. Chỉ số ở `spawn.stages` và `pressure`, `pressers`, `crowd` của từng tướng trong `data/arena.json`. Không áp dụng cho thử thách. Mục tiêu cho ải 2 đến 6: máy né đòn tức thì, thẻ 3 sao, không dùng đá, thắng ngay lần đầu khoảng 60% với boss phụ và 30% với boss chính. | Trang đặt mục tiêu, các chỉ số là đề xuất |
| B8 | Boss có đòn tay tầm gần, mỗi boss một bộ đòn. Hero đứng gần thì khoảng một nửa số lần ra chiêu là đòn tay. Vùng trúng được tô đỏ trước khi chém. | Trang, tỉ lệ là đề xuất |
| B9 | Boss dịch chuyển hiện ra cạnh hero rồi chém ngay một nhát có báo trước 0,42 giây. | Trang, thời gian là đề xuất |
| B10 | Hai tia kẹp khép lại nhanh, hai lượt liền nhau, luôn chừa một khe để đứng. | Trang, tốc độ là đề xuất |
| B11 | Đại tướng hồng giáp, golem và mặt trời đen có lúc mặc giáp và thả bốn thùng thuốc súng. Đánh vỡ thùng thì nó cháy 0,6 giây rồi nổ, kéo theo thùng gần đó. Nổ cạnh boss thì vỡ giáp, mất 1,2% máu và boss choáng 2,2 giây. Nổ cạnh hero thì hero mất máu. Thùng để quá 12 giây tự cháy. | Trang, boss và con số là đề xuất |
| B12 | Boss chính hoặc boss phụ chết thì có 2,1 giây cảnh gục ngã rồi mới tới phần thưởng. Trận đã thắng và đã lưu từ lúc boss chết. Nhấp chuột hoặc Enter để bỏ qua. | Đề xuất |
| B13 | Các sóng xung kích liền nhau có khe hở gần nhau, lồng đạn luôn mở về phía giữa sân. | Đề xuất |

## 4. Phần thưởng

| Mã | Quy định | Nguồn |
|---|---|---|
| P1 | Vượt một phòng thì được chọn một lính sao Bạc, không tung xúc xắc và không tung lại. Thưởng thường của boss không bao giờ quá 2 sao. | Trang |
| P2 | Hạ boss chính được xu, một lượt nâng cây kỹ năng và một rương cổ vật. Hạ boss phụ cũng được một lượt nâng. Boss ải 6 cho thêm một đá tiến hóa. | Trang |
| P3 | Mỗi lần thắng boss phụ hoặc boss chính được nâng một nút của cây kỹ năng, không tốn xu. Lượt được trả một lần, ngay khi boss chết. Số lượt ở `tree.sub_boss_steps` và `tree.boss_steps`. Lượt chưa dùng được để dành. Xu chỉ để mở khóa anh hùng, và không mất khi thua, bỏ cuộc hay bắt đầu chiến dịch mới. Đổi `tree.pay_with` thành `coins` trong `data/arena.json` để mua bằng xu như trước. | Trang |
| P4 | Xu của boss trả đúng một lần cho mỗi lần hạ, ngay khi boss chết. Thoát ở màn cổ vật rồi vào lại không được trả lần nữa. | Đề xuất |
| P5 | Không cổ vật nào được nhận hai lần. Chọn cổ vật đã có thì đổi thành 2 xu. | Đề xuất |
| P6 | Không được âm xu, âm vàng, hay mua khi chưa đủ. Xu tối đa 99. Vàng trong tệp lưu được cắt về tối đa 99.999. | Đề xuất |

## 4b. Khám phá

| Mã | Quy định | Nguồn |
|---|---|---|
| K1 | Phòng 1 của mọi ải có đúng một pháo đài tùy chọn ở vị trí ngẫu nhiên. Hộ vệ ở ải 1 ít máu hơn và mỗi đòn chỉ trừ 1 điểm. Ở vô tận và thử thách ngày, mọi đêm đều có. Tới gần đánh thức ba hộ vệ. Rời xa khi chưa thắng thì pháo đài đặt lại. | Trang, chỉ số là đề xuất |
| K2 | Hạ hết hộ vệ rồi chạm rương giữa sân để nhận vàng, một phước lành và 5 cấp. Pháo đài không cho đá tiến hóa. Vô tận và thử thách ngày chỉ cho vàng và phước lành. Hộ vệ không rơi đồ riêng. | Trang |
| K3 | Phòng 1 của mỗi ải có hai rương gỗ từ giây 60 đến 255: một rương hồi 25% máu tối đa, một rương hút ngọc và vàng rời, thứ tự ngẫu nhiên. Ở vô tận và thử thách ngày, mỗi đêm có 60% cơ hội sinh một rương. Rương khám phá chưa mở không được tự thu khi hết giờ. | Trang, chi tiết là đề xuất |
| K4 | Phòng 1 của mỗi ải luôn mở đúng một hố tím ở vị trí ngẫu nhiên, trong 55 giây. Ở vô tận và thử thách ngày, hố có 75% cơ hội mở mỗi đêm. | Trang, thời gian là đề xuất |
| K5 | Ở ải 1 của chiến dịch, khi chơi tướng bắn xa (Nữ xạ thủ, Pháp sư lửa, Thợ máy), nhiều quái tấn công cùng lúc hơn và ra đòn dày hơn. Sức đánh cộng thêm lên quái thường của ba tướng này cũng thấp hơn các ải sau. Từ ải 2, Nữ xạ thủ và Pháp sư lửa đánh yếu hơn khoảng 12%, ở ải 1 giữ sức đánh cũ. Tướng cận chiến ở ải 1 không bị ảnh hưởng. | Trang muốn ải 1 khó hơn, cách làm và chỉ số là đề xuất |
| K6 | Thụ vương mục rữa liên tục cho rễ trồi lên dưới chân người đứng xa, kể cả lúc nó đang mệt. Ở thanh máu thứ hai, rễ nhanh hơn và để lại vũng độc. Đứng gần thì không bị rễ đuổi. | Trang muốn boss phụ khó hơn, cách làm là đề xuất |

## 4c. Giao ước Nhật thực

| Mã | Quy định | Nguồn |
|---|---|---|
| C1 | Sau khi hạ boss phụ của ải 1, 2 và 3, xem rõ bất lợi, quà và thời hạn rồi nhận bằng Y hoặc từ chối bằng Esc. Cả hai cách đều cho đủ phần thưởng vượt phòng. | Trang |
| C2 | Ải 1 cho một lính Vàng cùng hệ với hero, ải 2 cho một cổ vật chưa sở hữu hoặc một lính Vàng nếu đủ bộ, ải 3 cho một lính Vàng cùng hệ với hero. Lính của giao ước tối đa 3 sao. Mỗi giao ước chỉ nhận một lần trong chiến dịch. | Trang (mức tối đa), loại quà là đề xuất |
| C3 | Theo thứ tự ải, nhận thêm 20% sát thương từ địch, chạy chậm 12%, hồi lướt lâu hơn 30%. Lời nguyền đã nhận đi qua các phòng và ải, giữ nguyên khi thử lại và tải lại. | Trang, mức phạt đề xuất |
| C4 | Bắt đầu chiến dịch mới xóa lời nguyền cùng thẻ trong lượt cũ. Cổ vật theo luật S10. | Đề xuất |

## 4d. Nhiệm vụ và thành tựu

| Mã | Quy định | Nguồn |
|---|---|---|
| N1 | Chốt tiến độ khi thắng phòng, chỉ tính số tinh anh và hố tím tăng thêm từ đầu phòng. Thua, tải lại rương và thử lại không cộng trùng. | Đề xuất |
| N2 | Ở màn hình chính hoặc đại sảnh, Q mở bảng nhận thưởng. Hero được mở qua cùng `unlockHero` như mua bằng xu. Khi đạt mục tiêu thì giá bằng 0, có thể nhận tại bảng hoặc màn chọn hero, mỗi thưởng chỉ một lần. | Trang |
| N3 | Nếu đã có hero hoặc cổ vật, nhận 2 xu. Nếu không còn chỗ cho 2 xu thì giữ quyền nhận. | Đề xuất |
| N4 | Nhiệm vụ, thành tựu, quyền nhận quà và ngoại hình được giữ qua chiến dịch mới. Nhận ngoại hình sẽ trang bị ngay, chọn lại để tháo. Ngoại hình chỉ đổi hình vẽ. | Đề xuất |

## Cây kỹ năng từng tướng

| Mã | Quy định |
|---|---|
| U1 | Bảy tướng dùng chung số lượt nâng nhưng mỗi tướng có cây riêng. |
| U2 | Chân dung là gốc miễn phí. Mỗi nút nâng một lần, tốn một lượt, và mở khi nối với gốc hoặc với một nút đã nâng. |
| U3 | Mỗi nút cộng điểm, không cộng phần trăm: sức mạnh +3 ở nút nhỏ, +4 ở nút vừa, +6 ở nút lớn. Sức mạnh cộng vào nền 35, tốc chạy vào nền 238. Tốc đánh, lính, phép, giáp, cổ vật và nhặt vàng tính trên nền 100. Bất tử và hồi lướt tính bằng giây. Nút sinh lực không tăng máu hay giáp chắn. |
| U4 | Nút hồi sức hồi 1 máu mỗi phút khi thiếu máu. Tro nóng làm chậm nhịp hồi. |
| U5 | Bản lưu có cây cũ, hoặc cây với cách xếp nút khác (`tree.layout`), được trả lại mỗi bước đã nâng thành một lượt nâng, tối đa 99. Bản sao bậc cũ trên các tướng khác không được tính. |

## Hiểm họa địa hình

| Mã | Quy định |
|---|---|
| DH1 | Mỗi kiểu bản đồ xác định hiểm họa. Vùng tác dụng chính là các ô có vân màu trên nền. Đường mòn và vùng quanh điểm bắt đầu an toàn. |
| DH2 | Bụi gai đồng cỏ giảm 15% tốc đi bộ. Lướt qua bình thường và không mất máu. Nghĩa địa có âm khí làm hồi lướt chậm một nửa. Tro nóng giảm 65% lượng hồi máu thụ động. Bùn lầy giảm 35% tốc đi bộ. Thiên giới có gió đẩy sang phải. |
| DH3 | Dung nham trừ 1 máu mỗi nhịp 1,25 giây, cháy thêm tối đa 2,5 giây sau khi rời vùng. Bước ra rồi quay lại dung nham không rút ngắn nhịp trừ máu. Cát nóng rút ngắn lướt 28%. Băng khiến tướng trượt khi đổi hướng. Khe hư không tăng 15% sát thương nhận từ địch. Cháy vẫn gây sát thương trong lúc bất tử, không cấp bất tử. Hiệu ứng địa hình đặt lại khi vào phòng. |

## 5. Thua, thoát và chơi tiếp

| Mã | Quy định | Nguồn |
|---|---|---|
| S1 | Phòng boss chưa xong, hoặc phòng nào bị thua, thì chơi lại từ cửa phòng. Mọi thứ có trong phòng đó bị bỏ: thẻ, sao, cấp, vàng, phước lành, số hạ gục, **thẻ đang giữ và phép vừa nhặt**. Khôi phục phép lúc vào phòng theo V6. Mở lại phòng 1 đang chơi thì tiếp tục với số phép hiện tại, vẫn giữ mốc đầu phòng cho lần thử lại. | Đề xuất, mở rộng cách đang có |
| S2 | Rời phòng thường giữa trận, về sảnh hay tắt game, thì vào lại đánh tiếp: thời gian, máu, cấp, thẻ, xúc xắc đang tung, quái, đồ rơi. Đạn đang bay bị bỏ và tướng bất tử 3 giây. Rời phòng boss thì đánh lại từ cửa phòng, để thoát game không thành cách né boss. | Trang, phần boss là đề xuất |
| S3 | Đã vượt phòng thì phần thưởng đang chờ được giữ nguyên khi thoát, gồm mặt xúc xắc, ba thẻ và quyền tung lại. | Đang có |
| S4 | Bản lưu đời cũ phải mở được. Đổi ý nghĩa dữ liệu thì tăng số phiên bản và viết bước chuyển đổi. | Đang có |
| S5 | Tệp lưu hỏng, bị sửa sai hoặc của bản game mới hơn thì không được nạp. Game chép ngay tệp đó sang một bản có đuôi `.bak` trước khi có thể ghi đè. | Đề xuất |
| S6 | Ghi tệp lưu theo hai bước, ghi tệp tạm rồi mới thay tệp chính, để mất điện không làm hỏng bản lưu. Nếu tệp chính đang bị chương trình khác giữ thì thử lại trong khoảng 0,25 giây. | Đang có |
| S7 | Lịch sử chơi ghi 60 lượt gần nhất: một lượt cho mỗi chiến dịch hoặc thử thách, gồm anh hùng, chỗ xa nhất, kết quả, thời gian đánh, số hạ gục, sát thương. Ghi 10 giây một lần khi đang đánh, nên tắt giữa phòng vẫn còn. Chơi lại phòng không làm giảm số đã đạt. | Trang, chi tiết là đề xuất |
| S8 | Rời game giữa phòng đầu tiên thì lần sau vẫn hiện **Tiếp tục** ở ải 1 phòng 1. Bản web hỏi lại khi người chơi đóng trang giữa trận boss hoặc thử thách. | Trang, chi tiết là đề xuất |
| S9 | Bản lưu từ lúc mỗi ải có bốn phòng được chuyển sang ba phòng: phòng 3 cũ thành phòng 2 và phòng boss cũ thành phòng 3. Thẻ, cấp, xu và cổ vật giữ nguyên. | Đề xuất |
| S10 | Bảng thua có nút **Bỏ cuộc** (X), hỏi lại trước khi làm. Bắt đầu mới khi lượt cũ chưa xong cũng là bỏ cuộc và cũng hỏi lại. Bỏ cuộc thì mất thẻ, cấp, lời nguyền, cây kỹ năng của cả bảy tướng, lượt nâng chưa dùng, mọi cổ vật và đá tiến hóa. Xu, anh hùng đã mở, nhiệm vụ, lịch sử và kỷ lục được giữ. Thắng cả sáu ải không phải bỏ cuộc: mọi thứ đó đi theo sang lượt mới. | Trang, phần được giữ là đề xuất |

## 5b. Cấp độ Nhật thực

| Mã | Quy định | Nguồn |
|---|---|---|
| E1 | Thắng boss cuối của chiến dịch thì mở bậc kế tiếp. Có tám bậc. Bậc đã mở không bao giờ mất. | Trang, số bậc là đề xuất |
| E2 | Bậc được chọn lúc bắt đầu chiến dịch và giữ nguyên tới hết chiến dịch đó. Bậc n bật n luật đầu trong danh sách. | Trang, danh sách là đề xuất |
| E3 | Tám luật theo thứ tự: Đêm dài, Bão quái, Song sát, Boss cuồng nộ, Vết thương sâu, Xác nổ, Mưa thiên thạch, Hai mạng. Mô tả nằm ở `lawInfo` trong `src/arena/Modes.hpp`. | Đề xuất |
| E4 | Mỗi bậc tăng 10% máu quái và boss, 6% sát thương. Mỗi boss trả thêm một xu cho mỗi bậc. | Đề xuất |

## 5c. Thử thách ngoài chiến dịch

| Mã | Quy định | Nguồn |
|---|---|---|
| R1 | Đấu boss, vô tận và thử thách ngày không đụng tới chiến dịch đang chơi, không tính lời nguyền của giao ước, và không trả xu hay cổ vật. Thoát giữa chừng thì lượt đó kết thúc. | Đề xuất |
| R2 | Đấu boss liên tiếp là mọi boss theo thứ tự. Tung thẻ trước mỗi boss, giữa hai boss hồi 50% máu. Boss có 18% máu và 30% sát thương so với chiến dịch vì bộ thẻ nhỏ hơn. Chỉ tính thời gian đánh, phải hạ đủ boss mới có kỷ lục. Hết giờ của một boss là thua. | Trang, cách chia là đề xuất |
| R3 | Vô tận: một đêm 90 giây, một boss phụ rồi một boss chính, lặp mãi. Sau mỗi phòng quái thêm 12% máu cộng dồn và 8% sát thương. Hạ một boss chính thì thêm một luật Nhật thực. Đêm mới hồi 20% máu. Boss khởi điểm bằng 25% máu và 35% sát thương so với chiến dịch, rồi mạnh dần theo số phòng. Trùm phụ tới ở giữa mỗi đêm. | Trang, con số là đề xuất |
| R4 | Thử thách ngày lấy đề từ ngày trên máy: anh hùng, vũ khí, hai lính, cổ vật, hai luật và mọi lượt tung thẻ. Không tính nâng cấp vĩnh viễn. Anh hùng chưa mở khóa được cho mượn riêng ở chế độ này. Phần còn lại chơi như vô tận. | Trang, chi tiết là đề xuất |
| R5 | Kỷ lục lưu ở máy này: năm lượt nhanh nhất, năm lượt trụ lâu nhất, và điểm cao nhất của từng ngày. Lượt bắt đầu trước nửa đêm tính cho ngày bắt đầu. Về sảnh giữa lượt vô tận hoặc thử thách ngày vẫn được tính. | Trang, chi tiết là đề xuất |
| R6 | Điểm ngày: quái 10, tinh anh 150, boss 2.000, mỗi giây trụ được 5. | Đề xuất |

## 5d. Khóa tạm nội dung chưa chỉnh

Mục `locks` của `data/arena.json`. Đây là khóa tạm: mở dần bằng cách tăng `stages` (ải cuối được chơi), bỏ số của tướng khỏi `heroes` hoặc bỏ tên chế độ khỏi `modes`.

| Mã | Quy định | Nguồn |
|---|---|---|
| K1 | Chỉ chơi được ải 1 đến 5, ba anh hùng có sẵn và chiến dịch thường. Khóa chỉ áp dụng khi chơi thật, các bài kiểm thử vẫn chạy toàn bộ nội dung. | Trang |
| K2 | Anh hùng ngoài ba người đầu không mở khóa được và không chọn được, kể cả khi đã mở từ trước. Lượt mở khóa và xu vẫn được giữ. | Trang, phần giữ lại là đề xuất |
| K3 | Đấu boss, vô tận, thử thách ngày và các bậc Nhật thực bị khóa. Kỷ lục và bậc đã mở vẫn được giữ. | Trang, phần giữ lại là đề xuất |
| K4 | Lượt đang chơi dở với anh hùng bị khóa được chơi tiếp tới hết ải 5. Lượt mới phải chọn anh hùng đang mở. | Đề xuất |
| K5 | Lượt đang ở ải bị khóa thì chờ nguyên vẹn tới khi ải mở lại. Bắt đầu lượt mới lúc đó không tính là bỏ cuộc: chỉ mất thẻ, cấp và vị trí, còn cây kỹ năng, cổ vật và đá tiến hóa được giữ. | Đề xuất |
| K6 | Hạ boss ải 5 và nhận cổ vật xong thì về đại sảnh chờ ải 6. Đá tiến hóa vẫn cần thắng đủ sáu ải nên tạm thời chưa nhận được. | Đề xuất |

## 6. Giới hạn để máy không quá tải

| Mã | Quy định | Nguồn |
|---|---|---|
| G1 | Tối đa 110 quái do game tự thả. Quái tinh anh và ba hộ vệ pháo đài có thể vượt thêm vài con. | Đang có |
| G2 | Tối đa 120 ngọc kinh nghiệm và 80 vật phẩm trên sân. Vượt mức thì ngọc được gộp, không mất điểm. | Đang có |
| G3 | Hiệu ứng hình ảnh có trần riêng và không ảnh hưởng tới luật chơi. | Đang có |
| G4 | Mọi vị trí nằm trong bản đồ và mọi chỉ số là số hữu hạn. | Đang có |
| G5 | Mô phỏng luôn chạy bước 1/60 giây, không phụ thuộc tốc độ khung hình. | Đang có |
| G6 | Tốc độ x2 và x3 chạy nhiều bước hơn trong mỗi khung hình, không đổi độ dài một bước. Luật, sát thương và phần thưởng giữ nguyên. | Trang, cách làm là đề xuất |

## Đo tải ngày 30/12/2026

Bộ bài toàn bạch kim kèm 30 phước lành tốc đánh ở phòng 3 ải 3, cả ba hero, đến giây 299: cao nhất 111 quái, 489 viên đạn và 120 ngọc. Một bước mô phỏng trung bình dưới 0,05 ms, chậm nhất 2,8 ms, trong khi mỗi khung hình có 16,7 ms. Số này chưa gồm phần vẽ hình.
