# Firmware: CE437 M3 NoHall WiFi + TFT v2 (cập nhật 28/12/2026: HUD_FIX + HUD Premium)

- `CE437_M3_CAN_DR_NoHall_WiFi_TFT_v2.zip`: gói firmware chính thức, cập nhật 28/12/2026. Gồm source STM32/ESP32 (comment đã dịch sang tiếng Việt, logic giữ nguyên), docs, BIN/ELF HUD live build sẵn và previews. SHA-256 ZIP: `d8152890cfabd44613ea8b89bc407fac21e8e139223a5670186b8a9e1b499351`, 78 mục.
- `source/`: 78 tệp, trùng từng byte với 78 mục trong ZIP; tên mục trong ZIP dùng dấu `/` theo POSIX. Mật khẩu và SSID được thay bằng placeholder. Cấu trúc:
  - `CE437_M3_CAN_DR/`: project chính: `stm32_nav_ecu/` (bare-metal F407VET6: bxCAN, DR2D, GPS, MPU6050, log, TFT), `esp32_speed_ecu/` (Arduino-ESP32: PCNT, TWAI, Wi-Fi/MQTT), `common/`, `tests/`, `tools/`, `docs/`, `build/f407ve_tft/` (BIN + ELF HUD Premium build sẵn).
  - `CE437_Bench_F407VE/`: M1 bench độc lập (đối chiếu, không nạp đồng thời với M3).
  - `START_HERE_NOHALL.md`: hướng dẫn nối dây, build, nạp, kiểm chứng đầy đủ.
  - `HUD_FIX_FLASH_FIRST.md`: lệnh nạp STM32, hash BIN/ELF, các bước kiểm tra sau reset.
  - `CE437_HUD_DESIGN.md`: bố cục, palette, font và chiến lược redraw của HUD Premium.
  - `previews/`: 6 ảnh PNG render từ renderer host (không phải ảnh kit).
- `diagnostics/CE437_TFT_SCREEN_TEST_F407VE_20261228.zip`: firmware test màn hình độc lập theo driver SmartT, đã dùng để chốt kit và màn hình hoạt động bình thường ngày 28/12 (BIN SHA-256 `19af64e7f0a703106e823aa59645db8fb123b5bc31d266c33296660ba80bf6a2`).
- `CE437_M3_CubeMX_F407VE/`: project STM32CubeIDE/CubeMX cho STM32F407VET6 (`.ioc`, `Core/Inc`, `Core/Src`, `Core/Startup`, `Drivers/CMSIS`, `Drivers/STM32F4xx_HAL_Driver`, `.project`, `.cproject`, `Makefile`); có các vùng `USER CODE BEGIN/END`, logic M3 giữ nguyên (BIN khớp bản Premium). Mở: STM32CubeIDE → File → Import → General → Existing Projects into Workspace → chọn thư mục này. Chi tiết trong `CE437_M3_CubeMX_F407VE/README.md`.
- `CE437_M3_CubeMX_F407VE_Premium.zip`: gói ZIP của project trên (136 mục, SHA-256 `00b3321ded12e36d808a2d2462a5bac724ed68879f21b4ab7dcf750d347f864d`).

## Cấu hình mặc định (nhánh NoHall)

- ESP32: `INPUT_MODE_HALL=0`, `ENABLE_OLED=0`, `WEB_ENABLE=1`, `WEB_PUBLISH_MS=500`, PWM LEDC 20 Hz duty 50% trên GPIO27 → nối jumper GPIO27 → GPIO32 (PCNT). `MM_PER_COUNT=25` là quy ước demo, không phải hiệu chuẩn.
- STM32F407VET6: TFT ILI9341 3.2" qua FSMC 16-bit bật mặc định (tắt bằng `--no-tft`), DR2D, bxCAN 250 kbit/s, GPS NEO-6M USART3 (PB11), MPU6050 I2C1 (PB6/PB7), log USART2 (PA2, 115200).
- Wi-Fi/MQTT: `WEB_WIFI_SSID` / `WEB_WIFI_PASSWORD` trong [sketch ESP32](source/CE437_M3_CAN_DR/esp32_speed_ecu/esp32_speed_ecu.ino) đang để placeholder `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`, sửa trước khi nạp, đừng commit mật khẩu thật. Broker `broker.hivemq.com:1883`, topic `greenyb/ce437/23521100/telemetry`, schema `ce437.m3.v1`.

## Build & test nhanh

Chạy trong `source/CE437_M3_CAN_DR` (cần host GCC, ARM GCC 13.3.1, Python 3.13, Arduino-ESP32 core 3.3.11 + PubSubClient 2.8):

```powershell
py -3.13 tools/build_m3.py host-test
py -3.13 tools/build_m3.py firmware            # TFT mặc định -> build/f407ve_tft/
py -3.13 tools/build_m3.py firmware --tft-selftest   # kiểm màu/chữ TFT
py -3.13 tools/build_m3.py firmware --no-tft         # fallback không TFT
arduino-cli compile --fqbn esp32:esp32:esp32 esp32_speed_ecu
```

Chi tiết flash (ST-Link/SWD, sao lưu flash trước khi ghi) và capture CSV xem `source/START_HERE_NOHALL.md`, `source/HUD_FIX_FLASH_FIRST.md`, `source/CE437_M3_CAN_DR/docs/QUICK_START.md`.

## Kiểm chứng

**HUD_FIX + HUD Premium (28/12)**: trên kit thật, screen test độc lập theo driver SmartT đúng 14/14 bước, chốt kit và màn hình hoạt động bình thường; HUD_FIX sửa framing cửa sổ `0x2A/0x2B` (4 giao dịch halfword mỗi trục) và timing FSMC, hiển thị đúng trên kit (chủ kit xác nhận). HUD Premium làm lại splash và giao diện HUD, giữ nguyên `tft_f4ve.c` của HUD_FIX; BIN `42aa82fb6df3d80711d1f47e9ee10f17ea9d5bae6366c3d211a386d7da4c70da` đã nạp, verify PASS; sau reset CAN vẫn chạy. Chi tiết và hash sao lưu: `../docs/EVIDENCE_BRINGUP_20261228.md`.

**NoHall Wi-Fi TFT v2 (27/12)**: 237 kiểm tra C + 12 bài Python và hai cấu hình HUD mock PASS; ARM GCC 13.3.1: 3/3 (HUD thường, giữ self-test, tắt TFT). ESP32 Arduino core 3.3.11: đã build PWM + web, Hall + web, PWM tắt web; chỉ NoHall + web được nạp trong lượt 27/12. ARM 4 cấu hình và ESP32 Hall/PWM × OLED on/off là kết quả của bản 26/12, không phải ma trận TFT v2. Bring-up kit thật 27/12/2026: PCNT/TWAI OK, CAN hai chiều, Wi-Fi/MQTT connected, web LIVE, TFT self-test PASS sau bản vá 16-bit; xem `../docs/EVIDENCE_BRINGUP_20261227.md`. Các mục chưa đo (GPS ngoài trời, IMU, sai số DR, timeout/reset) vẫn ghi rõ "CHỜ ĐO THỰC TẾ" trong tài liệu.
