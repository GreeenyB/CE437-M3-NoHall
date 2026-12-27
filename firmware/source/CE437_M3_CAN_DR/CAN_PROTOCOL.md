# CAN mô hình v1

Classic CAN, standard 11-bit, **data frame** DLC=8, 250 kbit/s. Little-endian, số có dấu bù hai. Không phải OBD/ACE/CAN OEM. Các ECU độc lập phát theo chu kỳ 50 ms, không có quan hệ request/reply mặc định.

| ID | B0..B3 | B4..B7 |
|---|---|---|
| 0x100 ESP→F407 | B0..3 int32 tổng xung ESP | B4..5 int16 vận tốc mm/s, B6 seq8, B7 flags |
| 0x200 F407→ESP | B0..3 int32 x_mm | B4..7 int32 y_mm |
| 0x201 F407→ESP | B0..1 int16 yaw_mrad; B2..3 int16 v_mm_s | B4 mode; B5 flags; B6 seq8 mẫu F407; B7 tuổi fix / 100 ms, floor, 255 = ≥25,5 s hoặc chưa biết |

0x100 flags: bit0 valid (PCNT đọc được, không khẳng định Hall/cơ khí còn tốt), bit1 direction-known (v1=0), bit2 reset/resync; bit khác 0. Seq tăng theo slot, modulo 256, không phải số gói đã ACK. ESP giữ reset/resync cho tới xác nhận TX thành công của frame hợp lệ, áp dụng cả lúc khởi động/phục hồi/resume. Một lần chỉ một gói wheel đang chờ; gửi single-shot. Tốc độ tính bằng Δcount × mm/count / Δt, saturate ±32767 phạm vi triển khai; số 0 ở một mẫu 50 ms có thể chỉ vì chưa có cạnh mới.

F407: gói đầu, reset mới, nối lại sau stale hoặc bước count bất khả thi → lấy lại baseline, **bỏ khoảng không biết**, không cộng count nhảy. Gói lỗi valid vô hiệu hóa wheel. Trong một phiên còn tươi, lặp/đến muộn bị bỏ, không kéo dài freshness; mất một gói vẫn dùng được Δcount cộng dồn từ gói hợp lệ tiếp theo. Wrap seq/count dùng số học modulo; clock ms cũng vậy. Lọc bước >8192 count/gói hoặc lùi với nguồn một kênh. Wheel timeout khi **age ≥200 ms** (cờ thể hiện ở vòng nav tiếp theo); tốc độ log trả 0 khi stale kèm cờ invalid, không có nghĩa xe đứng yên. Khi mất đoạn, chain/uncertainty bị hạ cho tới neo lại. Tổng count đã chuẩn hóa saturate int32 cho M2; khởi động phiên mới trước khi vượt. Một reset không có cờ và không phân biệt được với tiếp nối hợp lệ là giới hạn của giao thức.

0x201 mode: 0 WAIT_FIX, 1 GPS_TRACK, 2 OUTAGE, 3 RECOVERY. B5 lần lượt bit0 positioned, bit1 heading_ok, bit2 GPS raw fresh, bit3 gps_used, bit4 wheel stale, bit5 IMU ok, bit6 recovery, bit7 estimate chưa tin cậy (mất chain/uncalibrated/stale). Chỉ dùng x/y khi positioned, yaw khi heading_ok. 0x200 trước fix chứa 0 **placeholder**, không phải tọa độ hợp lệ.

F407VET6 (target v2, LQFP100; PB8 RX/PB9 TX AF9): HSI = PCLK1 = 16 MHz; prescaler vật lý 4, BS1=13 TQ, BS2=2 TQ, SJW=1; **16 MHz / [4 × (1+13+2)] = 250 kbit/s**; BTR normal = 0x001C0003 (BRP=3, TS1=12, TS2=1, SJW=0 encoded). Normal, ABOM=1, NART=1, TXFP=1, filter bank 0 mask chuẩn chỉ data ID 0x100 vào FIFO0. Đặt 2 gói nav vào 2 mailbox còn trống, nếu không đủ thì bỏ trọn cặp ở bước xếp hàng. Enqueue không chứng minh truyền thành công. Loopback compile tùy chọn riêng.

**Giới hạn không thể khắc phục bằng cách ghép CSV:** theo layout đã chốt, 0x200 dùng trọn 8 byte, *không có sequence*. Thời điểm tới gần nhau không chứng minh x/y và yaw thuộc một mẫu nếu mất một frame. Log USB ESP ghi tuổi/sequence và bộ đếm nhận độc lập của từng luồng; báo trống giá trị cũ/chưa hợp lệ, không dùng làm chứng cứ cặp nguyên tử. F407 UART cùng một hàng mới là gốc để tính sai số. Không cộng/trừ timestamp giữa hai MCU không đồng bộ. RTT từ gói yêu cầu tới gói phản hồi có cùng ID giao dịch **không quan sát được** với protocol v1; ghi N/A cho RTT, không đổi chu kỳ 50 ms thành RTT. Muốn RTT xác định phải có echo có tag riêng hoặc trace thời gian độc lập; ngoài bản v1.

Retarget từ M3 v1 không đổi protocol trên dây; phiên bản layout vẫn v1, không phải phiên bản firmware. ESP32 và các host codec/fixtures tương thích như cũ. OLED chỉ đọc trạng thái mới nhất, không bổ sung CAN ID.
