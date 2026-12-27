# Dashboard CE437

Đích triển khai: **https://greenyb.cv/ce437/**. v5.1.1 đã triển khai sau lượt đóng gói RC; cache-bump ở commit `d2238a1`.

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

Dashboard nhận telemetry qua MQTT WSS `wss://broker.hivemq.com:8884/mqtt`, topic `greenyb/ce437/23521100/telemetry`, schema JSON `ce437.m3.v1` (ESP32 publish TCP `broker.hivemq.com:1883`, QoS 0, ~2 Hz). HTML và JS v5.1.1 dùng query mới cho ảnh hoạt động; CSS và ảnh khối ban đầu giữ query v5.1. Vì ảnh khối không đổi byte, việc JS dùng query v5.1.1 cho cả bốn sơ đồ không làm lệch hình. Trạng thái LIVE chỉ hiện khi có gói mới hợp lệ; khi không có dữ liệu có thể dùng DEMO/REPLAY có nhãn rõ ràng.

Đặc điểm v5.1.1 (kế thừa v5.1): chế độ sáng/tối (nhớ trong `localStorage` khóa `ce437.theme`), Bàn đo tối khi ở dark mode với vùng sáng theo con trỏ/vệt quỹ đạo, sidebar INDEX scrollspy theo chương đang xem (`aria-current="location"`).
