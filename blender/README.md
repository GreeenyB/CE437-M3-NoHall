# Blender — mô hình minh hoạ hệ thống

- `CE437_M3_wired_A_v3.blend` — scene nhánh A (NoHall: jumper PWM GPIO27 → GPIO32).
- `CE437_M3_wired_B_v3.blend` — scene nhánh B (Hall + nam châm).
- `ce437_wired_v3.py` — script dựng scene (chạy `blender --background --python-exit-code 1 --python ce437_wired_v3.py -- --out CE437_output_v3`), xem `README_CE437_WIRED_v3.md`.
- `README_CE437_WIRED_v3.md` — mô tả linh kiện, net logic và cách chạy script.

Lưu ý: README v3 ghi firmware chưa điều khiển TFT — đó là trạng thái trước bản vá 16-bit; firmware chính thức v2 (`../firmware/CE437_M3_CAN_DR_NoHall_WiFi_TFT_v2.zip`) đã tích hợp bản vá TFT, xem `../docs/EVIDENCE_BRINGUP_20261227.md`.
