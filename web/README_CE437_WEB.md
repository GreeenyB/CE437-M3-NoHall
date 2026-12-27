# CE437 web v5.1.1 · Atlas trạm đo / Sáng & tối

Bản cập nhật giữ Atlas v4: giấy lạnh, mực xanh-đen, chartreuse, Bricolage Grotesque / Be Vietnam Pro / JetBrains Mono, poster và bàn vẽ quỹ đạo. Trang HTML/CSS/JS tĩnh, không build step hay framework.

## Tích hợp
Chép nguyên thư mục `ce437/` vào vùng static. Không sửa trang root. Để `/ce437/` và `/ce437/*` public, không redirect về login. Khuyến nghị redirect `/ce437` sang `/ce437/` (trang cũng có xử lý base). Gói triển khai kèm bốn bản PNG cập nhật (đúng chữ hoa/thường):
- `ce437/assets/ce437_M3_so_do_khoi_noHall.png`
- `ce437/assets/ce437_M3_so_do_khoi_Hall.png`
- `ce437/assets/ce437_M3_so_do_hoat_dong_noHall.png`
- `ce437/assets/ce437_M3_so_do_hoat_dong_Hall.png`

Mở index.html để chạy demo offline hoặc từ thư mục chứa ce437 chạy `python -m http.server 8000`, mở `http://localhost:8000/ce437/`. Thiếu ảnh vẫn hiển thị nội dung kỹ thuật và thông báo. Khi có ảnh, click/Enter để mở to, zoom 200%, Esc để đóng. Toggle NoHall/Hall đổi đồng bộ hai bản in + bảng chân, không điều khiển board hay thay nguồn live. Minh họa trên poster là tuyến tín hiệu, không phải quỹ đạo đo.

Font tự lưu trữ trong fonts/ (WOFF2, Latin mở rộng và tiếng Việt đầy đủ; giấy phép SIL OFL kèm theo, nguồn Google Fonts). MQTT.js 5.10.4 jsDelivr khóa SRI. Nếu site có CSP, cho phép CSS/font cùng origin, script jsDelivr và connect-src wss://broker.hivemq.com:8884. Với CSP cấm inline, cấu hình redirect trailing slash và nonce/hash cho đoạn base và đoạn khởi tạo theme trong head, hoặc bỏ đoạn base khi redirect đã đúng. Không nới bảo mật trang root.

## MQTT và console
WSS `wss://broker.hivemq.com:8884/mqtt`, topic `greenyb/ce437/23521100/telemetry`, schema `ce437.m3.v1`. Chỉ subscribe QoS0, không publish/lệnh, không nhận retained snapshot. Mỗi message một JSON object UTF-8; ví dụ minh họa, không phải phép đo:

```json
{"schema":"ce437.m3.v1","src":"esp32","branch":"noHall","t_ms":123456,"seq":42,"mode":"OUTAGE","x_mm":5000,"y_mm":120,"yaw_mrad":20,"speed_mm_s":250,"enc_count":200,"gps_fix":false,"gps_age_ms":3200,"can_ok":true,"wheel_valid":true,"unc_cm":null,"flags":163}
```

Số nguyên: t_ms uint32, seq/flags uint8, x/y/count int32, yaw/v int16, gps_age_ms uint32; bool thực, không chuỗi. Envelope bắt buộc: schema, src=esp32, branch, t_ms, seq, can_ok và wheel_valid. Trường tùy chọn thiếu/null hiển thị --; bỏ gói lỗi kiểu/range/schema. Khi có mode hoặc can_ok=true phải có flags; không hiển thị x/y nếu chưa positioned, GPS hiển thị -- nếu flags vắng hoặc bit raw_fix mâu thuẫn, NO FIX không khẳng định từng có fix. Mode WAIT_FIX/GPS_TRACK/OUTAGE/RECOVERY; branch noHall/Hall, nhận cả hall; uncertainty cm heuristic, firmware hiện gửi null. Không gửi vị trí GPS tuyệt đối/NMEA hoặc thông tin đăng nhập.

LIVE là nhận gói hợp lệ gần đây trên topic public, không chứng minh danh tính board hoặc số đo thực địa. OFFLINE khi chưa có gói, ngắt socket hoặc stale >5s; 8s chưa kết nối/CDN lỗi vẫn demo. ESP32 publisher TCP1883 không mã hóa/xác thực; WSS không bảo mật chặng ESP32→broker. Chỉ dùng tọa độ tương đối cho mô hình, không phát dữ liệu nhạy cảm.

Tạm dừng chỉ đóng băng view, kiểm tra stale vẫn chạy; đặt lại chỉ sửa trace. Dữ liệu canvas DPR-aware, trục bằng tỉ lệ. Bảng và nhật ký hỗ trợ đọc không cần canvas. DEMO 201 mẫu tổng hợp: 0–0,5 s WAIT_FIX rồi GPS_TRACK đến 2 s, 2–7s OUTAGE, 7s RECOVERY, đến 10s GPS_TRACK; tùy chọn 10/20s mất GPS; live hợp lệ ưu tiên xóa demo. Kịch bản web là hình minh họa bằng JavaScript (1 m/s sau mốc 0,5 s), không phải đầu ra core M2, không phải phép đo hoặc tốc độ danh định của M3. M3 NoHall mặc định có 20 cạnh/s × 25 mm/cạnh = 500 mm/s theo quy ước, không phải tốc độ xe đo được. Stale UI 5s khác timeout CAN 200ms.

## Đọc trạng thái đúng
Tài liệu thử kit ngày 27/12 là nội dung tĩnh. Không dùng dữ liệu lịch sử để bật LIVE.
NoHall: nhóm báo nạp hai board thành công, PCNT/TWAI OK, bộ đếm TX/RX tăng; MQTT connected, web nhận mẫu. Trong nhà chưa fix nên WAIT_FIX và x/y bỏ trống. TFT ILI9341 FSMC 16-bit đã hiện dải màu/chữ self-test sau sửa cách ghi; HUD cập nhật liên tục chưa thử. Không có ảnh hay log thô đi kèm lượt thử này.
Firmware TFT v2: host 237 C +12 Python, ARM 3/3 và 2 HUD mock PASS. ESP32 Wi-Fi 3/3 build, parser fixtures 8/8 PASS ở lượt kiểm chứng trước. Phần mềm / replay không chứng minh sai số hiện trường.
Bản web tách CAN phản hồi (can_ok) khỏi độ hợp lệ xung (wheel_valid); WAIT_FIX/không có fix khác mất tín hiệu UART. 4 ảnh mới nằm trong assets/. Không sửa HTML/Basic Auth của trang chủ. Khi cập nhật, chép trọn ce437 và xóa cache trang /ce437/, không cần đổi code/pin ESP32 hay STM32. Khôi phục bản cũ bằng bản sao thư mục ce437 cũ.

## Kiểm tra bản phát hành
Đối chiếu trang public cũ: JS và CSS trùng bản Atlas v2 đã lưu. Không sửa site thật. Chromium headless: 26 kiểm tra ở 375/768/1024/1440 px; kiểm DEMO, tạm dừng/tiếp tục, LIVE mock, gói sai/retained, WAIT_FIX, x/y null, stale >5 s, đổi nhánh, mở/phóng/đóng sơ đồ và bàn phím. Các thử nghiệm giao diện chạy offline với MQTT mock, không phát gói công khai, không phải lượt đo kit. Byte ảnh dùng chung với bộ sơ đồ v3; nếu DNS/CDN cache lâu, hãy purge đường dẫn /ce437/ và assets tương ứng sau tích hợp.


## Giao diện sáng/tối (v4)
Mặc định theo `prefers-color-scheme` của hệ điều hành. Nút **Chế độ tối** (Bật/Tắt, có ngữ nghĩa `aria-pressed`) trên đầu trang dùng chuột hoặc bàn phím. Chọn tay được lưu ở `localStorage` với khóa `ce437.theme` trên chính domain; nếu storage bị chặn, nút vẫn dùng được trong tab hiện tại. Xóa khóa này để trở lại mặc định hệ thống. Khi chưa có lựa chọn tay, đổi chế độ của hệ điều hành sẽ tự cập nhật. Script ngắn trước CSS xác định theme, tránh chớp giao diện trái màu khi mở/reload; nếu CSP chặn inline thì cần cho phép bằng nonce/hash, không nới CSP toàn trang. CSS vẫn theo hệ thống nếu JavaScript bị tắt.

Canvas đổi bảng màu từ CSS và vẽ lại khi đổi theme, không xóa dữ liệu MQTT/replay hay log. Bốn PNG sơ đồ gốc giữ nguyên byte cho giao diện sáng. Bản tối dùng bốn PNG _dark ánh xạ thang xám sang mực sáng trên nền lục-đen; dialog phóng to dùng đúng biến thể theme hiện tại và vẫn hỗ trợ Esc. Không thêm thư viện, credential, publisher, topic hoặc thay firmware. Chép cả thư mục ce437, bản v4 sử dụng `?v=atlas-v4` để tách cache CSS/JS.

Bản v4 đã từng chạy **107 kiểm tra Chromium PASS** với viewport 375/768/1024/1440 ở cả 2 chế độ; kiểm nhớ lựa chọn, bàn phím, thay theme theo OS, lưu trữ bị chặn, theme CSS khi tắt JS, canvas đổi màu không mất trace, MQTT mock LIVE/DEMO/OFFLINE, phóng/đóng sơ đồ desktop/mobile và byte PNG giữ nguyên. 14 điểm kiểm tra tương phản trên 3918 mẫu chữ hiển thị, nhỏ nhất 5,37:1; đồng thời kiểm tương phản nhãn canvas, đường vẽ và focus theo bảng màu. Đây là QA tự động trên mã tĩnh, không phải kiểm toán WCAG toàn diện; không deploy hoặc kết nối broker thật khi test.

## Điều chỉnh v5
- PLATE 00.A là mặt bàn vẽ nền tối khi chọn theme tối; theme sáng giữ nền giấy. Vùng sáng nhẹ bám con trỏ mouse/pen hoặc điểm cuối quỹ đạo thực/replay; chỉ là hiệu ứng hiển thị, không tạo mẫu telemetry hay điểm đo. Không khóa cuộn trên cảm ứng. Với reduced-motion, tắt hiệu ứng bám con trỏ; đường đi dữ liệu vẫn được vẽ.
- Chữ Be Vietnam Pro và JetBrains Mono dùng WOFF2 cục bộ có đầy đủ dấu tiếng Việt, không cần Google Fonts CDN. Bricolage Grotesque giữ nguyên họ font và cũng được lưu cục bộ. Nguồn: https://github.com/google/fonts/tree/main/ofl/ (bevietnampro, jetbrainsmono, bricolagegrotesque), kèm từng giấy phép OFL; không thay đổi nét/chữ của font.
- Mỗi sơ đồ có bản gốc và bản _dark cùng kích thước. Khi chuyển theme, đổi cả ảnh trong chapter lẫn dialog phóng to. Ban đầu <picture> chọn theo hệ điều hành; JS đồng bộ theo theme đang chọn.
- Không đổi nguồn, schema, đếm mẫu, replay, nội dung kỹ thuật hay wiring. Đã bỏ câu footer theo yêu cầu. Bản v5 dùng tham số cache `?v=atlas-v5`.

**QA v5:** 134 kiểm tra Chromium PASS ở 375/768/1024/1440 px cả sáng và tối, 14 điểm kiểm tra tương phản / 3.904 mẫu chữ, tỷ lệ thấp nhất 5,37:1. Font cmap đủ toàn bộ U+1EA0–1EF9 và các dấu tiếng Việt; Chromium CDP xác nhận 63 glyph mẫu trên mỗi họ font tùy chỉnh, không fallback, cả 2 theme. 4 PNG sáng đối chiếu SHA-256 giống ZIP v4, 4 PNG tối ánh xạ đúng grayscale và giữ kích thước 3508×1973. Kiểm thao tác đổi theme ngay trong dialog đang zoom, pointer glow cục bộ, giảm chuyển động, và DEMO/LIVE mock/OFFLINE. Không deploy và không publish broker.


## Điều chỉnh v5.1
INDEX tự cập nhật chương 00–06 theo vùng đang đọc, kể cả mục Nguồn / liên hệ ở cuối trang. Click hoặc Enter cập nhật `aria-current="location"` ngay; liên kết HTML/hash vẫn hoạt động, truy cập thẳng một chương và quay lại/tiến tới theo lịch sử vẫn đồng bộ. Cuộn tới đích êm khi hệ điều hành cho phép, không nhấp nháy qua chương trung gian; người dùng cuộn tay sẽ lấy lại quyền theo dõi vị trí. Tôn trọng reduced-motion. Theme, telemetry, diagram, font và nội dung kỹ thuật đều như v5. Dùng cache-buster `atlas-v5.1`.

**QA v5.1:** 235 kiểm tra scrollspy PASS (7 mục, 375/768/1024/1440 ở cả theme sáng/tối, click/keyboard, scroll hai chiều, cuối trang, hash/history/deep link, smooth scroll không nháy mục, đối chiếu file ảnh/font). Chạy lại 134 kiểm tra v5 PASS (MQTT mock, DEMO/OFFLINE/LIVE, font, contrast, zoom, glow, theme). Không sửa byte ảnh/font, không deploy/publish broker.

## Bản v5.1.1

- Parser yêu cầu đúng nguồn và envelope. Khi thiếu NavStatus, GPS hiển thị `--` thay vì kết luận mất fix; x/y chỉ hiển thị nếu có vị trí hợp lệ. Ví dụ JSON ở trên dùng flags=163 (có vị trí/hướng; raw_fix=false). Đây không phải cơ chế xác thực nguồn MQTT.
- Sơ đồ hoạt động NoHall/Hall, mỗi bản sáng và tối, dùng “bất định có thể tăng”; chỉ số heuristic không bắt buộc tăng ở mọi bước. Sơ đồ khối, CSS và font giữ nguyên.
- ZIP có một thư mục `ce437/`. Khi triển khai, tải JS và ảnh mới trước, sau cùng mới thay HTML. Sau tích hợp RC, commit `d2238a1` bổ sung query `atlas-v5.1.1` cho hai ảnh hoạt động NoHall ban đầu (sáng/tối) và tất cả ảnh sơ đồ được JS chọn khi đổi nhánh/theme hoặc zoom. CSS và ảnh khối ban đầu trong HTML giữ `atlas-v5.1`; ảnh khối không đổi nội dung. v5.1.1 đã triển khai; gói ZIP RC trước cache-bump vẫn là bản lịch sử. Khi cập nhật sau này, revalidate HTML và kiểm cả hai theme trong hộp phóng to.

**Kiểm tra RC (28/12/2026):** Trên Chromium offline, cả hai theme ở 375/768/1024/1440 px: 134 kiểm tra hồi quy giao diện và 235 kiểm tra INDEX/tài nguyên đạt. Kiểm thử ngữ nghĩa độc lập: 29 ca đạt, gồm envelope, trường vắng, cờ GPS/vị trí/hướng và ví dụ README. Cả 8 fixture JSON sinh từ serializer C++ của firmware RC hiển thị đúng các trường đã kiểm; replay JavaScript 5/10/20 s đạt (191 điểm x/y hợp lệ từ 201 mẫu/cảnh). Đây là test mock, **không phát gói lên broker, không xác nhận đường truyền thật và không phải sai số thực địa**.
