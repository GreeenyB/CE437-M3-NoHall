# TFT ILI9341 3.2 inch · STM32 F407VE / FSMC16

**HUD PREMIUM 28/12/2026 (ưu tiên cập nhật này):** người dùng đã xác nhận HUD_FIX cũ hiển thị đúng trên kit. Bản Premium chỉ đổi renderer và layout, dùng tile 16×16 ≤256 pixel/lượt, giữ driver TFT nguyên byte; chưa nạp kit mới. Xem `CE437_HUD_DESIGN.md` và `HUD_FIX_FLASH_FIRST.md` ở thư mục gốc của ZIP. Các mô tả kích thước/trace v2 và HUD_FIX ở dưới là lịch sử; không suy thành số đo bản Premium.

## Vì sao chỉ sáng đèn nền?
Đèn nền LCD và controller hiển thị là hai chức năng khác nhau. Có ánh sáng chỉ chứng minh nguồn/đường LED đang có điện, không chứng minh MCU đã gửi lệnh, reset LCD, chọn đúng bus hoặc vẽ pixel. M3 trước khi bổ sung TFT chưa cấu hình FSMC, chưa init ILI9341 và chưa vẽ. Bản TFT v1 đã có driver nhưng vẫn chỉ sáng nền trên kit này. Người dùng ngày 27/12/2026 đã thử bản vá local dưới đây và thấy màn self-test. Nếu bản mới vẫn trắng/đen, kiểm tra chân/cắm shield, tín hiệu /CS,/WR,D/C, nguồn 3,3 V, reset và đúng controller; không kết luận hỏng từ ánh sáng đơn lẻ.

Chủ kit xác nhận **cùng STM32F407VET6 + shield 3.2" đã hoạt động với SmartT_V2_2_GrandFinal**, cung cấp chính `lcd.c`, `lcd_bus.c`, `lcd.h`, `lcd_bus.h` và pin map/timing từ SmartT.ioc/main.c. Bản này port **chuỗi lệnh và bus đã có**; không đoán GPIO theo tên bán hàng. Không khẳng định mọi shield bán là ILI9341 hoặc mọi board đen đều giống. Với bộ khác, đối chiếu mặt trước/sau TFT, model controller, PCB revision, header J1 2×16 và vị trí pin1 trước khi cấp nguồn; dùng --no-tft nếu chưa rõ.

## Pin của profile F4VE V2.0 J1 (đơn vị là số chân header, không phải số chân chip)

| J1 | Tín hiệu | MCU |
|---|---|---|
| 3–9 | D15..D9 | PD10, PD9, PD8, PE15, PE14, PE13, PE12 |
| 10–14 | D8..D4 | PE11, PE10, PE9, PE8, PE7 |
| 15–18 | D3..D0 | PD1, PD0, PD15, PD14 |
| 19 | RD/NOE | PD4 |
| 20 | WR/NWE | PD5 |
| 21 | RS/DC (A18) | PD13 |
| 22 | CS/NE1 | PD7 |
| 23–27 | Touch (không dùng) | PB13, PB12, PB15, PB14, PC5 |
| 28 | BL | PB1 trên schematic; **không cấu hình/không điều khiển** như SmartT đang hoạt động |
| 2 | RST | NRST chung; không lái GPIO/không reset MCU qua màn |
| 31 | VCC | 3V3 của kit |
| 1/30/32 | GND | GND kit |
| 29 | VBAT | N.C. theo sơ đồ board tham chiếu; không đấu |

| Đường ngoài M3 | Chân hiện tại | Xung đột với TFT |
|---|---|---|
| GPS USART3 RX | PB11 | Không |
| MPU I2C1 | PB6/PB7 | Không |
| CAN1 RX/TX | PB8/PB9 | Không |
| CSV UART2 TX | PA2 | Không |
| SWD | PA13/PA14, NRST tùy ST-Link | Không đổi SWD; reset chung NRST cũng reset LCD theo board |
| ESP32 | GPIO25/26/32/27 | Không, thiết bị khác |

TFT mới dùng PD0/PD1 làm FSMC D2/D3, **không** chuyển CAN sang PD0/PD1. Driver chỉ cấu hình AF12 những chân PD/PE trên; không đụng touch, BL, LED hay SD. Không nối TFT dây rời, giữ các dây ngoài. Đừng gắn ngoại vi khác lên các chân FSMC. Tắt toàn bộ nguồn trước khi cắm/rút. Kiểm tra đúng hướng 32-pin, không lệch một hàng. Cấp nguồn riêng đúng mức/đủ dòng từng board, GND chung, không nối rail 3V3; tránh cấp 5 V ngược qua USB/ST-Link. Không cấp 5 V vào data/logic.

## Bản HUD_FIX 28/12: window và timing theo tester đã PASS
Self-test v2 27/12 có chữ và dải màu; HUD live v2 28/12 bị loạn. Người dùng đã chạy test độc lập SmartT-style trên cùng bộ kit: 14/14 màn PASS, kể cả lưới 260 ô 12×16, các dải clear 160×1 và biên tọa độ x=255/256. Kết quả này không chứng minh HUD tích hợp mới đã chạy.

`address16(v)` hiện gọi `dat(v>>8)` và `dat((uint8_t)v)`, mỗi hàm ghi một **halfword** vào LCD_DATA. CASET và PASET cần đúng 4 tham số byte cho mỗi trục; mỗi pixel RGB565 vẫn dùng một halfword. Ví dụ x=255..256: 0x2A, 00, FF, 01, 00. v2 gộp mỗi cặp tọa độ thành một lần ghi là không tương thích với chuỗi SmartT đã PASS. Khác biệt timing cũng được sửa đồng thời, nên không tuyên bố đã cô lập nguyên nhân điện học duy nhất.

## Driver và timing

Bare-metal FSMC Bank1 NE1, NOR/SRAM style async non-multiplexed, 16-bit. LCD command `0x60000000`, data `0x60080000`: A18 external tương ứng CPU A19 (địa chỉ byte). LCD RGB565, MADCTL 0x28 (MV+BGR), landscape 320×240. Chuỗi từ SmartT: chờ 100ms → SWRESET 0x01 → 150ms → 0x28, 0x3A/55, 0x36/28, 0x11 → 150ms → 0x29 → 50ms. Các khoảng chờ là trạng thái kiểm millis, không delay chặn vòng chính; giữ reset mềm và không đổi BL. HSI16 giữ nguyên nên CAN 250 kbit/s như cũ.

SmartT HCLK168 MHz dùng ADDSET/ADDHLD/DATAST/BUSTURN = 5/15/9/0. HUD_FIX giữ HCLK16 MHz (62,5 ns/chu kỳ) và áp dụng **đúng BTR1 0x0FF009F5, GPIO AF12 OSPEEDR=3** của tester PASS trên kit. BCR1 0x1091 sau enable. AccessMode A, không extended, không NWAIT, không burst; các trường synchronous CLKDIV/DATLAT=15/15 không dùng trong async. V2 dùng BTR1 0x00020903 và OSPEEDR=2. Chưa đo dạng sóng hoặc timing thực trên board với HUD_FIX.

M3 vẫn phục vụ GPS/CAN và tick DR2D 50ms trước. Khi chưa đến tick và còn ít nhất khoảng 5ms dư, thực hiện một lượt display. Chuẩn bị HUD snapshot mỗi 250ms (4Hz mục tiêu); renderer Premium tối đa một tile 16×16 (256 pixel)/lượt, vẽ đủ cảnh khi chuyển, sau đó chỉ redraw tile giao vùng dữ liệu đổi. Không framebuffer 150 KiB, không full redraw mỗi sample. Thời gian hoàn thiện HUD phụ thuộc idle budget, chưa chứng minh đúng 4Hz trên kit. Nếu GPS/IMU/CAN đang bận, display chờ, không thay đổi dữ liệu nav.

Màn chỉ ghi lệnh/pixel, không đọc ID/ACK. Dòng UART `#TFT,F4VE_V2_J1,FSMC16,HSI16; verify LCD splash visually` báo cấu hình dự định, **không phải TFT PASS**. Người dùng đã xác nhận nhìn được chữ và màu ở self-test sau bản vá 16-bit. Không suy kết quả đó thành PASS HUD live hoặc timing 20 Hz. Label SRC PWM SIM (ASSUMED) là cấu hình NoHall dự kiến của ESP32 (0x100 không có bit Hall/PWM), count là tổng cục bộ đã rebase của F407, tốc độ cm/s, yaw mrad, x/y m; -- khi dữ liệu chưa hợp lệ, GPS là raw fix và age kể từ fix, không đồng nghĩa được estimator sử dụng.

## Kiểm thử nhanh sau khi nạp (PowerShell tại CE437_M3_CAN_DR)

```powershell
py -3.13 tools/build_m3.py host-test
py -3.13 tools/build_m3.py firmware --tft-selftest
# ELF build/f407ve_tft_selftest/ce437_m3_f407ve.elf
# Kiểm tra quyền, model/chip và BACKUP flash theo QUICK_START trước ghi.
STM32_Programmer_CLI -c port=SWD -w build/f407ve_tft_selftest/ce437_m3_f407ve.elf -v -rst
# Sau khi kiểm màu/chữ:
py -3.13 tools/build_m3.py firmware
STM32_Programmer_CLI -c port=SWD -w build/f407ve_tft/ce437_m3_f407ve.elf -v -rst
# Fallback:
py -3.13 tools/build_m3.py firmware --no-tft
# build/f407ve/ce437_m3_f407ve.elf (không driver hay cấu hình TFT)
```

Chỉ cần nạp lại STM32 nếu ESP32 đã nạp NoHall Wi-Fi từ gói trước. Không cần đổi GPIO/driver TFT ESP32. Build mặc định bật TFT; `--tft-f4ve` đồng nghĩa. Vẫn có `--local-origin`, `--mask-ms` khi cần; chỉ là chế độ thử có nhãn.

1. Xác nhận 3V3/GND, ST-Link VTref sense và BOOT0=0, CAN H–L ≈60Ω khi tắt nguồn. Sau khi kiểm đúng shield/cắm chuẩn, nạp bản _tft_selftest. Chờ vài giây: phải nhìn được CE437 M3 / LCD SELF-TEST, nền + dải màu. Giữ test trên màn cho tới reset/nạp bản live. Ghi ảnh/video thật; không đánh dấu PASS trước khi nhìn.
2. Nạp bản mặc định, splash giữ tối thiểu 1s sau khi vẽ rồi HUD. Không có GPS fix → WAIT_FIX, GPS NO FIX/LOST, XY --, hoàn toàn bình thường; CAN STALE nếu ESP32 chưa gửi khung. ESP32 PWM chạy → count tăng gần 20 xung/s theo cửa sổ, tốc độ quy ước ~50cm/s, không quãng đường vật lý. GPS có fix mới xác nhận GPS_TRACK. Không bịa giá trị.
3. Mở CSV STM qua PA2 115200 và ESP32 Serial/Web. So mode/count/CAN age/vị trí với log; TFT chỉ là ảnh phụ, CSV STM gốc. ESP32/Wi-Fi mất mạng không ảnh hưởng TFT; ngừng wheel bằng USB pause/resume để kiểm CAN STALE và count rebase. Không tháo CAN/shield khi có nguồn.
4. Capture 30s mỗi cấu hình TFT on/off với cùng setup. So timestamp giữa hàng, median/max/seq gaps và #DIAG lỗi UART/CAN; mục tiêu chu kỳ 50ms không tăng skip/lỗi đáng kể với TFT. Nếu không đạt, báo số đo và dùng fallback --no-tft; đừng gọi mock/build là phép đo.
5. **Nếu trắng nhưng còn sáng:** kiểm Serial có banner #TFT, ELF có _tft (không phải fallback), reset sau nạp, test _tft_selftest và ảnh pin1/connector. Nếu firmware chạy/CSV còn nhưng màu/chữ không hiện, kiểm nguồn LCD, /NE1, /NWE, D/C A18, dữ liệu PD/PE bằng scope/LA nếu có; đối chiếu firmware SmartT đã biết chạy. **Nếu tối hẳn:** tắt nguồn, kiểm đường cấp/BL, shield cắm đúng, không tự nối PB1 vào nguồn. **Nếu màu đảo hoặc chữ xoay:** chụp selftest, kiểm MADCTL/BGR/controller; không đoán driver khác. Nếu board treo/ấm bất thường: ngắt nguồn, tháo shield khi mất điện, nạp fallback và xác minh lại sơ đồ. Không có mã lỗi ID tự động do write-only; log boot không chứng minh LCD nhận.
6. Nếu vẫn không hiện, gửi ảnh mặt trước/sau bo & TFT, mã PCB/shield, ảnh J1 pin1, nguồn, banner + trích CSV, video test màu và việc SmartT cũ có còn hiển thị không. Không đổi pin ngẫu nhiên.

## Nguồn và phạm vi đã kiểm

- Chủ kit: SmartT_V2_2_GrandFinal `lcd.c`, `lcd_bus.c`, `lcd.h`, `lcd_bus.h` đính kèm; cấu hình SmartT.ioc/main.c người dùng cung cấp. Chuỗi init và pin profile đã từng hoạt động theo báo cáo của người dùng, không phải đo từ Dot. Bố cục HUD tham khảo OledView cũ, code FSMC/renderer viết riêng.
- [Sơ đồ board F4VE V2.0 3 trang](https://stm32-base.org/assets/pdf/boards/original-schematic-STM32F407VET6-STM32_F4VE_V2.0.pdf) và [bảng chân J1](https://stm32-base.org/boards/STM32F407VET6-STM32-F4VE-V2.0); [ST RM0090](https://www.st.com/resource/en/reference_manual/dm00031020.pdf), FSMC và GPIO; [DS8626](https://www.st.com/resource/en/datasheet/stm32f407ve.pdf); ILI9341 datasheet v1.11 DBI 16bit, SWRESET/MADCTL/COLMOD/SLPOUT/DISPON.
- Build/host test: xem BUILD_VERIFICATION. Mock HUD kiểm pixel-window, invalid data, max chunk, giữ splash, update changed-only. Không mô phỏng điện áp, LCD controller hoặc latency FSMC thực. **Self-test PASS do người dùng xác nhận**, không có ảnh/log gốc kèm ZIP; HUD live và timing thực vẫn CHỜ ĐO.

### Kết quả bring-up do người dùng báo cáo (27/12/2026)

- Đã nạp STM32 M3 NoHall Wi-Fi TFT và ESP32 NoHall Wi-Fi, verify PASS, người dùng xác nhận trên kit.
- ESP32 Serial báo `PCNT=OK TWAI=OK INPUT=PWM`; `rx_nav` và `tx_ok` tăng đều, xác nhận luồng CAN hai chiều đã hoạt động ở mức bring-up. Chưa có log/đo tỉ lệ mất khung hoặc hiệu chuẩn tốc độ/quãng đường để kết luận định lượng.
- Wi-Fi hotspot 2,4 GHz kết nối, MQTT connected/publish enabled; web greenyb.cv/ce437 báo LIVE, tuổi gói gần nhất khoảng 0,4 s theo quan sát (không phải phép đo RTT).
- Trong nhà chưa GPS fix: WAIT_FIX, x/y bỏ trống đúng thiết kế.
- 27/12: người dùng báo self-test TFT v2 hiện chữ/dải màu. 28/12: HUD live v2 bị loạn, nhưng chương trình CAN vẫn chạy; người dùng xác nhận test màn độc lập theo SmartT (14/14 mẫu) PASS trên đúng kit. Bản vá HUD_FIX chuyển CASET/PASET sang bốn lần ghi halfword chứa từng byte cao/thấp mỗi trục, đồng thời khớp BTR/GPIO slew của tester. **HUD_FIX live đã được người dùng xác nhận hiển thị đúng; Premium chưa nạp/đo.**
- **CHỜ ĐO THỰC TẾ**: HUD live sau bản vá, GPS ngoài trời, IMU/bias/yaw thực, rig/Hall (ngoài phạm vi NoHall), kiểm timeout/reset trên kit, timing 20 Hz khi có TFT hoặc mất mạng, sai số quỹ đạo và ảnh/log/video minh chứng. Bo đã ngắt sau lần self-test. Không có ảnh/log thực được đính kèm vào ZIP, không bịa số liệu.
