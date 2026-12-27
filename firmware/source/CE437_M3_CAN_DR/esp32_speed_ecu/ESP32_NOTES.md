# ECU tốc độ (ESP32 DevKit classic)

**Toolchain:** Arduino-ESP32 3.3.11, FQBN `esp32:esp32:esp32`. Không cần thư viện ngoài nếu đồng thời đặt `WEB_ENABLE=0` và `ENABLE_OLED=0`; bản Wi-Fi mặc định cần PubSubClient 2.8; xem thư viện OLED ở cuối tài liệu. USB/UART0 115200 8N1. Lưu lại code/config trước khi đổi nhánh, không đổi dây khi còn điện.

- **B (tùy chọn, Hall):** OUT digital 0–3,3 V → GPIO32, pull-up 4,7 kΩ lên 3,3 V. Thử đưa nam châm lại gần rồi rút hẳn ra: PCNT chỉ tăng ở cạnh xuống. GPIO27 không nối. Một cảm biến/1 kênh không phân biệt chiều; bit direction-known = 0. Quan sát không có xung **không** đủ để kết luận cảm biến hỏng.
- **A (mặc định, giả lập):** giữ `INPUT_MODE_HALL` trong sketch thành 0 ; đã đặt trong bản NoHall. Tắt nguồn; **tháo OUT của Hall**, nối jumper GPIO27 → GPIO32 rồi cấp nguồn. LEDC mặc định 20 Hz / 50%, 1 cạnh xuống mỗi chu kỳ. Đo chênh count theo thời gian thực để so với 20 xung/s; không kỳ vọng chính xác một xung trên *từng* khung CAN vì hai bộ định thời không đồng bộ. A kiểm thử chuỗi GPIO/PCNT/CAN nhưng không thay thế kiểm tra Hall vật lý.
- TWAI normal 250 kbit/s, TX 25 / RX 26 → D / R của SN65HVD230 (3,3 V); bus hai đầu 120 Ω, chung GND. Cần node khác đang hoạt động để ACK. Không dùng CAN ô tô thật.
- `MM_PER_COUNT` mặc định 25 (mm/xung), chỉ là **hệ số quy ước** cho bench. Khi đã đo rig, cập nhật cả ESP32 lẫn `m_per_count` phía STM32 (m/xung = mm/xung ÷ 1000). Với bánh Ø70 mm, 4 cực độc lập, giá trị hình học gần 55 mm/xung, chưa phải hiệu chuẩn.
- PCNT bù lần tự reset ở giới hạn phần cứng ±30000 bằng `accum_count` + hai watch point, không xóa bộ đếm mỗi 50 ms. Giá trị trên dây là mẫu int32 theo modulo. Giới hạn thực nghiệm v1: mỗi phiên dưới 2³¹ xung; không giả định driver đếm vô hạn. Dùng cumulative count để tính quãng đường. Tốc độ mm/s = delta count × scale / delta thời gian mẫu thực, làm tròn và chặn int16; tốc độ thấp sẽ có số 0 xen kẽ.
- `0x100` mỗi 50 ms; không phát dồn khi trễ. Single-shot, tối đa 1 mẫu đang chờ truyền. Cờ valid = PCNT đã khởi tạo/đọc thành công, không xác nhận chất lượng dây Hall. Cờ reset/resync gửi khi khởi động, hồi phục bus-off hoặc `resume`; giữ qua các lần gửi lỗi cho đến khi TX_SUCCESS của **một khung hợp lệ có cờ reset**. ACK tầng CAN không chứng minh ứng dụng F407 đã sử dụng khung. Sau khi F407 khởi động trễ/mất khung, dùng timeout + rebase bên nhận.
- Lệnh USB kết thúc LF: `pause` ngừng phát 0x100, PCNT vẫn chạy; `resume` phát lại với yêu cầu đồng bộ. Có thể bấm EN để thử reset thật. Không ngắt dây bus đang có điện. Đóng chương trình capture nếu cần mở Serial Monitor (mỗi COM chỉ một chủ).
- CSV lặp lại tiêu đề mỗi 5 s để capture sau khi boot; các dòng `#` là chú thích. `seq` là số mẫu cục bộ uint8, kể cả mẫu không gửi được. `nav_seq` độc lập. `tx_ok` đếm TX_SUCCESS, `tx_skip` = bỏ qua trước khi gửi (kể cả pause), `tx_fail` = HW báo TX thất bại, `rx_xy/rx_nav` là số khung nhận riêng theo ID, `rx_overflow` đếm sự kiện đầy queue (không phải số khung chính xác đã mất), `serial_drop` đếm dòng bỏ khi TX UART bận. `can_ok` = cả hai loại khung trả về còn mới (<200 ms), không phải xác nhận cùng mẫu. `wheel_valid` cho biết PCNT đọc được.
- `x_mm,y_mm` và `yaw_mrad,mode,flags,gps_age_100ms` hiển thị *mẫu mới nhất của từng ID*, với hai tuổi riêng `xy_age_ms,nav_age_ms`. Nhóm giá trị tương ứng bỏ trống nếu mất/hết hạn; x/y chỉ hiện khi status còn mới và có cờ positioned, yaw chỉ hiện khi có cờ heading_ok. **0x200 không có số mẫu**, không suy ra cặp XY/trạng thái chắc chắn cùng timestep sau khi mất khung, cũng không suy ra RTT ứng dụng từ hai seq độc lập. Log UART F407 là nguồn chuẩn cho phân tích theo timestep. Đo RTT thật cần phép kích thích có token/echo riêng, ngoài ba frame gốc.
- `input_mode=HALL` hay `PWM` tách nguồn kích thích. Tốc độ/đường đi với hệ số quy ước không phải quãng đường xe đã đo. CSV ESP32 là telemetry, không thay cho log raw GPS, góc gyro và snapshot recovery khi kiểm chứng M2.

Từ thư mục gốc `CE437_M3_CAN_DR`, đã cài đúng core trên máy:

```text
arduino-cli core list
# Nếu chưa có thư viện:
arduino-cli lib install PubSubClient@2.8
arduino-cli compile --fqbn esp32:esp32:esp32 esp32_speed_ecu
# Nếu chủ động muốn thử nhánh Hall (không thuộc NoHall):
arduino-cli compile --fqbn esp32:esp32:esp32 --build-property "compiler.cpp.extra_flags=-DINPUT_MODE_HALL=1" esp32_speed_ecu
```

Nếu dùng Arduino IDE: chọn **ESP32 Dev Module** / 3.3.11, sửa define đầu file, Verify rồi kiểm tra đúng đấu dây nhánh A/B trước Upload. Xem lại banner `INPUT=HALL/PWM` sau reset. Build/link xác nhận API và ảnh firmware, **không xác nhận điện áp, số xung hay bus ACK trên bo thật**.

## Wi-Fi/MQTT public (mặc định bật)

- `WEB_ENABLE=1`, `WEB_PUBLISH_MS=500` (~2 Hz). Đổi `WEB_WIFI_SSID` / `WEB_WIFI_PASSWORD` trong sketch hoặc qua define. Chỉ cấu hình mật khẩu ở bản firmware private; không commit/public ZIP có mật khẩu. Không dùng thông tin đăng nhập trang chủ.
- Wi-Fi radio tích hợp, **không thêm GPIO, không đổi GPIO25/26/32/27, không đổi dây CAN và không dùng OLED** trong bản này.
- Broker TCP `broker.hivemq.com:1883`, topic `greenyb/ce437/23521100/telemetry`, JSON `ce437.m3.v1`, QoS 0, retain false, không nhận lệnh, client id riêng từ eFuse MAC hex. Browser WSS: `wss://broker.hivemq.com:8884/mqtt`; trang public https://greenyb.cv/ce437/.
- PubSubClient chạy ở task FreeRTOS ưu tiên thấp trên core 0; queue gửi snapshot không chặn loop 20 Hz. Reconnect Wi-Fi/MQTT backoff khoảng 2–30 s; không phát lại snapshot cũ >200 ms khi kết nối lại. `#WEB` do main in khi trạng thái đổi; không xen thêm cột CSV. Lệnh pause/resume vẫn chỉ dành cho CAN như cũ; không có lệnh mới.
- CAN tươi là hai ID nhận được riêng trong hạn; không đồng nghĩa XY và NavStatus cùng timestep. Chỉ xuất mode/flags/pose/yaw khi phù hợp cờ và độ tươi, giá trị số/trạng thái chưa biết là JSON null; boolean gps_fix=false nếu nav thiếu/hết hạn (xem can_ok/gps_age_ms). `gps_age_ms` là byte age × 100, riêng 255 là null; `unc_cm=null` vì CAN không chứa uncertainty. `speed_mm_s` từ wheel report local, `enc_count` từ reportCount, không dùng số tọa độ thô GPS/NMEA.
- Broker public TCP không xác thực/mã hóa, không có đảm bảo publisher; bất kỳ ai cũng có thể đọc/giả mạo topic. Chỉ telemetry tương đối và không dữ liệu nhạy cảm. Web không cần thông tin đăng nhập root. Xem [WEB_TELEMETRY](../docs/WEB_TELEMETRY.md).
- Tắt web để kiểm tra offline, không cần PubSubClient: `arduino-cli compile --fqbn esp32:esp32:esp32 --build-property "compiler.cpp.extra_flags=-DWEB_ENABLE=0" esp32_speed_ecu`. Kết quả build không xác nhận radio/broker thật; chờ thử trên board.

## OLED SPI tùy chọn lịch sử (v2, không áp dụng bản NoHall)

Màn hình SSD1306 SPI 128×64, cấp mức logic 3,3 V. Chỉ xác nhận pin khi nhìn module thật (không phải module I2C chỉ có 4 chân):

| SSD1306 SPI | ESP32 DevKit classic |
|---|---|
| SCK / D0 | GPIO5 |
| MOSI / D1 / SDA | GPIO23 |
| RES / RST | GPIO17 |
| DC / A0 | GPIO16 |
| CS | GPIO18 |
| GND | GND |
| VCC | 3V3 nếu module hỗ trợ; kiểm tra nguồn thực tế |

GPIO5 là chân strapping; mạch OLED không được kéo mức sai khi reset. Một số ESP32-WROVER/bo có PSRAM sử dụng GPIO16/17; pin map này dành cho ESP32-WROOM classic, phải kiểm tra model. Không nối MISO. Không cấp 5 V vào tín hiệu GPIO. Không cần màn hình để vận hành CAN.

Cài các thư viện qua Arduino Library Manager: **Adafruit SSD1306**, **Adafruit GFX Library**, **Adafruit BusIO** (dependency). OLED mặc định tắt (`ENABLE_OLED=0`); chỉ đặt 1 khi chủ động chọn phần cứng OLED cũ. Nếu không có màn hình hoặc chưa cài thư viện, sửa define thành 0 hoặc build với cờ dưới; các phần PCNT/CAN/CSV vẫn hoạt động.

```text
arduino-cli lib install "Adafruit SSD1306" "Adafruit GFX Library" "Adafruit BusIO"
arduino-cli compile --fqbn esp32:esp32:esp32 esp32_speed_ecu
arduino-cli compile --fqbn esp32:esp32:esp32 --build-property "compiler.cpp.extra_flags=-DINPUT_MODE_HALL=0" esp32_speed_ecu
arduino-cli compile --fqbn esp32:esp32:esp32 --build-property "compiler.cpp.extra_flags=-DENABLE_OLED=0" esp32_speed_ecu
arduino-cli compile --fqbn esp32:esp32:esp32 --build-property "compiler.cpp.extra_flags=-DENABLE_OLED=0 -DINPUT_MODE_HALL=0" esp32_speed_ecu
```

Màn hình gọi SPI.begin(5,-1,23,18) rõ ràng trước begin của thư viện; tốc độ SPI 4 MHz. Chỉ cập nhật 400 ms/lần, sau đọc PCNT/gửi CAN/CSV, không delay thêm; truyền màn hình đồng bộ khoảng 2,05 ms payload, chưa đo thời gian thực. Hai frame vị trí và trạng thái không ghép cặp chắc chắn, OLED chỉ hiển thị mẫu mới nhất còn hạn và có cờ hợp lệ: mode, CAN, tuổi/fresh GPS thô (G:Y/N; không đồng nghĩa estimator dùng GPS, nhất là LOCAL_ORIGIN), tick, tốc độ mm/s, x/y (mm), yaw (mrad). Dấu `!` = path_uncertain, `--` = không đủ dữ liệu/hết hạn. Tuổi GPS 255 biểu thị bão hòa/không rõ; OLED ghi SAT/? thay cho thời gian đo chính xác. `PWM SIM` là giả lập xung, không phải xe thật. Nếu begin trả về false, báo `#OLED init FAIL` rồi vẫn chạy. SPI chỉ ghi, không có ACK để nhận biết màn hình không được cắm hoặc nối sai; kết quả begin true KHÔNG chứng minh màn hình thật sáng. Chưa đo màn hình vật lý, không dùng ảnh giả làm minh chứng.
