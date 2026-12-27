# CE437 M3 | Premium HUD (28/12/2026)
 
## Phạm vi
Bản này là lựa chọn **giao diện mới**, không phải bản cần vá để chạy. HUD_FIX trước đó đã hiển thị đúng trên kit theo người dùng xác nhận 28/12/2026. Tất cả code bus TFT trong `stm32_nav_ecu/src/tft_f4ve.c` giữ nguyên logic bản HUD_FIX (lượt rút gọn comment 28/12 không đổi code; trace test PASS), kể cả từng byte lệnh ILI9341 trên bus halfword, FSMC BTR1 và GPIO AF12. Không đổi STM32/ESP32 main, CAN, PCNT, GPS/MPU, DR2D, MQTT, pin map, nguồn hoặc web. Không cần nạp lại ESP32. HUD Premium đã được nạp thử trên kit ngày 28/12 (`../../docs/EVIDENCE_BRINGUP_20261228.md`).
 
## Bố cục (320×240, landscape)
- Dải tiêu đề CE437 M3 / NAV ECU; mode pill có nhãn rõ (WAIT_FIX / GPS_TRACK / OUTAGE / RECOVERY / --).
- Card SPEED lớn: chữ số 35 pixel, đơn vị CM/S cố định; 20 HZ LOOP là tần số thiết kế, không phải phép đo. Tốc độ danh định PWM 20 Hz * 25 mm/xung = 50 cm/s, là quy ước demo chứ không đo vận tốc vật lý.
- Ba card GPS (raw fix/age), CAN (OK/STALE), WHEEL (OK/--).
- Lưới X/Y (m), YAW (mrad), COUNT; giữ giá trị âm và đơn vị, tự thu nhỏ font khi số cực dài. Dấu -- khi hiện trạng nguồn dữ liệu chưa hợp lệ; không đổi cách quyết định hợp lệ của HUD_FIX.
- Footer SRC PWM SIM (ASSUMED) và CE437 M3. Nguồn xung là cấu hình dự kiến (0x100 không truyền bit PWM/Hall); không tự nhận diện cảm biến. Không ghi kết luận số đo vào splash.
- Splash nền navy, tiêu đề lớn CE437 / M3 NAV ECU, LCD SELF-TEST, 8 dải RGB565, STM32F407VET6. Giữ ≥1000 ms **từ tile cuối cùng**. --tft-selftest giữ mãi.
 
## Cách renderer làm việc
20×15 tile 16×16, 300 tile/scene. Không framebuffer trong MCU; buffer 256 RGB565 (512 B), 38 B dirty bits. Mỗi lần `tft_hud_poll` tối đa 1 cửa sổ 16×16 + 256 pixel; paint splash/live lần đầu, sau đó chỉ tile giao vùng dữ liệu thay đổi. Tile chạm chữ/border tĩnh phải compositing lại đúng pixel để không để vệt chữ. Khi update gửi snapshot mới trong lúc vẽ, giữ ảnh chụp đã latch cho batch hiện tại; chốt snapshot mới nhất sau batch, không khởi động lại cursor. Tất cả clipping nằm trong 320×240. Không thêm delay/DMA/interrupt, không thay bộ lập lịch main (nav 50ms, HUD snapshot 250ms, TFT chỉ khi còn idle budget).
 
Đây là giới hạn số pixel của software, không phải số đo thời gian trên MCU; cần kiểm nhận CAN 20 Hz, redraw và thời gian splash trên kit thật sau khi nạp.
 
## Preview
`previews/*.png` lấy **trực tiếp từ cùng driver và C renderer chạy trên host** (MMIO trace thành framebuffer giả lập RGB565); phóng điểm ảnh 3x; nhãn HOST SIMULATION thêm bên dưới. Không phải ảnh chụp màn LCD. WAIT_FIX dùng ví dụ 50.0 cm/s, count 123, GPS thiếu, phù hợp trạng thái người dùng quan sát nhưng không khẳng định count 123 đã đo. GPS_TRACK/RECOVERY/extremes/stale là input kiểm thử tổng hợp, không phải số liệu thực nghiệm. Render lại: trong CE437_M3_CAN_DR chạy `python tools/build_m3.py host-test` rồi `build/host/tft_driver_trace <thư_mục_đã_tạo>` (Windows thêm .exe) để xuất PPM pixel gốc; file PNG trong gói chỉ là preview được phóng.
 
## Kiểm chứng bản Premium
ARM GNU Toolchain 13.3.Rel1 (GCC 13.3.1) build PASS:
| cấu hình | text | data | bss |
|---|---:|---:|---:|
| mặc định live | 24808 | 80 | 1812 |
| --tft-selftest | 24728 | 80 | 1804 |
| --no-tft | 19216 | 80 | 684 |
237 C checks + 12 Python, HUD mock 2 mode, real driver trace PASS. Trace bắt thiếu tham số byte window ở mutation pair16 (FAIL chủ ý). Bản thuần host: 1374 cửa sổ thực thi trong kịch bản trace, 351744 pixel / 366858 strobes giả lập; kiểm giới hạn <=256, 1 window/poll; splash wrap/hold; count-only dirty; extreme signed; tốc độ update liên tục; invalid→valid→invalid trả framebuffer đúng. Reviewer độc lập kiểm 1000 snapshot đối nghịch ASan/UBSan, fresh-vs-incremental, t_ms-only, hold wrap và max pixel PASS trên renderer trước hoàn thiện nhỏ nhãn/age. Thông số RAM/Flash từ build/size, không phải đo kit. Build lại ESP32 không cần vì source giữ nguyên.
 
## Nạp và hoàn tác
Xem `HUD_FIX_FLASH_FIRST.md` (đã cập nhật cho Premium) để nạp đúng BIN. Giữ ZIP HUD_FIX cũ, đã PASS trên board, làm phương án rollback. Không dùng binary tester/selftest thay cho HUD live. Không đưa preview vào mục ảnh đo thật trong báo cáo.
