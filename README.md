# CE437: Định vị khi GPS gián đoạn bằng hai ECU CAN

Đồ án lớp CE437.R11 (Chuyên đề thiết kế hệ thống nhúng 1), Trường Đại học Công nghệ Thông tin, ĐHQG-HCM.

- **Nhóm:** Trần Minh Nhật (23521100), Lê Nguyễn Thành Danh (23520241), Nguyễn Tiến Đạt (23520263), lớp CE437.R11
- **Dashboard:** https://greenyb.cv/ce437/ (public; v5.1.1 đã triển khai)
- **Nhánh firmware chính:** NoHall, ESP32 tự tạo xung PWM 20 Hz trên GPIO27, nối jumper sang GPIO32/PCNT, thay cho Hall + nam châm. `MM_PER_COUNT = 25` chỉ là quy ước demo (1 xung = 25 mm ảo), không phải hiệu chuẩn quãng đường.

## Ý tưởng

Hệ gồm hai ECU nói chuyện qua CAN classic 250 kbit/s (2× SN65HVD230):

| ECU | Board | Vai trò |
|---|---|---|
| ECU tốc độ | ESP32 DevKit classic | PCNT/đếm xung (PWM 20 Hz hoặc Hall), TWAI, Wi-Fi 2,4 GHz + MQTT, USB Serial |
| ECU định vị | STM32F407VET6 (LQFP100, 512 KB) | GPS NEO-6M (USART3), MPU6050 (I2C1), DR2D, bxCAN, log UART, TFT ILI9341 3.2" (FSMC 16-bit) |

Khung CAN: `0x100` WheelSpeed (ESP32 → STM32, 20 Hz), `0x200` Position và `0x201` NavStatus (STM32 → ESP32); dữ liệu bánh từ 200 ms bị coi là stale. Các trạng thái chính của DR2D: `WAIT_FIX → GPS_TRACK → OUTAGE → RECOVERY → GPS_TRACK` (khi fix dùng được tiếp tục).

ESP32 gửi telemetry lên broker MQTT (`broker.hivemq.com`, topic `greenyb/ce437/23521100/telemetry`, schema `ce437.m3.v1`, ~2 Hz); web hiển thị trạng thái LIVE/OFFLINE/DEMO, có chế độ REPLAY minh họa JavaScript cho kịch bản mất GPS; không phải replay trực tiếp log kit hoặc chạy lõi C.

## Cấu trúc repo

| Thư mục | Nội dung |
|---|---|
| `bao-cao/` | Báo cáo DOCX + PDF, slide PPTX final |
| `firmware/` | `CE437_M3_CAN_DR_NoHall_WiFi_TFT_v2.zip` (bản chính thức, cập nhật 28/12: HUD_FIX + HUD Premium) và `source/`: source STM32/ESP32 kèm hướng dẫn build, BIN/ELF HUD live build sẵn, previews; thêm `diagnostics/` chứa firmware test màn hình; `CE437_M3_CubeMX_F407VE/` + `CE437_M3_CubeMX_F407VE_Premium.zip`: project STM32CubeIDE/CubeMX (có `.ioc`, HAL, vùng `USER CODE`) cho STM32F407VET6 |
| `web/` | Nguồn dashboard v5.1.1 (đã triển khai; cache-bump ở commit `d2238a1`): HTML/CSS/JS, font WOFF2 tự host, sơ đồ bản sáng/tối; xem `web/README_CE437_WEB.md` |
| `diagrams/` | 4 sơ đồ (khối + hoạt động, NoHall + Hall); SVG/PDF vector, PNG 300 dpi; 2 sơ đồ hoạt động có thêm bản tối |
| `docs/` | Hướng dẫn nối dây, kiểm chứng M3, minh chứng bring-up kit 27/12/2026 và TFT/HUD 28/12/2026 |
| `blender/` | Scene minh hoạ hệ thống (`CE437_M3_wired_{A,B}_v3.blend`, script dựng cảnh và hướng dẫn; hình minh họa không phải ảnh kit) |

**Gói firmware cập nhật 28/12/2026 (HUD_FIX + HUD Premium):** 78 mục, SHA-256 ZIP `d8152890cfabd44613ea8b89bc407fac21e8e139223a5670186b8a9e1b499351`. Firmware vẫn là v2: không thay thuật toán, pin map hay máy trạng thái; chỉ sửa đường ghi cửa sổ `0x2A/0x2B` và timing FSMC của driver TFT (HUD_FIX) rồi làm lại splash và giao diện HUD (Premium). BIN HUD live build sẵn: SHA-256 `42aa82fb6df3d80711d1f47e9ee10f17ea9d5bae6366c3d211a386d7da4c70da`, đã nạp và verify PASS trên kit ngày 28/12. Chi tiết ở `docs/EVIDENCE_BRINGUP_20261228.md` và `firmware/README.md`. Bản ZIP mới nhất đóng lại sau khi dịch toàn bộ comment trong code sang tiếng Việt, logic giữ nguyên.

**Project STM32CubeIDE/CubeMX cho STM32F407VET6:** `firmware/CE437_M3_CubeMX_F407VE/` (và ZIP `firmware/CE437_M3_CubeMX_F407VE_Premium.zip`, 136 mục, SHA-256 `00b3321ded12e36d808a2d2462a5bac724ed68879f21b4ab7dcf750d347f864d`). Có `.ioc`, `Core/Src/main.c` kiểu CubeMX với các vùng `USER CODE BEGIN/END`, `Core/Inc`, `Core/Startup`, `Drivers/CMSIS`, `Drivers/STM32F4xx_HAL_Driver`, `.project`, `.cproject`; mở bằng STM32CubeIDE → File → Import → General → Existing Projects into Workspace → chọn thư mục `CE437_M3_CubeMX_F407VE` → Build Project (Debug/Release). Logic M3 giữ nguyên (BIN khớp bản Premium), nằm trong các vùng USER CODE, không đổi sang HAL; chi tiết ở `firmware/CE437_M3_CubeMX_F407VE/README.md`.

**Gói web RC v5.1.1 tại commit `8391c5b` (trước cache-bump):** SHA-256 gói triển khai `CE437_web_page_v5.1.1.zip` `0dcf6fcb0b7c9eb7e18e169426735717b30efc9fbcb1ae0cebc2aab182cf3256`; gói triển khai riêng đi kèm bộ RC, không nằm trong cây repo. Bản triển khai hiện tại có hai thay đổi query trong `web/index.html` và `web/ce437.js` ở commit `d2238a1`; gói ZIP RC lịch sử giữ nguyên hash trên. CSS và PNG không đổi byte trong commit cache-bump.

## Phần cứng & pin map (nhánh NoHall)

- STM32F407VET6: GPS NEO-6M TX → PB11 (USART3_RX); MPU6050 SCL PB6 / SDA PB7 (I2C1, 0x68, AD0=GND); CAN1 PB8/PB9; PL2303 log USART2 PA2 115200; SWD PA13/PA14/NRST; TFT 3.2" trên FSMC (RD=PD4, WR=PD5, CS=PD7, RS/A18=PD13).
- ESP32 DevKit: TWAI GPIO25/26; PCNT GPIO32; PWM LEDC 20 Hz duty 50% GPIO27 → jumper GPIO32; USB Serial; Wi-Fi 2,4 GHz.
- 2× SN65HVD230 6 chân có 120 Ω onboard → đo H–L khi tắt nguồn ≈ 60 Ω. Hai board dùng chung GND, không nối 3V3 giữa hai board.
- Chi tiết: `docs/WIRING_GUIDE_M3.md`.

## Kết quả đã kiểm chứng

- **TFT và HUD trên kit (28/12)**: firmware test màn hình độc lập theo driver SmartT hiện đúng 14/14 bước, chốt kit và màn hình hoạt động bình thường. HUD_FIX sửa cách gửi tham số cửa sổ `0x2A/0x2B` (4 giao dịch halfword mỗi trục) và timing FSMC, hiển thị đúng trên kit (chủ kit xác nhận). HUD Premium làm lại splash và giao diện HUD; BIN đã nạp, verify PASS; CAN vẫn chạy sau reset. Ghi chép: `docs/EVIDENCE_BRINGUP_20261228.md`.
- **NoHall Wi-Fi TFT v2 (27/12)**: 237 kiểm tra C + 12 bài Python và hai cấu hình HUD mock PASS; ARM GCC 13.3.1: 3/3 (HUD thường, giữ self-test, tắt TFT). ESP32 Arduino core 3.3.11: đã build PWM + web, Hall + web, PWM tắt web; chỉ NoHall + web được nạp trong lượt 27/12. ARM 4 cấu hình và ESP32 Hall/PWM × OLED on/off là kết quả của bản 26/12, không phải ma trận TFT v2.
- Bring-up kit thật 27/12/2026: nạp STM32 qua ST-Link và ESP32 qua COM5; PCNT/TWAI OK; CAN hai chiều; Wi-Fi/MQTT connected; web báo LIVE; TFT self-test PASS sau khi sửa ghi dữ liệu 16-bit qua FSMC. Ghi chép của người thao tác (không phải log thô đính kèm): `docs/EVIDENCE_BRINGUP_20261227.md`.
- Chưa đo thực địa: GPS fix ngoài trời, hiệu chuẩn gyro, sai số DR so với mốc độc lập, timeout/phục hồi CAN, PWM 30 s và CAN 500 khung; báo cáo ghi rõ "CHỜ ĐO THỰC TẾ".

## Chạy / build nhanh

- Firmware: xem `firmware/source/START_HERE_NOHALL.md` và `firmware/source/CE437_M3_CAN_DR/README.md`. Trước khi nạp ESP32, sửa `WEB_WIFI_SSID` / `WEB_WIFI_PASSWORD` trong `esp32_speed_ecu.ino`, repo để placeholder `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`, không đưa mật khẩu thật lên đây.
- Web tĩnh: mở `web/index.html` qua HTTP server bất kỳ (ví dụ `python -m http.server` trong thư mục `web/`), hoặc xem bản đang chạy tại https://greenyb.cv/ce437/.
- Sơ đồ: `diagrams/README.md`. Blender: `blender/README_CE437_WIRED_v3.md`.

## Tài nguyên & giấy phép

- `web/fonts/`: Be Vietnam Pro, Bricolage Grotesque, JetBrains Mono, tự host WOFF2, kèm giấy phép SIL OFL trong cùng thư mục.
- MQTT.js tải từ CDN jsDelivr (có SRI) khi mở dashboard.
