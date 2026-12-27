# CE437 M3 – Gói đầy đủ NoHall (PWM + Wi-Fi/MQTT + TFT HUD_FIX)

**HUD PREMIUM 28/12/2026 (ưu tiên cập nhật này):** người dùng đã xác nhận HUD_FIX cũ hiển thị đúng trên kit. Bản Premium chỉ đổi renderer và layout, dùng tile 16×16 ≤256 pixel/lượt, giữ driver TFT nguyên byte; chưa nạp kit mới. Xem `CE437_HUD_DESIGN.md` và `HUD_FIX_FLASH_FIRST.md` ở thư mục gốc của ZIP. Các mô tả kích thước/trace v2 và HUD_FIX ở dưới là lịch sử; không suy thành số đo bản Premium.

Bản HUD_FIX 28/12/2026 chỉ cần **nạp lại STM32**. Hãy đọc `HUD_FIX_FLASH_FIRST.md` ở cấp thư mục này. ESP32 Wi-Fi/MQTT, DR2D, CAN và dây ngoài không đổi. Không nạp lại ESP32 đang hoạt động. Gói kèm sẵn STM32 BIN/ELF live mặc định; source có Wi-Fi placeholder.

## 1. Các thư mục

- `CE437_M3_CAN_DR/esp32_speed_ecu/esp32_speed_ecu.ino`: mở trực tiếp Arduino IDE; ESP32 Dev Module, Arduino-ESP32 3.3.11. Đã chọn `INPUT_MODE_HALL=0`, `ENABLE_OLED=0`, `WEB_ENABLE=1`. Wi-Fi qua radio nội bộ, không chiếm GPIO mới.
- `CE437_M3_CAN_DR/`: import chính thư mục này trong STM32CubeIDE (**File > Import > General > Existing Projects into Workspace**), có .project/.cproject, Makefile, toàn bộ source/header, startup/linker F407VET6, thư mục common. Không tách riêng stm32_nav_ecu. Đây là bare-metal external Makefile, không phải project CubeMX .ioc.
- `CE437_M3_CAN_DR/tools/`, `tests/`, `docs/`: build, host tests, capture CSV, replay, dashboard, protocol, ma trận test.
- `CE437_Bench_F407VE/`: M1 bench độc lập nếu cần đối chiếu; không nạp đồng thời với M3.

## 2. Nối dây NoHall

Tắt/rút nguồn cả hai bo, ST-Link và USB trước khi nối.

| Khối | Nối |
|---|---|
| ESP32 | Jumper GPIO27 → GPIO32 (LEDC 20 Hz, duty 50%, PCNT cạnh xuống). Không Hall/nam châm. |
| CAN #2 | CTX ← GPIO25; CRX → GPIO26; 3V3/GND ESP32 |
| CAN #1 | CTX ← PB9; CRX → PB8; 3V3/GND STM32 |
| Bus | CANH ↔ CANH, CANL ↔ CANL; GND chung, KHÔNG nối hai rail 3V3; 250 kbit/s. Hai module có 121 = 120 Ω onboard, không thêm điện trở, mục tiêu đo H–L khoảng 60 Ω khi tắt nguồn. |
| GPS NEO-6M | TX → PB11, VCC/GND theo breakout (logic 3.3 V), RX hở |
| MPU6050 | SCL PB6, SDA PB7, 3V3/GND, AD0→GND |
| PL2303 | RXD ← PA2, GND chung; TXD, VCC adapter hở. Xác minh mức 3.3 V adapter. |
| SWD | ST-LINK/V2 20-pin chuẩn: pin7 SWDIO↔PA13, pin9 SWCLK↔PA14, pin15 NRST nếu có, pin20 GND, pin1 VAPP/VTref chỉ sense 3.3 V. Xác minh pinout/đầu IDC trên kit thật trước khi cắm; không dùng chân sense cấp nguồn. |
| TFT | Shield 32-pin J1 kiểu F4VE V2.0, cùng bộ đã chạy SmartT do chủ kit xác nhận. TFT mặc định bật trong M3; không thêm dây. [Pin map, self-test, fallback](CE437_M3_CAN_DR/docs/TFT_F4VE.md). Không có OLED. |

25 mm/xung là **giá trị quy ước** (20 xung/s tương ứng tốc độ giả lập danh định 500 mm/s), không phải khoảng cách đo. Phải được GV chấp nhận PWM thay Hall nếu Hall là yêu cầu bắt buộc.

## 3. Build / flash / thử

Tại PowerShell trong `CE437_M3_CAN_DR` (cài đúng host GCC, ARM GCC 13.3.1, Python 3.13 và Arduino core 3.3.11; thêm toolchain vào PATH):

```powershell
py -3.13 tools/build_m3.py host-test
py -3.13 tools/build_m3.py firmware
```

Build mặc định TFT tạo `build/f407ve_tft/ce437_m3_f407ve.elf` và .bin. Có thể kiểm màu/chữ độc lập trước bằng:

```powershell
py -3.13 tools/build_m3.py firmware --tft-selftest
# ELF ở build/f407ve_tft_selftest
# Fallback không dùng TFT/không cấu hình FSMC:
py -3.13 tools/build_m3.py firmware --no-tft
# ELF fallback ở build/f407ve
```

Khi đã xác nhận đúng bộ kit/shield và sao lưu flash, nạp ELF TFT mặc định như lệnh trong [QUICK_START](CE437_M3_CAN_DR/docs/QUICK_START.md). Dự kiến LCD hiện chữ CE437 M3 / LCD SELF-TEST và các dải màu, sau đó chuyển HUD mode/GPS/CAN/XY/speed/yaw/count. Bản self-test đã hiển thị đúng theo xác nhận của người dùng ngày 27/12 sau bản vá v2. HUD live chưa thử vì bo đã tháo; xem [TFT_F4VE](CE437_M3_CAN_DR/docs/TFT_F4VE.md). **Không cần nạp lại ESP32 nếu đã chạy đúng bản NoHall WiFi.** Nếu dùng CLI Arduino:

```powershell
$cli = 'D:\UIT\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
& $cli lib list
# Nếu chưa có PubSubClient 2.8:
& $cli lib install PubSubClient@2.8
& $cli compile --fqbn esp32:esp32:esp32 --build-path build/esp_A_no_oled esp32_speed_ecu
```

Dùng Arduino IDE Verify/Upload với COM ESP32 đúng. Để có TFT phải nạp bản STM32 mới. STM32CubeProgrammer: kết nối SWD chỉ đọc để xác định chip, sao lưu flash 512 KiB trước khi ghi, chỉ flash ELF khi đã chắc đúng kit và được phép ghi đè. **Không full erase.** Lệnh chi tiết (backup/flash/capture) trong `docs/QUICK_START.md`.

Đọc log UART hai bo 115200 8N1. Chạy normal trước để kiểm frame 0x100, 0x200/0x201, CAN counters, GPS/IMU; không fix trong nhà thì WAIT_FIX. Có thể dùng `firmware --local-origin` riêng để minh họa vị trí tương đối quy ước hoặc host replay với truth tổng hợp; không gọi đó là phép đo xe. Kiểm timeout/reset bằng pause/resume; xem `docs/DEMO_SCRIPT.md`.

## 4. Kết nối dashboard web

- Mặc định `WEB_ENABLE=1`, `WEB_PUBLISH_MS=500` (xấp xỉ 2 Hz). Hai hằng số `WEB_WIFI_SSID` và `WEB_WIFI_PASSWORD` ở đầu sketch có thể sửa riêng cho điểm phát Wi-Fi hoặc override bằng build define. Chỉ lưu mật khẩu trong cấu hình firmware riêng; không commit/public ZIP có mật khẩu, không đưa credentials vào website hoặc payload.
- Kết nối MQTT TCP `broker.hivemq.com:1883`, topic `greenyb/ce437/23521100/telemetry`, JSON schema `ce437.m3.v1`; chỉ publish QoS 0, không retained/không subscribe lệnh. Trang web đọc topic bằng WSS `wss://broker.hivemq.com:8884/mqtt`.
- Xem UART ESP32 để theo dõi chuyển trạng thái `#WEB` (Wi-Fi, MQTT). Mở trang public, đưa console về LIVE; chỉ khi có gói mới hợp lệ thì trạng thái mới là LIVE. WAIT_FIX/giá trị chưa biết là bình thường khi GPS/CAN chưa sẵn sàng. Dùng `WEB_ENABLE=0` để build không Wi-Fi/MQTT, không cần PubSubClient.
- Mất mạng không được làm ngừng PCNT/TWAI/CSV 20 Hz: kiểm tra bằng cách tắt rồi bật hotspot. Sau khi đã xác minh cấp nguồn riêng cho từng board phù hợp, GND chung và UART/ST-Link không cấp ngược, có thể rút dây log/laptop; vẫn giữ các dây MCU, cảm biến, CAN và nguồn. Laptop chỉ cần cho nạp/ghi log chuẩn; Wi-Fi qua hotspot có Internet.
- Broker TCP là công khai, không xác thực/mã hóa; người khác có thể đọc hoặc giả mạo topic. Chỉ gửi tọa độ tương đối, không raw GPS/NMEA hay dữ liệu thật nhạy cảm. Không dùng như hệ thống điều khiển an toàn.

Chi tiết build, mapping schema, và checklist xác minh: [WEB_TELEMETRY](CE437_M3_CAN_DR/docs/WEB_TELEMETRY.md).

## 5. Kiểm chứng

M3 v2 đã có build 4 cấu hình ARM, 4 cấu hình ESP32, 237 C + 8 Python PASS (người dùng đã verify local ngày 26/12); đây là lịch sử trước phần Wi-Fi. Xem [BUILD_VERIFICATION](CE437_M3_CAN_DR/docs/BUILD_VERIFICATION.md) cho kết quả thực tế của bản hiện tại. TFT self-test và bring-up PCNT/CAN/Wi-Fi/MQTT/web LIVE đã được người dùng báo cáo thành công trên kit. Dot cloud không trực tiếp flash hay đo board. Không có binary hoặc log đo giả; HUD live, GPS/IMU thực và thử lỗi/timing vẫn chờ kiểm.

### Kết quả bring-up do người dùng báo cáo (27/12/2026)

- Đã nạp STM32 M3 NoHall Wi-Fi TFT và ESP32 NoHall Wi-Fi, verify PASS, người dùng xác nhận trên kit.
- ESP32 Serial báo `PCNT=OK TWAI=OK INPUT=PWM`; `rx_nav` và `tx_ok` tăng đều, xác nhận luồng CAN hai chiều đã hoạt động ở mức bring-up. Chưa có log/đo tỉ lệ mất khung hoặc hiệu chuẩn tốc độ/quãng đường để kết luận định lượng.
- Wi-Fi hotspot 2,4 GHz kết nối, MQTT connected/publish enabled; web greenyb.cv/ce437 báo LIVE, tuổi gói gần nhất khoảng 0,4 s theo quan sát (không phải phép đo RTT).
- Trong nhà chưa GPS fix: WAIT_FIX, x/y bỏ trống đúng thiết kế.
- 27/12: người dùng báo self-test TFT v2 hiện chữ/dải màu. 28/12: HUD live v2 bị loạn, nhưng chương trình CAN vẫn chạy; người dùng xác nhận test màn độc lập theo SmartT (14/14 mẫu) PASS trên đúng kit. Bản vá HUD_FIX chuyển CASET/PASET sang bốn lần ghi halfword chứa từng byte cao/thấp mỗi trục, đồng thời khớp BTR/GPIO slew của tester. **HUD_FIX live đã được người dùng xác nhận hiển thị đúng; Premium chưa nạp/đo.**
- **CHỜ ĐO THỰC TẾ**: HUD live sau bản vá, GPS ngoài trời, IMU/bias/yaw thực, rig/Hall (ngoài phạm vi NoHall), kiểm timeout/reset trên kit, timing 20 Hz khi có TFT hoặc mất mạng, sai số quỹ đạo và ảnh/log/video minh chứng. Bo đã ngắt sau lần self-test. Không có ảnh/log thực được đính kèm vào ZIP, không bịa số liệu.
