# Quy định nghiệp vụ Kingdom

Tệp này ghi cách game phải hoạt động, kể cả ở các tình huống dễ lỗi. Khi mã và tệp này khác nhau, một trong hai đang sai: sửa mã, hoặc sửa quy định rồi mới sửa mã. Mỗi quy định có mã số để nhắc tới trong test và commit.

Các ca rủi ro nằm trong [rules_test.cpp](../tests/rules_test.cpp). Test này cần bản có hai xúc xắc, sao và cấp, nên sẽ được thêm vào CMake khi nhánh gộp xong.

Cột **Nguồn**: *Trang* là yêu cầu trực tiếp. *Đang có* là cách game đang chạy. *Đề xuất* là lựa chọn của Claude để lấp chỗ chưa ai quy định, Trang có thể đổi.

## 1. Trạng thái và thứ tự xử lý

| Mã | Quy định | Nguồn |
|---|---|---|
| T1 | Mỗi ải có ba phòng sinh tồn 300 giây rồi tới phòng boss. Có ba ải. | Đang có |
| T2 | Mỗi thao tác chỉ được nhận ở đúng màn của nó. Thao tác sai màn hoặc sai ô bị từ chối và không thay đổi gì. | Đang có |
| T3 | Hero chết cùng lúc hạ boss hoặc hết giờ thì tính là thua. | Đang có |
| T4 | Boss chết đúng lúc hết giờ thì tính là thắng. | Đang có |
| T5 | Trận đấu dừng hẳn khi đang chọn thẻ, ở phòng bí mật hoặc tạm dừng. | Đang có |
| T6 | Sau khi chọn thẻ giữa trận, hero bất tử 1 giây. Rời phòng bí mật thì 2 giây. | Đang có |

## 2. Lên cấp và xúc xắc

| Mã | Quy định | Nguồn |
|---|---|---|
| X1 | Mỗi lần hero lên cấp được tung hai xúc xắc một lần, rồi chọn một trong ba thẻ: lính, phép, kỹ năng hero. | Trang |
| X2 | Tổ hợp càng đẹp thì thẻ càng xịn. Đôi 6 ra bạch kim, đôi khác ra vàng, tổng từ 8 trở lên ra bạc, còn lại ra đồng. Tỉ lệ lần lượt là 1/36, 5/36, 12/36 và 18/36. | Trang, mức chia do Claude chọn |
| X3 | Lên nhiều cấp cùng lúc thì được đủ từng ấy lượt tung, lần lượt từng lượt. Không lượt nào bị mất, kể cả khi lên cấp đúng lúc hết phòng hoặc hạ boss. | Đề xuất |
| X4 | Mỗi lượt chọn được tung lại một lần. | Đang có |
| X5 | Tối đa cấp 30. Sau đó không nhận thêm kinh nghiệm hay lượt tung. | Đang có |

## 3. Lính, sao và thẻ

| Mã | Quy định | Nguồn |
|---|---|---|
| L1 | Ba lính cùng loại, cùng sao ghép thành một lính cao hơn một sao. Bốn bậc: đồng, bạc, vàng, bạch kim. Bạch kim không ghép tiếp. | Trang |
| L2 | Phép và kỹ năng hero cũng ghép theo quy tắc ba bản giống nhau. | Đang có |
| L3 | Mỗi thẻ lính cho hai lính. Việc ghép tính theo số lính. | Đang có |
| L4 | Chỉ có một hero và tối đa 10 lính ra trận. Lính nhiều sao ra trước. Lính dư vẫn được giữ để ghép. | Đề xuất, Trang đã được báo |
| L5 | Ghép sao không bao giờ làm đội yếu đi. | Đề xuất |
| L6 | Thẻ kỹ năng luôn thuộc về hero đang chọn. Đổi hero thì kỹ năng đổi theo, giữ nguyên số sao. | Đang có |
| L7 | Giữ được một thẻ, kèm số sao của nó. Mỗi chiến dịch loại được ba thẻ, và mỗi nhóm luôn còn ít nhất một thẻ. | Đang có |
| L8 | Thẻ thay cho thẻ vừa bị loại có số sao của lượt tung, không lấy số sao của thẻ đang giữ. | Đề xuất |

## 4. Phần thưởng

| Mã | Quy định | Nguồn |
|---|---|---|
| P1 | Vượt một phòng thì được chọn một phép hoặc một kỹ năng. | Trang |
| P2 | Hạ boss được xu và một rương cổ vật. | Trang |
| P3 | Xu chỉ dùng để nâng cây kỹ năng vĩnh viễn. Xu và các bậc đã nâng không mất khi thua hay bắt đầu chiến dịch mới. | Trang, phần không mất là đề xuất |
| P4 | Xu của boss trả đúng một lần cho mỗi lần hạ, ngay khi boss chết. Thoát ở màn cổ vật rồi vào lại không được trả lần nữa. | Đề xuất |
| P5 | Không cổ vật nào được nhận hai lần. Khi rương chỉ còn cổ vật đã có, chọn cổ vật đó đổi thành 2 xu. | Đề xuất |
| P6 | Không được âm xu, âm vàng, hay mua khi chưa đủ. Xu tối đa 99, vàng tối đa 99.999. | Đề xuất |

## 5. Thua, thoát và chơi tiếp

| Mã | Quy định | Nguồn |
|---|---|---|
| S1 | Phòng chưa xong thì chơi lại từ cửa phòng. Mọi thứ có trong phòng đó bị bỏ: thẻ, sao, cấp, vàng, phước lành, số hạ gục, **thẻ đang giữ và thẻ đã loại**. | Đề xuất, mở rộng cách đang có |
| S2 | Thua rồi thử lại, về sảnh rồi vào lại, và tắt game rồi mở lại phải cho cùng một kết quả. | Đề xuất |
| S3 | Đã vượt phòng thì phần thưởng đang chờ được giữ nguyên khi thoát, gồm mặt xúc xắc, ba thẻ và quyền tung lại. | Đang có |
| S4 | Bản lưu đời cũ phải mở được. Đổi ý nghĩa dữ liệu thì tăng số phiên bản và viết bước chuyển đổi. | Đang có |
| S5 | Bản lưu hỏng, bị sửa sai hoặc của bản game mới hơn thì không được nạp. Trước khi ghi đè, game giữ lại một bản sao có đuôi `.bak`. | Đề xuất |
| S6 | Ghi tệp lưu theo hai bước, ghi tệp tạm rồi mới thay tệp chính, để mất điện không làm hỏng bản lưu. | Đang có |

## 6. Giới hạn để máy không quá tải

| Mã | Quy định | Nguồn |
|---|---|---|
| G1 | Tối đa 110 quái do game tự thả. Quái tinh anh có thể vượt thêm vài con. | Đang có |
| G2 | Tối đa 120 ngọc kinh nghiệm và 80 vật phẩm trên sân. Vượt mức thì ngọc được gộp, không mất điểm. | Đang có |
| G3 | Hiệu ứng hình ảnh có trần riêng và không ảnh hưởng tới luật chơi. | Đang có |
| G4 | Mọi vị trí nằm trong bản đồ và mọi chỉ số là số hữu hạn. | Đang có |
| G5 | Mô phỏng luôn chạy bước 1/60 giây, không phụ thuộc tốc độ khung hình. | Đang có |

## Chỗ mã chưa đạt

Kiểm tra ngày 30/12/2026 trên bản đang gộp của nhánh `claude/kingdom-integration` (chưa commit). Xóa dòng khi đã sửa và có test.

| Quy định | Hiện tượng | Nơi sửa |
|---|---|---|
| S1 | Thẻ giữ từ trước, nếu chọn trong phòng rồi thua, sẽ mất hẳn: thẻ bị thu lại mà ô giữ cũng trống. | `Run::beginRoom` |
| S1 | Thẻ giữ hoặc loại trong lần thua vẫn còn khi thử lại. Có thể giữ thẻ bạch kim rồi chơi lại phòng. | `Run::beginRoom`, `Save::write` |
| S1 | Số hạ gục trên thanh trạng thái không về lại sau khi thua. | `Run::beginRoom` |
| S2 | `Run::menu` gọi từ màn thưởng bỏ mất vàng và cấp của phòng vừa vượt. Giao diện hiện chưa có nút nào đi đường này. | `Run::menu` |
| S5 | Bản lưu không đọc được bị ghi đè ngay lần lưu kế tiếp, nên mất toàn bộ tiến trình. | `Save::write` |
| S5 | Bản lưu có phần thưởng của phòng chưa từng vượt vẫn được nạp. | `Save::read` |
| S5, P6 | Tệp kỷ lục chấp nhận số âm và số quá lớn cho quái tinh anh, kinh nghiệm và vàng. | `Records::read` |
| P5 | Đã đủ sáu cổ vật thì rương boss không cho gì. | `Run::choose` |
| L8 | Loại thẻ đang giữ thì thẻ thay thế hưởng luôn số sao của thẻ đó. | `Run::banish` |

Đo tải trong cùng lần kiểm tra: bộ bài toàn bạch kim kèm 30 phước lành tốc đánh ở phòng 3 ải 3, cả ba hero, đến giây 299. Cao nhất 111 quái, 489 viên đạn và 120 ngọc. Một bước mô phỏng trung bình dưới 0,05 ms, chậm nhất 2,8 ms, trong khi mỗi khung hình có 16,7 ms. Số này chưa gồm phần vẽ hình.
