# Kingdom · Công thức và kế hoạch cân bằng

**M1 · Kết quả mô phỏng** trên bản đồ 1 (100×100 ô), seed 2048. Có 8 lính, thành 1.100 HP, 20 giây chuẩn bị, chu kỳ 32 giây và khoảng cách sinh quái 0,72 giây. Số quái đọc trực tiếp từ `monsters_bosses.json`. Mỗi đợt sau đợt đầu tăng tuyến tính 6,5% HP gốc và 3,5% sát thương gốc. Mỏ thử chỉ kiểm tra trạng thái làm việc.

| Kịch bản không ra thêm lệnh | Kết quả | Thời gian mô phỏng |
|---|---|---:|
| Giữ vị trí xuất phát ở ATTACK | Thua đợt 12 | 456,20 giây |
| Tập kết cả đội ở (17, 89) | Thắng đợt 12, còn 5 lính và 1.100 HP thành | 474,03 giây |
| Tập kết ở (12, 88) | Thắng đợt 12, còn 6 lính và 1.100 HP thành | 478,12 giây |
| Tập kết ở (13, 88) | Thua đợt 12 | 511,80 giây |

Địa hình theo `terrain.json`. Đòn tầm xa trượt thêm 5 điểm phần trăm mỗi ô rừng, cộng thêm mức che chắn tại đích. Rừng 5, bụi 8, đá 12, tàn tích 15 điểm phần trăm. Kiểm tra tia từ tâm ô khi phát hiện và kiểm tra thêm đoạn nối vị trí thực khi ngắm và di chuyển đạn. Các công thức tiến triển kinh tế, nâng cấp, Boss và Endless ở dưới là đề xuất cho các mốc sau.

## 1. Đường đi, tầm nhìn và phục kích · M1

Đo khoảng cách bằng ô, thời gian bằng giây mô phỏng. Ở tốc độ 2× và 3× chạy thêm bước cố định. Tạm dừng giữ nguyên đồng hồ đợt, thu nhập, hồi chiêu và thời gian lộ diện.

**A\*.** Đề xuất lưới bốn hướng. Chi phí vào ô bằng `1 / speed_factor` với cùng loại quân. Đồng bằng tốn 1, rừng tốn 1,25. Dùng khoảng cách Manhattan chia cho hệ số tốc độ lớn nhất hợp lệ làm ước lượng. Loại ô cấm trước khi tính chi phí. Quái bay có thể vượt núi nội địa nhưng mọi kiểu di chuyển đều bị chặn ở núi hậu phương. Đường truy đuổi phải nằm trọn trong giới hạn `leash_range` tính từ điểm đóng hoặc điểm phản công.

**Tia nhìn.** Thử DDA từ tâm ô quan sát đến tâm ô mục tiêu. Bỏ ô xuất phát, tính ô đích. Nếu tia đúng góc, kiểm tra cả hai ô kề cạnh cho vật cản cứng để tránh nhìn hoặc bắn xuyên khe núi. Chỉ tính rừng trên đoạn tia có chiều dài dương. Hồ không cộng chi phí nhìn.

1. Có núi chắn thì luôn trả về bị khuất và chặn đạn thẳng, bất kể lộ diện. Đạn đang bay kiểm tra cả đoạn di chuyển mỗi bước.
2. Gọi `d` là khoảng cách Euclid, `R` là bán kính phát hiện và `f` là số ô rừng trên tia. Chỉ xét mục tiêu khi `d ≤ R`. Mặc định đặt giới hạn xuyên rừng là một ô. Khi mục tiêu chưa lộ, cần cả `f ≤ 1` và `d + 2f ≤ R`. Kỹ năng phát hiện có thể giảm giá trị phạt 2. Ví dụ với R = 6, mục tiêu cách 5 ô trên đồng bằng nhìn thấy được, trong một ô rừng thì bị khuất.
3. Khi bắn hoặc tung chiêu từ rừng, đặt `reveal_until = tick + ceil(reveal_duration × 60)`. Mặc định 2,5 giây tương ứng 150 bước. Trước thời điểm này, bỏ phạt che khuất rừng cho chính mục tiêu lộ diện, giữ giới hạn khoảng cách và núi. Không làm sáng cả khu rừng cho những mục tiêu khác.
4. Lưu kết quả hình học theo ô đầu, ô cuối và phiên bản địa hình. Tính lại khoảng cách, trạng thái lộ và kỹ năng cho từng lần truy vấn. Gộp tầm nhìn đồng minh trước khi làm mềm sương ở lớp vẽ.

**Đánh trúng và phục kích.** Đề xuất `P(hit) = clamp(accuracy − dodge − 0.05 × f − 0.05 × in_forest, 0, 1)` cho đạn đi thẳng. Biến `in_forest` bằng 1 khi mục tiêu trong rừng. Đòn đầu khi đang ẩn nhận hệ số `1 + ambush_bonus`, với bonus từ 0,5 đến 1. Xác định phục kích trước khi đánh dấu lộ, tiêu hao ngay khi ra đòn dù bắn trượt. Đề xuất lấy hệ số cao hơn giữa chí mạng thường và phục kích để tránh nhân đôi. Chỉ tái kích hoạt khi thực sự ẩn lại.

**Kiểm thử.** Tia qua hồ, góc núi, một và hai ô rừng, lộ tại bước 149 và hết lộ ở 150. Thử cả hai hướng. Đánh trúng quân WAIT hoặc GATHER phải ngắt nhiệm vụ ngay trong bước nhận sát thương. Xác minh kẻ tấn công chết, ra ngoài giới hạn, vào vùng cấm hoặc người chơi đổi lệnh đều kết thúc phản công đúng cách.

## 2. Thu nhập và giới hạn quân · M2–M3

Với tài nguyên `r`, tổng thu mỗi giây là tổng sản lượng thành, các quân đang khai thác thực sự và các mỏ có cờ sạch quái.

```text
town[r] = base[r] × (1 + 0.20 × (building_level − 1)) × (1 + town_bonus[r])
active[r] = Σ (node_rate[r] × gather_power[unit] × (1 + mining_bonus[r]))
flags[r] = Σ (node_rate[r] × 0.10) trên các mỏ có cờ, không tranh chấp
balance[r] += (town[r] + active[r] + flags[r]) / 60
```

Đề xuất tốc độ gốc của Lúa, Gỗ, Nước, Đá lần lượt là 2, 1, 1 và 0,5 mỗi giây. Sáu tài nguyên còn lại có `base = 0`. Giữ phần lẻ khi cập nhật, chỉ làm tròn xuống để hiển thị. Sau 60 giây tại cấp 1, không chi tiêu và không có mỏ, mức tăng phải là 120, 60, 60 và 30.

Trong `x_gather`, tự tìm điểm làm việc có đường đến. Đề xuất bắt đầu thu khi ở ô làm việc cạnh mỏ. Mỗi quân chỉ thu từ một mỏ và mỗi cờ chỉ cộng một lần. Cờ được dựng sau 5 giây khai thác liên tục khi sạch quái. Ví dụ hai quân có sức khai thác 1 và 1,5 trên mỏ Vàng tốc độ 2 đã có cờ thu tổng cộng 5,2 Vàng/giây. Quân thứ hai chuyển sang phản công và mỏ bị tranh chấp thì chỉ còn 2 Vàng/giây từ quân thứ nhất.

| Thao tác khi đang 30/30 | Quân sau thao tác | Đề xuất hạch toán |
| --- | ---: | --- |
| Giải ngũ một quân | 29 | Hoàn 50% chi phí cơ bản thực trả, làm tròn xuống theo tài nguyên, cộng Tinh hoa |
| Dung hợp một hoặc hai quân | 29 hoặc 28 | Giữ quân chính, cộng XP và sao, hoàn 25% chi phí cơ bản của quân hiến |
| Thay quân yếu nhất | 30 | Kiểm tra và xác nhận trước khi thay, trả trang bị về kho |
| Đổi kết quả sang vật liệu | 30 | Nhận `floor(10 × rarity_mult)` Tinh hoa hoặc Mảnh tướng tương ứng |

Không hoàn phí đổ lại hoặc chi phí chiêu mộ giả định cho quân nhận miễn phí. Khi kho không đủ, từ chối toàn bộ giao dịch. Mô phỏng đợt 1–20 cần ghi thu, chi, thời gian giữ mỏ, số quân và lần bị từ chối. Kiểm tra số dư không âm, không vượt 30 kể cả trong bước thêm quân, vẫn nâng cấp và chiêu mộ được khi đầy.

## 3. Xúc xắc và Rune · M3

Đề xuất `n` viên có cùng `s` mặt. Mặc định n = 3, s = 6. Mở rộng n = 4 và s thuộc 8, 10, 12. Dùng tổng mặt đã xử lý `S`, gồm điểm nổ thêm. Chuẩn hóa về thang 3–18 để có thể dùng chung bảng, tăng nhẹ mức thưởng khi nâng bệ.

```text
score = clamp(3 + floor(15 × (S − n) / (n × (s − 1)) + (s − 6) / 6 + (n − 3) / 2), 3, 18)
```

Với 3d6 công bằng, chưa áp dụng Rune, bảo đảm hoặc thưởng Danh tiếng, điểm bằng tổng ba mặt. Liệt kê toàn bộ 6³ kết quả có thứ tự cho phân phối lý thuyết sau.

| Điểm đề xuất | Độ hiếm | Số kết quả / 216 | Xác suất | Hệ số | Ô cổ vật |
| --- | --- | ---: | ---: | ---: | ---: |
| 3–8 | Common | 56 | 25,926% | 1,00 | 2 |
| 9–11 | Uncommon | 79 | 36,574% | 1,15 | 2 |
| 12–14 | Rare | 61 | 28,241% | 1,35 | 3 |
| 15–16 | Epic | 16 | 7,407% | 1,65 | 3 |
| 17 | Legendary | 3 | 1,389% | 2,00 | 4 |
| 18 | Mythic | 1 | 0,463% | 2,50 | 4 |

**Thứ tự tính một lượt.**

1. Khắc Mặt và Đức Tin điều chỉnh trọng số dương `w[i]` theo mặt và tài nguyên đã chốt khi mở khay. Xác suất mặt i là `p[i] = w[i] / Σw`. Ví dụ tăng riêng mặt 6 lên trọng số 2 thì xác suất ra 6 là 2/7.
2. Rune tự đổ lại mặt 1 một lần cho từng viên. Khi bật, xác suất sau xử lý là `q[1] = p[1]²`, `q[i] = p[i] × (1 + p[1])` với i khác 1. Nếu có Rune nổ, mỗi mặt tối đa sau xử lý được cộng một lần rút phụ theo p. Không lặp nổ trên lần phụ.
3. Dùng các mặt chính sau đổ lại để xét combo. Ưu tiên Sám (ít nhất ba mặt giống nhau), Sảnh (ít nhất ba mặt liên tiếp), rồi Đôi. Chỉ nhận một combo. Đề xuất Sám nhân 1,30 chỉ số gốc, Đôi nhân 1,10, Sảnh hoàn một phần phí hoặc tặng gói mini. Rune cộng hưởng tăng phần thưởng Đôi và Sám. Với 3d6 công bằng có 6 Sám, 24 Sảnh, 90 Đôi và 96 kết quả không combo.
4. Lấy bậc cao nhất giữa bậc điểm, sàn Danh tiếng và các mốc bảo đảm đang đến hạn. Đề xuất bảo đảm tối thiểu Rare ở lượt thứ 5, Epic thứ 15, Legendary thứ 50 nếu các lượt trước đều thấp hơn bậc tương ứng. Mỗi bậc có bộ đếm riêng. Trước khi chốt, nếu `misses + 1 ≥ threshold` thì áp sàn đó. Khi chốt, đặt lại mọi bộ đếm có bậc không cao hơn kết quả, tăng các bộ đếm còn lại lên một.
5. Đề xuất phí chiêu mộ 40 Lúa và 10 Vàng. Lần đổ lại có phí thứ k tốn `5 × k` Vàng. Tính thưởng combo, ghi bộ đếm và cấp quân hoặc vật liệu đúng một lần khi chốt. Đổ lại thủ công chỉ thay kết quả xem trước và trừ phí. Chuyển động khay chỉ minh họa kết quả.

**Kiểm định.** Dùng hạt giống cố định, ghi lại cấu hình. Với 100.000 lượt độc lập và từng xác suất lý thuyết p, chấp nhận khi `|count − Np| ≤ 5√(Np(1−p)) + 1`. Chạy riêng bộ cơ sở và từng biến thể Rune, so với phân phối liệt kê từ p, q và lần rút phụ. Bật bảo đảm trong bài kiểm thử riêng vì các lượt khi đó phụ thuộc nhau. Ép chuỗi toàn điểm thấp để thử lượt ngay trước và đúng ngưỡng, nhiều mốc trùng, đổ lại và quy đổi khi đầy.

## 4. Tướng và đột phá · M3

Với cấp `L ≥ 1` và `a = floor(L / 10)`, giữ công thức tăng không giới hạn cấp.

```text
Stat(L) = BaseStat × RarityMult × (1 + alpha × (L − 1)) × AscensionMult(a)
AscensionMult(a) = 1 + 0.25 × a
upgrade_gold(L → L+1) = ceil(10 × L^1.2)
```

Đề xuất alpha = 0,08 cho máu và sát thương. Với chỉ số gốc 100, Common, không combo, cấp 9 đạt 164, cấp 10 đạt 215, cấp 20 đạt 378. Đích nâng cấp chia hết cho 10 yêu cầu thêm `a` Kim cương, `2a` Đá quý và `5a` Danh tiếng, tính a theo cấp đích. Dung hợp cho XP không được bỏ qua phí đột phá. Lưu giá trị chưa làm tròn và tính lại từ gốc, tránh sai số tích lũy.

## 5. Đợt quái, Boss và Endless · M1–M4

Đề xuất đặt m là số thứ tự bản đồ từ 1, w là số đợt từ 1 kể cả phần kéo dài. Mỗi loài có máu và sát thương cơ sở riêng trong `monsters_bosses.json`.

```text
t = w − 1
map_factor = 1 + 0.15 × (m − 1)
count = min(150, 6 + 2 × t + 2 × (m − 1))
hp = base_hp × map_factor × (1 + 0.12 × t + 0.005 × t²)
damage = base_damage × map_factor × (1 + 0.07 × t)
early_gold = floor(10 × remaining_time / preparation_time)
```

Giới hạn 150 ở đây là đề xuất theo mục tiêu đo tải đồng thời. Tính cả quân triệu hồi và Boss, xếp hàng phần vượt giới hạn. Đợt 1 bản đồ 1 có 6 quái ở chỉ số gốc. Đợt 20 bản đồ 4 có 50 quái trước triệu hồi. Đề xuất Mini-Boss nhân 5 máu, Boss nhân 10 máu, có thời gian báo chiêu tối thiểu 1 giây mô phỏng. Thưởng gọi sớm kèm 1 Danh tiếng nếu còn thời gian, với `preparation_time > 0`. Bản đồ kết thúc ở 12, 15, 18, 20 đợt tương ứng. Dùng số đợt Endless riêng để xét Boss mỗi 10 đợt, tiếp tục tăng w để tránh giảm độ khó sau chiến thắng.

## 6. Gói và cổ vật · M4

Đề xuất rút 3–5 lá theo loại gói và kỹ năng. Tách bảng trọng số loại lá và độ hiếm theo bậc gói. Dùng `P(i) = weight[i] / Σweight` cho mỗi bảng, kiểm tra không có trọng số âm và tổng dương. Ví dụ với xác suất Rare trở lên p mỗi lá độc lập, xác suất có ít nhất một lá như vậy trong k lá là `1 − (1 − p)^k`. Nếu áp dụng bảo đảm theo gói, kiểm thử theo luật bảo đảm riêng.

Đề xuất cộng dồn các phần trăm tốc đánh trước khi nhân tốc cơ sở. Mỗi đòn gốc chỉ kích hoạt từng hiệu ứng một lần trên mỗi đích. Đạn sét nảy không tự tạo chuỗi sét mới, phản sát thương không kích hoạt phản sát thương lẫn nhau. Hút máu tính trên lượng máu thực mất của mục tiêu và không vượt máu tối đa của người dùng.
