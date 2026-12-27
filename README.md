# CE437 — Định vị khi GPS gián đoạn bằng hai ECU CAN

Đồ án CE437 (Công nghệ IoT và ứng dụng) — UIT.

- **Nhóm:** Trần Minh Nhật (23521100), Lê Nguyễn Thành Danh (23520241), Nguyễn Tiến Đạt (23520263) — lớp CE437.R11
- **Dashboard:** https://greenyb.cv/ce437/ (public)
- **Nhánh firmware chính:** NoHall — ESP32 tự tạo xung PWM 20 Hz trên GPIO27, nối jumper sang GPIO32/PCNT, thay cho Hall + nam châm. `MM_PER_COUNT = 25` chỉ là quy ước demo (1 xung = 25 mm ảo), không phải hiệu chuẩn quãng đường.

## Ý tưởng

Hệ gồm hai ECU nói chuyện qua CAN classic 250 kbit/s (2× SN65HVD230):

| ECU | Board | Vai trò |
|---|---|---|
| ECU tốc độ | ESP32 DevKit classic | PCNT/đếm xung (PWM 20 Hz hoặc Hall), TWAI, Wi-Fi 2,4 GHz + MQTT, USB Serial |
| ECU định vị | STM32F407VET6 (LQFP100, 512 KB) | GPS NEO-6M (USART3), MPU6050 (I2C1), DR2D, bxCAN, log UART, TFT ILI9341 3.2" (FSMC 16-bit) |

Khung CAN: `0x100` WheelSpeed (ESP32 → STM32, 20 Hz), `0x200` Position và `0x201` NavStatus (STM32 → ESP32); dữ liệu bánh quá 200 ms bị coi là stale. State machine DR2D: `WAIT_FIX → GPS_TRACK → OUTAGE → RECOVERY`.

ESP32 gửi telemetry lên broker MQTT (`broker.hivemq.com`, topic `greenyb/ce437/23521100/telemetry`, schema `ce437.m3.v1`, ~2 Hz); web hiển thị trạng thái LIVE/OFFLINE/DEMO, có chế độ REPLAY để xem lại kịch bản mất GPS.

## Cấu trúc repo

| Thư mục | Nội dung |
|---|---|
| `bao-cao/` | Báo cáo DOCX + PDF, slide PPTX final |
| `firmware/` | `CE437_M3_CAN_DR_NoHall_WiFi_TFT_v2.zip` (bản chính thức) và `source/` — source STM32/ESP32 kèm hướng dẫn build (`START_HERE_NOHALL.md`) |
| `web/` | Nguồn dashboard v5.1: HTML/CSS/JS, font WOFF2 tự host, sơ đồ bản sáng/tối — xem `web/README_CE437_WEB.md` |
| `diagrams/` | 4 sơ đồ (khối + hoạt động, NoHall + Hall) dạng SVG/PDF/PNG 300 dpi |
| `docs/` | Hướng dẫn nối dây, kiểm chứng M3, minh chứng bring-up kit 27/12/2026 |
| `blender/` | Scene minh hoạ hệ thống (`CE437_M3_wired_{A,B}_v3.blend`, script và ảnh tham khảo gốc) |

## Phần cứng & pin map (nhánh NoHall)

- STM32F407VET6: GPS NEO-6M TX → PB11 (USART3_RX); MPU6050 SCL PB6 / SDA PB7 (I2C1, 0x68, AD0=GND); CAN1 PB8/PB9; PL2303 log USART2 PA2 115200; SWD PA13/PA14/NRST; TFT 3.2" trên FSMC (RD=PD4, WR=PD5, CS=PD7, RS/A18=PD13).
- ESP32 DevKit: TWAI GPIO25/26; PCNT GPIO32; PWM LEDC 20 Hz duty 50% GPIO27 → jumper GPIO32; USB Serial; Wi-Fi 2,4 GHz.
- 2× SN65HVD230 6 chân có 120 Ω onboard → đo H–L khi tắt nguồn ≈ 60 Ω. Hai board dùng chung GND, không nối 3V3 giữa hai board.
- Chi tiết: `docs/WIRING_GUIDE_M3.md`.

## Kết quả đã kiểm chứng

- Host tests: 237 check C + 12 test Python PASS; ARM GCC 13.3.1 build PASS 4 cấu hình; ESP32 Arduino core 3.3.11 build PASS 4 cấu hình (Hall/PWM × OLED on/off).
- Bring-up kit thật 27/12/2026: nạp STM32 qua ST-Link và ESP32 qua COM5; PCNT/TWAI OK; CAN hai chiều; Wi-Fi/MQTT connected; web báo LIVE; TFT self-test PASS sau khi sửa ghi dữ liệu 16-bit qua FSMC. Log & lệnh: `docs/EVIDENCE_BRINGUP_20261227.md`.
- Chưa đo thực địa: GPS fix ngoài trời, hiệu chuẩn gyro, sai số DR so với mốc độc lập, HUD live trên TFT sau bản v2, timeout/phục hồi CAN — báo cáo ghi rõ "CHỜ ĐO THỰC TẾ".

## Chạy / build nhanh

- Firmware: xem `firmware/source/START_HERE_NOHALL.md` và `firmware/source/CE437_M3_CAN_DR/README.md`. Trước khi nạp ESP32, sửa `WEB_WIFI_SSID` / `WEB_WIFI_PASSWORD` trong `esp32_speed_ecu.ino` — repo để placeholder `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`, không đưa mật khẩu thật lên đây.
- Web tĩnh: mở `web/index.html` qua HTTP server bất kỳ (ví dụ `python -m http.server` trong thư mục `web/`), hoặc xem bản đang chạy tại https://greenyb.cv/ce437/.
- Sơ đồ: `diagrams/README.md`. Blender: `blender/README_CE437_WIRED_v3.md`.

## Tài nguyên & giấy phép

- `web/fonts/`: Be Vietnam Pro, Bricolage Grotesque, JetBrains Mono — tự host WOFF2, kèm giấy phép SIL OFL trong cùng thư mục.
- MQTT.js tải từ CDN jsDelivr (có SRI) khi mở dashboard.
