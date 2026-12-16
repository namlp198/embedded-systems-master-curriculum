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

### 3.2. Cờ biên dịch quan trọng

| Cờ | Ý nghĩa |
|---|---|
| `-mcpu=cortex-m4 -mthumb` | Sinh lệnh Thumb-2 cho Cortex-M4 |
| `-mfloat-abi=hard -mfpu=fpv4-sp-d16` | Dùng FPU phần cứng single precision |
| `-O0 / -Og / -O2 / -Os` | Mức tối ưu: debug dễ nhất → nhanh/nhỏ nhất |
| `-g3` | Thông tin debug đầy đủ (gồm macro) |
| `-ffunction-sections -fdata-sections` + `-Wl,--gc-sections` | Loại bỏ code/dữ liệu không dùng |
| `-Wall -Wextra -Wconversion -Wshadow -Werror` | Cảnh báo nghiêm ngặt, coi cảnh báo là lỗi |

### 3.3. Gỡ lỗi qua SWD

SWD (Serial Wire Debug) dùng 2 dây SWDIO/SWCLK. Debug unit trong lõi (Cortex-M có DWT, FPB, ITM) cho phép dừng CPU, đặt breakpoint phần cứng (FPB, thường 6–8 cái), watchpoint (DWT). GDB nói chuyện với OpenOCD qua TCP; OpenOCD nói chuyện với ST-LINK qua USB.

```
arm-none-eabi-gdb ──TCP :3333──► OpenOCD ──USB──► ST-LINK ──SWD──► MCU
```

### 3.4. Unit test trên host

Logic không phụ thuộc phần cứng (bit manipulation, ring buffer, parser, CRC, filter) nên tách thành thư viện C thuần và test trên PC. Vòng phản hồi vài giây thay vì phút nạp board. Mẫu: arrange – act – assert.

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

Target `flash` gọi OpenOCD; lệnh tương đương với OpenOCD bản gốc:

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
