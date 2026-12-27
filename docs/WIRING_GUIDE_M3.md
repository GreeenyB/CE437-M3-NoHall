# CE437 – Nối dây M3: cấu hình NoHall dùng trên bàn và kế hoạch Hall ban đầu

**Phân vai:** ESP32 xử lý nguồn xung (tốc độ quy ước ở nhánh NoHall); STM32F407VET6 xử lý định vị. Vai trò hai ECU không đổi khi chọn A/PWM hoặc B/Hall.
Hai board nói chuyện với nhau bằng **CAN classic 250 kbit/s** qua 2 module **SN65HVD230**.
M1 (`CE437_Bench`) và M2 (`CE437_M2_DR`) giữ nguyên; phần tích hợp làm ở project mới `CE437_M3_CAN_DR`.

> Lưu ý: pin map dưới đây đúng theo datasheet STM32F407VET6 (LQFP100, 512 KB Flash) và ESP32-WROOM DevKit, nhưng **phải xem bo thật** xem các chân có được đưa ra header, nguồn/jumper thế nào. Nếu bo khác hoặc thiếu chân, dừng lại và chỉnh pin map trước khi cấp nguồn.

## Cấu hình để nạp hiện tại: NoHall Wi-Fi TFT v2 (27/12)

Các mục 1–13 bên dưới lưu kế hoạch Hall ban đầu; chúng không phải danh sách phần cứng đã đo hay cấu hình mặc định để nạp. Dùng [bảng nối dây NoHall](../firmware/source/START_HERE_NOHALL.md) và [hướng dẫn TFT FSMC](../firmware/source/CE437_M3_CAN_DR/docs/TFT_F4VE.md). Không thêm dây theo kế hoạch Hall/OLED vào kit NoHall.

- ESP32: jumper PWM GPIO27 → GPIO32 PCNT; TWAI TX25/RX26. Không Hall, nam châm, OLED hay rig. Wi-Fi dùng radio nội bộ.
- STM32: GPS TX → PB11; MPU SCL PB6/SDA PB7; CAN PB9 TX/PB8 RX; PA2 TX → RXD bộ log; SWD PA13/PA14; NRST tùy chọn, VAPP/VTref chỉ sense.
- Shield ILI9341: PD4/RD, PD5/WR, PD7/CS, PD13/A18; D2/D3 của bus LCD ở PD0/PD1. Không gán lại PD0/PD1 cho CAN.
- Hai SN65HVD230 6 chân: VCC 3V3 của từng board, CTX ← MCU_TX, CRX → MCU_RX. CANH ↔ CANH, CANL ↔ CANL. Mỗi module có 120 Ω (121); không lắp thêm. Khoảng 60 Ω H–L là **tiêu chí khi ngắt toàn bộ nguồn**, không phải phép đo đã báo cáo.
- Hai bo cấp nguồn USB qua cổng thích hợp, chung GND; không nối hai đường 3V3 hoặc 5V với nhau. Nếu VTref thấp bất thường, dùng đồng hồ đo VCC tại mỗi module CAN dưới tải trước khi nạp; đối chiếu [SN65HVD230 của TI](https://www.ti.com/product/SN65HVD230) 3,0–3,6 V. Không dùng probe cấp nguồn.
- TFT: self-test màu/chữ đã được người thao tác xác nhận. HUD thường, thời gian vẽ, GPS fix ngoài trời và sai số DR thực địa **CHỜ ĐO THỰC TẾ**.

## 1. Sơ đồ khối (kế hoạch lịch sử nhánh Hall)

```
Hall + nam châm trên bánh xe
        │
        ▼
ESP32 (ECU tốc độ)
  PCNT đếm xung → tính tốc độ
        │
        │ CAN 2.0, 250 kbit/s (2 chiều)
        │   0x100 tốc độ/số đếm: ESP32 → F407
        │   0x200/0x201 vị trí/trạng thái: F407 → ESP32
        ▼
STM32F407VET6 (ECU định vị)
  ├── NEO-6M qua USART3 (PB11)
  ├── MPU6050 qua I2C1 (PB6/PB7)
  ├── M2 Dead Reckoning 2D
  └── log CSV qua USART2 (PA2) hoặc gửi kết quả về ESP32 để log/Wi-Fi
```

## 2. Vật tư

| Thiết bị | Vai trò | Ghi chú |
|---|---|---|
| Kit STM32F407VET6 (kit LAB1) | ECU định vị | Chưa xác nhận model/revision bo và header |
| ESP32 DevKit (ESP32-WROOM) | ECU tốc độ + gateway | Thường có USB-UART CP210x/CH340 trên board |
| 2 × SN65HVD230 | Transceiver CAN | 3,3 V; kiểm tra điện trở 120 Ω onboard |
| NEO-6M + antenna | GPS | TX → PB11; 9600 baud |
| MPU6050 (GY-521) | Gyro Z | PB6/PB7, địa chỉ 0x68 |
| Hall rời + nam châm | Đo tốc độ bánh | Ưu tiên DRV5033 (3,3 V) nếu mua mới; A3144 dùng được nếu có |
| 2 × 120 Ω, 1/4 W | Kết thúc bus CAN | Chỉ thêm nếu module chưa có |
| 4,7 kΩ, tụ 100 nF | Pull-up Hall, lọc nguồn | Gần cảm biến |
| ST-Link / USB-UART 3,3 V | Nạp / log | USB-UART chỉ dùng RX + GND |
| Dây, breadboard, VOM | Đấu dây, kiểm tra | Không tin màu dây |

Không cần mua thêm: STM32 thứ hai, TFT ILI9341 (để lại), motor driver, MCU thứ ba.

## 3. Bảng nối dây STM32F407VET6 (ECU định vị)

| Module / chân | Nối tới | Ghi chú |
|---|---|---|
| NEO-6M VCC | Nguồn theo breakout đã xác nhận | Chip 2,7–3,6 V; VIN 5 V chỉ khi module có LDO phù hợp; đo đầu ra LDO ~3,3 V |
| NEO-6M GND | GND F407 | Chung mass |
| NEO-6M TX | **PB11** (USART3_RX) | Logic 3,3 V; 9600 8N1 |
| NEO-6M RX | Để hở | PB10 chỉ dùng khi cần cấu hình GPS |
| MPU6050 VCC | Nguồn theo breakout | VDD chip 2,375–3,46 V; đo LDO nếu dùng 3,3 V |
| MPU6050 GND | GND F407 | Chung mass |
| MPU6050 SCL | **PB6** (I2C1_SCL) | Pull-up 4,7 kΩ lên 3,3 V nếu board chưa có |
| MPU6050 SDA | **PB7** (I2C1_SDA) | Pull-up 4,7 kΩ lên 3,3 V nếu board chưa có |
| MPU6050 AD0 | GND | Địa chỉ 0x68 |
| USB-UART RXD | **PA2** (USART2_TX) | Logic 3,3 V; 115200 8N1 |
| USB-UART GND | GND F407 | **Không nối** TX và VCC của adapter |
| ST-Link SWDIO | **PA13** | SWD |
| ST-Link SWCLK | **PA14** | SWD |
| ST-Link NRST | NRST | Tùy chọn |
| ST-Link GND | GND F407 | Chung mass |
| ST-Link VTref | 3V3 target | Chỉ nếu đúng chân sense; không dùng để cấp nguồn bừa |
| SN65HVD230 #1 D/TXD | **PB9** (CAN1_TX, AF9) | Vào chân D của transceiver |
| SN65HVD230 #1 R/RXD | **PB8** (CAN1_RX, AF9) | Ra chân R của transceiver |
| SN65HVD230 #1 VCC/GND | 3V3 / GND của F407 | 3,3 V; không cấp 5 V |
| Nguồn F407 | USB/nguồn theo thiết kế kit | Xác nhận jumper nguồn trước khi cắm |
| PC6 / PC7 | **Không nối Hall** trong hệ thống B | Giữ cho M1 bench riêng (TIM3 CH1/CH2) |

Chân F407 **không dùng**:
- **PD0/PD1 có trên LQFP100**; không dùng cho CAN (CAN1 ở PB8/PB9). Trên bản TFT hiện tại hai chân này dành cho FSMC_D2/D3.
- **PA11/PA12** là CAN1 thay thế nhưng trùng USB FS, tránh dùng.
- PA13/PA14 dành cho SWD.
- Không đưa 5 V trực tiếp vào GPIO.

## 4. Bảng nối dây ESP32 DevKit (ECU tốc độ)

| Module / chân | Nối tới | Ghi chú |
|---|---|---|
| DRV5033 VCC | 3V3 ESP32 | Tụ 100 nF gần cảm biến giữa VCC–GND |
| DRV5033 GND | GND ESP32 | Chung mass |
| DRV5033 OUT | **GPIO32** | Pull-up 4,7 kΩ lên 3V3; PCNT đếm cạnh xuống |
| Encoder B (nếu nâng lên A/B) | **GPIO33** | Mức logic 3,3 V; xác nhận kiểu ngõ ra |
| SN65HVD230 #2 D/TXD | **GPIO25** (TWAI_TX) | Logic 3,3 V |
| SN65HVD230 #2 R/RXD | **GPIO26** (TWAI_RX) | Logic 3,3 V |
| SN65HVD230 #2 VCC/GND | 3V3 / GND ESP32 | 3,3 V |
| USB DevKit | PC | Cấp nguồn + log UART0 qua CP210x/CH340 |
| GND ESP32 | GND F407 | **Chỉ nối mass chung**, không nối 3V3–3V3 hay 5V–5V |

Nếu dùng **A3144** thay DRV5033:
- VCC Hall = **5 V** (theo datasheet A3144), GND chung.
- OUT (open-collector) vẫn kéo lên **3,3 V** bằng 4,7 kΩ và nối GPIO32.
- Kiểm tra module/breakout có pull-up cứng lên 5 V hay không; nếu có phải xử lý trước khi nối GPIO.
- A3144 đáp ứng với một cực (thường cực Nam hướng vào mặt cảm biến); thử thực tế để xác nhận.

ESP32 tránh dùng: GPIO6–11 (flash), các chân strapping (0, 2, 5, 12, 15) khi không cần, GPIO34–39 chỉ input. Bộ chân đã chọn: **GPIO25, 26, 32, 33**.

## 5. SN65HVD230 (áp dụng cho cả 2 module)

| Chân IC | Nối tới | Ghi chú |
|---|---|---|
| 1 — D | TX của MCU tương ứng | PB9 (F407) hoặc GPIO25 (ESP32) |
| 2 — GND | GND board tương ứng | Mass chung hai board |
| 3 — VCC | 3V3 board tương ứng | **Không cấp 5 V**; tụ 100 nF gần IC nếu chưa có |
| 4 — R | RX của MCU tương ứng | PB8 (F407) hoặc GPIO26 (ESP32) |
| 5 — VREF | Không nối | Để hở |
| 6 — CANL | CANL của module còn lại | Đi xoắn cặp với CANH |
| 7 — CANH | CANH của module còn lại | Không nối chéo H/L |
| 8 — RS | GND | Normal/high-speed nếu module đưa chân này ra |

- Đây là số chân **IC**; module có thể in nhãn `CTX/CRX` hoặc `D/R`. Xem đúng silkscreen trước khi cắm.
- Kết thúc bus: **một điện trở 120 Ω giữa CANH–CANL ở mỗi đầu** (2 đầu = 2 điện trở).
- Đo khi **tắt nguồn**: CANH–CANL khoảng **60 Ω** là đúng. 120 Ω → thiếu một đầu; 40 Ω → thừa một điện trở. Kiểm tra module có sẵn 120 Ω để không lắp trùng.
- Dây CANH/CANL nên xoắn với nhau, không nối chéo, GND chung.

## 6. Hall + nam châm trên bánh xe

- Gắn **8 nam châm nhỏ** cách đều 45° quanh vành bánh, **cùng cực** hướng ra mặt cảm biến (DRV5033 nhận cả hai cực; A3144 thường nhận cực Nam).
- Gá Hall cố định, khe hở khởi đầu **2–3 mm**; điều chỉnh theo độ mạnh nam châm và tín hiệu đo thực tế.
- Nam châm cố định chắc chắn, bánh quay không chạm cảm biến; chỉ thử xe tốc độ thấp.
- Chu vi bánh 20 cm + 8 nam châm → độ phân giải danh nghĩa 2,5 cm/xung. Phải quay đúng 10 vòng để đếm xung, sau đó hiệu chuẩn quãng đường 5–10 m thực tế.
- Nếu cần đo cả chiều lùi hoặc mịn hơn: dùng encoder A/B (GPIO32 = A, GPIO33 = B).
- IMU gắn cứng trên xe: quy ước +X hướng đầu xe, +Y sang trái, +Z hướng lên; quay trái 90° để kiểm tra dấu gyro Z.

Trả lời câu hỏi của thầy về "engine có Hall + magnet":
- Ví dụ động cơ DC giảm tốc **Pololu tích hợp encoder Hall A/B** có đĩa nam châm nhiều cực và 2 ngõ ra A/B, không cần gắn thêm nam châm.
- Với đồ án mô hình, **Hall rời + 8 nam châm trên bánh** là đủ và khả thi; không bắt buộc mua động cơ Pololu.
- Driver: ESP32 có PCNT + TWAI; F407 có bxCAN (cần viết driver mới trong M3); F407 TIM3 đã build PASS cho Hall/A-B ở M1 nhưng chưa kiểm chứng vật lý. Chưa có driver CAN cho ECU ô tô thật; chỉ là CAN giữa hai ECU mô hình.

## 7. Nguồn và GND

- Cấp nguồn **độc lập** cho hai board từ USB của cùng một PC khi chạy bench:
  - ESP32 DevKit: cáp USB riêng (nguồn + Serial).
  - STM32 kit: dùng cổng USB cấp nguồn của kit hoặc nguồn theo nhà sản xuất; **chưa xác nhận bo nên không cấp 5 V bừa vào header**.
- Hai SN65HVD230 lấy 3,3 V từ board kết nối với nó.
- **Nối GND chung** giữa hai board; **không nối 3V3–3V3**, **không nối 5V–5V**.
- Cắm hai cáp USB cùng lúc vào cùng PC được. Không đồng thời cấp USB và nguồn ngoài vào cùng một board nếu chưa xác nhận mạch nguồn cho phép.
- Nếu chỉ có một USB-UART TTL: dành cho STM32 (PA2/GND). ESP32 dùng USB-UART onboard của DevKit.
- ST-Link có thể cần cáp USB riêng; ST-Link không mặc nhiên có VCP để log.

## 8. Thứ tự đấu dây an toàn (tất cả chưa cấp nguồn)

1. Rút USB hai board, ST-Link, USB-UART và mọi nguồn ngoài.
2. Xác nhận model board, chân header, chiều chân module; chụp ảnh (xem mục 10). Không cắm theo màu dây.
3. Nối mass/GND chung trước; nối VCC từng module đúng nguồn; nối tín hiệu (GPS, IMU, Hall, USB-UART, SWD).
4. Nối D/R giữa mỗi transceiver và MCU; nối CANH ↔ CANH và CANL ↔ CANL giữa hai transceiver (dây xoắn); không đấu chéo H/L.
5. Kiểm tra hai điện trở kết thúc có sẵn mã 121 trên hai module thực; mỗi đầu chỉ một điện trở 120 Ω, không thêm điện trở ngoài.
6. Kiểm tra jumper nguồn, **BOOT0 = 0**, kiểu chân SWD/VTref.
7. Đo kiểm tra (mục 9) rồi mới cấp nguồn từng board riêng để kiểm tra rail; sau đó tắt nguồn, nối đủ bus CAN + GND, rồi cấp cả hai.

## 9. Checklist đo trước khi cấp nguồn / trước khi flash

- [ ] Điện trở CANH–CANL khi nối bus và **chưa cấp nguồn** ≈ **60 Ω** (2 × 120 Ω song song).
- [ ] Không có ngắn mạch rõ ràng giữa 3V3–GND và 5V–GND trên từng board (tiếng bíp tức thời do tụ không tính là ngắn).
- [ ] Đúng chiều TX/RX của hai SN65HVD230 (D ← TX MCU, R → RX MCU), không nối chéo CANH/CANL.
- [ ] BOOT0 = 0 khi chạy app; jumper nguồn đúng; SWD không cần kéo BOOT0 lên 1 để nạp.
- [ ] USB-UART chỉ nối RXD ← PA2 và GND; TXD/VCC adapter bỏ hở.
- [ ] Không nối 3V3 hai board, không nối 5V hai board, chỉ GND chung.
- [ ] VCC Hall đúng loại (DRV5033 = 3,3 V; A3144 = 5 V) và OUT không vượt 3,3 V.
- [ ] Sau khi cấp nguồn từng board: đo 3V3 ổn định, không nóng bất thường; đưa nam châm lại gần/ra xa, Hall OUT đổi mức 0 ↔ ~3,3 V.
- [ ] Không nối motor/nguồn motor, không chạy xe trong giai đoạn bring-up.

## 10. Ảnh cần chụp gửi lại trước khi flash

- STM32: mặt trước/sau, chữ trên chip **STM32F407VET6**, tên/revision bo; header PB6–PB9, PB11, PA2, PC6/PC7, PA13/PA14, SWD, GND, 3V3/5V; cận cảnh jumper BOOT0 và jumper nguồn; cổng USB/ST-Link onboard nếu có.
- Nếu ST-Link rời: model, màu dây và chân cắm.
- ESP32: toàn bộ board, chữ trên module (WROOM/S3/C3…), tên chip USB-UART, hai hàng header.
- Hai SN65HVD230: mặt trước/sau, thứ tự chân TX/RX/H/L, có điện trở 120 Ω/jumper termination hay không.
- GPS, MPU6050, Hall: mặt trước/sau, tên IC, chân VIN/VCC, chân tín hiệu.
- USB-UART: model chip, jumper chọn mức logic 3,3 V.
- Bánh xe/nam châm/encoder và ảnh toàn bộ dây sau khi đấu.

## 11. Kế hoạch firmware M3 (tóm tắt)

Tạo project mới `CE437_M3_CAN_DR/` (không sửa M1/M2 gốc):
- `esp32_speed_ecu/`: PCNT đọc Hall + TWAI gửi frame tốc độ, log CSV qua USB.
- `stm32_nav_ecu/`: copy module GPS/IMU/timestamp/log của M1 + core DR2D của M2 + bxCAN nhận/gửi.
- CAN classic 11-bit, 250 kbit/s, phát mỗi 50 ms:
  - `0x100` WheelSpeed (ESP32 → F407): 4 B tổng số đếm int32, 2 B tốc độ mm/s int16, 1 B sequence, 1 B flags (bit0 valid, bit1 có chiều, bit2 reset/resync).
  - `0x200` Position (F407 → ESP32): 4 B x_mm int32, 4 B y_mm int32.
  - `0x201` NavStatus (F407 → ESP32): 2 B yaw_mrad int16, 2 B v_mm_s int16, 1 B mode, 1 B flags, 1 B sequence, 1 B tuổi GPS đơn vị 100 ms (bão hòa 255).
- Mất CAN quá 200 ms: F407 đánh dấu dữ liệu tốc độ stale, không tích phân vô hạn; resync baseline khi ESP32 reset/wrap.

Thứ tự test:
1. M1 standalone trên F407 (flash, log UART, GPS/IMU).
2. ESP32 standalone PCNT: quay Hall 10 vòng, đúng số xung, đứng yên không đếm ma.
3. CAN trên bàn (không motor): hai node normal, gửi frame 0x100 thử, F407 giải mã đúng, không bus-off.
4. CAN hai chiều: ESP32 nhận 0x200/0x201 đúng sequence/dữ liệu.
5. Test fault: ngắt ESP32/CAN, F407 báo stale; khôi phục không nhảy vị trí sai.
6. Tích hợp M2: dữ liệu giả có kiểm chứng, GPS valid/outage/recovery.
7. Xe mô hình thật: hiệu chuẩn encoder/gyro, tuyến thẳng và chữ L, outage 5/10/20 s; so với mốc đo độc lập.

## 12. Còn phải xác nhận trên bo thật

1. Model/revision kit và các header có đủ chân không (PB6–PB9, PB11, PA2, PC6/PC7, PA13/PA14, SWD, GND, 3V3/5V).
2. Jumper nguồn, BOOT0 = 0, chân SWD/VTref, điện áp cấp module (GPS/MPU/Hall).
3. Điện trở kết thúc CAN (60 Ω khi tắt nguồn), đúng chiều TX/RX/H/L, không ngắn mạch.
4. Loại Hall thực có (DRV5033/A3144/module khác) và mức áp ngõ ra.
5. Loại ESP32 DevKit thực (ESP32-WROOM hay S3/C3) — nếu khác, chân TWAI/PCNT có thể phải đổi.

Nếu bất kỳ điểm nào chưa rõ, dừng đấu dây để xác minh trước.

## 13. Phụ lục lịch sử: phương án OLED (không lắp, không bật trong bản NoHall TFT)

Người dùng có sẵn ESP32 Dev Module + màn OLED 7 chân SPI 128×64 (SSD1306) dùng trong repo SmartT (`GreeenyB/SmartT`) với thư viện Adafruit_SSD1306 + Adafruit_GFX.

| OLED 7 chân | ESP32 |
|---|---|
| GND | GND |
| VDD | 3V3 |
| SCK | GPIO5 |
| SDA/MOSI | GPIO23 |
| RES | GPIO17 |
| DC | GPIO16 |
| CS | GPIO18 |

- Không trùng TWAI (GPIO25/26), Hall (GPIO32), encoder B (GPIO33), PWM giả lập (GPIO27).
- Màn hiển thị trạng thái M3: mode, LINK/NO CAN, số xung/tốc độ, x/y, yaw, GPS/CAN. Không có dữ liệu thì hiện `NO LINK`/`--`, không bịa số 0.
- Trong firmware ESP32 bật/tắt bằng define `ENABLE_OLED` (mặc định 1 trong kế hoạch cũ; bản NoHall Wi-Fi TFT hiện tại đặt 0). Nếu `display.begin()` thất bại thì cảnh báo Serial và firmware vẫn chạy.
- Đây là tính năng bonus, không thay đổi kiến trúc CAN/DR. Trong báo cáo/slide ghi rõ nguồn cảm hứng từ SmartT.
