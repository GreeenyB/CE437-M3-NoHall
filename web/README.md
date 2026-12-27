# Dashboard CE437

Đích triển khai: **https://greenyb.cv/ce437/**. Gói này là v5.1.1; chưa triển khai trong lượt đóng gói.

- `index.html`, `ce437.css`, `ce437.js` — trang dashboard v5.1.1 (JS: `?v=atlas-v5.1.1`; CSS: `?v=atlas-v5.1`).
- `assets/` — 4 sơ đồ khối/hoạt động, mỗi sơ đồ có bản sáng và bản `_dark` cho chế độ tối.
- `fonts/` — WOFF2 tự host (Be Vietnam Pro, Bricolage Grotesque, JetBrains Mono) kèm giấy phép SIL OFL.
- `README_CE437_WEB.md` — tài liệu chi tiết của web (schema telemetry, MQTT, QA, dark/light).

## Chạy thử local

```powershell
cd web
python -m http.server 8000
# mở http://localhost:8000/
```

Dashboard nhận telemetry qua MQTT WSS `wss://broker.hivemq.com:8884/mqtt`, topic `greenyb/ce437/23521100/telemetry`, schema JSON `ce437.m3.v1` (ESP32 publish TCP `broker.hivemq.com:1883`, QoS 0, ~2 Hz). Khi triển khai, revalidate HTML và purge bốn URL ảnh hoạt động (cả query v5.1). Trạng thái LIVE chỉ hiện khi có gói mới hợp lệ; khi không có dữ liệu có thể dùng DEMO/REPLAY có nhãn rõ ràng.

Đặc điểm v5.1: chế độ sáng/tối (nhớ trong `localStorage` khóa `ce437.theme`), Bàn đo tối khi ở dark mode với vùng sáng theo con trỏ/vệt quỹ đạo, sidebar INDEX scrollspy theo chương đang xem (`aria-current="location"`).
