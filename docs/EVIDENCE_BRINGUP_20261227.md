# CE437 M3 — Minh chứng bring-up kit thật (27/12/2026)

Ghi nhận từ phiên làm việc trực tiếp trên máy user (ST-Link qua SWD, ESP32 qua COM5 CH340). Đây là ghi chép của nhóm, không phải bản ghi console gốc hay phép đo hiệu chuẩn/quỹ đạo thực địa. VTref do probe hiển thị không thay phép đo VCC từng transceiver dưới tải.

## 1. STM32F407VET6 qua ST-Link
- Probe: ST-LINK/V2, firmware V2J46S7. Số sê-ri không công bố.
- Target: Device ID `0x413`, STM32F405xx/F407xx/F415xx/F417xx, Flash 512 KB, Cortex-M4, Rev 2.0; VTref do ST-Link báo khoảng 2,89 V (chưa đo VCC của SN65HVD230).
- Backup firmware gốc trước khi nạp: `_flash_backup/before_m3_20261227.bin` (524.288 B), SHA-256 `CD8AA97A7C5A676103894984A4264FDC85B738ED55E666ED6F1A6CF09C4CF008`.
- Đã nạp các bản: M3 NoHall WiFi (non-TFT), M3 NoHall WiFi TFT, và bản `--tft-selftest` sau khi vá 16-bit; tất cả `Download verified successfully` + `MCU Reset`.

## 2. ESP32 DevKit qua COM5 (USB-SERIAL CH340)
- Đã build và nạp sketch `CE437_M3_CAN_DR/esp32_speed_ecu` (NoHall PWM, Wi-Fi/MQTT) bằng Arduino-ESP32 3.3.11: sketch ~924.955 B (70% flash), globals 46.972 B (14%); upload 925.104 B, `Hash of data verified`.
- Serial 115200 ghi nhận:
  - `#CE437 ESP32 M3 INPUT=PWM PCNT=OK TWAI=OK; pause/resume + LF`
  - CSV (chu kỳ cấu hình 50 ms): người thao tác ghi nhận `enc_count` tăng khoảng 20 xung/s và có giá trị `speed_mm_s=500`. Theo quy ước, 20 cạnh/s × 25 mm/cạnh = 500 mm/s; chưa đối chiếu tần số bằng thiết bị độc lập, chưa đo tốc độ vật lý. Trong log hiển thị: `input_mode=PWM`, `tx_ok`/`rx_nav` tăng đều → ESP32 nhận khung CAN từ STM32.
  - `#WEB WiFi connecting` → (sau khi bật hotspot) `#WEB WiFi OK; MQTT connecting` → `#WEB MQTT connected; publish enabled`.
  - Khi hotspot chưa bật: `#WEB WiFi offline; retry later` (đã quan sát thông báo thử lại, chưa đo jitter hay xác nhận không trễ mỗi chu kỳ 50 ms).
  - GPS trong nhà: `mode=0` (WAIT_FIX), `gps_age_100ms=255`, x/y trống — đúng thiết kế khi chưa có fix.

## 3. Web public
- `https://greenyb.cv/ce437/` — kiểm tra DOM lúc board chạy: trạng thái **LIVE**, “0.4 s trước” (tuổi gói do giao diện hiển thị tại thời điểm quan sát, không phải RTT), có dữ liệu telemetry; hiển thị “Chưa xác lập vị trí / Chờ vị trí hợp lệ từ ECU” do WAIT_FIX.
- Đường dẫn /ce437/ công khai, độc lập với cơ chế đăng nhập trang chủ. Không công bố thông tin đăng nhập.

## 4. TFT ILI9341 3.2" (shield F4VE 32-pin)
- Bản TFT đầu tiên (theo driver port từ SmartT) chỉ sáng đèn nền, không hiện.
- Phát hiện lỗi trong `tft_f4ve.c`: thanh ghi ánh xạ vốn là volatile uint16_t; trước sửa, pair16 tách high/low thành hai lần ghi halfword. Sau sửa, pair16 ghi một halfword cho mỗi tọa độ; cmd/dat ép kiểu tường minh. Không có trace bus để gán nguyên nhân duy nhất cho phép ép kiểu.
- Build `--tft-selftest` + nạp qua ST-Link → **user xác nhận nhìn thấy dải màu và chữ `CE437 M3 / LCD SELF-TEST`** → bus FSMC 16-bit + driver init hoạt động trên kit thật.
- Chưa test HUD live trên TFT (user đã ngắt board sau khi thấy self-test). Bản NoHall Wi-Fi TFT v2 đã chứa bản vá. Board được ngắt khi còn chạy self-test, không phải HUD live.

## 5. Chưa kiểm chứng / còn chờ
- Chưa có GPS fix ngoài trời, chưa test GPS/MPU/Hall/PWM với quỹ đạo thực địa; chưa hiệu chuẩn; chưa có rig vật lý; chưa test HUD TFT live; chưa có ảnh chụp minh chứng (TFT self-test, web LIVE, nối dây) trong thư mục này.
- CAN là CAN mô hình giữa 2 ECU tự định nghĩa (250 kbit/s), không phải CAN ECU ô tô.
- Firmware thiết kế ba ID 0x100/0x200/0x201. Trên bus hai nút, `tx_ok` của ESP32 tăng là chỉ dấu TX_SUCCESS cho 0x100 (ACK tầng CAN, không phải biên nhận ứng dụng). `rx_nav` tăng cho thấy ESP32 đã nhận 0x201. Ghi nhận này ủng hộ giao tiếp hai chiều; không lưu `rx_xy`/trace theo từng ID để chứng minh riêng 0x200. Có thể đối chiếu `rx_xy`, `rx_nav` và `#DIAG` STM32 ở lượt tiếp theo; chưa đo tỷ lệ mất khung hoặc RTT.
