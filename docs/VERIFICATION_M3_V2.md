# CE437 M3 v2 – Kiểm chứng local (orchestrator, 26/12/2026)

Môi trường: Windows, STM32CubeIDE 1.18.1 (ARM GCC 13.3.1, GNU Make 4.4.1), host GCC 14.2.0 (MSYS2 UCRT64), Python 3.13.7 + pyserial 3.5 + matplotlib 3.10.6 + numpy 2.2.6, Arduino CLI kèm Arduino IDE + ESP32 core 3.3.11, PowerPoint Office16.

> Hồ sơ lịch sử của gói trước Wi-Fi/TFT. Với bản nạp NoHall Wi-Fi TFT v2, dùng [bảng build ngày 27/12](../firmware/source/CE437_M3_CAN_DR/docs/BUILD_VERIFICATION.md) và [ghi nhận bring-up](EVIDENCE_BRINGUP_20261227.md). Không cộng hai ma trận phiên bản.

## Nguồn nhận từ Dot

- `CE437_M3_CAN_DR_v2.zip` (91.194 bytes), SHA-256 `6AC3126E4790D30ACA5A476057BB50FD05EEADDE8D58F9303A563FD75C4605FA`; giải nén gồm `CE437_M3_CAN_DR/` và `CE437_Bench_F407VE/` (55 file source/docs, không kèm binary).
- `CE437_DoAn_M3_23521100.pptx` (bản ACADEMIC FINAL theo skill `academic-pptx-skill`, đã bỏ References/citation và toàn bộ SmartT, 17 slide, 113.335 bytes), SHA-256 `2AC53684822035F45EDCBE2066D0074F273332138D7D5B8AB0042728ACD17553`; PDF export từ PowerPoint: `CE437_DoAn_M3_23521100.pdf` (246.646 bytes, SHA-256 `1113A15CDBBEDCF0732D44445807533D4CBC8CA58561C6A31136E44E6EAB7721`).
- `CE437_DoAn_M3_23521100_noHall.pptx` (bản ACADEMIC cho nhánh A: không Hall, không nam châm, không rig, PWM GPIO27→GPIO32; 17 slide, 114.037 bytes), SHA-256 `D92106F06CEBD8E6568A0D64486C99EE453A2CE9661FA81EFE13421D3FE68515`; PDF: `CE437_DoAn_M3_23521100_noHall.pdf` (249.402 bytes, SHA-256 `8D723FB5DBD5365CD3A70609D631BAB7A03AAD7D4A6954F3B915C4424201BC7D`).
- Bản 18 slide có References lưu ở `_dot_incoming/CE437_DoAn_M3_23521100_academic_with_refs.pptx`; bản template 16 slide cũ lưu ở `_dot_incoming/CE437_DoAn_M3_23521100_template_v2.pptx`.

## Kết quả kiểm chứng local

| Hạng mục | Lệnh / cách kiểm | Kết quả |
|---|---|---|
| M3 host tests | `python tools/build_m3.py host-test` | PASS 30 C (bench) + 148 C (DR2D) + 59 C (M3) = 237 C checks; 8 Python tests OK |
| M3 firmware normal | `python tools/build_m3.py firmware` | PASS; text=18064, data=80, bss=684; linker `f407ve.ld` (FLASH 512K, RAM 128K, vector ASSERT 392 B) |
| M3 firmware `--mask-ms 10000` | `python tools/build_m3.py firmware --mask-ms 10000` | PASS; text=18152, data=80, bss=684 |
| M3 firmware `--local-origin` | `python tools/build_m3.py firmware --local-origin` | PASS; text=18248, data=80, bss=684 |
| M3 firmware `--loopback` | `python tools/build_m3.py firmware --loopback` | PASS; text=18312, data=80, bss=684 |
| M1 F407VE host tests | `cd CE437_Bench_F407VE; python tools/build.py host-test` | PASS 30 C + 10 Python tests |
| M1 F407VE firmware | `python tools/build.py firmware --encoder hall` / `--encoder ab` | PASS; Hall text=3968 data=0 bss=392; A/B text=3984 data=0 bss=392 |
| ESP32 Hall + OLED=1 (mặc định) | `arduino-cli compile --fqbn esp32:esp32:esp32` | PASS; 324.048 B flash, 23.828 B globals |
| ESP32 Hall + OLED=0 | `-DINPUT_MODE_HALL=1 -DENABLE_OLED=0` | PASS; 287.532 B, 22.268 B |
| ESP32 PWM + OLED=1 | `-DINPUT_MODE_HALL=0 -DENABLE_OLED=1` | PASS; 332.775 B, 24.040 B |
| ESP32 PWM + OLED=0 | `-DINPUT_MODE_HALL=0 -DENABLE_OLED=0` | PASS; 295.999 B, 22.472 B |
| PPTX format | Mở bằng PowerPoint COM, `SaveAs` PDF, render trang kiểm tra bằng pdftoppm; QA script kiểm bounds/overflow/font | Bản ACADEMIC FINAL (bỏ References/citation + SmartT): mở được 17 slide trong Microsoft PowerPoint, export PDF OK; ZIP testzip OK; toàn bộ font Arial; 17/17 speaker notes; 0 cờ out-of-bounds/overflow; trang số 02–17; Conclusions slide 11 giữ khi Q&A, Appendix A–F slide 12–17; không còn text F405/RGT6/LQFP64, SmartT hay "Cảm ơn/Q&A".
| PPTX noHall | Mở bằng PowerPoint COM, `SaveAs` PDF, render 17 trang bằng pdftoppm; QA script + grep nội dung | PASS: 17 slide, 17/17 notes, 0 out-of-bounds/overflow, Arial, không còn SmartT/References/citation; nội dung chỉ nhánh A PWM GPIO27→GPIO32 (20 Hz, duty 50%, 25 mm/xung là quy ước demo), nêu rõ không Hall/nam châm/rig, không đo từ trường, cần thầy chấp nhận PWM thay Hall; mọi kết quả phần cứng ghi "CHỜ ĐO THỰC TẾ". |

Ghi chú: kích thước text M3 local nhỏ hơn bảng Dot cloud (19216 B) do khác phiên bản/khối lượng compiler hoặc thứ tự link; cả hai đều link PASS. Số liệu build không phải đo runtime.

## Chưa kiểm chứng (chờ phần cứng)

- Chưa nạp F407VET6, chưa nạp ESP32, chưa cắm OLED thật, chưa đo bus CAN vật lý/bus-off/timeout, chưa đọc Hall/MPU/GPS thật, chưa đo rig hay thời gian vẽ OLED thực tế.
- Chưa xác nhận kit F407VET6 thực tế (header/jumper/nguồn) và header màn OLED SmartT trên board đang dùng.
- Không có số liệu đo nào được đưa vào báo cáo/slide; các mục phần cứng ghi rõ "CHỜ ĐO THỰC TẾ".
