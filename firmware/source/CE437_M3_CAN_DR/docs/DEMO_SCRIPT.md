# Demo trước giảng viên (để trống mọi số đo đến ngày chạy)

**Phạm vi bản NoHall:** chọn nhánh A PWM, không Hall/nam châm/rig, không OLED. Bỏ qua các bước riêng cho Hall, rig hoặc OLED. TFT shield ILI9341 đã có driver M3 mặc định cho bộ đã xác nhận SmartT; kiểm màu/chữ/HUD và timing thật theo [TFT_F4VE](TFT_F4VE.md), TFT self-test và bring-up PCNT/CAN/Wi-Fi/web LIVE đã được người dùng xác nhận; HUD live, timeout/timing và số liệu định lượng vẫn chờ kiểm. Dữ liệu PWM là giả lập, không phải độ chính xác quãng đường vật lý.

1. Chỉ hai board và hai transceiver: nêu đâu là ECU tốc độ/ECU định vị. Đây là frame mô hình chứ không phải đọc ECU động cơ thương mại. Chỉ đóng nguồn sau khi kiểm pin/termination/jumper. Mở hai COM hoặc PA2 để capture chính.
2. **B/Hall:** reset bo lúc bắt đầu phiên; đưa/rút cùng cực nam châm, so số lần với Δcount. Với **A/PWM** thay wiring khi tắt nguồn, flash đúng biến thể: cho xem INPUT=PWM, 1 cạnh xuống/chu kỳ. Bên nào cũng truyền frame thật khi bus thật; nhánh A không có phát hiện nam châm thật.
3. Chỉ counters wheel 0x100 và hai ID nav nhận thật; giải thích 50 ms là chu kỳ chứ không phải RTT. Khi chưa fix, default WAIT_FIX, không tuyên bố x=y=0 là tọa độ có thật.
4. Nếu có fix: giữ đúng hướng ban đầu, chạy firmware mask 5/10/20 s (mỗi build một thời lượng), xem GPS_USED=0 lúc mask rồi #REC trước khi neo lại. Nếu không có fix: lưu NO_FIX; dùng local-origin đã build riêng cho đường rig và **host replay synthetic** riêng cho chuyển trạng thái GPS. Không tráo hai nguồn.
5. Pause phát wheel bằng lệnh USB ESP; F407 hiển thị stale. Resume hoặc reset ESP, xác nhận không bước nhảy do bộ đếm reset. Chụp log hai phía. Không rút dây bus lúc đang cấp nguồn.
6. Chỉ phép đo rig đã hiệu chuẩn, kết quả sai số trên 5 lượt giữ lại. Vẽ đường từ CSV và cho xem so sánh synthetic 6 case DR2D/hold-last. Phân biệt số liệu đã đo với mục tiêu; nếu test lỗi, nêu FAIL và nguyên nhân chưa kết luận.

**Trả lời ngắn:** PCNT đếm xung Hall, TWAI/bxCAN là controller, SN65HVD230 là transceiver, còn giải mã CAN xe thương mại cần định nghĩa tín hiệu của đúng ECU. Không có GPS/heading ban đầu thì không suy ra tọa độ địa lý từ IMU. Đã bổ sung TFT và Wi-Fi cho NoHall; CSV STM32 vẫn là gốc để kiểm chứng thời gian, lỗi CAN và DR2D.

Kiểm TFT: chụp LCD SELF-TEST và HUD thật, so mode/GPS/CAN/count với CSV. Nếu chưa chạy, báo giới hạn và dùng fallback --no-tft, tiếp tục CSV.
