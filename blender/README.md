# Blender: mô hình minh hoạ hệ thống

- `CE437_M3_wired_A_v3.blend`: scene nhánh A (NoHall: jumper PWM GPIO27 → GPIO32).
- `CE437_M3_wired_B_v3.blend`: scene nhánh B (Hall + nam châm).
- `ce437_wired_v3.py`: script dựng scene (chạy `blender --background --python-exit-code 1 --python ce437_wired_v3.py -- --out CE437_output_v3`), xem `README_CE437_WIRED_v3.md`.
- `README_CE437_WIRED_v3.md`: mô tả linh kiện, net logic và cách chạy script.

Mặt kính TFT để trống trong mô hình, không phải ảnh của kit. Firmware [NoHall v2](../firmware/CE437_M3_CAN_DR_NoHall_WiFi_TFT_v2.zip) có driver FSMC 16-bit. Ngày 27/12/2026, người thao tác xác nhận self-test hiện dải màu và chữ sau khi sửa lệnh ghi 16-bit; ngày 28/12, HUD live đã hiện đúng và được làm lại giao diện (HUD Premium). Xem [minh chứng 27/12](../docs/EVIDENCE_BRINGUP_20261227.md) và [minh chứng 28/12](../docs/EVIDENCE_BRINGUP_20261228.md).

Vỏ terminal vít của hai module CAN là chi tiết minh họa lịch sử, không phải header thật. Module thực dùng 6 chân 3V3/GND/CTX/CRX/CANH/CANL và điện trở 120 Ω (121) onboard ở mỗi đầu; không thêm điện trở ngoài. Dùng [hướng dẫn đấu dây](../docs/WIRING_GUIDE_M3.md) khi lắp. Để dựng đúng bản NoHall, chọn `--branch A`; nhánh Hall chỉ là phương án chưa thử.
