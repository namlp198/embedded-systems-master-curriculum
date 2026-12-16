# Lab Module 00 – Toolchain, Debug, Test & Workflow

Lý thuyết: [Module 00](../../01-Engineering-Fundamentals/00-Toolchain-Debug-Test-Workflow.md). Nộp báo cáo theo [LAB-REPORT-TEMPLATE](../../templates/LAB-REPORT-TEMPLATE.md).

| Thư mục | Dùng cho | Cần board |
|---|---|---|
| `lab-00-1/` | Quan sát các bước biên dịch | Không |
| `blink/` | Build, nạp, debug (00.2, 00.3, Challenge 1, 3, 4) | Build: không · Nạp/debug: NUCLEO-F446RE |
| `tools/test_size_report.py` | Đặc tả cho Challenge 2 | Không |
| `reference/` | Lời giải và số đo tham khảo, **chỉ mở sau khi đã tự làm** | Không |

Hãy copy thư mục cần dùng sang repo portfolio của bạn rồi làm ở đó. `blink/` chỉ cần thêm file `starter/cmake/arm-none-eabi.cmake`.

## Chuẩn bị (Windows)

Từ thư mục gốc của repo, trong PowerShell:

```powershell
. .\tools\env.ps1
```

Script tìm công cụ trong STM32CubeIDE (`C:\ST`), Visual Studio và MSYS2, thêm vào PATH của **phiên hiện tại** và in ra công cụ nào còn `THIEU`. Trên Linux, cài `gcc-arm-none-eabi cmake ninja-build openocd gdb-multiarch` bằng trình quản lý gói.

## Lab 00.1 – Từ `.c` đến file chạy (30 phút)

```bash
cd labs/module-00/lab-00-1
gcc -save-temps -Wall -Wextra sum.c -o sum
```

1. So sánh `sum.i` với `sum.c`: chuyện gì xảy ra với `#include`, `N`, `SQUARE` và chú thích?
2. Trong `sum.s`, tìm nhãn `sum_squares` và lệnh gọi `printf`.
3. Chạy `nm sum.o`. Vì sao `printf` có chữ `U`, còn `sum_squares` là `t` thường chứ không phải `T`?
4. Thêm `-O2` rồi xem lại `sum.s`: `sum_squares` còn là một hàm riêng không?

**Đạt khi:** nêu được 3 khác biệt giữa `.i` và `.c`, và trả lời được câu 3.

## Lab 00.2 – Build và nạp blink (1–2 giờ)

```bash
cd labs/module-00/blink
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=../../../starter/cmake/arm-none-eabi.cmake
cmake --build build
cmake --build build --target flash
```

Lần đầu cần mạng: CMake tải CMSIS header và startup của ST (không có HAL), đúng phiên bản ghi trong `CMakeLists.txt`.

Trước khi nạp, kiểm tra file ELF ngay trên PC:

```bash
arm-none-eabi-objdump -s -j .isr_vector --stop-address=0x08000010 build/blink.elf
arm-none-eabi-nm build/blink.elf | grep -E "Reset_Handler|_estack"
```

1. Từ đầu tiên của vector table là gì? (Nhớ: little-endian.)
2. Từ thứ hai lệch 1 so với địa chỉ `Reset_Handler`. Vì sao?
3. Từ output của `size`, tính lượng Flash và RAM tĩnh đã dùng.

**Đạt khi:** một lệnh build không có cảnh báo, một lệnh nạp, LD2 đổi trạng thái mỗi 500 ms.

> OpenOCD kèm STM32CubeIDE cần `interface/stlink-dap.cfg`; dùng `interface/stlink.cfg` sẽ báo "Infinite eval recursion". OpenOCD bản gốc dùng `interface/stlink.cfg`. Target `flash` tự chọn giúp bạn.

## Lab 00.3 – Debug bằng GDB (1–2 giờ)

Cửa sổ 1 (OpenOCD của CubeIDE; với bản gốc thay bằng `interface/stlink.cfg`):

```bash
openocd -f interface/stlink-dap.cfg -f target/stm32f4x.cfg
```

Cửa sổ 2, trong `labs/module-00/blink`:

```bash
arm-none-eabi-gdb -x debug.gdb build/blink.elf
```

`debug.gdb` dừng ở `main` rồi in `pc`, `sp`, `lr`, VTOR và một biến toàn cục. Làm tiếp:

1. `next` qua dòng ghi `BSRR`, đọc ODR của GPIOA: `x/1wx 0x40020014`. Bit nào đổi?
2. `watch g_blink_count`, rồi `continue`. GDB dừng ở đâu?
3. `set var g_half_period_ms = 100`, xóa watchpoint (`delete`), `continue`. LED thay đổi thế nào dù không nạp lại?
4. `lr` tại `main` trỏ vào hàm nào? Kiểm tra bằng `info symbol $lr`.

**Đạt khi:** có ảnh chụp phiên GDB và giải thích được từng giá trị.

## Lab 00.4 – Unit test trên PC (1–2 giờ)

Bắt đầu từ [`starter/host-test`](../../starter/README.md), vốn có 2 test. Viết **thêm ít nhất 5 test** cho `bits_*`. Gợi ý cho trường hợp biên:

- bit 31 và bit 0;
- giá trị rộng hơn field: có tràn sang bit bên cạnh không?
- field rộng 32 bit;
- gọi `toggle` hai lần.

Sau đó kiểm tra chính các test của bạn: tạm sửa hỏng `bits.c` (ví dụ bỏ `& m` trong `bits_set_field`, hoặc đổi `>= 32u` thành `> 32u`). Test nào phát hiện được? Nếu không test nào fail, bộ test còn lỗ hổng.

**Đạt khi:** `ctest` pass với `-Werror`, và test của bạn bắt được lỗi bỏ `& m`.

## Lab 00.5 – Repo portfolio (30 phút)

Tạo repo Git riêng, có `.gitignore` (`build/`, `*.elf`, `*.map`, `*.i`, `*.s` sinh ra từ lab 00.1...), commit từng lab riêng, gắn tag `m00-done`.

**Đạt khi:** ≥ 4 commit có message rõ ràng; clone sang thư mục khác vẫn build và test được chỉ theo README của bạn.

## Engineering Challenges

1. **`-Og` và `-O2`:** build hai thư mục với `-DCMAKE_BUILD_TYPE=Debug` và `Release`, so sánh `size` và assembly của `main` (`arm-none-eabi-objdump -d --disassemble=main`).
2. **`size_report.py`:** viết `tools/size_report.py` có `parse_size`, `parse_nm`, `over_limit` thỏa `python tools/test_size_report.py -v`, rồi thêm phần dòng lệnh gọi `arm-none-eabi-size` và `nm`.
3. **Nạp một lệnh:** đọc target `flash` trong `blink/CMakeLists.txt`, thêm target `erase`.
4. **Thiếu `volatile`:** build với `-DCMAKE_BUILD_TYPE=Release -DDEMO_NO_VOLATILE=ON`. Tìm trong assembly của `main` bằng chứng vòng chờ không bao giờ thoát. Vì sao bản Debug/Release có `volatile` không bị?
