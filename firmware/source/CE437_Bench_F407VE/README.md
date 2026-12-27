# CE437 · Mốc 1: thu bench.csv trên STM32F407VETx

**Mục tiêu:** cứ 50 ms, kit gửi một dòng CSV qua UART ra laptop: thời gian MCU, xung bánh, gyro Z và vị trí GPS nếu còn mới. Bắt đầu bằng quay bánh bằng tay; **không cần động cơ, CAN, TFT, ESP hay bo STM32 thứ hai**. Đây là đường thu dữ liệu, chưa tính quỹ đạo, chưa hiệu chuẩn hướng và chưa có bộ lọc định vị.

## 1. Xác nhận trước khi cấp nguồn

Đọc mặt chip: **STM32F407VET6, LQFP100, flash 512 KiB**. Đây là bản tùy chọn retarget M1 từ F405RG sang F407VE, không phải bản M1 gốc. **Chưa xác nhận model/revision, header hay jumper của bo thật**. Đối chiếu sơ đồ chân của đúng bo (và bo con) với **tên chân MCU** dưới đây; đây không phải số chân của đầu nối. Ghi lại ảnh nhãn chip, vị trí jumper, kiểu encoder, điện áp ngõ ra và tên cổng COM. Nếu bo khác/không có chân rảnh, dừng đấu dây và sửa pin/AF trong `src/hw.c`, không thử mò theo số thứ tự header.

| Khối | Nối dây (chiều tín hiệu) | Cấu hình |
|---|---|---|
| GPS NEO-6M | TX của GPS → **PB11**; GND chung. Không cần nối RX GPS. | USART3_RX, AF7, **9600 8N1**; giả định module đang xuất RMC. |
| MPU6050 | SCL ↔ **PB6**, SDA ↔ **PB7**, GND chung | I²C1, AF4, 100 kHz; thử hai địa chỉ 7-bit 0x68/0x69, WHO_AM_I=0x68. |
| Hall hoặc encoder xung đơn (mặc định `hall`) | OUT → **PC6**, GND chung; PC7 để trống | TIM3_CH1, AF2, đếm cạnh lên qua TI1FP1; lùi cũng cộng, không suy ra chiều. |
| Encoder A/B (build `ab`) | A → **PC6**, B → **PC7**, GND chung | TIM3_CH1/2, AF2, quadrature x4. Đảo A/B sẽ đảo dấu. |
| Ghi CSV qua USB–TTL | **PA2 → RXD** của adapter, **GND ↔ GND**. Để TXD và VCC của adapter **không nối**. | USART2_TX AF7, **115200 8N1**, không flow control. Đây **không phải USB CDC**; cắm riêng dây USB nguồn không tạo cổng log. |
| Nạp qua ST-Link nếu có | SWDIO PA13, SWCLK PA14, GND, VTref theo sơ đồ probe; NRST nếu cần | BOOT0=0. Dùng nguồn kit theo hướng dẫn của kit, tránh cấp hai nguồn. |

* Tắt nguồn/rút USB khi thay dây. Mức **tín hiệu tối đa 3,3 V** cho cách đấu này; không dùng RS-232 ±V, không tin màu dây hay chữ “5V compatible” trên adapter. Mỗi module cần **nguồn VCC đúng bản breakout**, không tự suy từ điện áp logic. Kiểm tra chân RX adapter là TTL 3,3 V. Không cấp cả kit từ VCC phụ của PL2303/ST-Link nếu chưa xác minh dòng và sơ đồ.
* I²C phải có pull-up lên **3,3 V**, không kéo lên 5 V; cặp 4,7 kΩ là điểm khởi đầu cho dây ngắn nếu breakout chưa có. Với Hall open-collector, kéo OUT riêng lên 3,3 V (ví dụ 4,7 kΩ); kiểm tra module không có pull-up cứng lên 5 V. Nguồn Hall có thể phải là 5 V tùy mã. Encoder push-pull 5 V cần bộ chuyển mức. Ngõ A/B vi sai cần receiver phù hợp, không nối trực tiếp.
* Không để GPS và adapter TX cùng lái một chân. Kiểm tra jumper chuyển USART, route I²C có nối sẵn cảm biến cùng địa chỉ không, PC6/PC7 có dùng SDIO/LCD/ngoại vi khác không; tháo hoặc cách ly phần cứng xung đột khi tắt nguồn. Lưu ảnh cấu hình LAB1 trước khi thay. Giữ PA13/14 cho SWD. Gắn cứng IMU và đánh dấu chiều +Z trên xe khi thử xoay.
* Không dùng HSE/PLL: HSI nội 16 MHz, AHB/APB1/APB2 đều chia 1. Dấu thời gian dựa vào SysTick 1 ms của MCU; không phải thời gian UTC GPS hay timestamp máy tính, không phải chuẩn thời gian đã hiệu chuẩn.

## 2. Giải nén và build trên Windows

Giải nén vào `D:\UIT\CE437\DoAn` để có **`D:\UIT\CE437\DoAn\CE437_Bench_F407VE\.project`**. Không đặt trong LAB1. Có Makefile, linker, vector table/startup, driver thanh ghi, core thuần C và công cụ ghi log; **không cần HAL, STM32CubeF4 pack, sinh code, CubeMX hay .ioc**. Đây là project **external GNU Make / Eclipse CDT** dùng được trong CubeIDE, không phải project chỉnh pin bằng giao diện CubeMX. Bản ZIP chỉ chứa nguồn; tự build ELF cho đúng mode.

Trong PowerShell với toolchain, make, gcc host và Python 3.13 đã có trên PATH:

~~~powershell
Set-Location 'D:\UIT\CE437\DoAn\CE437_Bench_F407VE'
Get-Command arm-none-eabi-gcc, arm-none-eabi-objcopy, arm-none-eabi-size, make, gcc
py -3.13 --version
make "PY=py -3.13" host-test
if ($LASTEXITCODE) { throw "Host test failed" }
make "PY=py -3.13" all
if ($LASTEXITCODE) { throw "Hall build failed" }
# Chỉ dùng nếu bánh là encoder A/B:
make "PY=py -3.13" ENCODER=ab all
~~~

Nếu chỉ có `python` chứ không có `py`, thay `py -3.13` bằng `python` sau khi kiểm tra version. Output **`build/hall/ce437_bench_f407ve.elf`**, `.bin`, `.map` hoặc **`build/ab/...`**; hai mode tách thư mục. `clean` chỉ xóa thư mục build sinh ra, **không cất log/bản sao firmware ở đó**. Không gộp source LAB1.

Nếu shell chưa nhận công cụ: thêm vào PATH của **phiên chạy** thư mục `bin` chứa `arm-none-eabi-gcc.exe` và thư mục chứa `make.exe` trong `STM32CubeIDE_1.18.1\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.*\tools\bin` của bản cài thực tế. GCC host là gcc.exe cho Windows, không phải arm-none-eabi-gcc. Có thể đặt `$env:HOST_CC` bằng đường dẫn đầy đủ đến gcc.exe. Build trực tiếp không cần make nếu PATH của ARM đã đúng:

~~~powershell
py -3.13 tools/build.py host-test
py -3.13 tools/build.py firmware --encoder hall
# hoặc: py -3.13 tools/build.py firmware --encoder ab
~~~

**Trong CubeIDE 1.18.1:** mở với một workspace riêng (ví dụ `D:\UIT\CE437\workspace-bench`, không chọn chính thư mục project). File → Import → General → Existing Projects into Workspace → Select root directory = thư mục có `.project` → chọn **CE437_Bench_F407VE**, bỏ “Copy projects into workspace” nếu muốn build tại DoAn → Finish. Chọn project → Project → Build Project. Cấu hình `Debug` gọi `make all` (Hall mặc định); muốn mặc định A/B, đổi dòng `ENCODER ?= hall` trong Makefile thành `ab`. Console phải hiện đúng chuỗi `--encoder hall` hoặc `--encoder ab`. Nếu IDE báo thiếu make/Python/compiler, thêm PATH ở Project → Properties → C/C++ Build → Environment, hoặc mở IDE từ shell có PATH đúng. Trong Windows Makefile dùng lệnh `python`; có thể đặt biến môi trường `PY=py -3.13`. Nếu máy chỉ có `mingw32-make`, dùng đúng lệnh này hoặc đặt executable đó ở Builder Settings. Project không tự nạp vào bo khi Build. Nếu indexer gạch đỏ dù build thành công: xác nhận output ELF, Project → C/C++ Index → Rebuild; kiểm tra include/ và built-in headers của toolchain ở C/C++ General → Paths and Symbols / Preprocessor Include Paths. Không dùng New STM32 Project để tạo một project rỗng đè lên source này.

## 3. Nạp sau khi đã bảo toàn LAB1

**Việc nạp sẽ thay chương trình đang có** ở đầu flash, không phải chạy song song LAB1. Nếu kit mượn hoặc có bootloader của lớp, chỉ làm khi được phép và có bản firmware LAB1/ảnh sao lưu có thể khôi phục; nếu khởi động qua bootloader ở offset riêng, **không nạp build này** (link tại 0x08000000). Không xóa toàn chip, không đổi option bytes/RDP. Ngắt các ngoại vi lab có thể tranh chấp, bỏ SD đã chứa dữ liệu trước khi thử.

Với **ST-Link**, chỉ nối một target. Bước đầu chỉ đọc; xác nhận 512 KiB đúng mã, đúng probe/kit. Lưu vào file mới **ngoài build** (ví dụ dưới). Nếu read protection hoặc không đọc được, dừng; không hạ RDP. Đừng gửi bản sao firmware riêng tư lên chat.

~~~powershell
STM32_Programmer_CLI -c port=SWD freq=1000
# Chỉ với flash F407VE 512 KiB đã xác nhận; đổi tên riêng cho mỗi kit.
if (Test-Path before_bench_lab1.bin) { throw "Backup exists; choose another name" }
STM32_Programmer_CLI -c port=SWD freq=1000 -u 0x08000000 524288 before_bench_lab1.bin
if ($LASTEXITCODE -or (Get-Item before_bench_lab1.bin).Length -ne 524288) { throw "Backup failed; do not flash" }
Get-FileHash before_bench_lab1.bin -Algorithm SHA256
~~~

Sau khi kiểm tra đúng mode, cho phép ghi và có bản khôi phục:

~~~powershell
STM32_Programmer_CLI -c port=SWD freq=1000 -w build/hall/ce437_bench_f407ve.elf -v -rst
~~~

Với A/B thay `hall` → `ab`. Dừng nếu verify fail. Giữ BOOT0=0 khi chạy ứng dụng. Muốn trở về LAB1, dùng **đúng firmware gốc của kit** hoặc bản flash sao lưu đã kiểm tra (file BIN cần địa chỉ bắt đầu 0x08000000); việc phục hồi cùng cần được phép và phải Verify.

**Nếu chỉ có PL2303, không có ST-Link:** chỉ dùng nếu xác nhận jumper/chân ROM loader của bo F407. Tắt nguồn, tạm ngắt TX của GPS (tránh ROM phát hiện nhầm USART3), nối **adapter TX → PA10, adapter RX ← PA9**, GND chung, VCC không nối. Chọn BOOT0=1, BOOT1=0 để vào system memory, cấp nguồn/RESET. Trong CubeProgrammer chọn UART và COM đúng, 115200, even parity, 1 stop; Connect rồi sao lưu 512 KiB flash trước (nếu được phép, cùng nguyên tắc trên). Chọn ELF đúng mode, Download + Verify, ngắt kết nối. Tắt nguồn, **BOOT0=0**, chuyển **adapter RX sang PA2**, rút TX adapter, nối lại GPS vào PB11. Cấp nguồn và RESET. **USART1 nạp ROM ≠ USART2 log**, không chỉ đổi baud trên cùng dây. Nếu board không đưa UART boot ra hoặc không xác nhận boot straps, dùng SWD, không thử ngẫu nhiên.

## 4. Thu file đầu tiên, không cần động cơ

Chỉ lệnh **capture** cần PySerial; build, host-test và đọc CSV cũ không cần nó. Xem COMx trong Device Manager, đóng PuTTY/CubeIDE terminal/Programmer đang giữ cổng. Khi logger in “Port open”, ấn RESET với BOOT0=0 trong 30 s để lấy đúng header của firmware. Chương trình không ghi đè CSV có sẵn. Đầu tiên chạy 5 s với chỉ USB–TTL để xác nhận đường log:

~~~powershell
py -3.13 -m pip install pyserial==3.5
py -3.13 -m serial.tools.list_ports
py -3.13 tools/benchlog.py capture --port COM7 --seconds 5 --output uart_only.csv
~~~

Thay COM7 bằng cổng thực tế. Không có cảm biến, vẫn phải có timestamp/seq; `imu_ok=0`, tọa độ và gyro **trống**, `gps_valid=0`; `imu_err` có thể tăng vì probe lại. Kế tiếp thử từng phần: **(1)** lắp IMU đứng yên rồi xoay +90°/−90°, xác nhận `imu_ok=1`, gz đổi dấu tương ứng; **(2)** quay bánh đúng 10 vòng, xem chênh `enc_count`, kiểm tra đảo chiều chỉ ở bản A/B; **(3)** đưa ăng-ten GPS ra thoáng, chờ RMC A. Mất fix thật không nhất thiết tức thì; câu V làm invalid ngay, nếu ngừng có RMC thì hết hạn sau 2500 ms. Không tháo dây lúc đang cấp điện.

Đo chính thức: cho GPS đã có fix (RESET MCU không cần cắt nguồn GPS), giữ yên một đoạn rồi quay bánh/xe. Ghi một lần tối thiểu 60 giây **theo đồng hồ MCU**:

~~~powershell
py -3.13 tools/benchlog.py capture --port COM7 --seconds 60 --output bench.csv
py -3.13 tools/benchlog.py check bench.csv --min-seconds 60 --sensors
~~~

USB 115200 8N1 mang khoảng 11,5 kB/s trước overhead; 20 dòng/s có dư băng thông. Mục tiêu là khoảng **1201 dòng dữ liệu cho span 60 s** (gồm hai mốc đầu/cuối), seq tăng đúng 1, t_ms đơn điệu, không mất tick mẫu, cảm biến cho tín hiệu thật. Checker yêu cầu span đủ, không gap seq/reset, số cột và dữ liệu nhất quán. Với `--sensors` còn yêu cầu có mẫu gyro, fix mới và bánh có thay đổi, các bộ đếm lỗi không tăng trong cửa sổ quan sát. Đây là **kiểm tra bằng chứng tối thiểu**, không kết luận mọi mẫu đều tốt hay hệ thống đã chính xác. Nếu lỗi giữa lúc ghi, file dang dở không phải PASS; giữ để chẩn đoán, chạy lại bằng tên mới. Đừng lấy dữ liệu test làm kết quả thực nghiệm.

## 5. Đọc CSV và khoanh vùng lỗi

| Cột | Ý nghĩa |
|---|---|
| seq, t_ms | Thứ tự kỳ 50 ms và timestamp lúc lấy mẫu bánh, trước burst đọc IMU; không cam kết phép đo ba cảm biến đồng thời. Nếu bỏ kỳ, seq nhảy thay vì bịa mẫu. Số 32-bit, mỗi file trong một lần boot, ngắn hơn chu kỳ wrap (~49,7 ngày với ms). |
| enc_count | Tổng count có dấu từ lúc khởi động, không phải mét, không phải số vòng. Timer 16-bit được mở rộng theo delta; cần dưới 32768 count mỗi kỳ với A/B (Hall dưới 65536). Khi bão hòa int32, bắt đầu phiên mới. Đo thực tế count/vòng tại **bánh** và chu vi dưới tải. |
| imu_ok, gz_raw, gz_mdps | Gyro trục Z 16-bit có dấu; ±250°/s, 131 LSB/(°/s); mdps = milli-degree/s, chia 1000 để có °/s. Đây là tốc độ góc thô, **chưa trừ bias**, không phải yaw tuyệt đối. DLPF_CFG=6, SMPLRT_DIV=9; log đọc định kỳ 20 Hz, không đọc FIFO. |
| gps_valid, gps_age_ms | RMC GP/GN, XOR checksum, status A và tọa độ hợp lệ, tuổi ≤2500 ms. Tuổi tính từ lúc foreground nhận xong câu A gần nhất, không phải thời gian phát GPS. V làm invalid mà không refresh tuổi; câu hỏng không ghi đè fix; chưa bao giờ có fix thì age trống. |
| lat_e7, lon_e7, gps_used | Tọa độ có dấu theo độ ×10⁷, trống nếu invalid. `gps_used` luôn 0: bench chưa có thuật toán dùng GPS để cập nhật quỹ đạo. Đừng đánh đồng dữ liệu hợp lệ với đã được sử dụng. |
| gps_bad, gps_rx_err, imu_err | Bộ đếm tích lũy: khung NMEA/checksum/giá trị lỗi được parser phát hiện; lỗi UART/ring đầy; lần chưa khởi tạo được hoặc lần đọc IMU lỗi. |
| gps_bytes, gps_rmc | Số byte foreground đã đọc từ UART; số khung RMC GP/GN đúng checksum đã nhận diện (kể cả V). Bytes=0: kiểm tra TX/GND/PB11. Bytes tăng mà RMC đứng: sai baud, UBX-only, câu khác, checksum hỏng. RMC tăng nhưng valid=0: kiểm tra ăng-ten, tầm nhìn trời và trạng thái fix. |

* **Không thấy header:** đúng COM, RESET **sau** khi mở, BOOT0=0, GND, TX PA2 chứ không phải PA9/PB10, mức TTL và firmware đúng. Không lấy COM debug làm COM log nếu không có dây trên board.
* **imu_ok=0 liên tục:** xác nhận nguồn, pull-up, SDA/SCL, chân AD0, không ghép hai thiết bị cùng địa chỉ. Driver chờ cờ có timeout và thử lại; bus bị kéo thấp vĩnh viễn cần sửa phần cứng/power-cycle, không coi giá trị rỗng là 0°/s.
* **Số xung sai:** mode firmware, mức áp, khoảng hở nam châm, ngõ open collector, rung/bounce, PPR x4 và hộp số. Lọc đầu vào timer ngắn không thay thế chống dội cơ khí; chưa quy số tick thành mét khi chưa đẩy đoạn thẳng đo được 5–10 m.
* **Lúc nghiệm thu:** lưu CSV thô, ảnh pin/board, thông số encoder, chiều dương gyro, mode build và ELF/hash. Bước sau mới đo gyro bias 30–60 s, m/count và chạy dead reckoning; không dùng GPS NEO-6M như ground truth dưới mét.

## 6. Cấu trúc và mức kiểm chứng

- `src/bench.c`, `include/bench.h`: portable C11: parser RMC, validity/freshness, delta timer, quy đổi gyro, định dạng CSV; host không cần HAL.
- `src/hw.c`, `include/hw.h`: driver thanh ghi; ngắt USART3 có buffer nhận, I²C có timeout, TIM3 tự đếm. `src/main.c`: scheduler 20 Hz, trạng thái lỗi, không tạo số giả khi module rời.
- `src/startup.S`, `f407ve.ld`: vector reset/SysTick/USART3, init data/BSS; flash 512 KiB từ 0x08000000 đến 0x0807FFFF, SRAM thường 128 KiB, không dùng CCM 64 KiB.
- `.project`, `.cproject`, `Makefile`, `tools/build.py`: import/build/clean. `tests/`, `tools/benchlog.py`: host tests, ghi/check CSV. Không đòi TTY hoặc MCU cho host tests.
- Xem kết quả kiểm chứng bản retarget ở M3 docs/BUILD_VERIFICATION.md. Các kiểm thử Eclipse CDT và pseudo-TTY trước đây thuộc snapshot M1 gốc, không khẳng định đã lặp lại cho bản này. **Chưa thử chính CubeIDE 1.18.1 Windows, chưa nạp, chưa đo trên board thật**. Không có bench.csv thực đo trong gói. Biên dịch và link thành công không chứng minh pin, bus, gyro hay GPS trên bộ phần cứng của bạn hoạt động.

### Tài liệu để đối chiếu đúng kit

[ST DS8626, pinout và bảng Alternate function](https://www.st.com/resource/en/datasheet/stm32f407ve.pdf) · [ST RM0090, RCC, GPIO, TIM3, I²C, USART](https://www.st.com/resource/en/reference_manual/DM00031020.pdf) · [ST AN2606, STM32F40xxx system memory boot](https://www.st.com/resource/en/application_note/an2606-.pdf) · [ST UM2237, lệnh STM32CubeProgrammer](https://www.st.com/resource/en/user_manual/dm00403500-stm32cubeprogrammer-software-description-stmicroelectronics.pdf) · [TDK/InvenSense register map MPU6050](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map.pdf) · [u-blox NEO-6, mặc định giao tiếp](https://content.u-blox.com/sites/default/files/products/documents/NEO-6_DataSheet_%28GPS.G6-HW-09005%29.pdf).

