# CE437 M3 · Project STM32CubeIDE / CubeMX

**STM32F407VET6, LQFP100, HUD Premium, nhánh NoHall.**

Đây là phiên bản dùng cấu trúc STM32CubeIDE/CubeMX quen thuộc: có file `.ioc`, `.project`, `.cproject`, `Core/Inc`, `Core/Src/main.c`, khối `USER CODE BEGIN/END`, `Core/Startup`, `Drivers/CMSIS`, `Drivers/STM32F4xx_HAL_Driver`.

**Nguồn gốc:** lấy đúng project do CubeMX 6.14.1 (STM32Cube FW_F4 V1.28.3) sinh trước đây trong repo SmartT của nhóm, commit `0f67165573c7764f9dfdd6850b99d65643886465`, thư mục `SmartT_V2_2_GrandFinal/SmartT_V2_2_GrandFinal`; giữ skeleton thật và thư viện ST, bỏ chức năng SmartT cũ, chỉnh bằng tay các cấu hình CE437. Khi làm bản này, máy đám mây không tải được installer ST; chưa chạy lại CubeMX hoặc mở/kiểm chứng .ioc bằng GUI. Đây **không phải** một lần sinh code mới bằng CubeMX.

## 1. Mở và build

1. Giải nén ZIP, giữ thư mục `CE437_M3_CubeMX_F407VE` và các file ẩn.
2. Mở STM32CubeIDE → **File → Import… → General → Existing Projects into Workspace**.
3. Chọn thư mục `CE437_M3_CubeMX_F407VE` tại **Select root directory**, tích project → **Finish**.
4. Chọn cấu hình **Debug** → **Project → Build Project** (búa). Nếu cần bấm F5 để refresh.
5. Kết quả `Debug/CE437_M3_CubeMX_F407VE.elf` (debug) và `Debug/CE437_M3_CubeMX_F407VE.bin` (ảnh nạp).

Để xem cấu hình pin, mở `CE437_M3_CubeMX_F407VE.ioc` trong IDE/CubeMX; cấu hình cơ sở dùng CubeMX 6.14.1, tương ứng project SmartT. Nếu IDE đề nghị migrate hoặc Generate Code: **chưa Generate Code trực tiếp trên project đang dùng**. Cấu hình đã sửa bằng tay và chưa được GUI chính hãng xác nhận. Cần sao chép project sang thư mục khác trước khi thử sinh lại; so pin map/clock rồi phục hồi Makefile, startup/linker riêng và kiểm tra BIN. Không xóa hoặc sửa project đã chạy thật chỉ để thử.

## 2. Mã chạy thật nằm ở đâu?

- `Core/Src/main.c`: giữ skeleton thật của file do CubeMX tạo. Code M3 nằm trong `USER CODE BEGIN Includes`, `USER CODE BEGIN 0` và **`USER CODE BEGIN 1`**. Lúc reset, firmware đi vào chương trình M3 trong khối 1; vòng lặp này không kết thúc, do đó không chạy `HAL_Init()` hay `MX_..._Init()` phía dưới.
- `hw.c`, `bxcan.c`, `bench.c`: khởi tạo thanh ghi, SysTick, UART3, CAN và cảm biến; `dr2d.c`, `wheel_rx.c`, `can_protocol.c`: phần định vị; `tft_f4ve.c`, `tft_hud.c`: driver/hiển thị Premium.
- `Core/Startup/startup.S` và `STM32F407VETX_FLASH.ld`: giữ startup/linker chính xác của bản đã chạy trên kit. Bản startup/linker ST được sinh ban đầu lưu riêng dưới `Reference/*.txt`, không được build.
- `Drivers` và các file HAL/MSP/IT trong `Core`: skeleton/thư viện thật phục vụ xem code, học cách cấu hình và chuyển sang HAL sau này. **Không phải HAL port hoàn chỉnh**. Makefile không link các hàm HAL và file IRQ/startup của HAL vào bản đang chạy, để tránh tranh chấp tài nguyên/ngắt hoặc thay đổi timing. Đây là chủ ý giữ nguyên kết quả của firmware đã kiểm chứng.
- `.project`, `.cproject`: metadata STM32CubeIDE từ project gốc SmartT được chỉnh tên, MCU, include path/các define và chạy Makefile riêng. IDE dùng **external GNU Make builder**, không tự sinh Makefile. Thay build flags phải sửa Makefile gốc; không chỉ thay tùy chọn scanner/indexer. Debug/Release dùng cùng tối ưu `-Os -g` để giữ ảnh flash giống nhau.

## 3. Pin map thực tế của M3

| Ngoại vi | Chân/thiết lập |
|---|---|
| MCU | STM32F407VET6, HSI16, AHB/APB1/APB2 = /1, không PLL/HSE |
| USART3 GPS | PB11 RX, 9600 8N1; IRQ nhận trong hw.c |
| USART2 log | PA2 TX, 115200 8N1 |
| I2C1 MPU6050 | PB6 SCL, PB7 SDA, 100 kHz |
| bxCAN1 | PB8 RX, PB9 TX, classic 11-bit, 250 kbit/s; prescaler 4, BS1=13, BS2=2, SJW=1 |
| TFT FSMC 16-bit | D0–3 PD14/15/0/1; D4–12 PE7–15; D13–15 PD8/9/10; PD4 RD, PD5 WR, PD7 CS, PD13 RS/A18 |
| Debug | PA13 SWDIO, PA14 SWCLK |

PWM NoHall và Wi-Fi/MQTT chạy trên ESP32 như cũ, không nạp lại hoặc thay dây. TFT live mặc định, không loopback, không local origin, không GPS mask (không giả định GPS fix).

## 4. Build kiểm tra bằng terminal

GNU Make và arm-none-eabi-* có trên PATH. Dùng ARM GNU 13.3.Rel1/GCC 13.3.1 để so chính xác với Premium. Nếu IDE báo chưa tìm thấy make/gcc: **Project → Properties → C/C++ Build → Environment**, thêm thư mục `tools/bin` chứa `make.exe` và `arm-none-eabi-gcc.exe` từ `STM32CubeIDE/plugins` (giữ PATH cũ).

```text
make -C Debug clean
make -C Debug -j4 all
arm-none-eabi-size Debug/CE437_M3_CubeMX_F407VE.elf
```

Không xóa cả thư mục Debug/Release vì trong mỗi thư mục có Makefile đầu vào. Muốn nạp thật sau khi có kit, backup flash, giữ cách cấp nguồn/đấu SWD cũ; chọn Run → Debug Configurations → STM32 C/C++ Application, elf ở trên, ST-LINK/SWD. Hoặc STM32CubeProgrammer CLI:

```text
STM32_Programmer_CLI -c port=SWD freq=1000 -w Debug/CE437_M3_CubeMX_F407VE.bin 0x08000000 -v -rst
```

Không full erase. Chỉ để xem code không cần nạp lại kit.

## 5. Bằng chứng kiểm tra của bản đóng gói

ARM GNU 13.3.Rel1 (13.3.1): Debug và Release **text/data/bss = 24808/80/1812 B**. Ảnh BIN 24.888 B cùng từng byte với HUD Premium mà nhóm xác nhận hiển thị đúng trên kit:

SHA-256: `42aa82fb6df3d80711d1f47e9ee10f17ea9d5bae6366c3d211a386d7da4c70da`.

Chỉ đổi bố cục project/tạo skeleton và metadata. Không đổi thuật toán, dữ liệu, chân, xử lý CAN hoặc driver TFT. Không tạo số liệu mới. Không khẳng định đã chạy lại GUI CubeIDE hoặc nạp kit ở bản đóng gói này; không khẳng định firmware chạy HAL. Các giấy phép ST/CMSIS được giữ nguyên trong Drivers.
