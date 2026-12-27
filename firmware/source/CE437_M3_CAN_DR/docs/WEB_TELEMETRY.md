# Telemetry public CE437 M3

Trang: https://greenyb.cv/ce437/ (public, không dùng đăng nhập root). Firmware ESP32 NoHall gửi qua radio Wi-Fi nội bộ; **không** thêm hoặc đổi dây. Giữ jumper GPIO27 → GPIO32, TWAI TX/RX GPIO25/26, CAN Classic 250 kbit/s và các kết nối STM32F407VET6 như M3. 20 Hz CAN/CSV; publisher web khoảng 2 Hz.

## Cấu hình và build

Arduino-ESP32 3.3.11, board classic ESP32 Dev Module, PubSubClient 2.8 cài qua Library Manager hoặc:

```powershell
arduino-cli core list
arduino-cli lib install PubSubClient@2.8
arduino-cli compile --fqbn esp32:esp32:esp32 --build-path build/esp_A_web esp32_speed_ecu
# Build PWM, tắt web và giữ OLED tắt, không cần PubSubClient:
arduino-cli compile --fqbn esp32:esp32:esp32 --build-property "compiler.cpp.extra_flags=-DWEB_ENABLE=0" --build-path build/esp_A_offline esp32_speed_ecu
# Chỉ cho nhánh B nếu đã đấu Hall đúng, tháo jumper PWM khi tắt nguồn:
arduino-cli compile --fqbn esp32:esp32:esp32 --build-property "compiler.cpp.extra_flags=-DINPUT_MODE_HALL=1" --build-path build/esp_B_web esp32_speed_ecu
```

Chạy tại thư mục gốc CE437_M3_CAN_DR; nếu Arduino CLI không trên PATH, dùng đường dẫn trong QUICK_START. Mở sketch để xác nhận `INPUT_MODE_HALL=0`, `ENABLE_OLED=0`, `WEB_ENABLE=1`, `WEB_PUBLISH_MS=500` trước khi nạp NoHall. `WEB_WIFI_SSID` và `WEB_WIFI_PASSWORD` để cấu hình hotspot riêng, có thể đổi tại đầu sketch hoặc override bằng define kiểu chuỗi. **Không commit hoặc đăng ZIP có mật khẩu Wi-Fi.** Trước khi chia sẻ mã, thay hai chuỗi riêng tư bằng placeholder rồi build lại. Chỉ giữ firmware config trên máy người dùng; không copy credentials vào lệnh/log chia sẻ. Không có yêu cầu sửa website hay root/login.

## Contract với dashboard

| Thuộc tính | Giá trị |
|---|---|
| Publisher | ESP32, PubSubClient, TCP broker.hivemq.com:1883 |
| Subscriber | Website, WSS wss://broker.hivemq.com:8884/mqtt |
| Topic | greenyb/ce437/23521100/telemetry |
| Client id | ce437-23521100-<chipid>, eFuse MAC dạng hex |
| Payload | 1 JSON object UTF-8 / message |
| Delivery | QoS 0, retain false, không subscribe lệnh |
| Chu kỳ | WEB_PUBLISH_MS=500 mặc định, không đảm bảo mỗi gói đều đến |

| Field JSON | Kiểu / nguồn |
|---|---|
| schema, src | string cố định ce437.m3.v1, esp32 |
| branch | string noHall hoặc Hall theo INPUT_MODE_HALL |
| t_ms | uint32 millis(), có wrap/reset; không phải UTC |
| seq | số nguyên, seq mẫu wheel cục bộ |
| mode | WAIT_FIX / GPS_TRACK / OUTAGE / RECOVERY theo byte mode 0x201 (0–3); null nếu thiếu/hết hạn/không biết |
| x_mm, y_mm | int32, tọa độ tương đối 0x200, chỉ khi mẫu còn mới và status positioned; thiếu → null |
| yaw_mrad | int16 0x201, chỉ khi nav còn mới và heading_ok; thiếu → null |
| speed_mm_s | tốc độ wheel report local mm/s khi wheel_valid; nếu không hợp lệ → null; không phải tốc độ xe đo trong PWM |
| enc_count | số đếm reportCount cục bộ; nếu wheel_valid=false → null |
| gps_fix | bool bit raw_fix của status 0x201 còn mới; false nếu status thiếu/hết hạn. Dùng flags=null để nhận biết thiếu status; flags=0 là có status nhưng raw_fix=false. can_ok còn phụ thuộc 0x200 và gps_age_ms=null cũng có thể do byte tuổi bằng 255; raw_fix không có nghĩa GPS được dùng neo |
| gps_age_ms | byte tuổi GPS × 100; byte 255 hoặc nav thiếu/hết hạn → null |
| can_ok | bool, XY và NavStatus còn mới; không đồng nghĩa cùng timestep hoặc CAN xe thật |
| wheel_valid | bool, PCNT đọc thành công; không xác nhận Hall/rig đã hiệu chuẩn |
| unc_cm | null (không có trường uncertainty trên CAN) |
| flags | byte 0x201 nếu nav còn mới; thiếu → null |

0x200 không có seq; XY từ 0x200 và status 0x201 là mẫu mới nhất độc lập, có thể không cùng chu kỳ. Không nội suy giá trị thiếu. `25 mm/xung` là quy ước demo, không phải quãng đường đo. JSON LIVE nhận từ ESP32 có thể chứa PWM giả lập; chữ LIVE chứng minh có gói mới nhận qua mạng, không chứng minh chuyển động/định vị thực địa.

## Tách loop thời gian thực và mạng

Main xử lý PCNT/TWAI/CSV 20 Hz, ghi snapshot mới nhất vào queue không chờ. Worker FreeRTOS ưu tiên thấp trên core 0 đảm trách Wi-Fi/MQTT, kết nối DNS/TCP và publish; các thao tác mạng có thể block worker nhưng không đặt trong loop 20 Hz. Reconnect backoff khoảng 2 s đến 30 s. Snapshot đã quá 200 ms không được gửi lại như dữ liệu mới. Các dòng `#WEB` được main in theo thay đổi trạng thái, không thêm cột CSV, không in mật khẩu. `pause` / `resume` USB tiếp tục là lệnh dừng/gửi lại CAN 0x100 và resync; không thêm lệnh MQTT.

Mất gói QoS 0 là hợp lệ. Website mất dữ liệu quá 5 s → OFFLINE, không xem DEMO/REPLAY là LIVE. Khi mất CAN thì can_ok=false, các trường hết hạn không giả số 0; WAIT_FIX cũng chưa có tọa độ nếu chưa có mốc. Không thay thế CSV UART F407 cho phân tích định lượng và snapshot recovery.

## Checklist chạy lần đầu (chờ đo thực tế)

| Test | Kỳ vọng / minh chứng cần lưu |
|---|---|
| Bring-up tắt mạng | UART ESP32 xác nhận INPUT=PWM, PCNT tăng gần 20 xung/s theo cửa sổ đủ dài; CAN 0x100/0x200/0x201 và CSV vẫn chạy bình thường. 25 mm/xung là quy ước. |
| Hotspot có Internet (2,4 GHz) | Serial #WEB đổi trạng thái Wi-Fi và MQTT; trang public nhận JSON hợp lệ, LIVE + branch noHall, cập nhật khoảng 2 Hz; lưu ảnh/trích log không chứa credentials. |
| Tắt hotspot >5 s | Web OFFLINE; PCNT/TWAI và CSV vẫn tiếp diễn. Đo khoảng cách giữa timestamp, count, CAN counters để kiểm tra chu kỳ 20 Hz chứ không chỉ nhìn đèn. |
| Bật lại hotspot | Worker thử lại theo backoff, web trở về LIVE khi có gói mới; không replay dữ liệu tồn đọng. |
| CAN mất/reset | Gửi pause + LF để dừng riêng 0x100: STM32 báo wheel stale (flags bit 4) sau ≥200 ms; PCNT và chiều CAN về ESP vẫn có thể hoạt động, nên can_ok trên web có thể vẫn true. Gửi resume + LF để rebase, không bù xung đã bỏ lỡ. Kiểm tra mất chiều về riêng: khi 0x200 hoặc 0x201 hết hạn thì can_ok=false; không tháo dây lúc đang cấp điện. |
| GPS chưa fix | WAIT_FIX hoặc OUTAGE tùy có mốc trước hay chưa, GPS raw_fix false khi không fix; false cũng được dùng khi nav thiếu/hết hạn, xem flags: null nếu chưa có NavStatus mới, không kết luận GPS mất fix; không điền giá trị vị trí chưa biết. |
| WEB_ENABLE=0 | Build và nạp chế độ riêng nếu cần xác nhận offline; vẫn có PCNT/TWAI/CSV, không có MQTT. |
| Chạy độc lập laptop | Chỉ sau khi xác nhận nguồn riêng đúng mức/đủ dòng cho từng bo, không cấp ngược ST-Link/USB, bus có GND chung; điện thoại hotspot và browser xem telemetry. Dây UART debug có thể bỏ nếu không thu log. |

Bring-up publisher ESP32, hotspot, broker/MQTT và web LIVE đã được chính người dùng xác nhận 27/12/2026. Dot không trực tiếp đo board; độ đều vòng 20 Hz khi mất mạng vẫn cần kiểm. Không coi kết quả build, host test hoặc replay là kết quả đo phần cứng.

## Bảo mật và riêng tư

MQTT TCP:1883 ở đây không mã hóa, không xác thực, broker và topic công khai. Có thể có bên thứ ba đọc, phát giả/trùng client, hoặc broker gián đoạn; trang WSS không làm cho chặng ESP32 → broker trở nên mã hóa hay xác thực. Chỉ dùng trình diễn dữ liệu tương đối và không nhạy cảm, không điều khiển thiết bị/xe. Tuyệt đối không gửi NMEA, GPS lat/lon, mật khẩu Wi-Fi, tài khoản hoặc thông tin đăng nhập website. Tọa độ tương đối vẫn có thể tiết lộ kiểu chuyển động; tránh chia sẻ khi có rủi ro riêng tư.

### Kết quả bring-up do người dùng báo cáo (27/12/2026)

- Đã nạp STM32 M3 NoHall Wi-Fi TFT và ESP32 NoHall Wi-Fi, verify PASS, người dùng xác nhận trên kit.
- ESP32 Serial báo `PCNT=OK TWAI=OK INPUT=PWM`; `rx_nav` và `tx_ok` tăng đều, xác nhận luồng CAN hai chiều đã hoạt động ở mức bring-up. Chưa có log/đo tỉ lệ mất khung hoặc hiệu chuẩn tốc độ/quãng đường để kết luận định lượng.
- Wi-Fi hotspot 2,4 GHz kết nối, MQTT connected/publish enabled; web greenyb.cv/ce437 báo LIVE, tuổi gói gần nhất khoảng 0,4 s theo quan sát (không phải phép đo RTT).
- Trong nhà chưa GPS fix: WAIT_FIX, x/y bỏ trống đúng thiết kế.
- 27/12: người dùng báo self-test TFT v2 hiện chữ/dải màu. 28/12: HUD live v2 bị loạn, nhưng chương trình CAN vẫn chạy; người dùng xác nhận test màn độc lập theo SmartT (14/14 mẫu) PASS trên đúng kit. Bản vá HUD_FIX chuyển CASET/PASET sang bốn lần ghi halfword chứa từng byte cao/thấp mỗi trục, đồng thời khớp BTR/GPIO slew của tester. **HUD live với HUD_FIX chưa nạp/đo.**
- **CHỜ ĐO THỰC TẾ**: HUD live sau bản vá, GPS ngoài trời, IMU/bias/yaw thực, rig/Hall (ngoài phạm vi NoHall), kiểm timeout/reset trên kit, timing 20 Hz khi có TFT hoặc mất mạng, sai số quỹ đạo và ảnh/log/video minh chứng. Bo đã ngắt sau lần self-test. Không có ảnh/log thực được đính kèm vào ZIP, không bịa số liệu.
