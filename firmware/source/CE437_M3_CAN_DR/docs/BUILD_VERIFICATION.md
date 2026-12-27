# Kiểm chứng phần mềm v2 (Dot cloud, Linux, 26/12/2026)

**HUD PREMIUM 28/12/2026 (ưu tiên cập nhật này):** người dùng đã xác nhận HUD_FIX cũ hiển thị đúng trên kit. Bản Premium chỉ đổi renderer và layout, dùng tile 16×16 ≤256 pixel/lượt, giữ driver TFT nguyên byte; chưa nạp kit mới. Xem `CE437_HUD_DESIGN.md` và `HUD_FIX_FLASH_FIRST.md` ở thư mục gốc của ZIP. Các mô tả kích thước/trace v2 và HUD_FIX ở dưới là lịch sử; không suy thành số đo bản Premium.

**Mục tiêu thiết bị STM32F407VET6**, LQFP100. Các build/test cloud là phần mềm, không flash/đo kit. Kết quả bring-up do người dùng báo cáo được tách riêng ở mục đầu.

## HUD_FIX 28/12/2026 (Dot Cloud)
- Base public source: commit `57916af1f1df9044bb4801c7b0f554e26d816250`, toàn bộ 51 file source trong bug ZIP khớp byte với base.
- ARM GNU Toolchain 13.3.Rel1, GCC 13.3.1; build live/selftest/no-TFT đều PASS.
- size (text/data/bss, B): live 22648/80/2184; selftest 22608/80/2180; no-TFT 19216/80/684.
- 237 C checks + 12 Python + 2 HUD mock PASS. Test trace driver thật kết hợp renderer live PASS; 1342 cửa sổ hoàn tất, 224544 pixel, 239306 thao tác command/data giả lập. Test thay lại riêng cách ghi pair16 sai bị assert như kỳ vọng.
- Disassembly `address16`: hai STRH tới 0x60080000; lệnh STRH tới 0x60000000, mỗi pixel STRH. Kiểm software, không phải bằng chứng logic analyzer.
- Tester độc lập 14/14 màn PASS do người dùng xác nhận. **HUD_FIX cũ đã chạy trên kit; Premium chưa nạp kit**, ESP32 không đổi/không build lại; timing 20 Hz khi bật HUD vẫn chờ đo.

## Bản TFT v2 (bản vá theo self-test thực tế người dùng, 27/12/2026)

Sửa duy nhất logic driver LCD: explicit uint16_t vào LCD_CMD/LCD_DATA và pair16 ghi một tham số 16-bit, đúng patch user. Không đổi pin, clock, FSMC timing, ESP32, CAN, PCNT hoặc thuật toán DR2D. Volatile uint16_t ở bản v1 vốn đã mô tả halfword; chưa có trace bus nên không quy kết kiểu đối số uint8_t là nguyên nhân duy nhất, phân biệt thay đổi số lượt transfer của pair16.

Build lại cùng source v2 trên ARM GNU Toolchain 13.3.Rel1 / GCC 13.3.1:
 
| Profile | text B | data B | bss B | Kết quả |
|---|---:|---:|---:|---|
| TFT live mặc định | 22624 | 80 | 2184 | PASS |
| --tft-selftest | 22584 | 80 | 2180 | PASS |
| --no-tft | 19216 | 80 | 684 | PASS |

Host 237 C checks + 12 Python tests + hai mode TFT HUD mock assertions đều PASS. Đối chiếu `arm-none-eabi-objdump` trên code driver v1 và v2: v1 ghi tham số high/low bằng hai STRH vào 0x60080000, v2 `tft_rect_begin` ghi mỗi tọa độ bằng một STRH (tổng bốn tọa độ start/end x/y). Command ghi STRH vào 0x60000000, pixel ghi STRH vào 0x60080000. STRB còn lại dùng cho biến phase trong RAM, không phải bus LCD. Tất cả kết quả trên là build/test phần mềm; đính kèm source, không binary. Bản ESP32 không đổi nên giữ kết quả build trước.

### Kết quả bring-up do người dùng báo cáo (27/12/2026)

- Đã nạp STM32 M3 NoHall Wi-Fi TFT và ESP32 NoHall Wi-Fi, verify PASS, người dùng xác nhận trên kit.
- ESP32 Serial báo `PCNT=OK TWAI=OK INPUT=PWM`; `rx_nav` và `tx_ok` tăng đều, xác nhận luồng CAN hai chiều đã hoạt động ở mức bring-up. Chưa có log/đo tỉ lệ mất khung hoặc hiệu chuẩn tốc độ/quãng đường để kết luận định lượng.
- Wi-Fi hotspot 2,4 GHz kết nối, MQTT connected/publish enabled; web greenyb.cv/ce437 báo LIVE, tuổi gói gần nhất khoảng 0,4 s theo quan sát (không phải phép đo RTT).
- Trong nhà chưa GPS fix: WAIT_FIX, x/y bỏ trống đúng thiết kế.
- 27/12: người dùng báo self-test TFT v2 hiện chữ/dải màu. 28/12: HUD live v2 bị loạn, nhưng chương trình CAN vẫn chạy; người dùng xác nhận test màn độc lập theo SmartT (14/14 mẫu) PASS trên đúng kit. Bản vá HUD_FIX chuyển CASET/PASET sang bốn lần ghi halfword chứa từng byte cao/thấp mỗi trục, đồng thời khớp BTR/GPIO slew của tester. **HUD_FIX live đã được người dùng xác nhận hiển thị đúng; Premium chưa nạp/đo.**
- **CHỜ ĐO THỰC TẾ**: HUD live sau bản vá, GPS ngoài trời, IMU/bias/yaw thực, rig/Hall (ngoài phạm vi NoHall), kiểm timeout/reset trên kit, timing 20 Hz khi có TFT hoặc mất mạng, sai số quỹ đạo và ảnh/log/video minh chứng. Bo đã ngắt sau lần self-test. Không có ảnh/log thực được đính kèm vào ZIP, không bịa số liệu.

Các mục trở xuống là kết quả lịch sử các bản trước (trước báo cáo bring-up và bản vá v2).

## Bản NoHall Wi-Fi + TFT (27/12/2026, Dot cloud)

STM32 driver theo SmartT_V2_2_GrandFinal đã chạy trên cùng bộ board/shield theo xác nhận người dùng. M3 dùng FSMC register-level, HSI16. Không flash hoặc đo bo ở cloud. ARM GNU Toolchain 13.3.Rel1 (`arm-none-eabi-gcc 13.3.1 20240614`), official archive kiểm MD5 sidecar, SHA-256 95c011cee430e64dd6087c75c800f04b9c49832cc1000127a92a97f9c8d83af4. Build bằng entry `tools/build_m3.py firmware`:

| Profile (actual build/link/objcopy) | text B | data B | bss B | Kết quả |
|---|---:|---:|---:|---|
| TFT live mặc định | 22648 | 80 | 2184 | PASS |
| --tft-selftest | 22608 | 80 | 2180 | PASS |
| --no-tft | 19216 | 80 | 684 | PASS |

`arm-none-eabi-nm` xác nhận ELF fallback không có symbol TFT. Kích thước .bin lần lượt 22728, 22688, 19296 B; không kèm các binary. Giữ clock, linker, UART/I2C/bxCAN, thuật toán DR2D, CAN protocol và ESP32 Wi-Fi code như ZIP nguồn. Driver FSMC, HUD, integration main và build profile là thay đổi. **237 C checks + 12 Python tests PASS**; thêm 2 lượt HUD mock (live và selftest) PASS: kiểm format/null/biên signed, pixel-window trong 320×240, một write ≤192px/poll, 601 chunk splash, ≥1s hold hoặc hold mãi, idle không đổi không vẽ, changed-only. Mock không xác minh LCD thật hoặc timing 20Hz.

ESP32 giữ nguyên mã đã build ở lần NoHall Wi-Fi trước: PWM+Web 924987 B flash/46972 B global, Hall+Web 916052/46776 B, PWM WEB_ENABLE=0 296031/22472 B, cả 3 PASS Arduino-ESP32 3.3.11 + PubSubClient 2.8. Không build lại ESP32 ở lượt TFT. Chưa có số đo TFT/board, chưa xác nhận kết nối Wi-Fi thực địa. Thực hiện [TFT_F4VE](TFT_F4VE.md) trước ghi PASS.

Các kết quả sau là lịch sử trước khi thêm TFT.

## Bản NoHall Wi-Fi/MQTT (27/12/2026)

- Giữ nguyên từng byte 15 tệp của STM32 M3, 4 tệp common CAN/wheel và 15 tệp M1 standalone so với ZIP NoHall Full gốc. Không thay thuật toán, linker/startup, pin hoặc CAN layout.
- Host mới: 30 + 148 + 59 = **237 C checks PASS**, **12 Python tests PASS** (8 cũ + 4 nhóm kiểm thử JSON C++11, gồm 8 tình huống mẫu). Đã kiểm serializer với parser JavaScript của trang đã bàn giao: **8/8 JSON fixtures được chấp nhận**, chạy ngoại tuyến, không gửi broker. Kiểm cả thiếu dữ liệu/WAIT_FIX, ngưỡng 200 ms, hai frame hết hạn độc lập, GPS age bão hòa 255, CAN dừng, kiểu JSON, giá trị biên số và wrap uint32. 
- Vòng 20 Hz giữ nguyên xử lý PCNT/TWAI/CSV; thêm copy snapshot giá trị sang queue chiều dài 1, không chờ. Worker Wi-Fi/MQTT độc lập phụ trách kết nối/backoff và publish; thời gian task/jitter trên phần cứng chưa đo. Không có thêm pin hoặc thay dây.
- MQTT TCP1883 là public plaintext; chỉ publish QoS 0, không retained, không subscribe lệnh; không đưa GPS thô, mật khẩu, thông tin website vào payload. Không xác nhận uplink thật, broker thật, flash hoặc board thật. Cấu hình hotspot trong sketch là riêng tư, không đưa vào repo công khai.
- Test host cần thêm **g++ (C++11)** / tùy biến biến môi trường CXX; chạy bằng lệnh host-test cũ. 

### Build Wi-Fi hiện tại

Đã build/compile bằng **Arduino CLI 1.2.2**, Arduino-ESP32 **3.3.11**, Xtensa GCC **14.2.0**, PubSubClient **2.8.0**, FQBN `esp32:esp32:esp32` trên Dot cloud. Core/SDK/compiler/esptool tải từ gói chính thức, đối chiếu SHA-256. 

| Cấu hình | Program storage | Globals | Kết quả |
|---|---:|---:|---|
| PWM / WEB_ENABLE=1 / ENABLE_OLED=0 (mặc định) | 924.987 B (70%) | 46.972 B (14%) | PASS |
| Hall / WEB_ENABLE=1 / ENABLE_OLED=0 | - | - | Chưa xác nhận trong lúc đóng ZIP |
| PWM / WEB_ENABLE=0 / ENABLE_OLED=0 | - | - | Chưa xác nhận trong lúc đóng ZIP |

Giới hạn build FQBN mặc định: 1.310.720 B program storage, 327.680 B static/dynamic memory compiler report. Các số là báo cáo linker; stack task/Wi-Fi heap lúc runtime, jitter 20 Hz và độ ổn định mạng cần đo sau khi nạp.

Các mục sau là lịch sử M3 NoHall/v2 trước thay đổi Wi-Fi, không phải kích thước hay chứng cứ kiểm chứng Wi-Fi mới.

## Đóng gói NoHall (27/12/2026)

Mặc định sketch đặt INPUT_MODE_HALL=0 và ENABLE_OLED=0, tương đương cấu hình A PWM/OFF đã build ở v2. Chạy lại host 237 C checks + 8 Python tests PASS. ARM và Arduino CLI không hiện có trong môi trường đóng gói này; không build lại firmware ở bước này. Mã STM32 và speed_node.h giữ nguyên. Các bảng sau là số liệu kiểm chứng v2 lịch sử, không phải kết quả đo bo/TFT.

## Retarget và bộ nhớ

- Gói M3 v1 và M1 gốc được khôi phục nguyên vẹn: kiểm SHA-256 và CRC khớp bản bàn giao, không sửa hai bản gốc. M2 DR2D, codec/protocol và test logic giữ nguyên. M1 F407VE là bản sao standalone tùy chọn, không chạy đồng thời với firmware M3.
- Linker `f407ve.ld`: flash 512 KiB (0x08000000–0x0807FFFF); SRAM1 112 KiB và SRAM2 16 KiB liên tục từ 0x20000000–0x2001FFFF; CCM riêng 64 KiB tại 0x10000000 không dùng. Stack top = 0x20020000, linker bảo đảm ít nhất 2 KiB dành cho stack; compiler định nghĩa STM32F407xx, soft-float.
- Vector F407: 98 entry (16 core + 82 IRQ đến FPU số 81); linker ASSERT kích thước 392 byte. Đã kiểm readelf/nm/objdump của ELF M3 normal và M1 Hall: .isr_vector=0x08000000, 0x188 byte, stack = 0x20020000, SysTick ở +0x3C, USART3 IRQ39 ở +0xDC; cả hai con trỏ Thumb đúng handler. CAN1 polling, không bật IRQ CAN. .data và .bss thuộc SRAM thường.
- HSI 16 MHz, HCLK/PCLK1/PCLK2 chia 1; PB8/PB9 AF9 CAN1, PB6/PB7 AF4 I2C1, PB11 AF7 USART3 RX, PA2 AF7 USART2 TX. PD0/PD1 thực sự có trên LQFP100 nhưng không dùng. PC6/PC7 AF2 chỉ cấu hình trong M1 bench độc lập, PA13/PA14 giữ SWD. Header, jumper, nguồn và route trên PCB chưa xác minh.
- Đối chiếu [ST STM32F407VE](https://www.st.com/en/microcontrollers-microprocessors/stm32f407ve.html), [DS8626](https://www.st.com/resource/en/datasheet/stm32f407ve.pdf) (LQFP100 và alternate function), [RM0090](https://www.st.com/resource/en/reference_manual/dm00031020.pdf) (memory map, IRQ, bxCAN/RCC). 

## Build ARM GNU Toolchain 13.3.Rel1 (GCC 13.3.1)

| Project / build flags | text (B) | data (B) | bss (B) | Kết quả |
|---|---:|---:|---:|---|
| M3 normal | 19216 | 80 | 684 | Link/objcopy PASS |
| M3 `--mask-ms 10000` | 19296 | 80 | 684 | Link/objcopy PASS |
| M3 `--local-origin` | 19400 | 80 | 684 | Link/objcopy PASS |
| M3 `--loopback` | 19456 | 80 | 684 | Link/objcopy PASS |
| M1 F407VE Hall | 3968 | 0 | 392 | Link/objcopy PASS |
| M1 F407VE A/B | 3984 | 0 | 392 | Link/objcopy PASS |

ELF/BIN/map tạo khi chạy build, không kèm trong ZIP. Sau các cấu hình riêng, đã build lại M3 normal. Link DR2D sử dụng libm, libc_nano và libgcc.

## Host tests

| Project | Bộ kiểm tra | Kết quả |
|---|---|---|
| M3 | 30 C checks parser/bench M1, 148 C checks DR2D M2, 59 C checks M3 (codec/layout, sequence/count/time wrap, stale/reset/invalid/gap, state continuity, local origin); 8 Python tests | PASS (237 C + 8 Python) |
| M1 F407VE (standalone) | 30 C checks + 10 Python tests | PASS, kiểm riêng không cộng trùng vào M3 |

Sáu lượt REPLAY chạy trên host, cùng C DR2D. Ví dụ thử đường thẳng 10 s của fixture: error DR trước hiệu chỉnh ≈0,0791 m; baseline giữ GPS cuối 5,0000 m. Đây là kết quả của kịch bản SYNTHETIC_HOST, không phải đo ngoài thực địa. Serial ảo Linux và dashboard đã kiểm thực ở v1; v2 giữ nguyên công cụ và chạy lại host tests, chưa lặp lại phép thử PTY/PNG độc lập.

## ESP32 Arduino core 3.3.11

Arduino CLI 1.6.1, FQBN esp32:esp32:esp32; Arduino-ESP32 chính xác 3.3.11. OLED dùng Adafruit SSD1306 2.5.18, GFX 2.0.1, BusIO 1.17.4. 

| Nhánh | ENABLE_OLED | Program storage (B) | Globals (B) | Kết quả |
|---|---:|---:|---:|---|
| B Hall | 1 | 324504 | 23836 | PASS |
| A PWM | 1 | 333215 | 24048 | PASS |
| B Hall | 0 | 287548 | 22268 | PASS; lặp lại với Arduino user dir rỗng PASS |
| A PWM | 0 | 296015 | 22472 | PASS; lặp lại với Arduino user dir rỗng PASS |

Tổng 6 build/link kiểm chứng cuối: 4 cấu hình và thêm 2 cấu hình OFF trong môi trường `arduino-cli lib list` báo No libraries installed. Đây là kích thước do compiler báo, chưa phải số đo runtime. OLED refresh 400 ms, SPI 4 MHz; khoảng 2,05 ms lý thuyết cho payload 1024 byte, thời gian truyền thực tế chưa đo. `--` khi dữ liệu chưa hợp lệ/hết hạn, `SAT/?` khi GPS age 255 (bão hòa hoặc chưa biết); G:Y/N là GPS raw fresh, không có nghĩa đã dùng để neo. OLED không đổi protocol CAN.

## Chưa nghiệm thu phần cứng

Windows CubeIDE GUI của người dùng, COM/thực tế toolchain local, bo F407/ESP32, CAN vật lý/bus-off/timeout, Hall/rig, GPS/IMU, tốc độ thực khi bật OLED và raw CSV thực: **chờ xác nhận**. Build OLED không chứng minh panel thật bật; SPI không có ACK để phát hiện panel. Không có ảnh/log đo giả trong gói. 
