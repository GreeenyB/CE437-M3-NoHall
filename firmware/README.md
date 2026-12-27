# Firmware — CE437 M3 NoHall WiFi + TFT v2

- `CE437_M3_CAN_DR_NoHall_WiFi_TFT_v2.zip` — gói firmware chính thức (source STM32/ESP32 + docs, không kèm binary). Đây là bản đã tích hợp bản vá TFT ghi dữ liệu 16-bit qua FSMC.
- `source/`: 67 tệp, trùng từng byte với 67 mục trong ZIP release candidate. Tên mục trong ZIP dùng dấu `/` theo POSIX; không chứa binary/build hay bản sao dư của M1 ở gốc. Mật khẩu và SSID được thay bằng placeholder. SHA-256 ZIP: `2aa564924cd9ece7fe454cab1ca2240c022447f6dd1fb5f03584b09a6dd3176e`. Cấu trúc:
  - `CE437_M3_CAN_DR/` — project chính: `stm32_nav_ecu/` (bare-metal F407VET6: bxCAN, DR2D, GPS, MPU6050, log, TFT), `esp32_speed_ecu/` (Arduino-ESP32: PCNT, TWAI, Wi-Fi/MQTT), `common/`, `tests/`, `tools/`, `docs/`.
  - `CE437_Bench_F407VE/` — M1 bench độc lập (đối chiếu, không nạp đồng thời với M3).
  - `START_HERE_NOHALL.md` — hướng dẫn nối dây, build, nạp, kiểm chứng đầy đủ.

## Cấu hình mặc định (nhánh NoHall)

- ESP32: `INPUT_MODE_HALL=0`, `ENABLE_OLED=0`, `WEB_ENABLE=1`, `WEB_PUBLISH_MS=500`, PWM LEDC 20 Hz duty 50% trên GPIO27 → nối jumper GPIO27 → GPIO32 (PCNT). `MM_PER_COUNT=25` là quy ước demo, không phải hiệu chuẩn.
- STM32F407VET6: TFT ILI9341 3.2" qua FSMC 16-bit bật mặc định (tắt bằng `--no-tft`), DR2D, bxCAN 250 kbit/s, GPS NEO-6M USART3 (PB11), MPU6050 I2C1 (PB6/PB7), log USART2 (PA2, 115200).
- Wi-Fi/MQTT: `WEB_WIFI_SSID` / `WEB_WIFI_PASSWORD` trong [sketch ESP32](source/CE437_M3_CAN_DR/esp32_speed_ecu/esp32_speed_ecu.ino) đang để placeholder `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD` — sửa trước khi nạp, đừng commit mật khẩu thật. Broker `broker.hivemq.com:1883`, topic `greenyb/ce437/23521100/telemetry`, schema `ce437.m3.v1`.

## Build & test nhanh

Chạy trong `source/CE437_M3_CAN_DR` (cần host GCC, ARM GCC 13.3.1, Python 3.13, Arduino-ESP32 core 3.3.11 + PubSubClient 2.8):

```powershell
py -3.13 tools/build_m3.py host-test
py -3.13 tools/build_m3.py firmware            # TFT mặc định -> build/f407ve_tft/
py -3.13 tools/build_m3.py firmware --tft-selftest   # kiểm màu/chữ TFT
py -3.13 tools/build_m3.py firmware --no-tft         # fallback không TFT
arduino-cli compile --fqbn esp32:esp32:esp32 esp32_speed_ecu
```

Chi tiết flash (ST-Link/SWD, sao lưu flash trước khi ghi) và capture CSV xem `source/START_HERE_NOHALL.md`, `source/CE437_M3_CAN_DR/docs/QUICK_START.md`.

## Kiểm chứng

**NoHall Wi-Fi TFT v2 (27/12)**: 237 kiểm tra C + 12 bài Python và hai cấu hình HUD mock PASS; ARM GCC 13.3.1: 3/3 (HUD thường, giữ self-test, tắt TFT). ESP32 Arduino core 3.3.11: đã build PWM + web, Hall + web, PWM tắt web; chỉ NoHall + web được nạp trong lượt 27/12. ARM 4 cấu hình và ESP32 Hall/PWM × OLED on/off là kết quả của bản 26/12, không phải ma trận TFT v2. Bring-up kit thật ngày 27/12/2026: PCNT/TWAI OK, CAN hai chiều, Wi-Fi/MQTT connected, web LIVE, TFT self-test PASS sau bản vá 16-bit — xem `../docs/EVIDENCE_BRINGUP_20261227.md`. Các mục chưa đo (HUD live, GPS ngoài trời, IMU, sai số DR, timeout/reset) vẫn ghi rõ "CHỜ ĐO THỰC TẾ" trong tài liệu.
