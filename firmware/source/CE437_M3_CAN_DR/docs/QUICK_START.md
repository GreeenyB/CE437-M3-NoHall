# Bắt đầu từ Windows

**HUD PREMIUM 28/12/2026 (ưu tiên cập nhật này):** người dùng đã xác nhận HUD_FIX cũ hiển thị đúng trên kit. Bản Premium chỉ đổi renderer và layout, dùng tile 16×16 ≤256 pixel/lượt, giữ driver TFT nguyên byte; chưa nạp kit mới. Xem `CE437_HUD_DESIGN.md` và `HUD_FIX_FLASH_FIRST.md` ở thư mục gốc của ZIP. Các mô tả kích thước/trace v2 và HUD_FIX ở dưới là lịch sử; không suy thành số đo bản Premium.

**HUD_FIX 28/12:** tester độc lập đã PASS cả 14/14 mẫu trên kit; có sẵn BIN STM32 live đã sửa trong gói. Thao tác nhanh xem `../../HUD_FIX_FLASH_FIRST.md`. Không cần flash lại ESP32. Phiên bản HUD_FIX chưa được thử trên board.

Giải nén nguyên cây vào `D:\UIT\CE437\DoAn\CE437_M3_CAN_DR`. Sao lưu/đổi tên thư mục M3 v1 cũ trước rồi giải nén (không trộn cây v1/v2). M1/M2 gốc giữ nguyên. Thư mục ngang cấp CE437_Bench_F407VE là lựa chọn M1 bench retarget riêng; không cần khi chạy M3. Chạy PowerShell tại thư mục có README. Python 3.13, host GCC trên PATH (nếu chưa: `$env:HOST_CC = 'C:\...\gcc.exe'` và thêm thư mục MSYS2 bin vào PATH). ARM GCC 13.3.1, objcopy, size phải cùng bộ; thêm thư mục bin của STM32CubeIDE vào PATH. Hoặc đặt `$env:CROSS_COMPILE = 'D:\...\bin\arm-none-eabi-'`. Lệnh lập trình không cần Internet sau khi toolchain, Arduino core và các thư viện cần cho chế độ đã có.

```powershell
py -3.13 tools/build_m3.py host-test
py -3.13 tools/build_m3.py firmware
py -3.13 tools/analyze.py replay --out-dir out_replay
# chọn một file trace (không phải summary) vừa sinh
Get-ChildItem out_replay
```

Nếu `gcc` không có trên PATH, đặt thêm `$env:CC=$env:HOST_CC` cho runner replay. Build tạo `build/f407ve_tft/ce437_m3_f407ve.elf` và `.bin`, map, kích thước text/data/bss; source ZIP không kèm chúng. `py -3.13 tools/build_m3.py clean` chỉ xóa build/ cục bộ. GNU Make: `make PY=python all`. CubeIDE có thể import **Existing Projects** từ root như external Makefile; shell Python là entry đã kiểm. Không copy riêng stm32_nav_ecu vì còn dùng common/ cấp trên.

- `firmware --mask-ms 10000 --mask-delay-ms 5000`: reset, đợi fix đầu rồi sau 5 giây mask 10 giây. Để thử 5 s hoặc 20 s, đổi giá trị của --mask-ms thành 5000 hoặc 20000. Với ví dụ 10 s trên, ELF ở build/f407ve_tft_mask10000_delay5000; không ghi đè bản HUD mặc định. Không ngắt GPS thật, không nạp fake fix.
- `firmware --local-origin`: lượt PWM giả lập trên bàn, tọa độ tương đối quy ước; ELF ở build/f407ve_tft_local; không kết hợp mask. Đặt heading ban đầu, canh +X và giữ cố định cho tới khi có IMU + wheel. Khi reset, gốc mới. Không dùng số liệu này để nói đã có GPS.
- `firmware --loopback`: silent internal gửi/nhận thử 0x100 nội bộ và in `#LOOPBACK` trên PA2; không chứng minh CANH/CANL; ELF ở build/f407ve_loopback_tft. Trở về default normal để dùng ESP.

**ESP32, bản NoHall:** Arduino-ESP32 **3.3.11**, ESP32 Dev Module (classic WROOM). Mở `esp32_speed_ecu/esp32_speed_ecu.ino` trực tiếp bằng Arduino IDE; mặc định đã đặt `INPUT_MODE_HALL=0`, `ENABLE_OLED=0`. Không cần thư viện OLED. Với `WEB_ENABLE=1` mặc định, cần PubSubClient 2.8; thư viện WiFi đi kèm core. Không đổi dây nối. Dùng CLI nếu muốn:

```powershell
$cli = 'D:\UIT\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
& $cli core list
& $cli lib list
# Nếu chưa có PubSubClient 2.8:
& $cli lib install PubSubClient@2.8
& $cli compile --fqbn esp32:esp32:esp32 --build-path build/esp_A_no_oled esp32_speed_ecu
```

Có thể sửa `WEB_WIFI_SSID` và `WEB_WIFI_PASSWORD` ở đầu sketch, riêng trên máy cá nhân. Không công khai mật khẩu, không đưa thông tin đăng nhập website vào firmware/payload. Kiểm tra build tắt web (không cần thư viện ngoài khi OLED cũng tắt):
```powershell
& $cli compile --fqbn esp32:esp32:esp32 --build-property "compiler.cpp.extra_flags=-DWEB_ENABLE=0" --build-path build/esp_A_web_off esp32_speed_ecu
```
Giữ giới hạn publish mặc định `WEB_PUBLISH_MS=500`. Không dùng build tắt web để kết luận dashboard đã nhận gói.

Rút nguồn trước, chỉ nối jumper GPIO27 → GPIO32. Không cắm Hall/nam châm hoặc OLED. LEDC 20 Hz/50%; 25 mm/xung là quy ước. Serial phải ghi INPUT=PWM. TFT ILI9341 3.2 inch cùng bộ đã hoạt động với SmartT theo xác nhận chủ kit: firmware mặc định cấu hình FSMC16 đúng pin. Nếu bộ khác hoặc chưa chắc chân/nguồn, build --no-tft và tháo shield khi đã tắt nguồn. Self-test TFT v2 đã hiện màu/chữ theo xác nhận chủ kit; HUD live chưa thử. Nhánh Hall/OLED trong v2 vẫn là tính năng tùy chọn, không dùng ở cấu hình này.

**Chip STM32F407VET6; người dùng đã xác nhận bộ shield cùng board từng chạy SmartT. M3 đã được người dùng nạp, Dot cloud không trực tiếp flash; bản vá TFT v2 self-test đã quan sát thật.** Xác minh PCB model/revision, chân header theo datasheet LQFP100, BOOT/power/SWD, điện áp Hall, logic 3,3 V, CAN 60 Ω. Dùng HSI 16 MHz, không cần HSE. Firmware STM link tại 0x08000000, có thể ghi đè bootloader/bài lab; sao lưu và chỉ nạp nếu được phép dùng bo. Không full erase. Chọn đúng ST-Link/target, board variant, COM; không có lệnh nào trong build script tự flash. Khi chính chủ đã xác nhận, kết nối SWD chỉ đọc trước và xác nhận flash 512 KiB. Nếu flash LAB1 cần bảo toàn, kiểm tra quyền và sao lưu vào tên file mới:
```powershell
STM32_Programmer_CLI -c port=SWD
if (Test-Path before_m3_f407ve.bin) { throw "Backup exists; use another name" }
STM32_Programmer_CLI -c port=SWD -u 0x08000000 524288 before_m3_f407ve.bin
if ($LASTEXITCODE -or (Get-Item before_m3_f407ve.bin).Length -ne 524288) { throw "Backup failed; do not flash" }
Get-FileHash before_m3_f407ve.bin -Algorithm SHA256
# Sau khi xác nhận quyền ghi và bản sao khôi phục:
STM32_Programmer_CLI -c port=SWD -w build/f407ve_tft/ce437_m3_f407ve.elf -v -rst
# Ví dụ chỉ khi esp_A_no_oled là build muốn nạp và COM7 là cổng đúng
& $cli upload --fqbn esp32:esp32:esp32 --port COM7 --input-dir build/esp_A_no_oled esp32_speed_ecu
```

Capture qua hai COM riêng, **không mở 2 app cùng COM**. Cài pyserial/matplotlib trong Python local nếu thiếu; host tests/core không cần hai thư viện đó.
```powershell
py -3.13 -m pip install pyserial matplotlib
py -3.13 -m serial.tools.list_ports
py -3.13 tools/capture_serial.py --port COM8 --seconds 90 --output nav_A_01.csv --raw-output nav_A_01.raw
# Chạy cửa sổ khác nếu cần thu song song, thay cả 2 COM cụ thể
py -3.13 tools/capture_serial.py --port COM7 --seconds 90 --output wheel_A_01.csv
py -3.13 tools/dashboard.py --csv nav_A_01.csv --save nav_A_01.png
# Hoặc chỉ xem live khi COM trống
py -3.13 tools/dashboard.py --port COM8
```
### Kiểm tra TFT (khi lắp lại board; self-test đã được người dùng xác nhận)

```powershell
# Nếu muốn giữ màn test màu/chữ, build và nạp đường dẫn _tft_selftest thay default:
py -3.13 tools/build_m3.py firmware --tft-selftest
# Chỉ sau xác nhận board đúng, backup flash như trên:
STM32_Programmer_CLI -c port=SWD -w build/f407ve_tft_selftest/ce437_m3_f407ve.elf -v -rst
# Quay về HUD live:
py -3.13 tools/build_m3.py firmware
STM32_Programmer_CLI -c port=SWD -w build/f407ve_tft/ce437_m3_f407ve.elf -v -rst
# Khi cần không dùng màn:
py -3.13 tools/build_m3.py firmware --no-tft
# Fallback xuất build/f407ve/ce437_m3_f407ve.elf
```

Không cần nạp lại ESP32 nếu đã chạy đúng Wi-Fi NoHall. Hướng dẫn kiểm màn trắng/đen, ánh sáng, pin map và so sánh thời gian 20 Hz: [TFT_F4VE](TFT_F4VE.md).

### Kiểm tra Wi-Fi/web sau khi nạp

1. Mở Serial Monitor ESP32 115200. Xác nhận INPUT=PWM; đếm xung, CAN và CSV chạy trước khi chờ mạng. Theo dõi dòng `#WEB` khi Wi-Fi/MQTT đổi trạng thái.
2. Bật hotspot đã cấu hình (Internet, 2,4 GHz); kiểm tra có kết nối MQTT. Mở https://greenyb.cv/ce437/; dừng DEMO/REPLAY nếu đang chạy. LIVE chỉ có khi browser nhận gói JSON hợp lệ gần đây; chưa định vị thì x/y có thể `--`.
3. Giữ log USB, tắt hotspot; web sẽ OFFLINE khi gói cũ hơn 5 s, nhưng PCNT/TWAI/CAN/CSV không được dừng vì mạng. Bật lại hotspot; đợi backoff và gói mới. **Đây là tiêu chí cần đo/ghi, chưa có kết quả physical board.** Không thay GPS hoặc số đo bằng dữ liệu tự tạo để làm đèn LIVE.
4. Sau khi kiểm tra nguồn của mỗi board có thể hoạt động độc lập và không cấp ngược qua USB/ST-Link, dùng nguồn USB/power riêng đúng điện áp dòng của board và giữ GND chung. Khi đã nạp, laptop có thể không nối nếu chỉ xem dashboard; nếu cần log USB đầy đủ thì vẫn dùng UART. Không rút nguồn board cần chạy.
5. Chi tiết topic, schema, test timeout/reset và cảnh báo public broker: [WEB_TELEMETRY](WEB_TELEMETRY.md).

Tên output mới cho mỗi lượt. Tool không điền hàng thất lạc; giữ phần raw (cả NMEA, #REC, #DIAG). Nếu ESP reset lúc mở USB, chờ header và baseline mới; không nối các phiên lại thành một phép đo.

Chỉ tham khảo nếu làm rig vật lý ở nhánh B sau này (không áp dụng NoHall): lập bảng `run_id,phase,d_ref_mm,ticks` với `phase=cal|test_same|test_any`, ticks là **chênh lệch** trong cùng phiên. Chạy `py -3.13 tools/analyze.py rig rig.csv --output rig_eval.csv`. Không dùng hàng kiểm tra để hiệu chuẩn.

### Kết quả bring-up do người dùng báo cáo (27/12/2026)

- Đã nạp STM32 M3 NoHall Wi-Fi TFT và ESP32 NoHall Wi-Fi, verify PASS, người dùng xác nhận trên kit.
- ESP32 Serial báo `PCNT=OK TWAI=OK INPUT=PWM`; `rx_nav` và `tx_ok` tăng đều, xác nhận luồng CAN hai chiều đã hoạt động ở mức bring-up. Chưa có log/đo tỉ lệ mất khung hoặc hiệu chuẩn tốc độ/quãng đường để kết luận định lượng.
- Wi-Fi hotspot 2,4 GHz kết nối, MQTT connected/publish enabled; web greenyb.cv/ce437 báo LIVE, tuổi gói gần nhất khoảng 0,4 s theo quan sát (không phải phép đo RTT).
- Trong nhà chưa GPS fix: WAIT_FIX, x/y bỏ trống đúng thiết kế.
- 27/12: người dùng báo self-test TFT v2 hiện chữ/dải màu. 28/12: HUD live v2 bị loạn, nhưng chương trình CAN vẫn chạy; người dùng xác nhận test màn độc lập theo SmartT (14/14 mẫu) PASS trên đúng kit. Bản vá HUD_FIX chuyển CASET/PASET sang bốn lần ghi halfword chứa từng byte cao/thấp mỗi trục, đồng thời khớp BTR/GPIO slew của tester. **HUD_FIX live đã được người dùng xác nhận hiển thị đúng; Premium chưa nạp/đo.**
- **CHỜ ĐO THỰC TẾ**: HUD live sau bản vá, GPS ngoài trời, IMU/bias/yaw thực, rig/Hall (ngoài phạm vi NoHall), kiểm timeout/reset trên kit, timing 20 Hz khi có TFT hoặc mất mạng, sai số quỹ đạo và ảnh/log/video minh chứng. Bo đã ngắt sau lần self-test. Không có ảnh/log thực được đính kèm vào ZIP, không bịa số liệu.
