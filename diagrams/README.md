# CE437 M3 · Bộ sơ đồ NoHall / Hall
Hai nhánh (NoHall, Hall) có sơ đồ kiến trúc và hoạt động, mỗi sơ đồ ở ba định dạng: SVG, PDF vector (297 × 167,06 mm, 16:9), PNG (3508 × 1973 px, 300 dpi). Sơ đồ sáng dùng mực đen trên nền trắng; riêng hai sơ đồ hoạt động có thêm bộ SVG/PDF/PNG nền tối, hậu tố `_dark`. SVG dùng Arial, dự phòng Liberation Sans.

## Dùng bản nào?
- **noHall**: bản ưu tiên để thuyết trình. ESP32 tạo PWM 20 Hz, duty 50% trên GPIO27 → GPIO32/PCNT. 25 mm/xung là quy ước demo, không phải quãng đường đo.
- **Hall**: tùy chọn thay nguồn xung PWM; lắp cảm biến và nam châm, tháo jumper PWM. Chưa có kết quả vật lý nhánh Hall. Hình mô tả phương án, không được dùng làm bằng chứng thực nghiệm.
- `so_do_khoi`: thiết bị, bus, nguồn, hai đường hiển thị.
- `so_do_hoat_dong`: khởi động → chu kỳ 50 ms → state machine → TFT / CSV / MQTT → web.

## Tệp dùng cho báo cáo và web
1. Khi cập nhật thư mục `diagrams/`, giữ tiền tố **`CE437_`** viết hoa và đúng tên nhánh `noHall` / `Hall`. Bản sáng phù hợp để in; PDF giữ nét khi phóng to.
2. Web dùng bộ **8 PNG** trong `web/assets/` của repo, hoặc `ce437/assets/` khi giải nén gói web. Tên tài sản web bắt đầu **`ce437_`** viết thường. Dùng các tệp đã đóng gói; không chép đè toàn bộ thư mục web bằng thư mục sơ đồ.
3. Lượt RC chỉ thay nhóm `ce437_M3_so_do_hoat_dong_{noHall,Hall}{,_dark}.png`. Bốn ảnh kiến trúc sáng/tối giữ nguyên. Với trình duyệt/CDN đã lưu web v5.1, xóa cache bốn ảnh hoạt động khi triển khai rồi kiểm giao diện sáng/tối, nhánh A/B và hộp phóng to.

## Thay đổi trong RC 28/12/2026
Ô OUTAGE ghi **“DR; bất định có thể tăng.”** Giá trị là chỉ báo heuristic: cập nhật phụ thuộc quãng dịch chuyển, còn khi chuỗi dữ liệu không đủ tin cậy thì độ bất định có thể không xác định. Không hàm ý sai số luôn tăng theo thời gian hoặc đã được đo thực địa.

## Thay đổi so với các SVG đã giao trước
- Bản trước ghi shield TFT “chưa có firmware điều khiển” và nhấn mạnh laptop/USB CSV. Bản này cập nhật TFT ILI9341 3,2 inch điều khiển qua FSMC 16-bit, cùng tuyến ESP32 Wi-Fi/MQTT TCP → broker → WSS/dashboard; CSV và ST-LINK là tùy chọn khi vận hành.
- Trên kit ngày 27/12/2026, theo người thao tác: PCNT/TWAI hoạt động, CAN hai chiều, Wi-Fi/MQTT và web LIVE đã quan sát; test màu/chữ TFT PASS sau sửa cách chuyển giá trị 16-bit. Chưa xác nhận HUD thường, GPS fix ngoài trời, hiệu chuẩn IMU hay sai số quỹ đạo thực địa. Lượt này dùng nhánh NoHall. Không minh họa số liệu đo giả.
- Self-test khác HUD live. V2 (và thay đổi trình bày v3 nếu dùng) dùng FSMC16, RS/A18=PD13, NE1/CS=PD7, WR=PD5, RD=PD4. Không cần dây rời cho TFT.
- CAN: 0x100 chiều ESP→F407; 0x200/0x201 chiều ngược. 20 Hz là chu kỳ cấu hình, không phải RTT/jitter đã đo. Wheel stale từ ≥200 ms; mất đoạn phải rebase. 0x200 không có sequence: không tuyên bố ghép atom với 0x201.
- Wi-Fi/MQTT khoảng 2 Hz; QoS 0, không retain. Web không nhận lệnh điều khiển. LIVE chỉ là nhận telemetry gần đây; không chứng minh nguồn gửi được xác thực, GPS có fix hay hoàn thành kiểm thử quỹ đạo. Không gửi GPS thô hoặc mật khẩu qua topic. DEMO/REPLAY không phải đo trực tiếp.
- Nguồn USB 5V từng board; có thể dùng bộ nguồn hai ngõ độc lập về cổng cấp. Chỉ chung GND, không nối 3V3/5V giữa board. Mỗi module CAN 6 chân có 120 Ω onboard → tiêu chí ≈60 Ω giữa H–L khi tắt toàn bộ nguồn. Kiểm đúng module và jumper thực tế trước khi cấp điện.

## Phạm vi đối chiếu
Các mốc kỹ thuật đối chiếu với firmware v2: `CAN_PROTOCOL.md`, `main.c`, `dr2d.c`, `tft_hud.c` và `WEB_TELEMETRY.md`. Bản v3 HUD thay bố cục hiển thị, không đổi giao thức. Các sơ đồ mô tả thiết kế và ghi riêng kết quả bring-up do người thao tác báo lại; không thay cho log hoặc ảnh gốc từ kit.
