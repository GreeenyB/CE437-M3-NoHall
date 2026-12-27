# CE437 M3 · Bộ sơ đồ NoHall / Hall
**Thay thế bộ sơ đồ kiến trúc và hoạt động cũ.** Thư mục `diagrams/` chứa 4 sơ đồ × SVG, PDF vector và PNG trắng đen 3508 × 1973 px, 300 dpi. Khổ 297 × 167,06 mm (16:9). Các tệp SVG dùng Arial, có Liberation Sans dự phòng.

## Dùng bản nào?
- **noHall**: bản ưu tiên để thuyết trình. ESP32 tạo PWM 20 Hz, duty 50% trên GPIO27 → GPIO32/PCNT. 25 mm/xung là quy ước demo, không phải quãng đường đo.
- **Hall**: tùy chọn thay nguồn xung PWM; lắp cảm biến và nam châm, tháo jumper PWM. Chưa có kết quả vật lý nhánh Hall. Hình mô tả phương án, không được dùng làm bằng chứng thực nghiệm.
- `so_do_khoi`: thiết bị, bus, nguồn, hai đường hiển thị.
- `so_do_hoat_dong`: khởi động → chu kỳ 50 ms → state machine → TFT / CSV / MQTT → web.

## Chép vào DoAn và web
1. Giải nén ZIP ở thư mục tạm. Sao lưu các hình cũ nếu báo cáo đã nộp đang dùng chúng.
2. Chép nội dung thư mục `diagrams` vào `D:\UIT\CE437\DoAn\diagrams\`. Các phiên bản SVG/PDF/PNG mang cùng tên gốc, dùng PNG/PDF cho báo cáo; SVG chỉnh sửa được.
3. Đối với web, chỉ chép bốn tệp PNG dưới đây vào **thư mục `ce437/assets/` của bản web**, cùng cấp với `ce437/index.html` thông qua `./assets/`. Không thêm một tầng `diagrams/` trong `assets/`. Gói web v3 có thể đã chứa sẵn bốn ảnh này.
   - `ce437_M3_so_do_khoi_noHall.png`
   - `ce437_M3_so_do_khoi_Hall.png`
   - `ce437_M3_so_do_hoat_dong_noHall.png`
   - `ce437_M3_so_do_hoat_dong_Hall.png`
4. Giữ nguyên chữ hoa/thường khi đưa lên máy chủ Linux (`ce437_` viết thường, `M3`, `noHall` và `Hall` như trên). Kiểm cả hai công tắc nhánh và hai ảnh sau khi deploy. Không tự động sửa máy người dùng, không tự deploy.

## Thay đổi so với các SVG đã giao trước
- Bản trước ghi shield TFT “chưa có firmware điều khiển” và nhấn mạnh laptop/USB CSV. Bản này cập nhật TFT ILI9341 3,2 inch điều khiển qua FSMC 16-bit, cùng tuyến ESP32 Wi-Fi/MQTT TCP → broker → WSS/dashboard; CSV và ST-LINK là tùy chọn khi vận hành.
- Trên kit ngày 27/12/2026, theo người thao tác: PCNT/TWAI hoạt động, CAN hai chiều, Wi-Fi/MQTT và web LIVE đã quan sát; test màu/chữ TFT PASS sau sửa cách chuyển giá trị 16-bit. Chưa xác nhận HUD thường, GPS fix ngoài trời, hiệu chuẩn IMU hay sai số quỹ đạo thực địa. Lượt này dùng nhánh NoHall. Không minh họa số liệu đo giả.
- Self-test khác HUD live. V2 (và thay đổi trình bày v3 nếu dùng) dùng FSMC16, RS/A18=PD13, NE1/CS=PD7, WR=PD5, RD=PD4. Không cần dây rời cho TFT.
- CAN: 0x100 chiều ESP→F407; 0x200/0x201 chiều ngược. 20 Hz là chu kỳ cấu hình, không phải RTT/jitter đã đo. Wheel stale từ ≥200 ms; mất đoạn phải rebase. 0x200 không có sequence: không tuyên bố ghép atom với 0x201.
- Wi-Fi/MQTT khoảng 2 Hz; QoS 0, không retain. Web không nhận lệnh điều khiển. LIVE chỉ là nhận telemetry gần đây; không chứng minh nguồn gửi được xác thực, GPS có fix hay hoàn thành kiểm thử quỹ đạo. Không gửi GPS thô hoặc mật khẩu qua topic. DEMO/REPLAY không phải đo trực tiếp.
- Nguồn USB 5V từng board; có thể dùng bộ nguồn hai ngõ độc lập về cổng cấp. Chỉ chung GND, không nối 3V3/5V giữa board. Mỗi module CAN 6 chân có 120 Ω onboard → tiêu chí ≈60 Ω giữa H–L khi tắt toàn bộ nguồn. Kiểm đúng module và jumper thực tế trước khi cấp điện.

## Phạm vi đối chiếu
Đối chiếu bộ SVG đã giao trong cuộc trò chuyện với CAN_PROTOCOL.md, main.c, dr2d.c, tft_hud.c và WEB_TELEMETRY.md của firmware NoHall WiFi TFT v2. Bản v3 HUD thay phần trình bày không đổi giao thức. Không đọc hoặc sửa trực tiếp thư mục D: trên máy người dùng; nếu thư mục local đã có chỉnh riêng, so sánh trước khi thay. Bộ này chỉ thay sơ đồ, không thay firmware hoặc báo cáo đã chốt.

