# CE437 M3: sổ tay hiểu toàn bộ đồ án

Tài liệu này viết cho chính người học: đọc từ trên xuống là hiểu đồ án từ bài toán, phần cứng, sơ đồ khối, đường đi của dữ liệu, từng file code, cho tới web và số liệu. Khi thầy hỏi "cái này nằm ở đâu", mở kèm `CE437_CodeMap_VanDap.md` (bảng slide → file:line, 44 câu hỏi đáp); khi cần lời nói theo slide, mở `CE437_Notes_ThuyetTrinh.md`.

Số dòng và số liệu tính theo repo `CE437-M3-NoHall` (bản final 28/12/2026, commit `c46f7d5`). Gốc repo: https://github.com/GreeenyB/CE437-M3-NoHall . Web: https://greenyb.cv/ce437/

---

## 0. Tóm tắt 60 giây (đọc trước khi vào phòng)

**Bài toán.** Ước lượng quỹ đạo 2D của thiết bị khi GPS bị gián đoạn: lúc có GPS thì neo theo GPS, lúc mất GPS thì tự tính tiếp (dead reckoning, gọi tắt là DR2D) bằng số xung bánh và góc quay gyro.

**Cách làm: hai ECU nói chuyện qua CAN Classic 250 kbit/s.**

- **ESP32 = ECU tốc độ.** Không có cảm biến Hall hay động cơ, nên ESP32 tự tạo xung PWM 20 Hz, duty 50% ở GPIO27, nối jumper sang GPIO32; bộ đếm phần cứng PCNT đếm cạnh xuống; cứ 50 ms tính `v = Δcount × 25 mm × 1000 / Δt_ms`, gửi khung CAN `0x100` (count, speed, seq, flags).
- **STM32F407VET6 = ECU định vị.** Đọc GPS NEO-6M (USART3 9600, câu NMEA RMC), đọc MPU6050 (I2C1, gyro trục Z), nhận khung `0x100`. Cứ 50 ms gọi lõi `dr_step()` (file `dr2d.c`): cộng `ds = Δcount × k` theo hướng `yaw`, cộng góc gyro vào `yaw`, quản lý 4 trạng thái `WAIT_FIX → GPS_TRACK → OUTAGE → RECOVERY`. Kết quả gửi ngược lên CAN `0x200` (x, y) và `0x201` (yaw, speed, mode, flags, seq, tuổi GPS), đồng thời vẽ HUD lên màn TFT ILI9341 (FSMC 16-bit) và ghi CSV ra UART (USART2 115200).
- **ESP32 nhận `0x200/0x201`, đẩy Wi-Fi/MQTT khoảng 2 Hz** lên broker `broker.hivemq.com:1883`, topic `greenyb/ce437/23521100/telemetry`, schema `ce437.m3.v1`; trang web tại `greenyb.cv/ce437/` nghe WSS `:8884/mqtt` để hiện số và vẽ quỹ đạo.

**Kết quả đã có bằng chứng.** 237 kiểm tra C (30 + 148 + 59) và 12 bài Python trên host đều đạt; 6 ca replay (che GPS 5/10/20 s, tuyến thẳng và chữ L) cho sai số DR2D nhỏ hơn "giữ nguyên vị trí fix GPS cuối"; trên kit 27/12: hai ECU trao đổi CAN hai chiều, Wi-Fi/MQTT/web báo LIVE, TFT hiện self-test; ngày 28/12 sửa lỗi cửa sổ lệnh `0x2A/0x2B` của TFT, HUD live hiện đúng, sau đó làm lại giao diện HUD Premium. Các số về GPS ngoài trời, hiệu chuẩn gyro, sai số quỹ đạo thực địa vẫn để "CHỜ ĐO THỰC TẾ" (không bịa số).

**Nhánh Hall (B)** chỉ là phương án thay nguồn xung PWM bằng cảm biến Hall + nam châm; chưa lắp, chưa đo.

---

## 1. Cấu trúc repo và bản đồ tài liệu

```
CE437-M3-NoHall/
├─ README.md               Tổng quan, kết quả, cách chạy
├─ bao-cao/                Báo cáo DOCX/PDF, slide PPTX, lời thuyết trình, bản đồ code, sổ tay này
├─ firmware/
│  ├─ README.md            Hướng dẫn gói firmware
│  ├─ CE437_M3_CAN_DR_NoHall_WiFi_TFT_v2.zip   Gói firmware chính thức (78 mục)
│  ├─ diagnostics/         CE437_TFT_SCREEN_TEST_F407VE_20261228.zip (firmware test màn độc lập)
│  └─ source/
│     ├─ START_HERE_NOHALL.md, HUD_FIX_FLASH_FIRST.md, CE437_HUD_DESIGN.md
│     ├─ previews/         6 ảnh HUD mô phỏng trên host
│     ├─ CE437_M3_CAN_DR/  Mã nguồn chính (STM32 + ESP32 + common + tests + tools + docs)
│     └─ CE437_Bench_F407VE/  Mốc M1 (bench thu tín hiệu, bản cũ để tham chiếu)
├─ web/                    Web dashboard v5.1.1 đang deploy (HTML/CSS/JS tĩnh, assets, fonts)
├─ diagrams/               4 sơ đồ v3 × (SVG/PDF/PNG) + 2 sơ đồ hoạt động bản _dark + README
├─ blender/                Scene 3D v3 (.blend A/B) + script + README
└─ docs/                   WIRING_GUIDE_M3, VERIFICATION_M3_V2, EVIDENCE 27/12, EVIDENCE 28/12, README
```

Ghi nhớ 3 file "dẫn đường":

- `bao-cao/CE437_Notes_ThuyetTrinh.md`: lời nói theo từng slide (22 đoạn).
- `bao-cao/CE437_CodeMap_VanDap.md`: bảng slide → file:line, 44 câu hỏi đáp, nguồn số liệu.
- `docs/EVIDENCE_BRINGUP_20261227.md` và `..._20261228.md`: bằng chứng chạy trên kit.

---

## 2. Phần cứng, chân nối, nguồn

### 2.1 STM32F407VET6 (ECU định vị, board F4VE V2.0)

- Chip: STM32F407VET6, LQFP100, 512 KB Flash, 128 KB RAM (112+16), Cortex-M4; chạy **HSI 16 MHz** (không cần thạch anh/PLL).
- **GPS NEO-6M**: GPS TX → **PB11** (USART3 RX, 9600 8N1), GND chung; 3V3/GND theo breakout.
- **MPU6050**: SCL ↔ **PB6**, SDA ↔ **PB7** (I2C1, 100 kHz, open-drain), địa chỉ 0x68 (AD0 nối GND).
- **CAN1**: PB8 = RX, PB9 = TX (AF9) → module **SN65HVD230 #1** (CTX←PB9, CRX→PB8, VCC 3V3 của board định vị).
- **Log CSV**: PA2 = USART2 TX, 115200 8N1 → PL2303HX → PC (PL2303 chỉ nối RXD và GND, không dùng nguồn).
- **TFT ILI9341 3.2"**, shield cắm header J1, **FSMC 16-bit, NE1**: D0 PD14, D1 PD15, D2 PD0, D3 PD1, D4-D12 PE7-PE15, D13 PD8, D14 PD9, D15 PD10; D/C = A18 (PD13); WR = PD5; RD = PD4; CS = NE1 (PD7). Không dây SPI, không điều khiển touch/đèn nền.
- **Nạp**: ST-Link qua SWDIO PA13, SWCLK PA14, NRST, GND; BOOT0 = 0. VTref của ST-Link chỉ để cảm nhận điện áp.

### 2.2 ESP32 (ECU tốc độ, ESP32 DevKit classic, Arduino-ESP32 3.3.11)

- **PWM** GPIO27 (LEDC 20 Hz, 14-bit, duty 50%) → jumper → **GPIO32** (chân PCNT đếm cạnh xuống).
- **TWAI**: GPIO25 = TX, GPIO26 = RX → module **SN65HVD230 #2** (CTX←GPIO25, CRX→GPIO26, VCC 3V3 của board tốc độ).
- USB Serial 115200 (UART0) để log CSV, nhận lệnh `pause`/`resume`; Wi-Fi dùng radio nội bộ (không thêm GPIO).

### 2.3 Nguồn và bus CAN

- Mỗi board cấp nguồn **USB 5 V riêng** (có thể là bộ nạp 2 cổng USB ≥ 2 A); **chỉ chung GND**, không nối 3V3–3V3 hay 5V–5V giữa hai board.
- Hai SN65HVD230: **CANH ↔ CANH, CANL ↔ CANL**; mỗi module 6 chân có sẵn **120 Ω** (mã 121) → tắt toàn bộ nguồn đo H–L ≈ **60 Ω** là tiêu chí kiểm tra (không phải số đo đã làm).
- Tốc độ CAN **250 kbit/s**; cả hai ECU không dùng chung clock (CAN tự đồng bộ theo bit, mỗi node tự tính timing bằng thạch anh/clock của nó).

### 2.4 Vì sao thiết kế như vậy

- **Tách 2 ECU**: bài toán "truyền dữ liệu qua bus" và "định vị" tách nhau rõ ràng; ESP32 giỏi Wi-Fi và có PCNT phần cứng, STM32 giỏi thanh ghi/FSMC và chạy thuật toán; hai bên nói chuyện qua một giao thức CAN do nhóm tự định nghĩa.
- **Dùng PWM thay Hall**: nhóm không có xe/bánh/động cơ/nam châm, nên ESP32 tự tạo xung điện đúng tần số thiết kế (20 Hz) để kiểm chứng cả đường: PCNT → CAN → DR2D → HUD/web. "25 mm/xung" là **quy ước demo**, không phải quãng đường đo.
- **Không dùng HAL/CubeMX**: toàn bộ thanh ghi viết trực tiếp (RM0090), build bằng `arm-none-eabi-gcc` + Makefile/script; số liệu build nhỏ (text ~24 KB cho TFT live).

---

## 3. Từng sơ đồ khối và sơ đồ hoạt động

### 3.1 Bộ file sơ đồ (thư mục `diagrams/`)

| Tên | Nội dung | Bản |
|---|---|---|
| `CE437_M3_so_do_khoi_noHall` | Kiến trúc hệ thống nhánh A (NoHall, dùng PWM) | SVG/PDF/PNG |
| `CE437_M3_so_do_khoi_Hall` | Kiến trúc nhánh B (Hall thay PWM) | SVG/PDF/PNG |
| `CE437_M3_so_do_hoat_dong_noHall` | Trình tự hoạt động nhánh A | SVG/PDF/PNG + `_dark` |
| `CE437_M3_so_do_hoat_dong_Hall` | Trình tự hoạt động nhánh B | SVG/PDF/PNG + `_dark` |

Bản `_dark` (nền tối) dùng cho web dark mode; web dùng 8 PNG tên chữ thường `ce437_*` trong `web/assets/`. Sơ đồ vẽ trắng đen kiểu kỹ thuật; chữ dùng Arial/Liberation Sans.

### 3.2 Sơ đồ khối NoHall (trang 19 slide), đi từng khối

1. **TÍN HIỆU ĐỊNH VỊ**: GPS NEO-6M (UART 9600, TX→PB11/USART3_RX; 3V3/GND theo breakout) và MPU6050 (I2C1 0x68, SCL→PB6, SDA→PB7, AD0→GND).
2. **ECU ĐỊNH VỊ: STM32F407VET6** (LQFP100, 512 KB Flash, HSI16): khối **DR2D** nhận `RMC + gyro Z + Δcount` xuất `x, y, yaw, trạng thái, độ bất định heuristic`; **bxCAN1** PB8 RX / PB9 TX.
3. **CAN CLASSIC 11-bit, DLC 8, 250 kbit/s**: hai module SN65HVD230 (#1 CTX←PB9, CRX→PB8; #2 CTX←GPIO25, CRX→GPIO26); trên bus có `0x100 WheelSpeed 20 Hz` (ESP32 → STM32) và cặp `0x200 Position + 0x201 NavStatus 20 Hz` (STM32 → ESP32); H↔H, L↔L; 3V3/GND lấy cục bộ từ mỗi board; 120 Ω onboard mỗi đầu, không thêm R; tắt nguồn đo H–L ≈ 60 Ω.
4. **ECU TỐC ĐỘ: ESP32 DevKit** (classic, USB Serial 115200): PCNT GPIO32 đếm cạnh xuống + lọc glitch, `Δcount × k / Δt → mm/s`; TWAI GPIO25/26; Wi-Fi tích hợp.
5. **NGUỒN XUNG A (mặc định, giả lập)**: LEDC PWM GPIO27 20 Hz 50%, jumper 27 → 32, không Hall/nam châm; ghi chú "25 mm/xung là quy ước, không đo quãng đường".
6. **HIỂN THỊ TẠI BÀN (shield trên STM32)**: TFT ILI9341 3.2" FSMC 16-bit; PD/PE → D0…D15; CS = PD7, RS = PD13 (A18), WR = PD5, RD = PD4; không thêm dây SPI; self-test dải màu và chữ; HUD hiển thị trạng thái.
7. **TÙY CHỌN NẠP & GHI LOG**: ST-LINK/V2 (SWDIO PA13, SWCLK PA14, NRST, GND; VTref chỉ cảm nhận nguồn); PL2303HX (PA2 TX → RXD, GND; CSV 115200 8N1).
8. **TELEMETRY (radio nội bộ ESP32)**: ESP32 → `broker.hivemq.com:1883`, JSON khoảng 2 Hz, QoS 0, không retain; topic `greenyb/ce437/23521100/telemetry`; schema `ce437.m3.v1`; broker → WSS `:8884/mqtt` → trình duyệt tại `greenyb.cv/ce437/`. USB Serial ESP32 → PC là đường log dự phòng.
9. **NGUỒN & PHẠM VI**: USB 5 V cấp riêng từng board (có thể cùng một bộ nguồn 2 ngõ ra), chỉ chung GND; không nối 3V3/5V giữa board.

### 3.3 Sơ đồ khối Hall (trang 21 slide)

Giống 100% sơ đồ NoHall, chỉ thay khối **NGUỒN XUNG B (tùy chọn, chưa đo)**: Hall + nam châm; OUT → GPIO32, GND; OUT kéo 4,7 kΩ lên 3V3; DRV5033 cấp 3V3, A3144 rời cấp 5 V; tháo jumper 27 → 32 (GPIO27 không dùng). Phần này **chưa lắp, chưa đo**, không được dùng làm bằng chứng thực nghiệm.

### 3.4 Sơ đồ hoạt động NoHall (trang 20 slide), đi từng bước

Sơ đồ chia hai cột: **01 STM32F407VET6 (định vị)** và **02 ESP32 DevKit (đo xung)**, ở giữa là **BUS: hai SN65HVD230, CAN Classic 11-bit 250 kbit/s DLC 8, hai ECU không đồng bộ clock**.

1. **Khởi động STM32 (HSI16)**: mở GPS (RMC: PB11/9600), I2C1 PB6/PB7 cho MPU6050 (0x68, AD0 thấp), bxCAN1 PB8/PB9 lọc ID `0x100`, PA2 log 115200, FSMC16 khởi tạo ILI9341 (splash/self-test không chờ GPS).
2. **Khởi động ESP32 (nguồn xung A)**: mở PCNT, TWAI, LEDC 20 Hz duty 50% GPIO27 → jumper → GPIO32; TWAI TX GPIO25 / RX GPIO26 250 kbit/s; USB Serial 115200; Wi-Fi/MQTT chạy tác vụ riêng, có reconnect.
3. **Lặp mỗi 50 ms phía STM32**: kiểm độ tươi RMC (checksum đúng, status A, tuổi fix ≤ 2.500 ms); lấy gyro Z trừ bias; dùng `Δcount cộng dồn × k` và góc gyro để ước lượng x, y cục bộ; tuổi xung ≥ 200 ms thì **stale**, không tích phân tốc độ cũ; khi reset/nối lại thì lấy count mới làm mốc (baseline), bỏ quãng không biết.
4. **Lặp mỗi 50 ms phía ESP32**: tính `v = Δcount × k / Δt` (k = 25 mm/xung chỉ là quy ước demo); gửi `0x100`: count i32, speed i16 (mm/s), seq u8, flags u8; nhận `0x200` và `0x201`, kiểm tuổi riêng từng khung; `0x200` không có seq nên hai khung không phải một cặp nguyên tử.
5. **Bốn trạng thái DR2D**:
   - `WAIT_FIX`: chưa có fix hợp lệ, không công bố x/y.
   - `GPS_TRACK`: fix hợp lệ neo vị trí; giữa các fix thì DR.
   - `OUTAGE`: GPS mất, quá hạn hoặc bị mask → DR; "bất định có thể tăng" (chỉ báo heuristic).
   - `RECOVERY`: lưu `pre_x/pre_y` và innovation trước khi cập nhật theo fix, rồi quay lại `GPS_TRACK`, tiếp tục chu kỳ 50 ms.
6. **Đầu ra STM32**: TFT tại bàn (HUD lấy snapshot nhịp 250 ms, vẽ từng phần lúc rảnh); PA2 → PL2303HX → PC: CSV, `#NMEA`, `#REC`, `#DIAG`. Replay/hold-last chỉ chạy trên host để so sánh, không coi là số đo thực địa.
7. **Đầu ra ESP32**: snapshot → Wi-Fi → broker → web (khoảng 2 Hz).

### 3.5 Sơ đồ hoạt động Hall (trang 22 slide)

Y hệt NoHall, chỉ đổi bước khởi động nguồn xung: OUT Hall → GPIO32, kéo lên 3V3; không nối GPIO27 (chưa đo).

### 3.6 Chú thích trên sơ đồ cần đọc đúng

- Trên sơ đồ khối v3 còn câu "Chưa xác nhận HUD live trên kit sau bản sửa" (trạng thái 27/12). Ngày 28/12 HUD live đã được sửa và xác nhận hiển thị đúng, ghi ở `docs/EVIDENCE_BRINGUP_20261228.md`.
- "20 Hz", "2 Hz", "200 ms", "2500 ms" là **chu kỳ/ngưỡng thiết kế**, không phải jitter hay RTT đã đo trên kit.
- "Bất định có thể tăng" chỉ là mô tả heuristic cộng dồn, không phải sai số đã đo thực địa.
- "25 mm/xung", "50.0 cm/s" là quy ước demo từ 20 Hz × 25 mm.

---

## 4. Luồng dữ liệu từ lúc bật nguồn đến lúc web hiện số

1. **ESP32 `begin()`**: Serial 115200 → `startCounter()` (PCNT ±30000, lọc glitch 1 µs, LEDC 20 Hz 14-bit duty 50%) → `startCan()` (TWAI 250 kbit/s, nhận tất cả) → in `#CE437 ESP32 M3 INPUT=PWM PCNT=OK TWAI=OK` → in dòng tiêu đề CSV → `ce437_web::start()` (task mạng core 0, prio 1, stack 8192).
2. **ESP32 `poll()` chạy liên tục**: `serviceCAN()` xử lý alert (tx_ok/tx_fail/bus-off) và đọc 0x200/0x201; `commandPoll()` nghe Serial `pause`/`resume`; mỗi 50 ms: `readWheel()` (đọc PCNT, tính speed) → `sendWheel()` gửi 0x100 → `emitCSV()` in một dòng CSV → đẩy snapshot sang queue cho task web; `delay(1)`.
3. **STM32 `main()` khởi tạo**: `hw_init()` (chuyển HSI16, USART2 PA2 115200, USART3 PB11 9600 + ngắt RX, I2C1 PB6/PB7 100 kHz, SysTick 1 ms) → `dr_init()` với `meters_per_count = 25 mm / 1000`, bias 0, heading0 0, calibrated false → `can_begin()` (250 kbit/s, lọc đúng ID 0x100) → `tft_init()`, `tft_hud_init()` (splash) → in header.
4. **Vòng STM32** (lặp vô hạn): đọc ký tự GPS từ ring buffer → `gps_feed()` ghép câu → `parse()` kiểm checksum RMC; `can_service()`/`can_wheel()` → `wheel_ingest()` (seq, resync, baseline, timeout 200 ms); thử khởi tạo MPU6050 mỗi 1 s nếu chưa có; khi đến tick 50 ms: `wheel_stale()`, `imu_z()` đọc gyro Z, dựng `DrInput`, gọi `dr_step()`, gửi `0x200/0x201` (`can_nav_pair`), cập nhật snapshot HUD mỗi 250 ms, ghi dòng CSV, in `#REC` khi recovery, `#DIAG` mỗi 1 s.
5. **Thời gian rảnh** giữa hai tick: nếu còn ≥ 5 ms trước tick kế thì gọi `tft_poll()` (init màn) và `tft_hud_poll()` vẽ đúng 1 tile 16×16.
6. **Task web ESP32**: khi Wi-Fi OK và MQTT connected thì mỗi 500 ms lấy snapshot mới nhất (bỏ nếu cũ > 200 ms) → `formatPayload()` ra JSON → `mqtt.publish(topic)` QoS 0, không retain. Mất Wi-Fi/MQTT thì tự thử lại có backoff 2 → 30 s.
7. **Web**: trình duyệt nối WSS tới broker, nhận JSON `ce437.m3.v1`, hiện số, vẽ quỹ đạo; LIVE khi có gói hợp lệ gần đây, quá 5 s không có thì OFFLINE. Web chỉ nghe, không gửi lệnh.

---

## 5. Giải thích từng file code

Đường dẫn gốc: `firmware/source/CE437_M3_CAN_DR/`. Số dòng theo bản đã lọc comment 28/12.

### 5.1 `common/` (dùng chung 2 phía)

| File | Vai trò | Điểm cần nhớ |
|---|---|---|
| `common/can_protocol.h` | Định nghĩa 3 khung CAN, cờ, struct | `ID_WHEEL 0x100`, `ID_POSITION 0x200`, `ID_NAV 0x201` (L5-7); cờ `W_VALID=1`, `W_DIRECTION=2`, `W_RESYNC=4` (L8-10); `Wheel{count i32, speed i16, seq u8, flags u8}`, `Position{x,y i32}`, `Nav{yaw i16, speed i16, mode, flags, seq, age}` (L11-13) |
| `common/can_protocol.c` | Encode/decode little-endian | `wheel_encode` L11, `position_encode` L14, `nav_encode` L15; decode kiểm đúng ID và DLC = 8 (L18-29) |
| `common/wheel_rx.h` | Cấu trúc bộ nhận xung + timeout | `WHEEL_TIMEOUT_MS 200u` (L4); trạng thái `RX_IGNORED/RX_BASELINE/RX_DELTA/RX_INVALID`; `WheelRx` giữ `total` (count tích luỹ), `last_ms`, `seq`, `missing`, `rebase`, `ignored` |
| `common/wheel_rx.c` | Chuẩn hoá xung từ 0x100 | `wheel_stale()` L3 (quá 200 ms); `wheel_ingest()` L4-22: bỏ nếu cờ valid=0; seq trùng hoặc lệch ≥ 128 bỏ; `W_RESYNC` → baseline; delta ngoài ±8192 → baseline; đếm lùi khi không có `W_DIRECTION` → baseline; cộng `total` bão hoà int32; đếm `missing` |

### 5.2 `esp32_speed_ecu/` (ECU tốc độ)

| File | Vai trò | Điểm cần nhớ |
|---|---|---|
| `esp32_speed_ecu.ino` | Wrapper Arduino + các define | `INPUT_MODE_HALL 0` (NoHall, L3-5); `MM_PER_COUNT 25.0f` (L6-7); `PWM_TEST_HZ 20` (L9-10); `ENABLE_OLED 0`; `WEB_ENABLE 1`, `WEB_PUBLISH_MS 500` (L20-21); SSID/password để placeholder `YOUR_WIFI_SSID`; `setup()` gọi `speed_node::begin()`, `loop()` gọi `speed_node::poll()` |
| `speed_node.h` | Toàn bộ logic ESP32 (~325 dòng) | Chân: `CAN_TX 25`, `CAN_RX 26`, `HALL_PIN 32`, `TEST_PIN 27` (L27-28); `PERIOD 50`, `NAV_EXPIRY 200` (L29); `startCounter()` L60 (PCNT L62-79 + `ledcAttach/ledcWrite` L82); `startCan()` L88 (TWAI 250K L91); `serviceCAN()` L100 (alert + đọc 0x200/0x201 L127-133); `commandPoll()` L137 (pause/resume); `readWheel()` L152 (công thức speed ở L162); `sendWheel()` L168 (đóng gói 0x100 L170); `emitCSV()` L181; `begin()` L277; `poll()` L292 (tick 50 ms L298-300, gửi web L317) |
| `web_telemetry.h` | Task Wi-Fi/MQTT riêng | `BROKER broker.hivemq.com` (L20), `PORT 1883`, `TOPIC greenyb/ce437/23521100/telemetry` (L22), `MAX_SAMPLE_AGE_MS 200` (L23); `submit()` L57 ghi đè snapshot vào queue; `networkWorker()` L70-157: máy trạng thái WiFi/MQTT, backoff, keepalive 15 s, buffer MQTT 512 B, publish mỗi 500 ms (L140-151), bỏ gói cũ > 200 ms; `start()` L159; tạo task core 0 prio 1 stack 8192 (L171); `reportStatus()` in các dòng `#WEB ...` |
| `telemetry_web_payload.h` | Đóng gói JSON telemetry | `TelemetrySnapshot` (L12-18); `formatPayload()` L38-68: schema `ce437.m3.v1`, `src:"esp32"`, `branch: noHall/Hall`, `t_ms`, `seq`, `mode`, `x_mm`, `y_mm`, `yaw_mrad`, `speed_mm_s`, `enc_count`, `gps_fix`, `gps_age_ms`, `can_ok` (= xy_fresh && nav_fresh, mỗi khung < 200 ms), `wheel_valid`, `unc_cm: null`, `flags`; trường không hợp lệ ghi `null`; payload tối đa 400 B |
| `ESP32_NOTES.md` | Ghi chú vận hành phía ESP32 | Header CSV, pause/resume, cờ valid, cách kiểm |

### 5.3 `stm32_nav_ecu/include/` (header)

| File | Vai trò | Điểm cần nhớ |
|---|---|---|
| `m3_config.h` | Cấu hình biên dịch | `M3_MM_PER_COUNT 25.0` (L4-5); `M3_GYRO_BIAS_DPS 0.0` (L7-8); `M3_HEADING0_DEG 0.0`; `M3_CALIBRATED 0` (L13-14); `M3_LOCAL_ORIGIN 0` (L16-17); `M3_GPS_MASK_MS 0` / delay 5000 (L19-21); `CE437_TFT_PROFILE_F4VE_V2_J1`, `CE437_TFT_SELFTEST` |
| `dr2d.h` | Giao diện lõi DR2D | Enum `DrMode` (L9: WAIT_FIX, GPS_TRACK, OUTAGE, RECOVERY), `DrQuality` (L10), cờ `DR_F_*` (L11-24: NO_FIX, MASKED, GPS_STALE, GPS_REJECT, TIME_GAP, IMU_BAD, WHEEL_BAD, HEADING_LOST, PATH_LOST, UNCALIBRATED, FWD_ONLY, WAIT_NEW_GPS); struct `DrConfig`, `DrInput`, `DrOutput`, `DrState`; API `dr_config_defaults`, `dr_init`, `dr_step`, `dr_mode_name` |
| `local_origin.h` | Seed cho chế độ `--local-origin` | `seed_local_origin()`: lấy 0,0 làm gốc giả khi không dùng GPS (chỉ để demo trong nhà) |
| `bench.h` | Header cho GPS/bench (M1 format) | `GPS_FRESH_MS 2500u` (L7), `GPS_LINE_CAP 96u`; struct `Gps`; `gps_feed`, `gps_fresh`, `wheel_delta`, `gyro_mdps`, `bench_csv` |
| `bxcan.h` | API CAN1 | `CanStats` (rx, bad_rx, fifo_overrun, tx_pair, tx_skip, tx_ok, tx_fail, boff_seen); `can_begin`, `can_wheel`, `can_nav_pair`, `can_service` |
| `hw.h` | API phần cứng cơ bản | `hw_init`, `millis`, `gps_pop`, `gps_faults`, `log_line`, `imu_begin`, `imu_z` |
| `tft_f4ve.h` | API driver màn | `TFT_WIDTH 320`, `TFT_HEIGHT 240`, `TFT_CHUNK_PIXELS 256` (L7); `tft_init`, `tft_poll`, `tft_ready`, `tft_rect_begin`, `tft_pixels`, `tft_solid` |
| `tft_hud.h` | API bộ vẽ HUD | `TFT_HUD_ROWS 10`, `TFT_HUD_COLS 26`, `TFT_HUD_INPUT_HALL 0`; struct `tft_hud_snapshot_t`; `tft_hud_format`, `tft_hud_init`, `tft_hud_update`, `tft_hud_poll` |

### 5.4 `stm32_nav_ecu/src/` (nguồn chính)

| File | Vai trò | Điểm cần nhớ |
|---|---|---|
| `startup.S` | Vector table 98 entry (392 B) + `Reset_Handler` | Copy `.data`, xoá `.bss`, gọi `main`; có slot `USART3_IRQHandler` (IRQ 39, offset 0xDC) và `SysTick_Handler`; còn lại `Default_Handler` |
| `main.c` | Khởi tạo + vòng lặp 20 Hz + HUD/CSV | `PERIOD 50u` L14; `mask_at()` L32-42; `main()` L44; `cfg.meters_per_count = M3_MM_PER_COUNT/1000.0` L46; khởi tạo TFT L55-60; vòng `for(;;)` L62; idle TFT L87; dựng `DrInput` L97-99; `dr_step()` L106; `p` L108; `f` (bit flags Nav) L109-111; `age` L112; `Nav n` L113; gửi CAN L115; snapshot HUD L117-127 (`tft_hud_update` L127); dòng CSV L131-135; `#REC` L136-139; `#DIAG` mỗi giây |
| `dr2d.c` | Lõi thuật toán DR2D (~182 dòng) | `dr_config_defaults` L14, `dr_init` L22, `local_xy` (~L39: x = R·cos(lat0)·Δlon, y = R·Δlat, ≤10 km), `dr_step` L53; chi tiết ở mục 6 |
| `bxcan.c` | bxCAN1 bằng thanh ghi | `can_begin()` L27: clock, PB8/PB9 AF9, `MCR` SLEEP+INRQ+TXFP+NART+ABOM, `BTR` 250 kbit/s (L38), filter 0x100 (L41); `can_service()`; `can_wheel()` đọc FIFO0; `can_nav_pair()` L85 gửi 2 mailbox 0x200 + 0x201 |
| `hw.c` | GPIO/UART/I2C/SysTick | `USART3_IRQHandler` L33 đẩy ký tự GPS vào ring 256 B; `i2c_reset()` L46 (100 kHz, APB1 = 16 MHz); `hw_init()` L53: chuyển HSI16, bật clock, PA2 AF7 USART2 TX 115200 (L63), PB11 AF7 USART3 RX 9600 (L64), PB6/PB7 AF4 I2C1 open-drain, SysTick 1 ms; `imu_begin()` L114 (dò 0x68/0x69, WHO_AM_I 0x75 = 0x68, PWR_MGMT_1 0x6B=1, GYRO_CONFIG 0x1B=0 ±250 dps, CONFIG 0x1A=6, SMPLRT_DIV 0x19=9); `imu_z()` L123 đọc 0x47 |
| `bench.c` | Parse NMEA + đổi đơn vị | `coord()` L11 đổi ddmm.mmmm → độ × 1e7; `parse()` L32 kiểm checksum XOR, tách câu RMC (GPRMC/GNRMC), status A/V; `gps_feed()` L52 gom dòng; `gps_fresh()` L60 (≤ 2500 ms); `gyro_mdps()` L65 (`raw × 1000 / 131`); `bench_csv()` cho format M1 |
| `tft_f4ve.c` | Driver ILI9341 qua FSMC | Địa chỉ `LCD_CMD 0x60000000`, `LCD_DATA 0x60080000` (L24-25); `init_bus()` L41 (chân L49-54, BCR1 L56, BTR1 L58); `address16()` L68 (điểm sửa 28/12); `tft_poll()` L73-97 (máy trạng thái init); `tft_rect_begin()` L99-111 (0x2A/0x2B/0x2C); `tft_pixels()` L114, `tft_solid()` L121 |
| `tft_hud.c` | Bộ vẽ HUD không framebuffer | `tft_hud_format()` L121-161; tile 16×16 L164-167; dirty bitmap L187, buffer tile L190; `mark_*` L194-205; `live_tile()` L267-312; `splash_tile()` L313-324; `latch()` L325-337; `tft_hud_init()` L338; `tft_hud_update()` L343; `tft_hud_poll()` L346-372 |

### 5.5 Linker, Makefile, build

| File | Vai trò |
|---|---|
| `stm32_nav_ecu/f407ve.ld` | Flash 512 KB @ 0x08000000, RAM 128 KB @ 0x20000000; kiểm vector table = 392 B; đặt `.text/.rodata`, `.ARM.exidx`, `.data` (LMA flash, VMA RAM), `.bss`; assert còn ≥ 2 KB stack. CCM 64 KB không dùng |
| `stm32_nav_ecu/Makefile`, `stm32_nav_ecu/tools/build.py` | Gọi `tools/build_m3.py` (all/host-test/firmware/clean) |
| `tools/build_m3.py` | 4 action: `host-test` (L18-41), `firmware` (L43-64), `all`, `clean`; `--tft-f4ve` (mặc định), `--no-tft`, `--tft-selftest` (L80), `--loopback`, `--local-origin` (L73), `--mask-ms`/`--mask-delay-ms` (L74-75); output `build/<profile>/ce437_m3_f407ve.elf/.bin/.map`; các profile: `f407ve_tft` (live), `f407ve_tft_selftest`, `f407ve` (no TFT), `f407ve_loopback`, `f407ve_tft_local`, `f407ve_tft_mask...` |

### 5.6 `tests/` (kiểm thử trên host)

| File | Số check | Nội dung |
|---|---|---|
| `test_bench.c` | 30 | NMEA RMC (checksum, V/A, toạ độ âm, dòng lỗi, quá dài), CSV bench, `wheel_delta` wrap, `gyro_mdps` |
| `test_dr2d.c` | 148 | `straight_recovery` (WAIT_FIX → GPS_TRACK → OUTAGE → RECOVERY), turns (gyro, bias, heading0, quadrature), gaps_and_quality (mất tick, IMU lỗi, bão hoà, chưa hiệu chuẩn), gps_edges (tuổi fix, vòng độ, wrap uint32) |
| `test_m3.c` | 59 | codec CAN (encode/decode, từ chối ID/DLC sai), `wheel_rx` (seq, resync, timeout, wrap), tích hợp WheelRx → dr_step, local origin |
| `test_tft_hud.c` | (assert) | mock driver: format 10 hàng × 26 cột, giá trị cực trị INT32/INT16, `--`, mỗi poll ≤ 1 cửa sổ, splash hold 1000 ms (kể cả wrap), selftest, chỉ tile đổi mới vẽ |
| `test_tft_driver_trace.c` | (assert) | chạy đúng `tft_f4ve.c` + `tft_hud.c` trên sink MMIO: thứ tự lệnh init, `0x2A/0x2B` phải đủ 4 tham số, biên 320×240, ≤ 256 px, dirty đúng tile, giá trị cực trị, stale xoá glyph, vẽ lại khớp framebuffer. Kết quả: 1374 cửa sổ, 351.744 pixel, 366.858 strobe |
| `test_tools.py` | 8 method | `capture_serial` PacketReader, `analyze.py replay` (6 ca), `rig` calibration, schema switch |
| `test_web_payload.py` + `test_web_payload.cpp` | 4 method | JSON payload: schema, null khi chưa positioned, tuổi riêng xy/nav, cực trị int, wrap uint32, bus stopped |

Chạy tất cả: `python tools/build_m3.py host-test` (trong `CE437_M3_CAN_DR`).

### 5.7 `tools/` (tiện ích host)

| File | Vai trò |
|---|---|
| `tools/analyze.py` | `replay` (L109-123): dựng quỹ đạo chuẩn giải tích (`truth_at` L22-33; fixture L35-44: 25 mm/xung nhưng estimator giả định 25,25 mm tức +1%, gyro cố ý lệch +0,10 °/s), biên dịch `replay_runner.c` + `dr2d.c`, chạy 6 ca (thẳng/L × 5/10/20 s), tính sai số "DR" so với "hold" trước khi snap (L69-92), in bảng. `rig` (L126-170): hiệu chuẩn mm/tick từ dữ liệu đo tay (`run_id, phase=cal/test_same/test_any, d_ref_mm, ticks`) |
| `tools/replay_runner.c` | Chương trình stdin/stdout bọc đúng `dr2d.c`; cột vào `seq,t_ms,enc_count,gz_mdps,lat_e7,lon_e7,gps_age_ms,mask`; cấu hình `.02525` m và `calibration_confirmed=false` |
| `tools/capture_serial.py` | Đọc CSV thật từ cổng serial (mặc định 115200), lưu raw log; `PacketReader` xử lý header lặp, sai schema, dòng dài, ghi lỗi |
| `tools/dashboard.py` | Vẽ quỹ đạo từ CSV (hoặc serial live) bằng matplotlib, tô màu theo mode, ngắt nét khi có gap, tỉ lệ trục bằng nhau |
| `tools/build_m3.py` | Xem 5.5 |

### 5.8 Tài liệu kèm

- `README.md` (gốc repo): tổng quan, cấu trúc, kết quả, link.
- `docs/WIRING_GUIDE_M3.md`: bảng nối dây chi tiết, nguồn, tiêu chí an toàn.
- `docs/VERIFICATION_M3_V2.md`: biên bản kiểm chứng build/test M3 (26/12).
- `docs/EVIDENCE_BRINGUP_20261227.md`: kit 27/12 (CAN, PCNT/TWAI, Wi-Fi/MQTT/web LIVE, TFT self-test).
- `docs/EVIDENCE_BRINGUP_20261228.md`: TFT test 14/14, HUD_FIX, HUD Premium, 5 backup flash.
- `firmware/source/CE437_HUD_DESIGN.md`: bố cục HUD Premium, palette, tile, preview, số liệu build.
- `firmware/source/HUD_FIX_FLASH_FIRST.md`: lệnh nạp HUD Premium + hash BIN.
- `firmware/source/START_HERE_NOHALL.md`: hướng dẫn tổng từ đầu.
- Trong `CE437_M3_CAN_DR/`: `CAN_PROTOCOL.md` (đặc tả 3 khung), `docs/QUICK_START.md`, `docs/TFT_F4VE.md` (driver FSMC, lỗi 0x2A/0x2B), `docs/WEB_TELEMETRY.md` (MQTT/payload), `docs/BENCH_TEST_PLAN.md` (kế hoạch đo), `docs/DEMO_SCRIPT.md`, `docs/BUILD_VERIFICATION.md`, `esp32_speed_ecu/ESP32_NOTES.md`.
- `previews/*.png`: 6 ảnh HUD render từ cùng code trên host (00_SPLASH, 01_WAIT_FIX, 02_GPS_TRACK, 03_RECOVERY, 04_EXTREMES, 05_STALE), không phải ảnh chụp màn.

### 5.9 `CE437_Bench_F407VE/` (mốc M1, bản cũ)

Bộ firmware bench đầu tiên (15 file): thu `bench.csv` 50 ms/lần qua USART2 115200, đọc GPS NEO-6M (PB11), MPU6050 (I2C1), Hall/encoder (PC6/PC7, TIM3), chưa có CAN/TFT/DR. Giữ để tham chiếu lịch sử; bản chạy của đồ án là `CE437_M3_CAN_DR`.

---

## 6. Thuật toán DR2D giải thích bằng lời

### 6.1 Đầu vào / đầu ra (`dr2d.h`)

- `DrInput`: `seq`, `t_ms`, `enc_count` (tổng xung tích luỹ), `imu_ok`, `gz_mdps` (gyro Z), `gps_valid`, `mask`, `gps_age_ms`, `lat_e7`, `lon_e7`.
- `DrOutput`: `mode`, `quality`, `flags`, `x_m`, `y_m`, `yaw_rad`, `uncertainty_m`, `pre_x_m`, `pre_y_m`, `recovery_innovation_m`, `outage_ms`, `ds_m`, `wheel_delta_ok`...
- `DrState`: trạng thái nội bộ (mode, vị trí, yaw, các cờ chain/heading, lần thấy fix / lần dùng fix cuối, điểm neo, input trước).

### 6.2 Một bước `dr_step()` (gọi mỗi 50 ms)

1. **Chặn dữ liệu xấu**: nếu `dt = 0`, `dt > INT32_MAX`, `seq_delta = 0` hoặc > INT32_MAX (dữ liệu lùi/reset) → trả `false`, giữ nguyên trạng thái.
2. **Cờ trạng thái tức thời**: chưa hiệu chuẩn (`DR_F_UNCALIBRATED`), chỉ đo một chiều (`DR_F_FWD_ONLY`); tính `gps_fresh` = có fix, tuổi ≤ `fresh_ms` (2500), toạ độ hợp lệ; phát cờ `NO_FIX`, `GPS_REJECT`, `GPS_STALE`, `MASKED` khi tương ứng.
3. **Nhận diện fix mới**: `fix_tick = t_ms − gps_age_ms`; nếu khác lần thấy trước → `gps_new = true`. Mẹo này tránh hiểu 20 dòng dữ liệu 20 Hz là 20 fix GPS khác nhau.
4. **Chuyển toạ độ GPS về hệ cục bộ** (`local_xy`): gốc là fix đầu tiên (`lat0, lon0`); `x = R·cos(lat0)·Δlon(rad)`, `y = R·Δlat(rad)`, R = 6.371 km; vượt 10 km thì từ chối (`DR_F_GPS_REJECT`).
5. **Điều kiện nhận fix** (`accept`): fix tươi, không bị mask, chuyển toạ độ được, là fix mới, tuổi ≤ `apply_age_ms` (250 ms), và sau khi bỏ mask không nhận lại fix cũ hơn dòng mask cuối.
6. **Tích phân DR** (khi đã có vị trí):
   - `counts = enc_count − prev.enc_count`; `ds = counts × meters_per_count × wheel_sign` (mặc định 25 mm → `0.025 m`).
   - `wheel_delta_ok`: không bão hoà int32, không đếm lùi (trừ khi có quadrature), và `|ds|` ≤ `max_speed (3 m/s) × dt` + 1 count; nếu sai → cờ `DR_F_WHEEL_BAD`.
   - Gyro: `gz = (gz_now + gz_prev)/2 × 0.0005 − bias_dps` (trung bình hình thang, deg/s); `turn = rad(gz × gyro_sign) × dt`.
   - Cập nhật: `x += ds·cos(yaw + turn/2)`, `y += ds·sin(yaw + turn/2)`, `yaw += turn` (xấp xỉ midpoint). Nếu lỗi thời gian/IMU → `heading_ok = false`, `chain_ok = false` (cờ `HEADING_LOST`, `PATH_LOST`).
   - Bất định (heuristic, không phải covariance): `unc += |ds| × (wheel_frac 0.02 + sin(min(unc_deg, 90°)))`; `yaw_unc += bias_unc × dt`.
7. **Khi chưa có vị trí** (`!positioned`): chỉ cần `accept` → đặt `lat0/lon0`, `x = y = 0`, `yaw = heading0`, `unc = gps_nominal (3 m)`, `mode = GPS_TRACK`, `quality = GPS_ANCHOR`. Chưa có fix thì `WAIT_FIX`, không công bố x/y.
8. **Khi đã có vị trí**:
   - Nếu không accept và không còn fix dùng được → `mode = OUTAGE` (ghi `outage_start`).
   - Nếu đang `OUTAGE` mà accept lại → điền `pre_x_m/pre_y_m`, `pre_chain_ok`, `pre_uncertainty_m`, `recovery_innovation_m = hypot(gps − pre)`, `outage_ms`, `since_anchor_ms`, `mode = RECOVERY`; sau đó **snap** `x = gps_x`, `y = gps_y`, `unc = gps_nominal`, `chain_ok = true`. Mẫu kế tiếp về `GPS_TRACK`.
   - Nếu đang `GPS_TRACK` mà accept → cập nhật mốc neo, giữ trạng thái `GPS_TRACK`.
9. **Chất lượng**: `NO_POSITION` / `GPS_ANCHOR` (vừa dùng fix) / `HEURISTIC` (DR có chain, đã hiệu chuẩn) / `DEGRADED`.

### 6.3 Mask GPS (chế độ chẩn đoán)

`main.c` `mask_at()`: khi build có `--mask-ms`, sau fix đầu + `mask_delay` (mặc định 5000 ms) thì đặt `mask = true` trong đúng `mask_ms`; lúc mask, fix vẫn được đọc nhưng không dùng → DR2D chuyển OUTAGE → RECOVERY khi hết mask. Bản mặc định `M3_GPS_MASK_MS = 0` nên không mask.

### 6.4 So với "giữ fix GPS cuối" (bảng slide 10)

- Nguyên lý so sánh: cùng một đoạn 5/10/20 s mất GPS, một bên cho DR2D chạy (xấp xỉ bằng xung + gyro), một bên "hold" = đứng yên ở vị trí fix cuối; so sai số cuối so với **quỹ đạo chuẩn giải tích** trước lúc snap GPS.
- Số liệu (analyze.py, synthetic, estimator cố ý lệch +1% scale và +0,10 °/s gyro bias):
  - 5 s: thẳng DR 0,0318 m vs hold 2,5000 m; chữ L DR 0,0152 vs 1,4142.
  - 10 s: 0,0791 vs 5,0000; 0,0423 vs 3,1820.
  - 20 s: 0,2328 vs 10,0000; 0,1408 vs 6,7175.
- Đây là **synthetic host**, không phải đo kit hay đo thực địa.
- Slide 9 (replay M2 201 mẫu, che 5 s, t = 7.000 ms, pre 7,0008 m → sau snap 7,4945 m, innovation 0,4938 m) là bộ dữ liệu M2 cũ (24-25/12), cùng công thức innovation `hypot(gps − pre)` ở `dr2d.c:156`.

---

## 7. Giao thức CAN và thời gian

### 7.1 Ba khung (CAN Classic, 11-bit ID, DLC 8, little-endian, 250 kbit/s)

| ID | Hướng | Byte | Ý nghĩa |
|---|---|---|---|
| `0x100` WheelSpeed | ESP32 → STM32 | `count` i32 (0-3), `speed` i16 mm/s (4-5), `seq` u8 (6), `flags` u8 (7) | `flags` bit0 W_VALID, bit1 W_DIRECTION (chưa dùng, luôn 0), bit2 W_RESYNC |
| `0x200` Position | STM32 → ESP32 | `x_mm` i32, `y_mm` i32 | toạ độ cục bộ (mm), không có seq |
| `0x201` NavStatus | STM32 → ESP32 | `yaw` i16 mrad, `speed` i16 mm/s, `mode` u8, `flags` u8, `seq` u8, `age` u8 (100 ms, 255 = không rõ) | `flags` bit0 positioned, bit1 heading, bit2 raw GPS fix, bit3 gps_used, bit4 stale, bit5 imu_ok, bit6 recovery, bit7 degraded |

- `0x200` không có seq → STM32 và ESP32 đều không coi `0x200` và `0x201` là cặp nguyên tử; mỗi khung có tuổi riêng (ESP32 kiểm `< 200 ms` cho từng khung khi đóng gói JSON).
- `0x100` timeout 200 ms (`WHEEL_TIMEOUT_MS`), quá hạn → stale, speed gửi đi 0, không tích phân xung cũ.
- Bitrate STM32: prescaler 4, BS1 = 13 tq, BS2 = 2 tq, SJW = 1 → 16 tq/bit; PCLK1 = 16 MHz → tq = 250 ns → bit 4 µs → 250 kbit/s. ESP32 dùng `TWAI_TIMING_CONFIG_250KBITS()`.
- Chống trùng/lỗi: `seq` phát hiện mất gói; `W_RESYNC` hoặc đổi chiều/đột biến count → lấy baseline mới (bỏ quãng không biết), đếm `rebase`; `missing` đếm gói thiếu.

### 7.2 Vì sao hai khung tách rời (0x100, 0x200, 0x201)

Mỗi khung mang một loại dữ liệu độc lập (xung, vị trí, trạng thái), DLC 8 đủ chỗ; phía nhận kiểm tuổi riêng và không giả định hai khung đến cùng lúc. `flags` trong 0x201 cho biết cái gì đang hợp lệ.

---

## 8. TFT và HUD: màn hình hiển thị gì

### 8.1 Phần cứng và driver (tóm gọn)

- TFT ILI9341 3.2" nối FSMC 16-bit NE1 (chân ở mục 2.1); `LCD_CMD 0x60000000`, `LCD_DATA 0x60080000`; BCR1 = 0x1090, BTR1 = 0x0FF009F5 (ADDSET 5, ADDHLD 15, DATAST 9, BUSTURN 0).
- `tft_poll()` (L73-97) init màn theo máy trạng thái không delay: 0x01 SWRESET; 0x28; 0x3A=0x55 (RGB565); 0x36=0x28 (xoay ngang, BGR); 0x11; 0x29.
- `tft_rect_begin(x,y,w,h)` (L99-111) mở cửa sổ: 0x2A/0x2B + `address16` + 0x2C; `tft_pixels/tft_solid` ghi ≤ 256 px mỗi lần.
- **Lỗi 28/12**: ILI9341 cần 4 byte cho `0x2A/0x2B` (start_H, start_L, end_H, end_L), mỗi byte một giao dịch 16-bit; bản cũ gộp 2 byte mỗi toạ độ nên cửa sổ sai → HUD live bị loạn. Đã sửa ở `address16()` (L68): gửi byte cao rồi byte thấp. Test trace `tests/test_tft_driver_trace.c` bắt lỗi nếu quay lại.
- **HUD không framebuffer**: chia 320×240 thành lưới tile 16×16 (20×15 = 300); dirty bitmap 38 B; buffer pixel 256 × uint16 = 512 B; mỗi lần `tft_hud_poll()` vẽ đúng 1 tile; `latch()` chỉ đánh dấu vùng dòng nào đổi; mỗi 250 ms `tft_hud_update()` nhận snapshot mới; gọi trong lúc rảnh (`main.c:87`).
- `--tft-selftest` giữ splash mãi; `--no-tft` bỏ hẳn code TFT.

### 8.2 Từng ô trên màn HUD Premium

| Ô | Nghĩa | Nguồn / công thức | Khi nào `--` |
|---|---|---|---|
| `CE437 M3` / `NAV ECU / CAN` | Tên đồ án, vai trò board định vị | text tĩnh | luôn hiện |
| Mode pill: `WAIT_FIX`, `GPS_TRACK`, `OUTAGE`, `RECOVERY` | Trạng thái DR2D | `s->mode` (`dr2d.h:9`); màu: WAIT_FIX/OUTAGE vàng, GPS_TRACK xanh lá, RECOVERY teal | chưa có (luôn `mode_valid`) |
| `SPEED` + `CM/S` + `20 HZ LOOP` | Tốc độ tính từ xung | `speed_mm_s` → cm/s 1 số lẻ (`500 → 50.0`); gốc từ 0x100 (ESP32: `Δcount×25×1000/dt`); "20 HZ LOOP" là chu kỳ thiết kế 50 ms | khi CAN stale |
| `GPS`: `FIX` / `NO FIX` | Fix GPS thô còn mới không | `gps_fresh()`: đã từng có RMC hợp lệ, đang active, tuổi ≤ 2500 ms | `--` nếu không có dữ liệu |
| `GPS`: `AGE x.xS` | Tuổi fix gần nhất, tính từ lúc MCU nhận RMC | `(now − last_fix_ms)` ms → giây, 1 số lẻ | `--` nếu chưa từng có fix |
| `CAN`: `OK` / `STALE` | Link CAN còn frame 0x100 mới | `can && !stale`; stale khi quá 200 ms không có 0x100 | `--` nếu không có snapshot |
| `WHEEL`: `OK` / `--` | Nguồn xung hợp lệ | `can && !stale` (cùng điều kiện) | khi CAN stale |
| `X / M` | Vị trí trục Đông, đơn vị mét | `x_mm` (mm) in 3 số lẻ; gốc (0,0) = fix GPS đầu; +X = Đông | `position_valid = false` (chưa neo) |
| `Y / M` | Vị trí trục Bắc, đơn vị mét | `y_mm`, +Y = Bắc | như X |
| `YAW / MRAD` | Góc hướng, miliradian (1000 mrad ≈ 57,3°; 1571 ≈ 90°) | `yaw_mrad` từ tích phân gyro; dương = ngược chiều kim đồng hồ | `heading_valid = false` |
| `COUNT` | Số xung tích luỹ đã chuẩn hoá | `wheel.total` (không phải raw PCNT) | khi CAN stale |
| `SRC PWM SIM (ASSUMED)` | Nguồn xung là PWM giả lập, không phải Hall | text theo profile build (`TFT_HUD_INPUT_HALL=0`) | luôn hiện |

Màu: xanh lá = hợp lệ/OK; vàng = chờ/cảnh báo (WAIT_FIX, OUTAGE, NO FIX, SRC); đỏ = CAN STALE; teal = RECOVERY; xám = `--`.

**Splash** (hiện ≥ 1 s rồi vào LIVE): `CE437 / EMBEDDED SYSTEMS`, chữ `CE437`, `M3 NAV ECU`, `LCD SELF-TEST`, 8 thanh màu, `STM32F407VET6`.

---

## 9. Web dashboard (v5.1.1)

- Trang tĩnh HTML/CSS/JS tại `greenyb.cv/ce437/` (public, không đăng nhập; trang chủ `greenyb.cv` có Basic Auth riêng, không đụng).
- Nghe MQTT qua **WSS** `wss://broker.hivemq.com:8884/mqtt`, topic `greenyb/ce437/23521100/telemetry`, schema `ce437.m3.v1`, QoS 0, **chỉ subscribe**, không publish/không lệnh.
- JSON gồm: `schema, src="esp32", branch, t_ms, seq, mode, x_mm, y_mm, yaw_mrad, speed_mm_s, enc_count, gps_fix, gps_age_ms, can_ok, wheel_valid, unc_cm=null, flags`. Trường không hợp lệ là `null` → web hiện `--`.
- Trạng thái LIVE = có gói hợp lệ gần đây; quá 5 s không có → OFFLINE. DEMO 201 mẫu là hình minh hoạ JavaScript, không phải dữ liệu core M2/M3.
- Giao diện: sáng/tối theo hệ điều hành + nút chuyển (lưu `localStorage` khoá `ce437.theme`); font tự host (Be Vietnam Pro, JetBrains Mono, Bricolage Grotesque); sidebar INDEX cuộn theo chương (scrollspy); sơ đồ sáng/tối trong `assets/` (8 PNG `ce437_*`); bấm sơ đồ mở to 200%.
- Lưu ý bảo mật: ESP32 đẩy lên broker qua TCP 1883 không mã hoá/xác thực; topic công khai, ai cũng đọc được. Không gửi GPS thô/NMEA hay mật khẩu lên topic.

---

## 10. Số liệu và nguồn gốc (bảng tra)

| Con số | Giá trị | Nguồn |
|---|---|---|
| Kiểm tra C | 237 = 30 (`test_bench.c`) + 148 (`test_dr2d.c`) + 59 (`test_m3.c`) | `python tools/build_m3.py host-test` |
| Kiểm thử Python | 12 method: 8 (`test_tools.py`) + 4 (`test_web_payload.py`) | cùng lệnh trên |
| Trace TFT | 1374 cửa sổ, 351.744 pixel, 366.858 strobe | `test_tft_driver_trace.c` |
| Build ARM (Premium) | text/data/bss: live 24808/80/1812; selftest 24728/80/1804; noTFT 19216/80/684 | `docs/BUILD_VERIFICATION.md`, `CE437_HUD_DESIGN.md` |
| 6 ca replay (5/10/20 s) | thẳng: 0,0318 / 0,0791 / 0,2328 m; chữ L: 0,0152 / 0,0423 / 0,1408 m (hold: 2,5 / 5 / 10 m và 1,4142 / 3,1820 / 6,7175 m) | `tools/analyze.py replay` |
| Replay M2 slide 9 | 201 mẫu, che 5 s, pre 7,0008 → sau 7,4945, innovation 0,4938 m | bộ M2 cũ (không trong repo) |
| Kit 27/12 | PCNT/TWAI OK, CAN hai chiều, Wi-Fi/MQTT, web LIVE, TFT self-test | `docs/EVIDENCE_BRINGUP_20261227.md` |
| Kit 28/12 | screen test 14/14; HUD_FIX hiện đúng; HUD Premium nạp verify PASS, CAN vẫn chạy | `docs/EVIDENCE_BRINGUP_20261228.md` |
| BIN | screen test `19af64e7…`; HUD_FIX `f2891f97…`; Premium `42aa82fb…` (ELF `12d1094c…`) | evidence / `HUD_FIX_FLASH_FIRST.md` |
| ZIP firmware | 78 mục, sha `3dea4418…0821` | `firmware/README.md` |

---

## 11. Những gì CHƯA đo (nói sao cho đúng)

- GPS fix ngoài trời, quỹ đạo thực địa, sai số DR thực tế: **chưa đo** (trong nhà không fix → WAIT_FIX).
- Hiệu chuẩn gyro bias, heading0, tỉ lệ mm/xung thật: chưa; `M3_CALIBRATED 0`, 25 mm là quy ước.
- Nhánh Hall (B): chưa lắp, chưa đo.
- Tần số 20 Hz, 2 Hz, độ trễ, jitter: là chu kỳ thiết kế, chưa đo bằng máy đo.
- Ảnh/log thô của kit: không đính kèm; chỉ có quan sát ghi lại trong evidence.
- Test TFT/PWM mới ở bước sóng/điện: chỉ có test phần mềm + quan sát màn.
- HUD Premium: đã nạp, verify PASS, CAN vẫn chạy; chưa có xác nhận ảnh chụp màn hình.
- Mọi con số replay là **synthetic host**, không phải số đo kit.

Khi bị hỏi cái gì chưa làm: nói thẳng "cái đó em chưa đo, nằm trong kế hoạch kiểm chứng, ghi trong BENCH_TEST_PLAN / mục giới hạn", rồi nêu cách sẽ đo (dùng `analyze.py rig`, GPS ngoài trời, đo tần số bằng logic analyzer...).

---

## 12. Câu hỏi bảo vệ thường gặp (trả lời ngắn)

1. **Đề tài làm gì?** Ước lượng quỹ đạo 2D khi GPS gián đoạn: có GPS thì neo theo GPS, mất GPS thì DR bằng xung bánh + gyro trên hai ECU nối CAN.
2. **Vì sao 2 ECU?** Tách bài toán truyền dữ liệu (CAN) khỏi định vị; ESP32 có Wi-Fi + PCNT, STM32 có FSMC + thanh ghi; hai ECU trao đổi qua 3 khung CAN tự định nghĩa.
3. **PWM là gì, ở đâu?** Xung vuông 20 Hz, duty 50% (cao 25 ms, thấp 25 ms); `speed_node.h:82` `ledcAttach(TEST_PIN, 20, 14)` + `ledcWrite(TEST_PIN, 8192)`, GPIO27 → jumper → GPIO32.
4. **PCNT làm gì?** Đếm cạnh xuống phần cứng ở GPIO32, lọc glitch 1 µs, giới hạn ±30000 có bù tràn (`startCounter`, `speed_node.h:60-85`).
5. **Vì sao ra 50.0 cm/s?** 20 xung/s × 25 mm/xung = 500 mm/s = 50,0 cm/s; 25 mm là quy ước demo, chưa hiệu chuẩn (`M3_CALIBRATED 0`).
6. **Tốc độ tính ở đâu?** `speed_node.h:162`: `v = Δcount × MM_PER_COUNT × 1000 / dt`; STM32 nhận qua 0x100 rồi `wheel.speed`.
7. **Vì sao CAN 250 kbit/s?** `bxcan.c:38`: prescaler 4, BS1 13 tq, BS2 2 tq, SJW 1 → 16 tq/bit; PCLK1 16 MHz → 250 kbit/s.
8. **Ba khung CAN?** 0x100 ESP32→STM32 (count, speed, seq, flags); 0x200 (x, y); 0x201 (yaw, speed, mode, flags, seq, age). Định nghĩa `can_protocol.h:5-13`, codec `can_protocol.c:11-29`.
9. **Vì sao 0x200 và 0x201 tách rời?** 0x200 không có seq, không đảm bảo đến cùng lúc; mỗi khung có tuổi riêng, ESP32 kiểm từng khung < 200 ms.
10. **Mất xung quá lâu thì sao?** `wheel_rx.h:4` timeout 200 ms → stale; DR không tích phân speed cũ, Nav speed = 0, HUD CAN STALE.
11. **DR2D tính vị trí bằng công thức nào?** `ds = Δcount × meters_per_count`; `x += ds·cos(yaw + turn/2)`, `y += ds·sin(...)`, `yaw += turn`; turn lấy từ gyro trung bình hình thang trừ bias (`dr2d.c:105-119`).
12. **4 trạng thái?** WAIT_FIX (chưa fix) → GPS_TRACK (neo, giữa fix thì DR) → OUTAGE (mất fix/mask) → RECOVERY (có fix lại, lưu pre_x/pre_y + innovation rồi snap) → GPS_TRACK.
13. **Innovation là gì?** Khoảng cách giữa vị trí GPS mới và vị trí DR dự đoán trước khi snap: `hypot(gps − pre)` (`dr2d.c:156`); slide 9 ví dụ 0,4938 m.
14. **DR2D có tốt hơn giữ fix cuối không?** Trên 6 ca synthetic: có, sai số nhỏ hơn nhiều (0,03-0,23 m so với 2,5-10 m); đó là mô phỏng host, chưa phải đo thực địa.
15. **Mask 5/10/20 s để làm gì?** Chế độ chẩn đoán compile-time (`--mask-ms`, `mask_at()` `main.c:32-42`): giả vờ mất GPS sau fix đầu để thử DR2D.
16. **GPS đọc thế nào?** USART3 RX PB11 9600 (ngắt đẩy ring buffer), `gps_feed` ghép câu, `parse` kiểm checksum XOR, chỉ nhận RMC, lấy lat/lon E7, tuổi ≤ 2500 ms (`bench.c:32-60`).
17. **MPU6050 đọc gì?** I2C1 PB6/PB7 100 kHz, địa chỉ 0x68, WHO_AM_I 0x75 = 0x68; cấu hình ±250 dps, DLPF; đọc GYRO_ZOUT (0x47), đổi mdps = raw × 1000 / 131 (`hw.c:114-126`, `bench.c:65`).
18. **Vì sao trước đây màn loạn?** ILI9341 cần `0x2A/0x2B` 4 byte tham số mỗi trục (mỗi byte một giao dịch 16-bit); bản cũ ghi gộp 1 halfword/toạ độ → cửa sổ sai. Sửa `address16()` (`tft_f4ve.c:68`); test màn độc lập đúng 14/14 chứng minh phần cứng ok.
19. **HUD vẽ thế nào, có bị trễ không?** Không framebuffer: tile 16×16 (300 tile), dirty bitmap, mỗi `tft_hud_poll()` vẽ đúng 1 tile ≤ 256 px trong lúc rảnh (`main.c:87`); snapshot 250 ms/lần (`main.c:117-127`); vòng nav 20 Hz luôn ưu tiên trước.
20. **Web lấy dữ liệu kiểu gì?** ESP32 đẩy MQTT TCP 1883 mỗi 500 ms (QoS 0, no retain) topic `greenyb/ce437/23521100/telemetry`; web nghe WSS 8884; LIVE khi có gói hợp lệ gần đây, quá 5 s OFFLINE.
21. **Web có điều khiển được board không?** Không; chỉ subscribe, không publish/lệnh.
22. **Vì sao không dùng HAL?** Viết trực tiếp thanh ghi theo RM0090, build bằng arm-none-eabi-gcc, code nhỏ, kiểm soát timing, không phụ thuộc CubeMX.
23. **Hai ECU có cần chung clock không?** Không; CAN tự đồng bộ bit, mỗi node tự tính timing; dữ liệu 20 Hz danh định, sai lệch tuổi xử lý bằng `stale` 200 ms và seq.
24. **Số 237 với 12 lấy đâu?** `test_bench` 30 + `test_dr2d` 148 + `test_m3` 59 check C; 8 + 4 method Python; chạy `python tools/build_m3.py host-test`.
25. **Điểm mạnh / hạn chế?** Mạnh: kiến trúc rõ hai ECU, giao thức định nghĩa đầy đủ, DR2D có state machine, test dày (kể cả trace TFT bắt lỗi framing), HUD đẹp không framebuffer, web live. Hạn chế: chưa hiệu chuẩn thực địa, chưa có Hall thật, 25 mm là quy ước, chưa đo tần số/độ trễ bằng thiết bị.

---

## 13. 22 slide nói gì, chi tiết ở đâu

| Slide | Nội dung chính | Trong sổ tay / file |
|---|---|---|
| 1 | Bìa: hai ECU CAN ước lượng vị trí khi GPS gián đoạn | Mục 0 |
| 2 | Bối cảnh: khi mất GPS, xung PWM và gyro giúp ước lượng tương đối | Mục 0, 3.4 |
| 3 | Câu hỏi: DR2D có giảm sai số so với giữ GPS cuối không | Mục 6.4, 10 |
| 4 | Phương pháp: ESP32 gửi xung qua CAN, STM32 trả toạ độ + trạng thái | Mục 3.2, 7 |
| 5 | DR2D tích phân quãng đường theo gyro, giữ vị trí trước hiệu chỉnh | Mục 6 |
| 6 | 237 check C + 12 bài Python đều đạt | Mục 5.6, 10 |
| 7 | Firmware STM32 build được 3 cấu hình màn hình | Mục 5.5, 8.1 |
| 8 | Kết quả kit 27/12: CAN hai chiều, dashboard LIVE | Mục 10, EVIDENCE 27/12 |
| 9 | Replay M2: innovation 0,4938 m khi GPS trở lại | Mục 6.4, 10 |
| 10 | 6 ca replay: DR2D nhỏ hơn giữ fix cuối | Mục 6.4 |
| 11 | Giới hạn: PWM không cho quãng đường tham chiếu thực | Mục 11 |
| 12 | Kết luận: đã nhận dữ liệu trên web; độ chính xác cần kiểm chứng | Mục 0, 11 |
| 13 | Phụ lục A: đấu nối, 120 Ω, nguồn | Mục 2 |
| 14 | Phụ lục B: 3 khung CAN 8 byte | Mục 7.1 |
| 15 | Phụ lục C: LEDC PWM + PCNT | Mục 2.2, 12 câu 3-5 |
| 16 | Phụ lục D: TFT ILI9341 FSMC16, self-test | Mục 8.1 (cập nhật 28/12 ở EVIDENCE 28/12) |
| 17 | Phụ lục E: kế hoạch kiểm thử tiếp theo | Mục 11 |
| 18 | Phụ lục F: bảo vệ & liên hệ | Mục 12 |
| 19-22 | 4 sơ đồ v3 full trang (khối NoHall/Hall, hoạt động NoHall/Hall) | Mục 3 |

---

## 14. Checklist 5 phút trước khi vào phòng

1. Nhớ **4 con số**: 50 ms (20 Hz), 250 kbit/s, 25 mm/xung, 200 ms timeout; 4 trạng thái WAIT_FIX → GPS_TRACK → OUTAGE → RECOVERY.
2. Nhớ **3 ID CAN**: 0x100 ESP32→STM32; 0x200 x,y; 0x201 yaw/mode/flags/seq/age.
3. Nhớ **5 file trục**: `speed_node.h` (PWM/PCNT/TWAI), `main.c` (vòng 20 Hz), `dr2d.c` (thuật toán + trạng thái), `bxcan.c` (CAN), `tft_f4ve.c` + `tft_hud.c` (màn + HUD).
4. Câu chuyện TFT: 27/12 self-test đúng → 28/12 HUD live loạn → test màn độc lập 14/14 → lỗi `0x2A/0x2B` thiếu byte → sửa `address16` → HUD live + Premium chạy.
5. Nói đúng phần chưa đo: GPS thực địa, hiệu chuẩn, Hall, tần số đo; các số replay là synthetic host.
6. Mở sẵn `CE437_CodeMap_VanDap.md` (tra file:line) và `CE437_Notes_ThuyetTrinh.md` (lời nói theo slide).
