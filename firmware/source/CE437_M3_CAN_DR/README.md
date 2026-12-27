# CE437 M3 • Hai ECU CAN ước lượng quỹ đạo 2D

**HUD PREMIUM 28/12/2026 (ưu tiên cập nhật này):** người dùng đã xác nhận HUD_FIX cũ hiển thị đúng trên kit. Bản Premium chỉ đổi renderer và layout, dùng tile 16×16 ≤256 pixel/lượt, giữ driver TFT nguyên byte; chưa nạp kit mới. Xem `CE437_HUD_DESIGN.md` và `HUD_FIX_FLASH_FIRST.md` ở thư mục gốc của ZIP. Các mô tả kích thước/trace v2 và HUD_FIX ở dưới là lịch sử; không suy thành số đo bản Premium.

**Cập nhật HUD_FIX 28/12/2026 (ưu tiên hướng dẫn này):** tester màn độc lập 14/14 mẫu PASS trên kit theo xác nhận của chủ kit; HUD live v2 cũ bị loạn. Driver mới dùng CASET/PASET tách bốn byte thành bốn halfword, đồng thời khớp BTR và OSPEEDR của tester. HUD_FIX cũ đã hiển thị đúng; Premium chưa kiểm trên board. Dùng BIN live sẵn trong `build/f407ve_tft/`; xem `../HUD_FIX_FLASH_FIRST.md`. ESP32 giữ nguyên.

**ESP32 đo xung. STM32F407VET6 tính vị trí.** Đây là hệ thống hai ECU mô hình trên bàn, không giải mã CAN của ô tô thương mại. Bản phát hành không kèm log thô chạy trên bo, tọa độ hoặc sai số thực địa; các xác nhận bring-up dưới đây là do người dùng báo cáo. Các ví dụ REPLAY là tín hiệu tổng hợp có nhãn.

```
B: Hall + nam châm ─┐
A: GPIO27 PWM ─────┴─ GPIO32 / PCNT → ESP32 → 0x100 → F407 + DR2D ← GPS, IMU
                                         ← 0x200,0x201 ←┘          │
                                    USB-UART0 / Wi-Fi MQTT     PA2 → USB-UART
                                    web public                CSV thí nghiệm chính
```

**Bản v2: target STM32F407VET6** (LQFP100, flash 512 KiB 0x08000000–0x0807FFFF, SRAM thường 128 KiB 0x20000000–0x2001FFFF; CCM 64 KiB tại 0x10000000 không dùng). Không dùng ELF cũ của target F405. HSI 16 MHz, AHB/APB1/APB2 chia 1 như M1.

**Bản NoHall Wi-Fi + TFT: A/PWM, WEB_ENABLE=1 và không OLED là mặc định**; B tùy chọn. Radio Wi-Fi và publisher MQTT không thêm chân, không đổi CAN/PCNT/LEDC. Web public: https://greenyb.cv/ce437/. A chỉ là **xung điện giả lập**, không chứng minh đã đo vận tốc thật. Trong cả hai nhánh, bus CAN vật lý chạy normal khi có hai board. Cách dùng nhanh: [QUICK_START](docs/QUICK_START.md). [Protocol](CAN_PROTOCOL.md) · [Ma trận test](docs/BENCH_TEST_PLAN.md) · [Kịch bản demo](docs/DEMO_SCRIPT.md) · [Ghi chú ESP](esp32_speed_ecu/ESP32_NOTES.md).

### Phần cứng & chân

| Bo | Tín hiệu | Nối tới |
|---|---|---|
| STM32F407VE, LQFP100 | PB8 CAN1_RX, PB9 CAN1_TX (AF9) | R và D của SN65HVD230 #1 |
| F407 | PB11 USART3_RX (AF7), 9600 8N1 | TX của NEO-6M mức 3,3 V; GPS RX bỏ hở |
| F407 | PB6 SCL, PB7 SDA (AF4) | MPU6050 I2C1, AD0=GND (0x68; driver cũng thử 0x69); kéo lên 3,3 V |
| F407 | PA2 USART2_TX (AF7), 115200 8N1 | USB–UART RXD + GND, bỏ TXD/VCC adapter |
| F407 | PA13 SWDIO, PA14 SWCLK | ST-LINK/V2 20-pin CN3: 7 SWDIO, 9 SWCLK, 15 NRST tùy chọn, 20 GND, 1 VTref/VAPP sense; xác nhận connector/pinout bo, không cấp nguồn từ chân sense |
| ESP32 DevKit **classic** | GPIO25 TWAI_TX / GPIO26 TWAI_RX | D / R của SN65HVD230 #2 |
| ESP32 | GPIO32 PCNT (cạnh xuống) | B: OUT Hall; A: jumper từ LEDC GPIO27 **thay cho Hall** |
| ESP32 | UART0 trên USB DevKit | PC 115200 qua cầu USB–UART, không phải native CDC |
| TFT ILI9341 3.2 inch | shield trên STM32, nếu gắn | FSMC16 NE1/A18; driver mặc định bật cho bộ được chủ kit xác nhận; [pin map, self-test, fallback](docs/TFT_F4VE.md); không nối OLED |

Chú ý đây là tên chân MCU, không phải thứ tự chân header trên PCB. Theo DS8626, PB8/PB9 lần lượt là chân chip 95/96 và PD0/PD1 là chân 81/82 của LQFP100; không dùng số này để đoán chân đầu nối.

Mỗi transceiver dùng 3,3 V cục bộ; RS→GND (normal), VREF để hở; CANH nối H, CANL nối L, dây xoắn, GND chung. Hai module theo ảnh 6 chân: 3V3, GND, CTX (D/TX), CRX (R/RX), CANH, CANL. Có sẵn 120 Ω mỗi đầu (mã 121): không lắp điện trở ngoài; xác minh đo thực tế. **Tắt hết nguồn**, đo H–L khoảng 60 Ω và kiểm tra rail–GND không chập. Không nối 3V3/5V giữa hai board. Xác nhận bo, nguồn, jumper, header và vị trí RS/D/R từ bo thật; không dựa vào màu dây. BOOT0 thấp cho khởi động flash. PC6/PC7 chỉ dành cho M1 bench riêng; PD0/PD1 không dùng cho CAN, nay dùng FSMC D2/D3 của TFT; PA11/PA12 tránh xung đột USB. Header/jumper và các ngoại vi gắn sẵn trên kit vẫn cần xác minh.

DRV5033 chạy 3,3 V; A3144 rời thường cần 5 V. OUT open-drain/collector kéo lên **3,3 V** qua 4,7 kΩ, tụ 100 nF ở cảm biến. Nếu module có pull-up cố định 5 V, phải khắc phục trước; đo OUT 0↔3,3 V khi đưa/rút nam châm rồi mới nối GPIO32. Cấp VIN GPS/MPU theo đúng breakout thực tế, không giả định chịu 5 V ở chân tín hiệu.

### Phần mềm và nguồn gốc

- `common/`: codec byte tường minh, không ép con trỏ qua struct; xử lý count/sequence/reset/timeout độc lập thiết bị.
- `stm32_nav_ecu/`: parser RMC, USART/GPS, MPU/I²C, SysTick kế thừa **M1**; startup rà lại vector F407 và linker retarget 512 KiB; bỏ hẳn cấu hình GPIOC/TIM3. `dr2d.c/.h` từ **M2** giữ nguyên. Mới: bxCAN polling, bộ đếm đã khử reset, adapter DR, CSV 20 Hz, gốc cục bộ tùy chọn và TFT HUD riêng ở các lượt idle. Không HAL, không HSE, không dựa vào .ioc.
- `esp32_speed_ecu/`: Arduino-ESP32 3.3.11, PCNT mới + TWAI; sketch có codec cùng layout tự chứa để Arduino IDE build trực tiếp; không cần chép file khi build. Không dùng API PCNT legacy. GPIO33 **chưa triển khai** chiều B; chế độ hiện tại chỉ tiến. Publisher Wi-Fi/MQTT dùng PubSubClient 2.8, tách worker FreeRTOS ưu tiên thấp trên core 0. Vòng 20 Hz chuyển snapshot qua queue không chờ; DNS/kết nối TCP/MQTT chạy ở worker, không ở đường PCNT/TWAI. Backoff reconnect khoảng 2–30 s; không phát bù snapshot cũ quá 200 ms.
- `tools/`, `tests/`: build/kiểm thử C/Python; thu dữ liệu và lưu byte gốc; plot từ CSV/serial; chạy C M2 thật trên host cho replay, đánh giá rig với tập hiệu chuẩn tách riêng.

### TFT ILI9341 3.2 inch (STM32, mặc định bật)

Cùng board/shield mà người dùng xác nhận đã chạy SmartT_V2_2_GrandFinal. Driver FSMC16 bare-metal theo pin map/chuỗi lệnh thật từ SmartT `lcd.c/lcd_bus.c`, không đổi HSI16 hoặc dây ngoài. Init theo thời gian (không HAL_Delay), một lần ghi tối đa 256 pixel ở HUD, không full framebuffer; trong loop chỉ chạy khi chưa đến tick 50 ms và còn ≥5 ms. Chụp snapshot từ STM32 mỗi 250 ms; redraw tile giao vùng dữ liệu đổi. TFT self-test hiện màu và chữ sau bản vá 16-bit đã được người dùng xác nhận ngày 27/12; HUD live/timing chưa kiểm trên bo. Lệnh mặc định `firmware` → build/f407ve_tft; `firmware --tft-selftest` giữ splash; `firmware --no-tft` fallback không đụng FSMC hay chân màn. Xem [TFT_F4VE](docs/TFT_F4VE.md).

### Một chu kỳ STM32

PB11 nhận RMC qua IRQ → parser checksum; I²C đọc gyro Z ở vòng 20 Hz. Bộ đếm mới nhất từ CAN được đổi sang count liên tục của phiên F407, **không tích phân tốc độ tức thời**. DR dùng Δcount × hệ số đo và góc quay gyro; GPS mới, hợp lệ và đủ tươi mới được neo vị trí. Mất GPS → OUTAGE; khi quay lại, lưu dự đoán **trước** hiệu chỉnh và GPS mới, rồi mới neo lại. (x,y) mặc định là tọa độ cục bộ Đông/Bắc (mốc GPS đầu); yaw dương ngược kim đồng hồ từ +X. Hướng ban đầu và bias phải được đo/đặt; MPU6050 không tự tìm Bắc ở trạng thái tĩnh.

`M3_MM_PER_COUNT=25.0` và `MM_PER_COUNT=25.0f` là **quy ước demo** cho hai MCU. Thay cả hai sau hiệu chuẩn. Rig Ø70 mm với 4 nam châm cho xấp xỉ 55 mm/xung theo hình học, không phải 25 mm và chưa phải kết quả đo. Chỉnh bias, heading, hướng đặt trục ngay trong `stm32_nav_ecu/include/m3_config.h`; chỉ bật `M3_CALIBRATED` sau khi đo. Không dùng mô hình này để điều khiển phương tiện thật.

### Các chế độ không được nhập nhằng

| Chế độ | Dữ liệu/ghi nhãn |
|---|---|
| LIVE mặc định | GPS + IMU + Hall hoặc PWM; chưa có fix thì WAIT_FIX, x/y chưa biết; không tự giả fix |
| `--local-origin` trên F407 | Lượt riêng trên bàn: đặt (0,0) và heading thủ công khi có IMU/PCNT hợp lệ; GPS raw vẫn log nhưng **không bao giờ dùng** để neo. Có `#ORIGIN,LOCAL_ORIGIN` và flags bit 13. x/y tương đối, không có vị trí tuyệt đối hoặc GPS recovery. |
| `--mask-ms 10000` trên F407 | Sau fix thực đầu + 5 s, bỏ qua cập nhật GPS trong 10 s; vẫn ghi raw GPS. Không giả lập mất tín hiệu RF. |
| `analyze.py replay` | M2 C chạy trên **host**, kịch bản thẳng/L đồng bộ encoder/gyro/GPS, truth độc lập giải tích; không phải HIL hoặc thu từ board. |

UART F407 là bản ghi chuẩn theo mẫu 20 Hz, thường <110 B/dòng dữ liệu (khác dòng tiêu đề/diagnostic). Các cột x/y/yaw/unc/gz chưa hợp lệ để trống. `enc_count` là count liên tục đã rebase **trên F407**, không nhất thiết bằng số thô ESP. `flags` là bitmask M2 (`dr2d.h`) + bit12 wheel stale, bit13 local origin; không lẫn với byte flags 0x201. `gps_valid` = RMC A mới ≤ 2500 ms, không có nghĩa estimator đã sử dụng; `gps_used` chỉ bật ở lần neo. Độ bất định là heuristic chứ không phải khoảng tin cậy. `gz_mdps`: milli-độ/giây trước trừ bias.

Dòng comment trong bản thu raw: `#NMEA,$...*hh` RMC nhận được (kể cả RMC V); `#REC,t_ms,pre_x_mm,pre_y_mm,gps_x_mm,gps_y_mm,pre_chain_ok`; `#DIAG,t_ms,rx100,tx_pairs_enqueued,tx_ok,tx_fail,tx_skip,fifo_overrun,busoff_seen,missing_seq,rebase,ignored,gps_bytes,gps_rmc,gps_bad,gps_uart_err`. Không có RMC không đồng nghĩa chắc chắn receiver mất nguồn. Dữ liệu tọa độ thật có thể riêng tư; chỉ chia sẻ phần cần cho báo cáo.

### Telemetry public qua Wi-Fi/MQTT

Publisher gửi một JSON UTF-8 mỗi lần (mặc định khoảng 500 ms) với schema `ce437.m3.v1`, nguồn `esp32`, topic `greenyb/ce437/23521100/telemetry`, broker TCP `broker.hivemq.com:1883`. Web subscribe cùng topic bằng WSS `wss://broker.hivemq.com:8884/mqtt`. Chỉ publish QoS 0, không retained, không nhận lệnh. Client id riêng kiểu `ce437-23521100-<chipid>` lấy từ eFuse MAC (hex).

- `WEB_ENABLE=1` là mặc định. Dùng `WEB_ENABLE=0` để build không Wi-Fi/MQTT và không cần PubSubClient.
- `WEB_PUBLISH_MS=500`; `WEB_WIFI_SSID`, `WEB_WIFI_PASSWORD` được cấu hình trong sketch hoặc override bằng define. ZIP riêng gửi cho người sở hữu, không public mật khẩu Wi-Fi; xóa/thay placeholder trước khi commit hoặc chia sẻ.
- CSV ESP32 giữ nguyên; thêm các dòng `#WEB` báo chuyển trạng thái, không spam mỗi chu kỳ. Cơ chế pause/resume CAN cũ giữ nguyên; không có lệnh MQTT điều khiển.
- `x_mm/y_mm` là tọa độ cục bộ, chỉ hiện nếu status còn mới và positioned; yaw chỉ khi heading_ok. Không ghép chắc chắn 0x200 và 0x201 cùng timestep. `unc_cm=null` vì protocol không mang uncertainty; `gps_age_ms=null` nếu byte tuổi 255. Mất CAN hay dữ liệu hết hạn thì vị trí/tuổi chưa biết không được điền giả; gps_fix=false nếu status thiếu/hết hạn, dùng can_ok/gps_age_ms để phân biệt trạng thái không biết.
- MQTT broker TCP công khai, không xác thực, không mã hóa; topic có thể bị đọc/giả mạo, và relative x/y vẫn tiết lộ chuyển động. Không gửi GPS thô, NMEA, credentials hoặc thông tin đăng nhập website; không dùng telemetry làm bằng chứng xác thực hoặc điều khiển. Không bật publish dữ liệu nhạy cảm.

Xem [WEB_TELEMETRY](docs/WEB_TELEMETRY.md) cho bảng field, cài thư viện và phép thử mạng/lỗi.

### Mức kiểm chứng

Build/host và test vật lý là bằng chứng khác nhau. Kết quả build thành phần trong [BUILD_VERIFICATION](docs/BUILD_VERIFICATION.md). Riêng bring-up trên kit thật ngày 27/12 do người dùng báo cáo; chưa có log/ảnh minh chứng gốc để Dot kiểm độc lập. Không suy kết quả CAN/Wi-Fi bring-up thành kiểm timing, độ chính xác hay độ ổn định ngoài thực địa.

### OLED lịch sử (không dùng trong bản NoHall) và target M1 tùy chọn

Tùy chọn lịch sử của v2, hiện đã tắt mặc định: OLED SSD1306 128×64 SPI 7 chân trên ESP32 Dev Module, VCC 3,3 V/GND; D0/CLK→GPIO5, D1/DIN→GPIO23, RES→17, DC→16, CS→18. Không nhầm module I2C 4 chân. Kiểm tra chip/module ESP32 classic WROOM; GPIO16/17 của WROVER có thể đang dùng PSRAM; GPIO5 là chân strap lúc boot, module OLED không được ép mức sai khi reset. Không cố nối nếu xung đột; build `ENABLE_OLED=0` nếu không dùng OLED. Màn hình là hiển thị bổ sung, không là nguồn dữ liệu chuẩn; SPI không có ACK để biết màn hình có mặt. Cập nhật OLED mỗi 400 ms sau PCNT/CAN/CSV, hiển thị mode/CAN/GPS raw/tuổi fix/count/v/x/y/yaw; dấu -- là thiếu hoặc hết hạn, SAT/? là tuổi fix bão hòa/chưa biết; không thêm CAN ID, không suy ra cặp mẫu từ hai frame. `ENABLE_OLED=0` đã build khi không cài thư viện Adafruit. Kiểu hiển thị tham chiếu SmartT của sinh viên: https://github.com/GreeenyB/SmartT.

M1 gốc target F405RG chỉ là mốc lịch sử, giữ nguyên cùng M2 gốc. Gói này có thư mục ngang cấp `CE437_Bench_F407VE/` cho M1 bench độc lập trên F407VET6 (PC6 Hall hoặc PC6/PC7 A/B), không cần dùng để M3 chạy. Không chạy/nạp hai firmware STM cùng lúc. Nếu flash M1 để thử cảm biến, giữ CAN M3 không hoạt động; nạp lại M3 normal sau đó.

Nguồn đối chiếu: [ST STM32F407VE](https://www.st.com/en/microcontrollers-microprocessors/stm32f407ve.html), [DS8626](https://www.st.com/resource/en/datasheet/stm32f407ve.pdf) (LQFP100, pinout và AF), [RM0090](https://www.st.com/resource/en/reference_manual/dm00031020.pdf) (memory, vector, clock, bxCAN).

### Kết quả bring-up do người dùng báo cáo (27/12/2026)

- Đã nạp STM32 M3 NoHall Wi-Fi TFT và ESP32 NoHall Wi-Fi, verify PASS, người dùng xác nhận trên kit.
- ESP32 Serial báo `PCNT=OK TWAI=OK INPUT=PWM`; `rx_nav` và `tx_ok` tăng đều, xác nhận luồng CAN hai chiều đã hoạt động ở mức bring-up. Chưa có log/đo tỉ lệ mất khung hoặc hiệu chuẩn tốc độ/quãng đường để kết luận định lượng.
- Wi-Fi hotspot 2,4 GHz kết nối, MQTT connected/publish enabled; web greenyb.cv/ce437 báo LIVE, tuổi gói gần nhất khoảng 0,4 s theo quan sát (không phải phép đo RTT).
- Trong nhà chưa GPS fix: WAIT_FIX, x/y bỏ trống đúng thiết kế.
- 27/12: người dùng báo self-test TFT v2 hiện chữ/dải màu. 28/12: HUD live v2 bị loạn, nhưng chương trình CAN vẫn chạy; người dùng xác nhận test màn độc lập theo SmartT (14/14 mẫu) PASS trên đúng kit. Bản vá HUD_FIX chuyển CASET/PASET sang bốn lần ghi halfword chứa từng byte cao/thấp mỗi trục, đồng thời khớp BTR/GPIO slew của tester. **HUD_FIX live đã được người dùng xác nhận hiển thị đúng; Premium chưa nạp/đo.**
- **CHỜ ĐO THỰC TẾ**: HUD live sau bản vá, GPS ngoài trời, IMU/bias/yaw thực, rig/Hall (ngoài phạm vi NoHall), kiểm timeout/reset trên kit, timing 20 Hz khi có TFT hoặc mất mạng, sai số quỹ đạo và ảnh/log/video minh chứng. Bo đã ngắt sau lần self-test. Không có ảnh/log thực được đính kèm vào ZIP, không bịa số liệu.
