# CE437 M3 — Minh chứng bring-up kit thật (27/12/2026)

Ghi nhận từ phiên làm việc trực tiếp trên máy user (ST-Link qua SWD, ESP32 qua COM5 CH340). Không phải số đo hiệu chuẩn/quỹ đạo thực địa.

## 1. STM32F407VET6 qua ST-Link
- Probe: ST-LINK SN `1E3B0E12A418303030303032`, FW `V2J46S7`.
- Target: Device ID `0x413`, STM32F405xx/F407xx/F415xx/F417xx, Flash 512 KB, Cortex-M4, Rev 2.0; điện áp target đo ~2.89 V.
- Backup firmware gốc trước khi nạp: `_flash_backup/before_m3_20261227.bin` (524.288 B), SHA-256 `CD8AA97A7C5A676103894984A4264FDC85B738ED55E666ED6F1A6CF09C4CF008`.
- Đã nạp các bản: M3 NoHall WiFi (non-TFT), M3 NoHall WiFi TFT, và bản `--tft-selftest` sau khi vá 16-bit; tất cả `Download verified successfully` + `MCU Reset`.

## 2. ESP32 DevKit qua COM5 (USB-SERIAL CH340)
- Đã build và nạp sketch `CE437_M3_CAN_DR/esp32_speed_ecu` (NoHall PWM, Wi-Fi/MQTT) bằng Arduino-ESP32 3.3.11: sketch ~924.955 B (70% flash), globals 46.972 B (14%); upload 925.104 B, `Hash of data verified`.
- Serial 115200 ghi nhận:
  - `#CE437 ESP32 M3 INPUT=PWM PCNT=OK TWAI=OK; pause/resume + LF`
  - CSV 20 Hz: `enc_count` tăng ~20 xung/s (PWM 20 Hz), `speed_mm_s=500` theo quy ước 25 mm/xung, `input_mode=PWM`, `tx_ok`/`rx_nav` tăng đều → ESP32 nhận khung CAN từ STM32.
  - `#WEB WiFi connecting` → (sau khi bật hotspot) `#WEB WiFi OK; MQTT connecting` → `#WEB MQTT connected; publish enabled`.
  - Khi hotspot chưa bật: `#WEB WiFi offline; retry later` (đã kiểm tra đúng hành vi retry, không block vòng 20 Hz).
  - GPS trong nhà: `mode=0` (WAIT_FIX), `gps_age_100ms=255`, x/y trống — đúng thiết kế khi chưa có fix.

## 3. Web public
- `https://greenyb.cv/ce437/` — kiểm tra DOM lúc board chạy: trạng thái **LIVE**, “0.4 s trước”, có dữ liệu telemetry; hiển thị “Chưa xác lập vị trí / Chờ vị trí hợp lệ từ ECU” do WAIT_FIX.
- Trang chủ `https://greenyb.cv/` bảo vệ Basic Auth (username `23521100`, mật khẩu user cung cấp; worker chỉ lưu SHA-256); `/ce437` public.

## 4. TFT ILI9341 3.2" (shield F4VE 32-pin)
- Bản TFT đầu tiên (theo driver port từ SmartT) chỉ sáng đèn nền, không hiện.
- Phát hiện lỗi trong `tft_f4ve.c`: `cmd()`, `dat()`, `pair16()` ghi `uint8_t` vào thanh ghi 16-bit (khác `lcd_bus.c` SmartT ghi 16-bit). Đã sửa local thành ghi `uint16_t` cho lệnh/dữ liệu, `pair16` ghi 1 word 16-bit.
- Build `--tft-selftest` + nạp qua ST-Link → **user xác nhận nhìn thấy dải màu và chữ `CE437 M3 / LCD SELF-TEST`** → bus FSMC 16-bit + driver init hoạt động trên kit thật.
- Chưa test HUD live trên TFT (user đã ngắt board sau khi thấy self-test). Cần đưa fix 16-bit vào ZIP chính thức (Dot đang làm).

## 5. Chưa kiểm chứng / còn chờ
- Chưa có GPS fix ngoài trời, chưa test GPS/MPU/Hall/PWM với quỹ đạo thực địa; chưa hiệu chuẩn; chưa có rig vật lý; chưa test HUD TFT live; chưa có ảnh chụp minh chứng (TFT self-test, web LIVE, nối dây) trong thư mục này.
- CAN là CAN mô hình giữa 2 ECU tự định nghĩa (250 kbit/s), không phải CAN ECU ô tô.
- Các khung 0x100/0x200/0x201 đã chạy thật giữa ESP32 và STM32 (qua 2 module SN65HVD230 6-pin).
