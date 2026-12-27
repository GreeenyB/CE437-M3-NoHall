# CE437 M3 – Nạp thử HUD PREMIUM 28/12/2026
 
Bản giao diện mới kế thừa HUD_FIX đã hiện đúng thực tế, nhưng bản PREMIUM mới **CHƯA NẠP KIT**. Chỉ nạp lại STM32F407VET6; không flash ESP32 và không thay dây. Không cần build nếu dùng BIN sẵn. Đọc `CE437_HUD_DESIGN.md`.
 
Mở terminal tại `CE437_M3_CAN_DR`, file mặc định live:
- `build/f407ve_tft/ce437_m3_f407ve.bin` – SHA-256 **42aa82fb6df3d80711d1f47e9ee10f17ea9d5bae6366c3d211a386d7da4c70da**
- `build/f407ve_tft/ce437_m3_f407ve.elf` – SHA-256 **12d1094cad4227b391569addb945776508f662c0ee21f3fbc1925b61a12555fb**
- `Get-FileHash build/f407ve_tft/ce437_m3_f407ve.bin -Algorithm SHA256`.
 
Giữ backup cũ và ZIP HUD_FIX đã PASS. Tên backup mới, không ghi đè. Kit cấp nguồn ổn định, BOOT0=0, ST-Link VTref chỉ sense. Không tháo/cắm shield có điện.
```text
STM32_Programmer_CLI -c port=SWD freq=1000 --upload 0x08000000 0x80000 before_PREMIUM_512k.bin
STM32_Programmer_CLI -c port=SWD freq=1000 -w build/f407ve_tft/ce437_m3_f407ve.bin 0x08000000 -v -rst
```
Chỉ nạp sau khi backup đủ 524288 bytes; không full erase, không đổi option bytes. Nếu muốn build lại (Arm GNU GCC 13.3.1, Python3, PATH):
```text
python tools/build_m3.py host-test
python tools/build_m3.py firmware
```
Không dùng flag --tft-selftest nếu muốn live; --no-tft là fallback độc lập. Sau reset: splash navy + color bars giữ ≥1s sau khi hoàn thành, rồi premium dashboard. GPS chưa fix trong nhà → WAIT_FIX; X/Y --; CAN OK/WHEEL OK nếu ESP32 gửi frame; SPEED/COUNT theo dữ liệu thật (quy ước PWM). Chờ các tile hiện đủ. Web có thể offline nếu hotspot tắt.
 
Kiểm thực tế CAN vẫn nhận/gửi, count đổi, màn không lóa/loạn; lưu ảnh/video thật nếu cần. Nếu sai thì hoàn tác về HUD_FIX đã nạp PASS (BIN SHA-256 `f2891f97d4911e6eb1f9fe6121fb037cd48cf1fbe31c7dd1af0e575433b54541`), không kết luận lại rằng kit hỏng. Bản cũ có thể tìm trong ZIP HUD_FIX_20261228. Preview file là HOST SIMULATION, không phải ảnh kit.
