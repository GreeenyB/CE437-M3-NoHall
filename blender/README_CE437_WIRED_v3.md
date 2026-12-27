# CE437 M3 • Wired scene v3

## Chạy trên Blender

Script độc lập, không cần texture hoặc add-on. Chạy trong tiến trình Blender mới:

    blender --background --python-exit-code 1 --python ce437_wired_v3.py -- --out CE437_output_v3
    blender --background --python-exit-code 1 --python ce437_wired_v3.py -- --branch A --out CE437_output_v3

Mặc định nhánh B; thêm --branch A để thay Hall bằng jumper PWM, thêm --hide-tft để tạm tháo mô hình shield và nhìn bo JL-32/các linh kiện bên dưới. Mặc định 1920 × 1080, Cycles CPU, 64 samples; --samples 8 --scale 50 để preview hoặc --no-render để chỉ tạo .blend. Tên đầu ra CE437_M3_wired_B_v3 hoặc CE437_M3_wired_A_v3 (thêm _bare khi ẩn TFT). Không cần script v2. Nếu trùng tên đầu ra v3, script ghi đè tệp đó.

## Thay đổi theo ảnh

- ESP32 DevKit classic PCB đen 38-pin, shield WROOM, USB micro; GY-GPS6MV2 xanh với anten gốm rời/cáp coax; GY-521 xanh 8 pin; hai SN65HVD230 xanh; PL2303HX USB-A; Hall TO-92 và 3 nam châm Ø5×2 mm.
- ST-LINK/V2 kiểu hộp trắng có Mini-USB và cáp ribbon 20 sợi, thay dongle nhỏ. Có 5 net logic SWDIO, SWCLK, NRST, GND và VTref sense; sọc đỏ là dấu pin 1 của ribbon, không phải đường cấp nguồn bo.
- Bỏ hẳn OLED riêng trên ESP32 và 7 dây SPI. TFT ILI9341 3.2 inch cắm dạng shield lên STM32F407VET6 trong cả A/B. Mặt kính để trống trong mô hình, không phải ảnh quan sát. Firmware v2 đã tích hợp driver TFT qua FSMC 16-bit. Ngày 27/12/2026, người thao tác xác nhận self-test hiện dải màu và chữ sau khi sửa thao tác ghi 16-bit; HUD live trên kit chưa thử. Shield dùng header trực tiếp, vì vậy không có dây TFT rời trong scene. Nếu lắp không có OLED, đặt ENABLE_OLED=0 trong cấu hình firmware ESP32 hiện có. Đây không phải bản cập nhật firmware.
- Collection TFT_ILI9341 hiện mặc định. Bật/tắt đồng thời icon monitor/camera trong Outliner hoặc dùng --hide-tft khi dựng mới.

## Nối dây logic

| Khối | Net |
|---|---|
| GPS | TX → PB11, nguồn theo breakout, GND từ STM32; RX hở |
| MPU6050 | PB6=SCL, PB7=SDA, 3V3/GND cục bộ; AD0=GND |
| CAN node 1 | CTX (D) ← PB9, CRX (R) → PB8, 3V3/GND cục bộ STM32 |
| CAN node 2 | CTX (D) ← GPIO25, CRX (R) → GPIO26, 3V3/GND cục bộ ESP32 |
| CAN bus | H–H, L–L, 250 kbit/s; mỗi module thật có sẵn 120 Ω (121), không thêm R ngoài; H–L dự kiến ≈ 60 Ω khi cả hai đầu nối và tắt nguồn |
| ST-LINK/V2 CN3 | SWDIO pin 7 → PA13, SWCLK pin 9 → PA14, NRST pin15 → NRST, GND ví dụ pin20 → GND, VAPP pin1 → 3V3 target **sense** (không cấp nguồn) |
| USB-UART PL2303HX | PA2 → RXD, GND; TXD/VCC adapter hở |
| Nhánh B | DRV5033 dạng TO-92, VCC 3V3, GND, OUT → GPIO32, OUT kéo lên 3V3 qua 4,7 kΩ |
| Nhánh A | GPIO27 → GPIO32; LEDC 20 Hz, duty 50%; tháo Hall OUT, chọn firmware A |
| Mass | GND chung STM32–ESP32; KHÔNG nối 3V3–3V3 hay 5V–5V |
| TFT | Shield minh họa, không mô phỏng net LCD; firmware v2 điều khiển bằng FSMC16 |

Hai module CAN trong mô hình còn vỏ terminal vít minh họa; bản thật chỉ có header 6 chân (3V3/GND/CTX/CRX/CANH/CANL). Nhánh B là phương án Hall chưa thử, không dùng minh họa B để chứng minh có đo bánh xe.

**Quan trọng:** ảnh TO-92 là A3144 nhưng scene giữ DRV5033 để phù hợp nguồn 3V3 đã chốt. Nếu thực tế dùng A3144, phải cấp VCC theo datasheet (thường 5 V trên loại rời), OUT open-collector vẫn kéo lên 3V3; kiểm tra breakout không kéo cứng OUT lên 5 V. Không cắm A3144 vào rail 3V3 rồi giả định hoạt động. Nguồn GPS/IMU phải phù hợp breakout thật.

Đầu IDC trên kit chỉ mô hình hóa dạng cơ khí và net logic. Phải xác nhận đúng pinout 20-pin, pin 1, VAPP/VTref và GND ở đầu target trước khi gắn, hoặc dùng breakout đã xác nhận. Không nối nguồn ra của probe vào rail target. Tham khảo ST UM1075, bảng CN3: https://www.st.com/resource/en/user_manual/um1075-stsw-link007.pdf . Vị trí các header trên ESP32/STM32 là minh họa cho luồng dây, rail lặp lại biểu diễn fanout cục bộ, không phải bản đồ chân vật lý. Với kit/shield đã dùng, bus TFT là FSMC16: RD=PD4, WR=PD5, CS=PD7, RS/A18=PD13. Bản kit khác cần đối chiếu connector và pin trước khi gắn. Không coi hình render là minh chứng đã đo thực.

## Kiểm tra khi dựng v3 ban đầu

Các mục dưới đây là kết quả ở lượt dựng ban đầu bằng Blender 4.3.2, không phải phép đo kit:
- Dựng .blend và render thử cả B và A thành công; TFT hiện cả hai, tùy chọn ẩn được kiểm tra.
- 29 đoạn net logic tổng cộng (bao gồm hai cấu hình), B 28 active, A 26 active. Không tính 15 sợi ribbon IDC chưa gán net, anten RF hoặc đường mạch trên bo. Kiểm tra đầu-cuối, tập net, nguồn 3V3 riêng, VTref riêng khỏi nguồn và TFT không có net: PASS.
- Không còn module, nhãn hoặc dây OLED/SSD1306 trong script tạo scene. PNG preview 1344 × 756. Script mặc định vẫn tạo PNG 1920 × 1080.
- Blender dùng để kiểm lại hai file RC được ghi trong báo cáo phát hành ở bộ FINAL; việc mở lại cảnh không thay thế kiểm thử HUD live trên kit.

