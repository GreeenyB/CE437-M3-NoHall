# CE437 M3: bản đồ source code theo slide và hỏi đáp bảo vệ

Ghi chú tra nhanh khi thầy chỉ vào một câu trên slide và hỏi "đoạn này nằm ở đâu trong code". Số dòng tính theo repo `CE437-M3-NoHall` (commit `45c1cfc`, 28/12/2026).

Quy ước đường dẫn (bỏ tiền tố `firmware/source/CE437_M3_CAN_DR/`):

- `esp32_speed_ecu/`: firmware ESP32 (Arduino-ESP32 3.3.11). Logic nằm trong `speed_node.h` (320 dòng); `esp32_speed_ecu.ino` chỉ là wrapper + các define.
- `stm32_nav_ecu/`: firmware STM32F407VET6. `src/main.c` vòng lặp 20 Hz, `src/dr2d.c` thuật toán DR2D + máy trạng thái, `src/bxcan.c` CAN1, `src/hw.c` clock/UART/I2C, `src/bench.c` parse NMEA + đổi gyro, `src/tft_f4ve.c` driver ILI9341, `src/tft_hud.c` giao diện HUD.
- `common/`: `can_protocol.*` (định dạng 3 khung CAN), `wheel_rx.*` (nhận xung, timeout 200 ms).
- `tests/`, `tools/`: test host và replay.

## 1. Năm file trục (nhớ trước khi vào phòng)

| Muốn nói về | File | Hàm chính |
|---|---|---|
| PWM, PCNT, TWAI, khung 0x100, Wi-Fi/MQTT | `esp32_speed_ecu/speed_node.h` | `startCounter()` L60, `startCan()` L88, `serviceCAN()` L100, `readWheel()` L154, `sendWheel()` L170, `poll()` L297 |
| Vòng lặp 20 Hz của STM32 | `stm32_nav_ecu/src/main.c` | `main()` L45, `mask_at()` L33 |
| Thuật toán DR2D, máy trạng thái | `stm32_nav_ecu/src/dr2d.c` | `dr_step()` L53 |
| CAN 250 kbit/s, 0x200/0x201 | `stm32_nav_ecu/src/bxcan.c` | `can_begin()` L28, `can_wheel()` L74, `can_nav_pair()` L87 |
| Màn TFT ILI9341, HUD | `stm32_nav_ecu/src/tft_f4ve.c`, `tft_hud.c` | `tft_rect_begin()` L113, `address16()` L82, `tft_hud_poll()` L349 |

## 2. Slide nào nằm ở đâu trong code

| Slide | Ý trên slide | Code chính |
|---|---|---|
| 1 | Giới thiệu nhóm, phạm vi bench | Không có code; giới thiệu như lời mở đầu |
| 2 | Mất GPS mà giữ fix cuối thì vị trí đứng yên; dùng xung + gyro | `dr2d.c:151-152` (vào OUTAGE khi không có fix mới), `dr2d.c:119-123` (gyro + cộng x,y theo xung), `dr2d.h:12` (cờ `DR_F_NO_FIX`) |
| 3 | Câu hỏi DR2D tốt hơn giữ fix cuối; che GPS 5/10/20 s | `tools/analyze.py:112-126` (replay 2 tuyến × 3 mức mask), `analyze.py:36-46` (sinh dữ liệu), `analyze.py:71-95` (đo sai số trước khi snap GPS) |
| 4 | Kiến trúc hai ECU, CAN 250 kbit/s, 20 Hz, 0x100/0x200/0x201, MQTT 2 Hz | ESP32: `speed_node.h:27-29` (chân, chu kỳ 50 ms), `speed_node.h:88-95` (TWAI 250 kbit/s), `speed_node.h:170-181` (gửi 0x100), `speed_node.h:129-135` (nhận 0x200, 0x201), `web_telemetry.h:21-24` (MQTT, 500 ms). STM32: `main.c:15` (PERIOD 50), `bxcan.c:28-45` (CAN init), `bxcan.c:87-93` (gửi cặp 0x200 + 0x201), `main.c:56-62` (TFT), `hw.c:60-65` (chân UART/I2C) |
| 5 | DR2D: k = 25 mm/xung, gyro, WAIT_FIX → GPS_TRACK → OUTAGE → RECOVERY | `m3_config.h:5-6` (25 mm), `main.c:47` (đưa vào cfg), `dr2d.c:108` (ds từ số xung), `dr2d.c:119-123` (gyro + cập nhật x,y), `dr2d.c:143-170` (chuyển trạng thái), `dr2d.c:156-160` (pre_x/pre_y + innovation) |
| 6 | 237 kiểm tra C + 12 bài Python | `tests/test_bench.c` (30), `tests/test_dr2d.c` (148), `tests/test_m3.c` (59), `tests/test_tools.py` (8 method), `tests/test_web_payload.py` (4 method); chạy chung ở `tools/build_m3.py:18-43` (`host-test`) |
| 7 | Ba cấu hình build TFT (live, selftest, tắt TFT) | `tools/build_m3.py:45-66` (profile + define), `build_m3.py:73-84` (tham số `--tft-f4ve`, `--no-tft`, `--tft-selftest`) |
| 8 | Kết quả kit 27/12: PCNT/TWAI OK, CAN hai chiều, web LIVE | `speed_node.h:282-296` (in `#CE437 ESP32 M3 INPUT=... PCNT=... TWAI=...`), `speed_node.h:297-330` (poll 50 ms: đọc xung, gửi 0x100, in CSV, gửi snapshot web), `speed_node.h:183-210` (CSV), `web_telemetry.h:141-152` (publish) |
| 9 | Replay M2: 201 mẫu, che 5 s, mốc 7.000 ms: pre 7,0008, sau 7,4945, innovation 0,4938 | Cơ chế tính: `dr2d.c:156-160` (`pre_x_m`, `pre_y_m`, `recovery_innovation_m = hypot(gps − pre)`); test tương đương trong repo: hàm `straight_recovery()` ở `tests/test_dr2d.c`. Bộ 201 mẫu là dữ liệu M2 cũ (24-25/12), không nằm trong repo GitHub |
| 10 | Bảng 6 ca: tuyến thẳng / chữ L, mask 5/10/20 s, DR2D so với giữ fix cuối | `tools/analyze.py:15-33` (quỹ đạo chuẩn giải tích), `analyze.py:36-46` (fixture, cố ý scale +1% và bias gyro +0,10 °/s), `analyze.py:49-102` (chạy `replay_runner.c` + tính sai số), `analyze.py:112-126` (in 6 ca) |
| 11 | Giới hạn: chưa có xe/bánh, 25 mm là giả định, CAN tự định nghĩa | `m3_config.h:3-6` (25 mm là quy ước, không phải đo), `m3_config.h:14-15` (`M3_CALIBRATED 0`), `dr2d.c:53-70` (cờ `DR_F_UNCALIBRATED`), `docs/WIRING_GUIDE_M3.md` |
| 12 | Kết luận phần chính | Tổng hợp; không có code riêng |
| 13 | Phụ lục A: bảng nối dây, nguồn, 120 Ω | `docs/WIRING_GUIDE_M3.md`; chân trong code: `speed_node.h:27-28` (GPIO25/26/32/27), `bxcan.c:29-38` (PB8/PB9 AF9), `hw.c:60-65` (PA2 USART2, PB11 USART3, PB6/PB7 I2C1), `tft_f4ve.c:51-62` (chân FSMC), `tft_f4ve.h:6-8` (320×240, chunk 256) |
| 14 | Phụ lục B: ID 0x100/0x200/0x201, DLC 8, timeout 200 ms, seq | `common/can_protocol.h:5-15` (ID, cờ, struct), `can_protocol.c:11-29` (encode/decode, chặn ID/DLC lạ), `common/wheel_rx.h:4` (200 ms), `wheel_rx.c:3-22` (stale, seq, resync, baseline, cộng dồn), `bxcan.c:43` (filter đúng ID) |
| 15 | Phụ lục C: PWM 20 Hz duty 50% ở GPIO27, PCNT đếm cạnh xuống ở GPIO32, 25 mm → 500 mm/s | `esp32_speed_ecu.ino:8-12` (`MM_PER_COUNT`, `PWM_TEST_HZ`), `speed_node.h:60-85` (PCNT + LEDC, `ledcAttach`/`ledcWrite` ở L82), `speed_node.h:154-167` (`readWheel`, công thức v ở L164), `speed_node.h:139-152` (`pause`/`resume`) |
| 16 | Phụ lục D: TFT ILI9341 FSMC 16-bit, self-test 27/12 | `tft_f4ve.c:46-70` (chân FSMC, BCR1, BTR1), `tft_f4ve.c:82` (`address16`, điểm sửa 28/12), `tft_f4ve.c:87-111` (chuỗi init 0x01, 0x3A, 0x36, 0x11, 0x29), `tft_f4ve.c:113-125` (`tft_rect_begin`: 0x2A, 0x2B, 0x2C), `tft_hud.c:316-327` (splash), `tft_hud.c:269-315` (HUD live Premium) |
| 17 | Phụ lục E: kế hoạch test tiếp theo (600 cạnh/30 s, ±90°, 500 khung, GPS 60 s) | `tools/analyze.py:129-174` (`rig` để hiệu chuẩn mm/xung), `tests/test_tft_driver_trace.c` (trace TFT), `tests/test_m3.c` (codec + wheel_rx), `docs/BENCH_TEST_PLAN.md` |
| 18 | Phụ lục F: hỏi đáp nhanh (CAN động cơ, PWM thay Hall, WAIT_FIX) | `common/can_protocol.h:5-7` (giao thức tự định nghĩa), `speed_node.h:60-85` (PWM thay Hall), `tft_hud.c:116-119` (tên trạng thái WAIT_FIX) |
| 19 | Phụ lục G: sơ đồ khối NoHall | `speed_node.h:27-29` (chân), `bxcan.c:28-45`, `hw.c:54-74`, `main.c:45-151` (vòng lặp chính) |
| 20 | Phụ lục G: sơ đồ hoạt động NoHall | `main.c:64-145` (thứ tự 20 Hz: CAN → GPS → IMU → DR → gửi/nhận → HUD → log), `speed_node.h:297-330` (vòng ESP32) |
| 21 | Phụ lục G: sơ đồ khối Hall | `esp32_speed_ecu.ino:5-7` (`INPUT_MODE_HALL 0/1`), `speed_node.h:60-79` (PCNT dùng chung cho Hall hoặc PWM), `speed_node.h:80-83` (chỉ chế độ PWM mới bật LEDC) |
| 22 | Phụ lục G: luồng hoạt động Hall | Giống NoHall trừ nguồn cạnh PCNT; DR không đổi: `dr2d.c:143-170` |

## 3. Hỏi đáp theo chủ đề (kèm chỗ trong code)

### A. PWM và PCNT

1. **PWM là gì?** Tín hiệu vuông hai mức: tần số 20 Hz (chu kỳ 50 ms), duty 50% (cao 25 ms, thấp 25 ms), mức logic 3,3 V. Code: `esp32_speed_ecu.ino:11-12` (`PWM_TEST_HZ 20`), `speed_node.h:82` (`ledcAttach(TEST_PIN, PWM_TEST_HZ, 14)` và `ledcWrite(TEST_PIN, 8192)`; 14 bit thì 8192/16384 = 50%).
2. **Xung đi đâu?** GPIO27 → jumper → GPIO32; PCNT đếm cạnh xuống: `speed_node.h:69-70` (`pcnt_channel_set_edge_action(channel, HOLD, INCREASE)`), lọc gai 1 µs ở `speed_node.h:73-75`.
3. **PCNT là gì?** Bộ đếm xung phần cứng của ESP32: unit + channel cấu hình ở `speed_node.h:60-79`, đọc bằng `pcnt_unit_get_count()` ở `speed_node.h:156`.
4. **Vì sao 20 Hz?** Chu kỳ điều khiển thiết kế 50 ms (`speed_node.h:29` `PERIOD = 50`, `speed_node.h:303`), nên mỗi giây 20 xung; với 25 mm/xung ra 20 × 25 = 500 mm/s = 50,0 cm/s, đúng số SPEED 50.0 CM/S trên kit.
5. **25 mm/xung ở đâu, đo chưa?** Là giả định demo (không có bánh/encoder): `esp32_speed_ecu.ino:8-9` (`MM_PER_COUNT 25.0f`, comment ghi rõ "assumed demo scale"), phía STM32 `m3_config.h:5-6` (`M3_MM_PER_COUNT 25.0`), đưa vào cfg `main.c:47`, dùng ở `dr2d.c:108`. Chưa hiệu chuẩn nên có cờ `DR_F_UNCALIBRATED` (`dr2d.h:21`, do `M3_CALIBRATED 0` ở `m3_config.h:14-15`). Muốn đo thật: `tools/analyze.py rig` (`analyze.py:129-174`).
6. **Tốc độ tính ra sao?** `speed_node.h:154-167`: `v = Δcount × MM_PER_COUNT × 1000 / dt_ms` (mm/s), chặn tối đa 32767 (int16). Ví dụ 1 xung trong 50 ms: 1 × 25 × 1000 / 50 = 500 mm/s.
7. **Sao không dùng Hall?** Không có Hall, nam châm hay động cơ, nên nhóm tạo xung PWM giả lập đúng đường tín hiệu (vào GPIO32) để kiểm chứng cả chuỗi PCNT → CAN → DR. `INPUT_MODE_HALL 0` ở `esp32_speed_ecu.ino:5-7`. Khi có Hall thật: bỏ jumper, nối OUT Hall vào GPIO32, kéo 3V3 qua 4,7 kΩ (nhánh B, chưa đo).
8. **PCNT đếm tràn thì sao?** Giới hạn ±30000 kèm `accum_count = 1` (`speed_node.h:62-66`), watch point ở `speed_node.h:76-77`; phía STM32 `wheel_rx.c:4-22` xử lý seq, wrap và rebase.
9. **`pause`/`resume` để làm gì?** `speed_node.h:139-152`: gõ `pause` + LF ở Serial để ngừng phát 0x100 (tiêm lỗi thử), `resume` phát lại kèm yêu cầu đồng bộ (`resetPending`).

### B. CAN 250 kbit/s và 3 khung

10. **250 kbit/s tính sao?** `bxcan.c:40`: prescaler 4 (BRP=3), TS1=12 (BS1 = 13 tq), TS2=1 (BS2 = 2 tq), SJW=1 → 16 tq/bit. PCLK1 = HSI16 = 16 MHz → tq = 4/16 MHz = 250 ns → bit = 16 × 250 ns = 4 µs → 250 kbit/s. ESP32 dùng `TWAI_TIMING_CONFIG_250KBITS()` ở `speed_node.h:91`.
11. **Khung nào, ID nào?** `common/can_protocol.h:5-7`: 0x100 Wheel (ESP32 → STM32), 0x200 Position (x, y), 0x201 NavStatus (yaw, speed, mode, flags, seq, age). Bố cục byte ở `can_protocol.h:11-15`, encode/decode ở `can_protocol.c:11-29` (luôn DLC 8; decode từ chối ID/DLC khác).
12. **Ai gửi, bao lâu một lần?** ESP32 gửi 0x100 mỗi 50 ms (`speed_node.h:303`, `sendWheel()` L170-181); STM32 gửi cặp 0x200 + 0x201 mỗi vòng 20 Hz (`main.c:118`, `bxcan.c:87-93`).
13. **Lọc ID thế nào?** `bxcan.c:43`: filter bank 0, mask `0x7ff`, `ID_WHEEL << 21`, loại RTR và IDE. ESP32 nhận tất cả (`speed_node.h:92` `TWAI_FILTER_CONFIG_ACCEPT_ALL`) rồi tự so ID (`speed_node.h:129-135`).
14. **Timeout 200 ms ở đâu?** `common/wheel_rx.h:4` (`WHEEL_TIMEOUT_MS 200u`), `wheel_rx.c:3` (`wheel_stale`). Khi stale: DR đánh `chain_ok = false` (`main.c:98`), speed gửi đi = 0 (`main.c:116`), HUD hiện `CAN STALE` (`tft_hud.c:137-140`).
15. **Chống trùng / đếm nhảy?** `wheel_rx.c:4-22`: bỏ seq trùng hoặc lệch ≥ 128; cờ `W_RESYNC` → lấy baseline; delta vượt ±8192 → baseline; đếm lùi khi không có `W_DIRECTION` → baseline; `total` cộng dồn có bão hòa int32; `missing` đếm gói mất.
16. **Mất gói thì sao?** Không gửi lại: single-shot, NART = 1 (`bxcan.c:37-40`), ESP32 một TX đang chờ (`speed_node.h:170-181`); seq giúp phát hiện thiếu (`wheel_rx.c:17`); quá 200 ms thì stale, không dùng xung cũ.

### C. DR2D và máy trạng thái

17. **`dr_step()` nhận gì?** `dr2d.h:35-44` (`DrInput`: seq, t_ms, enc_count, imu_ok, gz_mdps, gps_valid, mask, gps_age_ms, lat_e7, lon_e7); điền ở `main.c:100-102`.
18. **Công thức cập nhật?** `dr2d.c:105-124`: `ds = Δcount × meters_per_count` (L108); gyro trung bình hình thang `gz = (gz_prev + gz_now)/2 × 0.0005 − bias` (deg/s, L119), `turn = rad(gz × sign) × dt` (L120); `x += ds·cos(yaw + turn/2)`, `y += ds·sin(yaw + turn/2)` (L122-123); `yaw += turn`.
19. **Vì sao `yaw + turn/2`?** Xấp xỉ midpoint cho khoảng 50 ms vừa đi vừa quay.
20. **Máy trạng thái ở đâu?** `dr2d.c:143-170`: khởi tạo `DR_WAIT_FIX` (`dr2d.c:22-32`); nhận fix đầu → neo lat0/lon0, x = y = 0 → `DR_GPS_TRACK` (L143); mất fix hoặc bị mask → `DR_OUTAGE` (L151-152); fix mới được nhận lại → `DR_RECOVERY` (L155-163) rồi về `DR_GPS_TRACK` (L164, L170). Enum tên trạng thái ở `dr2d.h:9`, in tên ở `dr2d.c:185`.
21. **RECOVERY lưu gì?** `dr2d.c:156-160`: `pre_x_m`, `pre_y_m`, `pre_chain_ok`, `pre_uncertainty_m`, `recovery_innovation_m = hypot(gps − pre)`, `outage_ms`. Xuất dòng `#REC` ở `main.c:141-144`.
22. **Replay slide 9 (pre 7,0008 → 7,4945, innovation 0,4938) ở đâu?** Chạy trên cùng lõi `dr2d.c`; công thức innovation ở `dr2d.c:160`; test tương tự trong repo ở `straight_recovery()` (`tests/test_dr2d.c`). Bộ 201 mẫu là dữ liệu M2 cũ (ngoài repo).
23. **Bảng 6 ca slide 10 lấy ở đâu?** `tools/analyze.py replay`: sinh dữ liệu tổng hợp (`analyze.py:15-46`, cố ý cho scale +1% và bias gyro +0,10 °/s ở L44-46), biên dịch `tools/replay_runner.c` cùng `dr2d.c` (`L49-56`), tính sai số DR và kiểu "giữ fix cuối" (`L59-102`), lặp 5/10/20 s × tuyến thẳng/L (`L112-126`).
24. **Mask 5/10/20 s lúc chạy firmware thật nằm đâu?** `main.c:33-43` (`mask_at`), bật bằng `--mask-ms` khi build (`tools/build_m3.py:76-77`, define `M3_GPS_MASK_MS` ở `m3_config.h:20-22`). Mặc định `M3_GPS_MASK_MS = 0` nên không mask.
25. **Uncertainty tính sao?** `dr2d.c:125-131`: cộng dồn heuristic `|ds| × (wheel_frac + sin(min(unc, 90°)))`, không phải covariance. `quality` ở `dr2d.c:180-181` (GPS_ANCHOR / HEURISTIC / DEGRADED / NO_POSITION, enum `dr2d.h:10`).
26. **Các cờ lỗi?** `dr2d.h:11-24` (DR_F_*), đóng gói vào Nav.flags ở `main.c:112-114`.

### D. GPS và IMU

27. **GPS đọc ở đâu?** USART3 RX PB11 9600 (`hw.c:60-65`), ngắt đẩy vào ring buffer (`hw.c:34-46`), `gps_feed` gom dòng (`bench.c:53-60`), `parse()` kiểm checksum XOR + tách RMC (`bench.c:33-51`), đổi độ-ddmm.mmmm sang E7 (`bench.c:12-31`); dữ liệu tươi 2500 ms (`bench.h:7`, `bench.c:61`).
28. **Vì sao chỉ parse RMC?** RMC có đủ trạng thái A/V, vĩ độ, kinh độ, có checksum; các câu khác bị bỏ qua (`bench.c:44-46`). Test ở `tests/test_bench.c`.
29. **MPU6050 ở đâu?** I2C1 PB6/PB7 100 kHz (`hw.c:47-53`, `hw.c:61-62`). `imu_begin()` (`hw.c:116-123`) dò 0x68/0x69, đọc `WHO_AM_I` (0x75) phải ra 0x68, rồi ghi `PWR_MGMT_1` 0x6B = 1 (thức), `GYRO_CONFIG` 0x1B = 0 (±250 dps), `CONFIG` 0x1A = 6 (DLPF), `SMPLRT_DIV` 0x19 = 9. Đọc `GYRO_ZOUT` 0x47 ở `hw.c:125-128`; đổi mdps: `raw × 1000 / 131` (`bench.c:66-68`).
30. **Bias gyro?** `m3_config.h:8-9` (`M3_GYRO_BIAS_DPS 0.0`, chưa hiệu chuẩn), đưa vào cfg ở `main.c:48`; cờ `DR_F_UNCALIBRATED`.

### E. TFT và HUD (gồm câu chuyện 27-28/12)

31. **TFT nối kiểu gì?** FSMC 16-bit trên NE1: D0 PD14, D1 PD15, D2 PD0, D3 PD1, D4-D12 PE7-PE15, D13 PD8, D14 PD9, D15 PD10, D/C A18 = PD13, WR PD5, RD PD4, CS NE1 = PD7 (`tft_f4ve.c:51-62`). Thanh ghi: BCR1 = 0x1090, BTR1 = 0x0FF009F5 (`tft_f4ve.c:65-69`). `LCD_CMD` 0x60000000, `LCD_DATA` 0x60080000 (đầu `tft_f4ve.c`).
32. **Init màn ra sao?** `tft_poll()` (`tft_f4ve.c:87-111`): reset 0x01 (chờ 100 ms), 0x28, 0x3A = 0x55 (RGB565), 0x36 = 0x28 (MV=1 xoay ngang, BGR=1), 0x11 (chờ 150 ms), 0x29 (chờ 50 ms) → READY. Không blocking, mỗi lần poll làm một bước.
33. **Lỗi màn 28/12 sửa ở đâu?** `tft_f4ve.c:82`: `address16(v)` gửi 2 giao dịch (byte cao rồi byte thấp) cho mỗi tọa độ, thành ra mỗi trục có đủ 4 giao dịch halfword như SmartT (start_H, start_L, end_H, end_L). `tft_rect_begin()` (`tft_f4ve.c:113-125`) ghi 0x2A (CASET), 0x2B (PASET), 0x2C (RAMWR); pixel vẫn 1 halfword RGB565. `tests/test_tft_driver_trace.c` assert mỗi 0x2A/0x2B có đủ 4 tham số. Bằng chứng kit: `docs/EVIDENCE_BRINGUP_20261228.md`.
34. **HUD vẽ kiểu gì?** `tft_hud.c`: chia màn thành tile 16×16 (20×15 = 300 tile, `L166-169`), bitmap dirty (`L189`); `tft_hud_poll()` (`L349-375`) mỗi lần vẽ đúng 1 tile (≤ 256 px = `TFT_CHUNK_PIXELS`, `tft_f4ve.h:8`) qua `tft_rect_begin` + `tft_pixels`; `main.c:90` chỉ gọi khi còn ≥ 5 ms trước tick kế; không có framebuffer.
35. **Chữ to, thẻ, layout ở đâu?** `live_tile()` (`tft_hud.c:269-315`: header, mode chip, SPEED scale 5, thẻ GPS/CAN/WHEEL, X/Y/YAW/COUNT, footer SRC), `splash_tile()` (`L316-327`), glyph 5×7 (`L27-65`), formatter chuẩn 10 hàng × 26 cột (`L121-161`), dirty theo hàng (`latch()` L328-340).
36. **SPEED 50.0 CM/S lấy từ đâu?** `tft_hud.c:147-149` (đổi mm/s → cm/s 1 chữ số), dữ liệu từ snapshot `main.c:125-132`.
37. **Selftest TFT bật sao?** `tools/build_m3.py:82` (`--tft-selftest` → define `CE437_TFT_SELFTEST`); `tft_hud.c:351-357` giữ splash mãi; splash vẽ ở `tft_hud.c:316-327`.

### F. Wi-Fi / MQTT / web

38. **Web task có làm chậm vòng 20 Hz không?** Không: task riêng chạy core 0 (`web_telemetry.h:173`), nhận snapshot qua queue overwrite (`web_telemetry.h:58`, gọi từ `speed_node.h:323`), publish ~2 Hz (`web_telemetry.h:141-152`; `WEB_PUBLISH_MS = 500` ở `esp32_speed_ecu.ino:23-24`), topic `greenyb/ce437/23521100/telemetry` (`web_telemetry.h:23`), broker `broker.hivemq.com:1883` (`L21-22`), JSON ở `telemetry_web_payload.h:41`, QoS 0, retain false (`web_telemetry.h:150`), snapshot cũ quá 200 ms thì bỏ (`L24`).
39. **Mất Wi-Fi thì sao?** `networkWorker()` (`web_telemetry.h:71-158`) tự thử lại có backoff 2 → 30 s; không ảnh hưởng CAN/CSV.

### G. Kiểm thử và build

40. **237 kiểm tra C nằm đâu?** `tests/test_bench.c` (30: NMEA/CSV), `tests/test_dr2d.c` (148: DR2D), `tests/test_m3.c` (59: codec CAN, wheel_rx, tích hợp, local origin); chạy chung trong `tools/build_m3.py:18-43` (`host-test`). 12 method Python: `tests/test_tools.py` (8) và `tests/test_web_payload.py` (4).
41. **Trace test TFT kiểm gì?** `tests/test_tft_driver_trace.c`: chạy đúng `tft_f4ve.c` + `tft_hud.c` trên bus giả lập, kiểm thứ tự lệnh init, mỗi 0x2A/0x2B phải đủ 4 tham số (từ chối framing cũ 2 bước), cửa sổ nằm trong 320×240, mỗi lần ghi ≤ 256 px. Không kiểm điện/quang.
42. **Ba cấu hình build?** `tools/build_m3.py:45-66`: `firmware` mặc định TFT live (`f407ve_tft`), `--tft-selftest` (`f407ve_tft_selftest`), `--no-tft` (`f407ve`); thêm `--loopback`, `--local-origin`, `--mask-ms` cho kịch bản chẩn đoán; mỗi profile một thư mục build riêng (`L46-51`).
43. **`--local-origin` để làm gì?** `build_m3.py:75`, `m3_config.h:17-18`: chạy trong nhà, không dùng GPS, lấy (0,0) làm gốc giả để demo DR; `local_origin.h`, seed ở `main.c:104-107`.
44. **Vì sao 20 Hz?** `main.c:15` (`PERIOD 50u`); chống dồn mẫu ở `main.c:85-94`, phía ESP32 ở `speed_node.h:303-305`.

### H. Câu hỏi khó và câu trả lời trung thực

- **"Số này đo thật hay mô phỏng?"** Sáu ca slide 10 là synthetic host (`tools/analyze.py`); 237 check là host test; kit 27/12 mới có CAN/Wi-Fi/web/self-test TFT; 28/12 TFT live + HUD Premium đã chạy trên kit (`docs/EVIDENCE_BRINGUP_20261228.md`); GPS ngoài trời, hiệu chuẩn gyro, sai số DR thực địa vẫn "CHỜ ĐO THỰC TẾ".
- **"25 mm/xung lấy ở đâu?"** Giả định demo, chưa hiệu chuẩn; muốn chuẩn dùng `tools/analyze.py rig`.
- **"Sao tin CAN nhận được?"** Hai node; ACK tầng link chỉ có thể từ node kia, nhưng vẫn không phải xác nhận cấp ứng dụng (`bxcan.c:93` ghi rõ "enqueued, NOT proof that peer received").
- **"Sao ghép 0x200 và 0x201 rời?"** 0x200 không có seq, không được coi là một cặp nguyên tử (`main.c:122-124`, `speed_node.h:184`); mỗi bản tin có tuổi riêng.
- **"Mất GPS 20 s thì sao?"** Vào OUTAGE, DR tiếp tục bằng xung + gyro; có fix mới → RECOVERY lưu pre_x/pre_y + innovation rồi snap (`dr2d.c:155-170`); nếu chain đứt (timeout, IMU lỗi, time gap) thì bật cờ `HEADING_LOST`/`PATH_LOST` (`dr2d.h:19-20`).
- **"Phần TFT không có trên slide (sửa 28/12)?"** Kể ngắn: 27/12 self-test đúng; 28/12 HUD live bị loạn; test màn theo driver SmartT đúng 14/14 → chốt lỗi code; sửa `address16` (0x2A/0x2B đủ 4 byte); sau đó làm HUD Premium tiled. Chỗ: `tft_f4ve.c:82`, `tft_f4ve.c:113-125`, `tft_hud.c:163-375`, `docs/EVIDENCE_BRINGUP_20261228.md`.

## 4. Số liệu nào từ đâu

| Con số trên slide | Nguồn | Ghi chú |
|---|---|---|
| 237 kiểm tra C, 12 bài Python | `tests/*`, `tools/build_m3.py:18-43` | host test, không phải đo kit |
| 6 ca mask 5/10/20 s (slide 10) | `tools/analyze.py:15-126` | synthetic host; scale +1%, bias gyro +0,10 °/s |
| Innovation 0,4938 m (slide 9) | replay M2, 201 mẫu, che 5 s | cùng lõi `dr2d.c`; test tương đương `tests/test_dr2d.c` |
| SPEED 50.0 CM/S, COUNT trên kit | `speed_node.h:154-167`, `tft_hud.c:147-149` | 20 Hz × 25 mm giả định = 500 mm/s |
| PCNT/TWAI OK, Wi-Fi/MQTT, web LIVE | `speed_node.h:282-296`, `web_telemetry.h:141-152` | log Serial, xem `docs/EVIDENCE_BRINGUP_20261227.md` |
| TFT live + HUD Premium (28/12) | `docs/EVIDENCE_BRINGUP_20261228.md` | nạp bằng STM32CubeProgrammer, verify PASS |

## 5. Trả lời nhanh 10 giây

- "Xung PWM tạo ở đâu?" → `esp32_speed_ecu/speed_node.h:82` (LEDC 20 Hz, 14-bit, 50%) ở GPIO27; PCNT đếm ở GPIO32 (`L60-79`).
- "Đổi xung ra mm ở đâu?" → `speed_node.h:164` và `dr2d.c:108`; hằng số `m3_config.h:6`.
- "Cập nhật x, y ở đâu?" → `dr2d.c:122-123`.
- "Máy trạng thái ở đâu?" → `dr2d.c:143-170`.
- "Khung CAN định nghĩa ở đâu?" → `common/can_protocol.h:5-15`; codec `common/can_protocol.c:11-29`.
- "Quá 200 ms không có xung thì sao?" → `common/wheel_rx.h:4`, `wheel_rx.c:3`.
- "Lỗi màn 28/12 sửa ở đâu?" → `tft_f4ve.c:82` (address16) và `tft_f4ve.c:113-125` (0x2A/0x2B).
- "Chỗ gửi web?" → `web_telemetry.h:141-152`.
- "Test ở đâu?" → `tests/` và `tools/build_m3.py:18-43`.
