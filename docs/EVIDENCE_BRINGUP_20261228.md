# CE437 M3: minh chứng TFT và HUD trên kit thật (28/12/2026)

Ghi nhận các lượt nạp STM32F407VET6 qua ST-Link trong ngày 28/12/2026, tiếp sau `EVIDENCE_BRINGUP_20261227.md`. Không nạp lại ESP32 trong các lượt này. Các lượt nạp dùng `STM32_Programmer_CLI` qua SWD (`freq=1000`), có `-v` (verify PASS) và `-rst`; trước mỗi lượt đều đọc trước ảnh flash 512 KiB vùng `0x08000000`.

## 1. HUD live v2 bị loạn màn

- Bản `build/f407ve_tft` của v2 (`CE437_TFT_SELFTEST=0`) nạp sáng 28/12. Firmware vẫn chạy (CAN hai chiều với ESP32 tiếp tục tăng bộ đếm) nhưng màn hình bị loạn: chữ và ô vỡ thành mảng chấm màu, nền sáng, không đọc được.
- Bản `--tft-selftest` đã hiện đúng từ 27/12, nên nghi vấn nằm ở đường vẽ HUD live (ghi nhiều cửa sổ nhỏ liên tiếp) chứ không ở panel.

## 2. Firmware test màn hình độc lập (theo driver SmartT)

- Gói `firmware/diagnostics/CE437_TFT_SCREEN_TEST_F407VE_20261228.zip`, SHA-256 `14739b3a6b1dc2952d7ccb0c65f406beea37cc205f5a6ae02ef5410c4ab5beb5`; driver theo SmartT V2.2 (`lcd.c`, `lcd_bus.c`) đã chạy trên cùng kit. BIN SHA-256 `19af64e7f0a703106e823aa59645db8fb123b5bc31d266c33296660ba80bf6a2`.
- Nạp và quan sát trực tiếp: 14/14 bước hiển thị đúng, gồm 5 màu phủ kín, 8 thanh màu dọc, 8 thanh ngang, bảng chữ 0-9 A-Z, 4 ô góc và ô giữa, lưới 10x26 ô 12x16 qua set-window, sọc mịn/bàn cờ, biên x=255/256.
- Kết luận: kit và màn hoạt động bình thường; lỗi nằm ở code M3 v2. Khác biệt chính so với bản test: cách gửi tham số cửa sổ `0x2A/0x2B` (bản test gửi 4 giao dịch halfword mỗi trục, mỗi byte một giao dịch; driver v2 gom mỗi tọa độ vào một halfword 16-bit) và timing FSMC.

## 3. HUD_FIX

- Sửa `stm32_nav_ecu/src/tft_f4ve.c`: `address16()` gửi 2 giao dịch `dat(byte cao)` và `dat(byte thấp)` cho mỗi tọa độ (4 giao dịch mỗi trục như SmartT và bản test); `FSMC_BTR1 = 0x0FF009F5` (ADDSET 5, ADDHLD 15, DATAST 9, BUSTURN 0); OSPEEDR=3 cho các chân FSMC. `tests/test_tft_driver_trace.c` chạy driver thật trên bus giả lập; đảo lại framing cũ thì test FAIL.
- Build bằng Arm GNU Toolchain 13.3.1: text/data/bss 22648/80/2184. Biên dịch lại trên máy local bằng GNU Tools for STM32 13.3.1: PASS, 21512/80/2184 (cùng source, khác newlib nên hash khác). BIN đã nạp: SHA-256 `f2891f97d4911e6eb1f9fe6121fb037cd48cf1fbe31c7dd1af0e575433b54541`.
- Nạp, verify PASS, reset. Chủ kit xác nhận hiển thị đúng: splash, HUD 10 hàng, WAIT_FIX, CAN OK, WHEEL OK, COUNT tăng, SPEED 50.0 CM/S, SRC PWM SIM (ASSUMED).

## 4. HUD Premium

- Giao diện mới: splash navy (CE437 / M3 NAV ECU / LCD SELF-TEST, 8 thanh màu, STM32F407VET6); HUD nền navy gồm dải tiêu đề và badge mode, card SPEED chữ 35 px, ba card GPS / CAN / WHEEL, lưới X / Y / YAW / COUNT, footer SRC. Mô tả trong `../firmware/source/CE437_HUD_DESIGN.md`; 6 ảnh preview từ renderer host ở `../firmware/source/previews/`.
- Chỉ đổi `tft_hud.c/h`, test và tài liệu; `tft_f4ve.c` giữ nguyên logic bản HUD_FIX. Ngày 28/12 có lượt rút gọn comment trong source (code không đổi: token C và AST Python khớp bản trước, host test + trace PASS), nên hash tệp khác bản HUD_FIX.
- Build bằng Arm GNU Toolchain 13.3.1: text/data/bss 24808/80/1812. BIN SHA-256 `42aa82fb6df3d80711d1f47e9ee10f17ea9d5bae6366c3d211a386d7da4c70da`, ELF SHA-256 `12d1094cad4227b391569addb945776508f662c0ee21f3fbc1925b61a12555fb`.
- Nạp, verify PASS, reset. Đọc Serial ESP32 sau đó: CAN vẫn chạy (`rx_xy`, `rx_nav`, `tx_ok` tăng đều; `tx_fail` đứng yên). Chưa có ghi nhận lỗi hiển thị nào sau khi nạp.

## 5. Sao lưu flash (512 KiB, `0x08000000`)

| Tệp | Lúc đọc | SHA-256 |
|---|---|---|
| `before_m3_20261227.bin` | firmware gốc kit (27/12) | `cd8aa97a7c5a676103894984a4264fdc85b738ed55e666ed6f1a6cf09c4cf008` |
| `before_final_20261228.bin` | trước bản v2 live bị loạn | `ec9c216b150926fb286b874630595182c743c5b89e70b11e6a87be10c92a68d6` |
| `before_tft_test_20261228.bin` | trước screen test | `07854d2fef297a06ba81685e660c332de36d5d18d546927d30daad6d7fda1541` |
| `before_HUD_FIX_20261228.bin` | trước HUD_FIX (đang chạy screen test) | `72851bb8c33c938e8ffd5cb08bd3aaafabe47559576e0d69504c30f300ac9510` |
| `before_PREMIUM_20261228.bin` | trước Premium (đang chạy HUD_FIX) | `acd5eeb03c2ec62eb55cd8392b65489941b4d3b0f8caa041eea413a8d54c8070` |

Các tệp sao lưu lưu ngoài repo tại `D:\UIT\CE437\DoAn\_flash_backup` (không đưa lên GitHub).

## 6. Trạng thái sau ngày 28/12

- STM32 đang chạy HUD Premium: `firmware/source/CE437_M3_CAN_DR/build/f407ve_tft/ce437_m3_f407ve.bin` (SHA-256 `42aa82fb6df3d80711d1f47e9ee10f17ea9d5bae6366c3d211a386d7da4c70da`).
- Rollback: nạp lại ảnh sao lưu tương ứng; `before_PREMIUM_20261228.bin` là ảnh flash của HUD_FIX, `before_HUD_FIX_20261228.bin` là ảnh flash của bản v2 live trước sửa, `before_tft_test_20261228.bin` là ảnh flash của bản v2 live bị loạn.
- Vẫn "CHỜ ĐO THỰC TẾ": GPS fix ngoài trời, hiệu chuẩn gyro, sai số DR so với mốc độc lập, timeout/phục hồi CAN, PWM 30 s và CAN 500 khung.
