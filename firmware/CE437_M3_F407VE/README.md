# CE437 M3 · STM32CubeIDE · ECU định vị

**STM32F407VET6 / F4VE V2.0 J1 · NoHall · TFT ILI9341 HUD Premium.**
Đây là project C cho **riêng STM32**, dùng lại firmware bare-metal đã chạy trên kit của nhóm. Mở, sửa, build và debug bằng STM32CubeIDE; không cần Arduino, ESP-IDF hay Python. Không cần sửa hoặc nạp lại ESP32.

## Mở bằng STM32CubeIDE

1. Giải nén ZIP, giữ nguyên thư mục **CE437_M3_F407VE**, kể cả các file ẩn `.project` và `.cproject`. Dùng tên project mặc định. Chọn workspace khác với thư mục project.
2. **File → Import… → General → Existing Projects into Workspace**. Ở **Select root directory**, trỏ vào thư mục vừa giải nén. Tích **CE437_M3_F407VE** → **Finish**. Không chọn New STM32 Project, Open File hay Import STM32CubeMX Project.
3. Bấm phải project → **Build Configurations → Set Active → Debug**. Chọn **Project → Build Project** (biểu tượng búa). Mở thư mục **Debug**; bấm **Refresh/F5** nếu chưa thấy kết quả:
   - `Debug/CE437_M3_F407VE.elf`: dùng để debug với ký hiệu nguồn.
   - `Debug/CE437_M3_F407VE.bin`: ảnh flash tại **0x08000000**.
   - `Debug/CE437_M3_F407VE.map`: bản đồ phân bổ bộ nhớ.
4. Muốn đặt breakpoint: vào **Run → Debug Configurations… → STM32 C/C++ Application**, tạo cấu hình cho project này. Chọn **C/C++ Application = Debug/CE437_M3_F407VE.elf**, probe **ST-LINK (ST-LINK GDB server)**, giao tiếp **SWD**. Chỉ bấm **Debug** khi muốn nạp thật. Có thể mở `Core/Src/main.c`, đặt breakpoint ở `main` rồi chạy tiếp bằng Resume.

Dùng **Clean Project** của IDE hoặc `make clean` để dọn kết quả. **Không xóa cả thư mục Debug/Release**: Makefile nhỏ trong đó là lối vào của IDE. Nếu đã xóa, phục hồi Makefile tương ứng từ ZIP.

### Nếu Windows báo không tìm thấy make / arm-none-eabi-gcc

Project dùng GNU Make và GNU Tools for STM32 đã có trong bản cài IDE. Nếu chúng chưa có trên PATH của builder: **Project → Properties → C/C++ Build → Environment**, thêm hai thư mục `.../tools/bin` có `make.exe` và `arm-none-eabi-gcc.exe` vào đầu PATH, **giữ lại PATH cũ**. Tìm trong `STM32CubeIDE/plugins` của bản đang cài (tên plugin có `externaltools.make` / `gnu-tools-for-stm32`); không trỏ nhầm gcc x86 của Windows. Kiểm tra bằng Build Console hoặc `where.exe make`, `where.exe arm-none-eabi-gcc` trong terminal có cùng PATH. Toolchain chuẩn so khớp là **Arm GNU Toolchain 13.3.Rel1, GCC 13.3.1**.

## Cấu trúc và sự khác nhau với project do CubeMX sinh

| Vị trí | Nội dung |
| --- | --- |
| `Core/Src/main.c` | Khởi tạo ngoại vi, vòng định vị và lịch cập nhật HUD |
| `Core/Src/hw.c`, `bench.c`, `bxcan.c` | Phần cứng STM32, dữ liệu cảm biến và CAN |
| `Core/Src/dr2d.c`, `can_protocol.c`, `wheel_rx.c` | Ước lượng quỹ đạo, mã hóa khung và xử lý xung bánh |
| `Core/Src/tft_f4ve.c`, `tft_hud.c` | FSMC 16-bit đã sửa cửa sổ và giao diện HUD Premium |
| `Core/Inc/`, `Core/Startup/startup.S` | Header ứng dụng, vector ngắt và reset |
| `STM32F407VETX_FLASH.ld` | Flash 512 KiB, SRAM 128 KiB; không dùng CCM |
| `.project`, `.cproject`, `.settings/` | Project Eclipse CDT/STM32CubeIDE với MCU STM32F407VETx, Debug và Release |
| `Makefile` | Build được gọi bởi cả CubeIDE và dòng lệnh; cờ biên dịch và thứ tự link giống bản Premium |

**Không có file .ioc hay Drivers/HAL**: firmware tự cấu hình thanh ghi, không được CubeMX sinh ra. Đây là một project STM32CubeIDE dùng **Makefile do project quản lý**, không phải project HAL có thể bấm Generate Code. Để nguyên startup, linker và clock gốc; không chèn thêm startup/SystemInit từ project HAL. Nếu muốn đổi cờ biên dịch thực sự, sửa Makefile gốc, không chỉ đổi cờ của indexer trong Properties.

M1 là bài đọc cảm biến trên bàn, M2 là lõi DR2D được thử bằng dữ liệu phát lại, M3 ghép thành hai ECU giao tiếp CAN. Đây là **M3 đang dùng trên kit**, không phải ba chương trình phải nạp lần lượt. Nguồn xung PWM ở ESP32; chương trình STM32 nhận xung qua CAN, không phát PWM thay cho ESP32.

## Build bằng dòng lệnh (không cần IDE)

Từ thư mục chứa `.project`, với GNU make và arm-none-eabi-* trên PATH:

```text
arm-none-eabi-gcc --version
make -C Debug clean
make -C Debug -j4 all
arm-none-eabi-size Debug/CE437_M3_F407VE.elf
```

Lối vào thay thế: `make -j4` từ gốc tương đương Debug; `make -C Release -j4 all` dùng thư mục riêng. Hai cấu hình cố ý cùng dùng `-Os -g`, pin map và hành vi, nhờ đó debug không thay thời gian firmware đang chạy. Build mặc định: Cortex-M4/Thumb, soft float ABI, HSI16, CAN thật 250 kbit/s, không loopback, không ép gốc hoặc che GPS, TFT bật và **HUD live** (không phải tự kiểm màn hình).

**Nếu chỉ muốn mở source:** dừng ở bước build. **Nếu chủ động muốn nạp lại:** giữ bản sao flash trước đó, chọn đúng STM32F407VET6; cấp nguồn cho board như cũ, dùng ST-LINK/SWD có GND chung và VTref sense. Với STM32CubeProgrammer CLI:

```text
STM32_Programmer_CLI -c port=SWD freq=1000 -w Debug/CE437_M3_F407VE.bin 0x08000000 -v -rst
```

Không cần full erase. Khởi động bình thường sẽ qua splash tới HUD; khi GPS chưa có fix thì WAIT_FIX, không suy diễn tọa độ. Không thay cấu hình ở ESP32 hay nối lại dây.

## Kết quả kiểm tra của bản đóng gói

So với ZIP HUD Premium `CE437_M3_CAN_DR_NoHall_WiFi_TFT_PREMIUM_20261228.zip`: logic 21/21 tệp nguồn, header, startup và linker giữ nguyên (chỉ đường dẫn/tên linker đổi; comment đã dịch sang tiếng Việt và đồng bộ với repo). Build sạch Debug và Release với Arm GNU 13.3.Rel1: **text 24.808 / data 80 / bss 1.812 byte**; BIN **24.888 byte**, giống từng byte với BIN Premium trong gói gốc. Cả hai cấu hình tạo cùng ảnh flash. Không so hash ELF vì ELF còn chứa DWARF với đường dẫn build.

SHA-256 BIN chuẩn: `42aa82fb6df3d80711d1f47e9ee10f17ea9d5bae6366c3d211a386d7da4c70da`.

Kiểm trên Windows PowerShell: `Get-FileHash .\Debug\CE437_M3_F407VE.bin -Algorithm SHA256`. Bản dịch khác phiên bản hoặc biến thể thư viện có thể cho BIN khác; để đối chiếu tuyệt đối hãy dùng toolchain nêu trên.

Phạm vi QA: kiểm XML project, đường dẫn, build lại từ ZIP, clean/incremental, hash và kích thước trên Linux cloud. Không khẳng định đã mở GUI STM32CubeIDE 1.18.1 trên Windows, chạy phiên GDB hay nạp lại board trong lần đóng gói này. Kết quả chạy trên kit là của bản Premium mà nhóm đã xác nhận; không bổ sung số đo mới.
