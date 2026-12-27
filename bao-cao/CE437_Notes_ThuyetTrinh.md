# Lời thuyết trình đồ án CE437 (NoHall)

## Slide 01: Giới thiệu đồ án

Dạ, em xin chào quý thầy cô trong hội đồng. Nhóm em gồm Lê Nguyễn Thành Danh (23520241), Nguyễn Tiến Đạt (23520263) và Trần Minh Nhật (23521100). Hôm nay nhóm em trình bày cách dùng hai ECU trao đổi qua CAN để ước lượng vị trí khi GPS bị gián đoạn, với phạm vi thử nghiệm trên bàn.

## Slide 02: Bối cảnh

Khi còn tín hiệu định vị hợp lệ, GPS cho hệ thống một mốc vị trí; nhưng khi mất fix, nếu cứ giữ nguyên mốc cuối thì vị trí ước lượng sẽ đứng yên. Nhóm em muốn dùng số xung để tính phần quãng đường tăng thêm và dùng gyro để biết hướng thay đổi ra sao. Với điều kiện hiện tại, xung PWM chỉ đại diện cho chuyển động giả lập, còn sai lệch góc có thể tích lũy theo thời gian. Hình trên là minh họa nguyên lý, chưa phải tín hiệu đo trên xe.

## Slide 03: Câu hỏi và cách đánh giá

Vậy DR2D có thực sự tốt hơn cách giữ GPS cuối hay không? Nhóm em so sánh hai phương án trên cùng dữ liệu tổng hợp, có tọa độ tham chiếu biết trước, rồi che GPS lần lượt 5, 10 và 20 giây. Sau mỗi khoảng che, nhóm em tính sai số của vị trí ước lượng ngay trước khi GPS hiệu chỉnh lại. Cách này giúp đánh giá thuật toán mà không nhầm sai số trong mô phỏng với sai số của một xe chạy thật.

## Slide 04: Kiến trúc hai ECU

Ở sơ đồ này, ESP32 đóng vai ECU tốc độ, tạo PWM 20 Hz ở GPIO27 rồi đưa sang GPIO32 để PCNT đếm cạnh xuống. Cứ 50 ms theo thiết kế, ESP32 gửi khung 0x100 qua CAN 250 kbit/s cho STM32F407VET6. STM32 kết hợp thông tin xung với GPS NEO-6M và gyro MPU6050 để tính vị trí, trả kết quả qua hai khung 0x200 và 0x201. Màn TFT nằm trên STM32, còn ESP32 chuyển trạng thái lên web qua Wi-Fi và MQTT khoảng hai lần mỗi giây.

## Slide 05: Thuật toán DR2D

Nhóm em lấy chênh lệch số xung nhân với hệ số k để có quãng đường quy ước, rồi dùng góc quay tính từ gyro để cập nhật x và y. Hệ số 25 mm mỗi xung được dùng trong từng bước DR, kể cả giữa các lần nhận fix GPS. Ban đầu hệ thống chờ fix hợp lệ để neo gốc; nếu GPS gián đoạn sau đó, DR tiếp tục ước lượng khi đầu vào đủ tin cậy. Lúc GPS trở lại, nhóm em giữ pre_x và pre_y trước khi hiệu chỉnh bằng fix mới để đối chiếu.

## Slide 06: Kiểm thử trên máy tính

Trước khi ráp kit, nhóm em kiểm tra lần lượt từng phần của chương trình trên máy tính. Tổng cộng có 237 kiểm tra C đạt, gồm 30 kiểm tra bench M1, 148 kiểm tra thuật toán DR2D M2 và 59 kiểm tra logic CAN M3; 12 bài Python cũng đều đạt. Kết quả này cho thấy phần xử lý qua được các trường hợp kiểm thử đã xây dựng. Còn tốc độ xử lý thật và khả năng mất khung CAN phải kiểm tra riêng trên phần cứng.

## Slide 07: Kết quả biên dịch

Tiếp theo là kết quả biên dịch của hai ECU. STM32 build thành công cả bản TFT có HUD, bản giữ self-test và bản tắt TFT; ESP32 cũng build được ba cấu hình với Arduino core 3.3.11. Nhóm em chọn NoHall có Wi-Fi cho buổi thử trên bàn và dùng bản self-test riêng để kiểm tra màn hình. Việc build thành công cho biết mã nguồn đã biên dịch và liên kết được, còn ngoại vi hoạt động ra sao thì cần nhìn vào kết quả trên kit.

## Slide 08: Kết quả trên kit

Nhóm em nạp STM32 qua ST-Link, ESP32 qua COM5 và cả hai đều xác minh nạp thành công. Serial báo PCNT và TWAI OK, INPUT là PWM; tx_ok và rx_nav tăng cho thấy CAN có trao đổi hai chiều. ESP32 kết nối hotspot 2,4 GHz, MQTT báo connected và trang web hiện LIVE. Trong nhà GPS chưa fix nên hệ thống vẫn ở WAIT_FIX, x và y để trống. Đây là kết quả nhóm trực tiếp quan sát, chưa có ảnh hoặc log thô đính kèm để đo tỷ lệ mất khung hay độ trễ.

## Slide 09: Replay M2 và RECOVERY

Trước khi ghép hai ECU, nhóm em đã thử riêng lõi M2 trên một tệp dữ liệu tổng hợp gồm 201 mẫu, trong đó che GPS trong 5 giây. Ở mốc 7.000 ms, tọa độ x trước hiệu chỉnh khoảng 7,0008 m, sau khi nhận fix mới là 7,4945 m. Innovation khoảng 0,4938 m là độ lệch hai chiều giữa ước lượng trước hiệu chỉnh và fix vừa chấp nhận. Con số này giúp kiểm tra cách RECOVERY ghi lại thông tin, chứ chưa phải sai số so với vị trí thật.

## Slide 10: So sánh với giữ fix GPS cuối

Ở bảng này, nhóm em so sai số cuối khoảng mất GPS của hai cách trên tuyến thẳng và tuyến chữ L, tại các mốc 5, 10 và 20 giây. Ví dụ khi che 20 giây, tuyến thẳng dùng DR2D sai 0,2328 m, trong khi giữ fix cuối sai 10 m; ở tuyến chữ L, hai giá trị tương ứng là 0,1408 m và 6,7175 m. Cả sáu ca đều cho thấy DR2D có lợi hơn đối chứng, dù sai số tăng theo thời gian. Kết quả này chỉ áp dụng cho dữ liệu tổng hợp đã thử.

## Slide 11: Giới hạn nghiên cứu

Điểm cần lưu ý là bộ thử này chưa có xe, bánh hay cơ cấu đo quãng đường, nên 25 mm mỗi xung mới là giả thiết của demo. CAN là chuẩn giao tiếp có sẵn. Nhóm em tự quy định mã và nội dung bản tin, chưa đọc dữ liệu ECU ô tô. Trong lần thử trên kit, GPS trong nhà chưa có fix, gyro chưa đo sai số góc và màn TFT mới được xác nhận ở chế độ self-test. Nếu đề bài yêu cầu bắt buộc Hall và nam châm, nhóm em cần thầy chấp thuận phương án PWM thay thế.

## Slide 12: Kết luận phần chính

Tóm lại, nhóm em đã kết nối hai ECU qua CAN, đưa dữ liệu lên web và kiểm tra được chế độ tự kiểm tra TFT. Replay trên máy tính cũng cho thấy DR2D giảm sai số so với giữ nguyên fix cuối trong các ca đã thử. Ở thời điểm chốt kết quả này, nhóm em còn cần đo GPS ngoài trời, kiểm tra HUD live và đối chiếu vị trí ước lượng với các mốc tọa độ đã biết.

## Slide 13 · Phụ lục A: Đấu nối và nguồn

Phần này là bảng nối dây để đối chiếu khi lắp kit. STM32 dùng PB9 và PB8 cho CAN, PB11 nhận GPS, PB6 và PB7 nối MPU6050; ESP32 dùng GPIO25 và GPIO26 cho CAN, GPIO27 nối jumper vào GPIO32 để đếm xung. Hai mô-đun SN65HVD230 đã có điện trở 120 Ω mỗi đầu, nên không thêm trở ngoài. Trước khi cấp nguồn cần đo điện trở CANH–CANL khoảng 60 Ω khi tắt điện, cấp nguồn riêng từng bo, nối GND chung nhưng không nối hai đường 3V3.

## Slide 14 · Phụ lục B: Giao thức CAN

Nhóm em dùng CAN Classic, ID 11 bit và mỗi khung có 8 byte; cụ thể 0x100 gửi count và tốc độ, 0x200 trả x và y, còn 0x201 mang yaw cùng trạng thái. Nếu dữ liệu bánh hết hạn từ 200 ms thì dừng dùng xung cũ, khi nhận lại sau timeout hoặc có báo reset thì lấy count làm mốc mới. Khi bộ đếm chỉ quay vòng hợp lệ, vẫn tính chênh lệch theo modulo. Vì 0x200 không có seq, khi cần đối chiếu cùng một mẫu nhóm em dùng log UART STM32.

## Slide 15 · Phụ lục C: Nguồn xung PWM

Ở nhánh NoHall, GPIO27 phát PWM 20 Hz với duty 50%, đưa qua jumper vào GPIO32 để PCNT đếm mỗi cạnh xuống. Nếu lấy quy ước một xung bằng 25 mm, tốc độ danh định tính ra là 500 mm/s, tức 0,5 m/s. Dạng sóng ở đây là minh họa, số cạnh trong 30 giây và dạng sóng thật vẫn cần đo độc lập. Phương án này kiểm tra được cả đường đếm xung và CAN, nhưng không đo được từ trường hay vận tốc xe.

## Slide 16 · Phụ lục D: Màn hình TFT

Màn TFT ILI9341 cắm trên STM32 sử dụng FSMC 16 bit, với các chân điều khiển và dữ liệu như bảng bên trái. Lúc đầu màn hình chỉ sáng đèn nền; sau khi nhóm em sửa cách ghi tham số qua bus FSMC, bản self-test đã hiện dải màu và dòng CE437 M3 / LCD SELF-TEST. Kết quả này được quan sát trên đúng bộ kit. Ở thời điểm chốt slide này, HUD live chưa được thử nên nhóm em chỉ xác nhận phần tự kiểm tra.

## Slide 17 · Phụ lục E: Kế hoạch kiểm thử tiếp theo

Đây là các tiêu chí đề xuất cho lần đo tiếp theo, chưa phải số liệu đạt trên kit. Nhóm em sẽ đếm PWM trong 30 giây, mục tiêu khoảng 600 cạnh khi bật và không có cạnh mới sau khi tắt ổn định; với IMU, xoay theo mốc ±90 độ, mục tiêu sai số không quá 5 độ. Về CAN sẽ kiểm 500 khung mỗi ID, thử pause hoặc reset để kiểm timeout 200 ms và không nhảy vị trí khi nối lại. Ngoài ra cần lấy fix GPS ở nơi thoáng ít nhất 60 giây và lưu log để đối chiếu.

## Slide 18 · Phụ lục F: Bảo vệ và liên hệ

Nếu thầy hỏi nhóm đã đọc CAN động cơ chưa, câu trả lời của nhóm em là chưa: hai driver TWAI và bxCAN mới trao đổi khung tự thiết kế giữa hai ECU. Nguồn xung cũng đang là PWM qua jumper chứ không phải Hall và nam châm. Khi GPS trong nhà chưa có fix, phần mềm hiển thị WAIT_FIX và để trống tọa độ. Trang web bên dưới dùng để theo dõi trạng thái, còn việc dùng PWM thay Hall cần được thầy đồng ý nếu đó là yêu cầu bắt buộc.

## Slide 19 · Phụ lục G: Kiến trúc NoHall

Đây là sơ đồ đấu nối tổng thể của nhánh NoHall đã chọn. Theo chiều từ phải sang trái, ESP32 gửi số xung cho STM32 qua hai mô-đun CAN; STM32 kết hợp GPS và IMU rồi trả trạng thái. TFT nằm phía STM32, còn dữ liệu web đi qua Wi-Fi của ESP32.

## Slide 20 · Phụ lục G: Luồng hoạt động NoHall

Ở sơ đồ vận hành, hai ECU có chu kỳ danh định 50 ms; ESP32 đếm xung còn STM32 kiểm tra độ mới dữ liệu để chuyển trạng thái DR2D. Kết quả quay về ESP32 để đưa lên web khoảng hai lần mỗi giây. Nếu chưa có fix hợp lệ thì chưa công bố x và y.

## Slide 21 · Phụ lục G: Kiến trúc Hall

Nhánh Hall là phương án thay thế khi có cảm biến và nam châm. Nhóm sẽ bỏ jumper PWM rồi nối OUT Hall vào GPIO32, kéo lên 3,3 V qua điện trở 4,7 kΩ; CAN, GPS và IMU giữ nguyên. Nhánh này chưa có kết quả thử trên kit.

## Slide 22 · Phụ lục G: Luồng hoạt động Hall

Khi dùng Hall, PCNT sẽ nhận cạnh từ cảm biến thay cho PWM; các chế độ WAIT_FIX, GPS_TRACK, OUTAGE và RECOVERY vẫn hoạt động theo thiết kế cũ. Muốn quy số xung thành quãng đường thực thì phải hiệu chuẩn lại hệ số k. Đây là hướng mở rộng, chưa phải kết quả đã đo.
