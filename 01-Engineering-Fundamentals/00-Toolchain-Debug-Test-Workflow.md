# Module 00. Toolchain, Debug, Test & Workflow

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** biết lập trình cơ bản bằng một ngôn ngữ bất kỳ

## 0. Module Info

**Deliverable:** repo `portfolio/` có `CMakeLists.txt`, build sạch bằng một lệnh từ bản clone mới; unit test host chạy bằng một lệnh; README hướng dẫn nạp và debug.

**Tiêu chí đạt:**
- `cmake -S . -B build && cmake --build build` thành công, không cảnh báo với `-Wall -Wextra -Werror`.
- `ctest` chạy ≥ 5 test và pass.
- Dừng được chương trình bằng GDB qua SWD, đọc được `pc`, `sp`, `lr` và một biến toàn cục.

Module này đặt đầu chương trình vì Module 02, 05 và 07 đều dùng công cụ ở đây. Phần nâng cao (SWO/ITM/ETM, HIL, coverage, CI/CD) nằm ở Module 22.

## 1. Learning Objectives

Sau module, người học có thể:
1. Giải thích preprocess → compile → assemble → link, và file nào sinh ra ở bước nào.
2. Tự build project C cho PC và cho Cortex-M bằng CMake + `arm-none-eabi-gcc`.
3. Nạp firmware bằng OpenOCD hoặc STM32CubeProgrammer CLI mà không dùng IDE.
4. Debug bằng GDB: breakpoint, step, xem register/memory, backtrace.
5. Viết unit test bằng Unity cho logic thuần, chạy trên host.
6. Dùng Git hằng ngày: commit nhỏ, branch, tag.

## 2. Prerequisites

- Biết biến, vòng lặp, hàm bằng một ngôn ngữ bất kỳ.
- Biết dùng terminal (bash hoặc PowerShell).
- Đã cài: `arm-none-eabi-gcc`, CMake ≥ 3.20, Ninja, OpenOCD, Git, GDB (`arm-none-eabi-gdb` hoặc `gdb-multiarch`), Python 3.
- Một board NUCLEO-F446RE (ST-LINK onboard).

## 3. Core Theory

### 3.1. Từ source đến firmware

```
main.c ──preprocess──► main.i ──compile──► main.s ──assemble──► main.o ─┐
startup.s ───────────────────────────────────────────► startup.o ───────┤ link (linker script)
                                                                        ▼
                                                                  firmware.elf ──objcopy──► .bin / .hex
```

| File | Chứa gì |
|---|---|
| `.o` (ELF relocatable) | Code và dữ liệu của một translation unit, địa chỉ chưa cố định |
| `.elf` | Code đã gán địa chỉ + symbol + debug info (GDB đọc file này) |
| `.bin` | Ảnh thô để nạp vào flash, không có địa chỉ, không có symbol |
| `.hex` | Ảnh có địa chỉ (Intel HEX), dùng khi nhiều vùng |
| `.map` | Bản đồ: symbol nào ở địa chỉ nào, section nào chiếm bao nhiêu |

**Giải thích từng bước.**

1. **Preprocess** (`gcc -E`): chỉ xử lý văn bản. Thay `#include` bằng nội dung file, mở rộng `#define`, cắt bỏ nhánh `#if` sai, xóa comment. Kết quả `.i` vẫn là C, thường dài gấp hàng chục lần `.c`. Hai hệ quả: (a) macro không có kiểu, `#define SQUARE(x) x*x` sai với `SQUARE(a+1)` vì chỉ là thay chữ; (b) lỗi "không tìm thấy header" xảy ra ở bước này.
2. **Compile** (`gcc -S`): dịch từng **translation unit** (một `.c` sau preprocess) thành assembly. Compiler chỉ biết những gì nhìn thấy trong file đó: một hàm ở file khác chỉ cần *khai báo* (prototype) để compiler biết kiểu tham số, còn *định nghĩa* nằm nơi khác. Đây là bước chịu ảnh hưởng của `-O`: tối ưu có thể xóa biến, gộp vòng lặp, đổi thứ tự lệnh.
3. **Assemble** (`as`): assembly thành mã máy trong `.o`. Địa chỉ của hàm/biến ở file khác chưa biết nên để chỗ trống kèm **relocation entry** ("chỗ này cần điền địa chỉ của `uart_send`").
4. **Link** (`ld`): ghép mọi `.o`, giải quyết symbol (mỗi symbol được dùng phải có đúng một định nghĩa), điền relocation, và đặt từng **section** vào địa chỉ theo linker script (`.text` vào flash, `.data` vào RAM với bản gốc trong flash...). Hai lỗi kinh điển: `undefined reference to 'foo'` (đã khai báo nhưng không ai định nghĩa, hoặc quên thêm file vào build) và `multiple definition of 'foo'` (định nghĩa trong header được include ở hai nơi; sửa bằng `static`/`inline` hoặc để định nghĩa trong một `.c`).

Trên PC, `gcc` tự thêm `crt0` (đoạn code chạy trước `main`: chuẩn bị stack, gọi `main`, rồi `exit`). Trên MCU không có hệ điều hành, vai trò đó thuộc **startup code** do bạn cung cấp (Module 07): đặt stack pointer, copy `.data`, xóa `.bss`, gọi `SystemInit` rồi `main`. Vì vậy link với `-nostartfiles` để không kéo `crt0` của PC vào.

Ví dụ lỗi link thường gặp, kèm cách đọc:

```
main.c:  int main(void){ return add(1,2); }      // add khai báo trong util.h
util.c:  int add(int a,int b){ return a+b; }
$ arm-none-eabi-gcc main.c -o fw.elf
undefined reference to `add'     # quên util.c trong lệnh/CMake -> thêm vào add_executable
```

**Vì sao phải có `.elf` rồi mới sinh `.bin`?** `.elf` mang đủ thông tin cho *người và công cụ* (symbol, dòng source, kích thước từng section). `.bin` chỉ là byte thô cho *chip*. GDB phải nạp `.elf`; nếu đưa `.bin` thì không đặt được breakpoint theo tên hàm và không thấy biến cục bộ.

### 3.2. Cờ biên dịch quan trọng

| Cờ | Ý nghĩa |
|---|---|
| `-mcpu=cortex-m4 -mthumb` | Sinh lệnh Thumb-2 cho Cortex-M4 |
| `-mfloat-abi=hard -mfpu=fpv4-sp-d16` | Dùng FPU phần cứng single precision |
| `-O0 / -Og / -O2 / -Os` | Mức tối ưu: debug dễ nhất → nhanh/nhỏ nhất |
| `-g3` | Thông tin debug đầy đủ (gồm macro) |
| `-ffunction-sections -fdata-sections` + `-Wl,--gc-sections` | Loại bỏ code/dữ liệu không dùng |
| `-Wall -Wextra -Wconversion -Wshadow -Werror` | Cảnh báo nghiêm ngặt, coi cảnh báo là lỗi |

**Giải thích các cờ.**

- **`-mcpu=cortex-m4 -mthumb`**: Cortex-M chỉ chạy tập lệnh Thumb/Thumb-2; không có chế độ ARM 32 bit. Quên `-mthumb` cho lỗi lạ ngay lúc link hoặc chạy.
- **`-mfloat-abi`** có ba giá trị. `soft`: mọi phép float gọi thư viện (chậm, không cần FPU). `softfp`: dùng lệnh FPU nhưng truyền tham số float qua thanh ghi số nguyên (tương thích với code `soft`). `hard`: dùng lệnh FPU *và* truyền float qua thanh ghi FPU (nhanh nhất). Trộn object `hard` với object `soft` cho lỗi link kiểu `uses VFP register arguments, ... does not`. Mọi thư viện phải build cùng ABI. F446 có FPU `fpv4-sp-d16` (chỉ single precision: `double` vẫn chạy bằng phần mềm và rất chậm, nên dùng hậu tố `f`, ví dụ `1.0f`).
- **Mức tối ưu**: `-O0` giữ nguyên từng dòng source (dễ debug, chậm, lớn); `-Og` tối ưu vừa phải mà vẫn debug được, là lựa chọn debug tốt; `-O2` nhanh; `-Os` tối ưu kích thước (hay dùng khi flash eo hẹp). Không có mức nào "sai", nhưng **phải test đúng mức tối ưu sẽ phát hành**.
- **`-ffunction-sections -fdata-sections` + `--gc-sections`**: mỗi hàm/biến vào section riêng để linker vứt đi những cái không ai tham chiếu. Thiếu cặp cờ này, một thư viện lớn kéo cả khối vào firmware.
- **`--specs=nano.specs`**: dùng newlib-nano (libc nhỏ hơn nhiều). Đổi lại `printf("%f")` mặc định không in được float; cần thêm `-u _printf_float` (tốn vài KB flash). **`--specs=nosys.specs`** cung cấp các hàm hệ thống rỗng (`_write`, `_sbrk`...) để link qua khi chưa có hệ điều hành.
- **`-Wconversion`** bắt lỗi thu hẹp kiểu ngầm, ví dụ `uint8_t x = a + b;` với `a`, `b` là `int` (mất bit cao). Thoạt đầu gây nhiều cảnh báo, nhưng chính là loại lỗi gây hỏng dữ liệu âm thầm (ví dụ cộng hai `uint8_t` rồi gán lại vào `uint8_t` mất bit cao).
- **`-Werror`**: cảnh báo bị bỏ qua sẽ tích lũy thành hàng trăm dòng và che mất cảnh báo thật. Bắt đầu strict từ đầu rẻ hơn nhiều so với siết sau.

### 3.3. Gỡ lỗi qua SWD

SWD (Serial Wire Debug) dùng 2 dây SWDIO/SWCLK. Debug unit trong lõi (Cortex-M có DWT, FPB, ITM) cho phép dừng CPU, đặt breakpoint phần cứng (FPB, thường 6–8 cái), watchpoint (DWT). GDB nói chuyện với OpenOCD qua TCP; OpenOCD nói chuyện với ST-LINK qua USB.

```
arm-none-eabi-gdb ──TCP :3333──► OpenOCD ──USB──► ST-LINK ──SWD──► MCU
```

**Cơ chế bên trong.** Cortex-M có sẵn khối debug nằm trong lõi, hoạt động độc lập với phần mềm đang chạy:

- **Giao thức SWD** gồm hai tầng: **DP** (Debug Port, nhận lệnh từ ST-LINK) và **AP** (Access Port, một AP là cổng truy cập bus nội bộ của chip). Nhờ AP, debugger đọc/ghi *bộ nhớ và ngoại vi* như thể là CPU, kể cả khi CPU đang chạy; đó là cách xem biến "live" mà không dừng chương trình.
- **Halt**: debugger đặt bit `C_DEBUGEN` + `C_HALT` trong `DHCSR`; CPU dừng sau lệnh hiện tại. Khi dừng, ngoại vi vẫn chạy (timer vẫn đếm, ngắt vẫn pending) trừ khi đã cấu hình `DBGMCU` để đóng băng chúng. Đó là lý do một chương trình PWM vẫn xuất xung khi bạn đang dừng ở breakpoint, hoặc watchdog vẫn reset board trong lúc đang debug (cấu hình `DBGMCU_APB1_FZ` để dừng watchdog theo CPU).
- **Breakpoint phần cứng (FPB)**: so sánh địa chỉ lệnh, nên đặt được cả trên flash (không sửa nội dung). Cortex-M4 chỉ có khoảng 6 điểm; hết thì GDB báo lỗi hoặc tự chuyển sang breakpoint phần mềm (ghi lệnh `BKPT` vào RAM, không dùng được trên flash).
- **Watchpoint (DWT)**: dừng khi *dữ liệu* tại một địa chỉ bị đọc/ghi; thường có 4 comparator. Rất hợp để tìm "ai ghi đè biến này".
- **`monitor reset halt`**: reset chip rồi dừng ngay tại lệnh đầu tiên (Reset_Handler), trước khi bất cứ code nào chạy. Dùng khi cần debug từ lúc khởi động.
- **Không kết nối được** (`init mode failed`/`target not halted`) thường do: firmware tắt chân SWD (cấu hình PA13/PA14 thành GPIO) hoặc đưa MCU vào sleep sâu. Cách cứu: giữ nút RESET rồi nối (`connect under reset`), hoặc dùng STM32CubeProgrammer chế độ "Hardware reset" để xóa flash.
- **Semihosting** (printf qua debugger) làm chương trình dừng vĩnh viễn nếu không có debugger nối vì lệnh `BKPT` không được xử lý. Đừng để sót trong bản phát hành.

### 3.4. Unit test trên host

Logic không phụ thuộc phần cứng (bit manipulation, ring buffer, parser, CRC, filter) nên tách thành thư viện C thuần và test trên PC. Vòng phản hồi vài giây thay vì phút nạp board. Mẫu: arrange – act – assert.

**Chi tiết một unit test.** Unity là framework một-file-header: mỗi test là một hàm `void test_xxx(void)`, dùng `TEST_ASSERT_EQUAL_UINT32(expected, actual)` (thứ tự *expected trước*), và `RUN_TEST` trong `main`. `setUp()`/`tearDown()` chạy trước/sau mỗi test để dựng/hủy trạng thái, nên các test không ảnh hưởng nhau.

```c
void test_set_field_masks_oversized_value(void)
{
    uint32_t reg = 0u;
    bits_set_field(&reg, /*pos*/4, /*width*/3, /*value*/0xFFu);   // chỉ 3 bit thấp của value được ghi
    TEST_ASSERT_EQUAL_HEX32(0x70u, reg);                          // không tràn sang bit khác

    reg = 0xFFFFFFFFu;
    bits_set_field(&reg, 4, 3, 0u);                               // xóa đúng 3 bit, giữ nguyên phần còn lại
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFF8Fu, reg);
}
```

Một test tốt kiểm tra **hành vi ở biên**: giá trị 0, giá trị lớn nhất, độ rộng 32 bit (nơi `1u << 32` là hành vi không xác định), đầu vào sai. Chạy test trên host còn có lợi thế: bật được `-fsanitize=address,undefined` (Linux/WSL) để bắt tràn mảng và undefined behavior mà board không báo.

**Không phải gì cũng test được trên host.** Test host cho logic thuần (bit, parser, CRC, bộ lọc, máy trạng thái). Phần chạm thanh ghi, ngắt, thời gian thực, DMA phải thử trên board hoặc qua mô phỏng; cách tách phần cứng bằng giao diện (con trỏ hàm) để vẫn test được logic điều khiển là chủ đề của Module 02 và Module 22.

**Vì sao `-Werror` khi build test?** Một cảnh báo `-Wconversion` trong code test thường chỉ ra đúng lỗi biên mà test nên bắt (ví dụ ép `int` âm sang `uint8_t`).

## 4. Deep Dive

### 4.1. Đọc output `size`

```
$ arm-none-eabi-size firmware.elf
   text    data     bss     dec     hex filename
   3120      24    1056    4200    1068 firmware.elf
```

- Flash dùng = `text + data` (data nằm trong flash dưới dạng giá trị khởi tạo, được copy sang RAM khi boot).
- RAM dùng tĩnh = `data + bss` (chưa tính heap và stack).

### 4.2. `objdump`, `nm`, `readelf`

```bash
arm-none-eabi-objdump -d -S firmware.elf | less      # disassembly xen kẽ source
arm-none-eabi-nm --size-sort -S firmware.elf | tail  # symbol lớn nhất
arm-none-eabi-readelf -S firmware.elf                # danh sách section
```

### 4.3. Debug build và release build

`-O0` làm biến bị "optimized out" ít nhất, nhưng timing và kích thước khác bản release. Quy tắc: lỗi chỉ xuất hiện ở `-O2` thường là lỗi của code (thiếu `volatile`, undefined behavior), không phải lỗi compiler.

### 4.4. Git cho embedded

- `.gitignore`: `build/`, `*.elf`, `*.map`.
- Commit nhỏ, một ý một commit; message dạng `module-09: add GPIO driver`.
- Tag mốc: `git tag m09-done`.
- Không commit file sinh ra của IDE nếu build được bằng CMake.

### 4.5. Đọc file `.map` và lỗi thường gặp

Thêm `-Wl,-Map=firmware.map` khi link. Hai đoạn đáng xem trước:

```
.text           0x08000000     0x7d4         <- vùng code bắt đầu ở đầu flash, dài 0x7d4 byte
 .isr_vector    0x08000000     0x1c4         <- bảng vector nằm ĐẦU TIÊN (CPU đọc ở đây khi reset)
 .text.main     0x08000314      0x88          <- hàm main chiếm 136 byte
.bss            0x20000000      0x8
 .bss.tick      0x20000000      0x4           <- biến toàn cục `tick` ở RAM 0x20000000
```

Dùng nó để trả lời "vì sao flash đầy?" (xem `*(.text.*)` nào lớn), "biến này ở đâu?" và "bảng vector có đúng ở 0x08000000 không?".

| Hiện tượng | Nguyên nhân thường gặp | Cách xử lý |
|---|---|---|
| `undefined reference to ...` | Quên file `.c` trong CMake; khai báo mà không định nghĩa; thứ tự thư viện sai | Thêm nguồn; kiểm tra tên; đặt thư viện sau object cần nó |
| `multiple definition of ...` | Định nghĩa biến/hàm trong header | Chuyển vào `.c`, header chỉ `extern`/khai báo |
| `region 'FLASH' overflowed by N bytes` | Code lớn hơn flash | `-Os`, `--gc-sections`, bỏ `printf` float, xem map |
| Board không chạy sau nạp, LED không nháy | Sai địa chỉ bảng vector, thiếu startup, sai clock | `monitor reset halt` rồi `x/2wx 0x08000000` (word 0 = đỉnh stack, word 1 = địa chỉ `Reset_Handler` lẻ) |
| GDB: `Cannot access memory at address ...` | Truy cập ngoại vi khi chưa bật clock của nó | Bật clock RCC rồi mới đọc |
| Biến `<optimized out>` | Đang ở `-O2` | Debug bằng `-Og`/`-O0` |
| Test host pass, board sai | Khác `sizeof(int)`, endianness, hoặc căn hàng | Dùng kiểu có kích thước (`uint32_t`), `_Static_assert` |

### 4.6. Git, các lệnh dùng hằng ngày

```bash
git status                       # thay đổi nào chưa commit
git add -p                       # chọn từng mảng thay đổi cần commit (giữ commit nhỏ, một ý)
git commit -m "module-09: add gpio_set/clear via BSRR"
git switch -c fix/uart-overrun   # nhánh riêng cho một sửa lỗi
git log --oneline --graph        # nhìn lịch sử
git bisect start; git bisect bad; git bisect good m09-done   # tìm commit gây lỗi bằng tìm nhị phân
```

`git bisect` đặc biệt hữu ích với firmware: lỗi "đột nhiên xuất hiện" thường tìm ra trong ~log2(N) lần build thay vì đọc cả lịch sử. Muốn dùng được, mỗi commit nên *build được* và *đủ nhỏ*.

## 5. STM32 Implementation

Module 00 chưa yêu cầu tự viết startup/linker (đó là Module 07). Project blink hoàn chỉnh nằm ở [`labs/module-00/blink`](../labs/module-00/README.md), dùng startup và header CMSIS của ST (tải tự động, không có HAL) cùng một linker script viết sẵn, chỉ để học quy trình build và debug.

```
labs/module-00/blink/
├── CMakeLists.txt                 # tải CMSIS, build, sinh .bin, target flash
├── src/main.c                     # LD2 nháy bằng SysTick
├── src/init_stub.c                # _init() rỗng vì link với -nostartfiles
├── ld/STM32F446RETx_FLASH.ld
└── debug.gdb
```

Phần cốt lõi của `CMakeLists.txt`:

```cmake
add_executable(blink.elf src/main.c src/init_stub.c <system_stm32f4xx.c> <startup_stm32f446xx.s>)
target_link_options(blink.elf PRIVATE -T${LD_SCRIPT} -nostartfiles)
add_custom_command(TARGET blink.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary blink.elf blink.bin
    COMMAND ${CMAKE_SIZE} blink.elf)
```

Build và nạp:

```bash
cd labs/module-00/blink
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=../../../starter/cmake/arm-none-eabi.cmake
cmake --build build
cmake --build build --target flash
```

Target `flash` gọi OpenOCD; lệnh tương đương với OpenOCD bản gốc (OpenOCD đi kèm STM32CubeIDE cần `interface/stlink-dap.cfg`; `stlink.cfg` ở đó báo "Infinite eval recursion". Cách chọn tự động nằm trong `CMakeLists.txt` của blink):

```bash
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
        -c "program build/blink.elf verify reset exit"
```

## 6. Register-level Implementation

Chưa tự viết register code ở module này. `main.c` mẫu dùng CMSIS header (`stm32f446xx.h`) chỉ để có `main` chạy; Module 09 sẽ viết GPIO ở mức register.

Phần "register" duy nhất cần làm quen: xem register bằng GDB.

```gdb
(gdb) target extended-remote :3333
(gdb) monitor reset halt
(gdb) info registers
(gdb) x/4wx 0x40020014          # ODR của GPIOA (word, hex)
(gdb) p/x *(uint32_t*)0xE000ED08  # VTOR
(gdb) break main
(gdb) continue
(gdb) bt
```

## 7. HAL/LL Comparison

Không áp dụng cho module này. Ghi lại cỡ binary của bản blink dùng HAL để so sánh với bản register ở Module 09:

| Bản | text | data | bss |
|---|---|---|---|
| HAL (`-Os`) | | | |
| Register (Module 09) | | | |

## 8. Laboratory Exercises

Hướng dẫn từng bước, mã nền và lời giải tham khảo: [`labs/module-00`](../labs/module-00/README.md).

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 00.1 | Build một chương trình C cho PC bằng `gcc -save-temps`, xem `.i`, `.s`, `.o` | Giải thích được 3 khác biệt giữa `.i` và `.c` |
| 00.2 | Build blink cho F446 bằng CMake + Ninja, nạp bằng OpenOCD | Một lệnh build, một lệnh nạp; LED nháy |
| 00.3 | GDB: break tại `main`, step, xem `pc/sp/lr`, đọc ODR | Chụp màn hình phiên GDB, giải thích từng giá trị |
| 00.4 | Viết thêm 5 unit test cho `bits_*` bằng Unity (bắt đầu từ `starter/host-test`) | `ctest` pass, build `-Werror` |
| 00.5 | Tạo repo Git cho toàn chương trình, commit lab 00.1–00.4 | ≥ 4 commit có message rõ ràng, có `.gitignore` |

## 9. Engineering Challenges

1. Cùng một chương trình, build ở `-O0` và `-O2`, đo kích thước và so sánh assembly của một vòng lặp. Giải thích khác biệt.
2. Viết script Python gọi `arm-none-eabi-size` và `nm` để in 10 symbol lớn nhất và cảnh báo khi flash vượt 80%.
3. Làm lệnh `make flash` / target CMake `flash` để nạp một lệnh.
4. Cố tình tạo lỗi chỉ thể hiện ở `-O2` (biến thiếu `volatile` trong vòng chờ) và chứng minh bằng assembly.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 – Understand | Giải thích được từng bước build và vai trò file `.elf`, `.bin`, `.map` |
| L2 – Implement | Tự dựng project CMake build ra firmware chạy được |
| L3 – Debug | Dùng GDB tìm giá trị sai của biến và register |
| L4 – Engineer | Repo build tái lập được trên máy khác, có test và README |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *Hàm `foo` khai báo trong `a.h`, định nghĩa trong `a.c`; `main.c` gọi `foo` nhưng build báo `undefined reference`. Lỗi nằm ở bước nào và kiểm tra gì?* Ở bước link. Kiểm tra `a.c` có trong danh sách nguồn của CMake không, và chữ ký khai báo/định nghĩa có khớp (nhất là `extern "C"` nếu lẫn C++).
2. *`size` cho text = 3120, data = 24, bss = 1056. Flash và RAM tĩnh dùng bao nhiêu?* Flash = 3120 + 24 = 3144 byte; RAM tĩnh = 24 + 1056 = 1080 byte (chưa tính heap và stack).
3. *Vì sao chương trình đang dừng ở breakpoint mà LED PWM vẫn sáng?* Ngoại vi tiếp tục chạy khi CPU bị halt, trừ khi `DBGMCU` được cấu hình đóng băng timer đó.
4. *Một vòng chờ `while (!flag);` chạy ở `-O0` nhưng treo ở `-O2`. Nguyên nhân?* `flag` thiếu `volatile`; compiler nạp `flag` một lần ngoài vòng lặp rồi lặp vô hạn (Challenge 4).
5. *Vì sao link với `-mfloat-abi=hard` nhưng thư viện build với `soft` bị lỗi?* ABI truyền tham số float khác nhau (thanh ghi FPU và thanh ghi số nguyên); linker từ chối trộn.

