# Module 07. Memory Architecture & Linker

> **Track:** Core · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 00, 06

## 0. Module Info

**Deliverable:** firmware blink chạy bằng linker script và startup code **tự viết** (không dùng file của ST); báo cáo map file chỉ ra 5 symbol lớn nhất và vị trí stack/heap.

**Tiêu chí đạt:**
- Chip boot, vào `main`, LED nháy; biến `.data` có đúng giá trị khởi tạo, biến `.bss` bằng 0 (kiểm tra bằng GDB).
- Vector table nằm đúng tại 0x08000000: word0 = đỉnh stack, word1 = Reset_Handler | 1.
- Phát hiện được tràn stack có chủ đích bằng canary hoặc MPU.

## 1. Learning Objectives

1. Vẽ memory map của STM32F446 và đặt đúng section vào Flash/RAM.
2. Viết linker script: MEMORY, SECTIONS, symbol, load address vs run address.
3. Viết startup code: vector table, Reset_Handler (copy `.data`, zero `.bss`, gọi `SystemInit`, `__libc_init_array`, `main`).
4. Đọc map file để tối ưu bộ nhớ.
5. Hiểu weak symbol, handler mặc định.

## 2. Prerequisites

Module 00 (toolchain, map file), Module 06 (vector, exception, MSP).

## 3. Core Theory

### 3.1. Memory map STM32F446

| Vùng | Địa chỉ | Kích thước |
|---|---|---|
| Flash (alias qua boot) | 0x0000_0000 | Alias của Flash/ROM hệ thống/SRAM tùy chân BOOT |
| Flash chính | 0x0800_0000 | 512 KB |
| SRAM1 | 0x2000_0000 | 112 KB |
| SRAM2 | 0x2001_C000 | 16 KB |
| APB1 / APB2 | 0x4000_0000 / 0x4001_0000 | Ngoại vi |
| AHB1 / AHB2 | 0x4002_0000 / 0x5000_0000 | Ngoại vi |
| Core peripherals (NVIC, SysTick, SCB) | 0xE000_0000 | PPB |

F446 không có CCM RAM (F405/F407 mới có).

**Vì sao phải có linker script.** Compiler sinh các *object file* (`.o`) trong đó code và dữ liệu chưa có địa chỉ cuối cùng: mỗi file chia nội dung vào các *section* (`.text`, `.data`, `.bss`, `.rodata`...). Linker làm ba việc: (1) *gom* các section cùng tên từ mọi `.o`; (2) *đặt* chúng vào địa chỉ cụ thể theo `MEMORY`/`SECTIONS`; (3) *vá* (relocate) mọi tham chiếu để trỏ đúng địa chỉ. Trên PC, hệ điều hành và linker mặc định lo việc này; trên MCU, *bạn* quyết định "code nằm ở 0x0800_0000, RAM bắt đầu ở 0x2000_0000".

Bộ nhớ F446: flash 512 KiB = `0x80000` nên vùng flash kết thúc ở `0x0807_FFFF`; RAM 128 KiB = `0x20000` nên `_estack = 0x2000_0000 + 0x20000 = 0x2002_0000`. Con số `0x2002_0000` là giá trị MSP ban đầu (ô đầu của vector table), như đã kiểm chứng ở lab bên dưới: `.isr_vector` bắt đầu bằng `00 00 02 20` (little-endian của `0x20020000`).

### 3.2. Section

| Section | Nội dung | LMA (nơi lưu) | VMA (nơi chạy) |
|---|---|---|---|
| `.isr_vector` | Vector table | Flash | Flash |
| `.text` | Code | Flash | Flash |
| `.rodata` | Hằng | Flash | Flash |
| `.data` | Biến khởi tạo ≠ 0 | Flash | RAM |
| `.bss` | Biến khởi tạo 0 | — | RAM |
| `.heap`/`.stack` | Vùng dành riêng | — | RAM |

`.data` có **LMA ≠ VMA**: giá trị khởi tạo nằm trong Flash, Reset_Handler copy sang RAM.

**LMA và VMA bằng ví dụ.** Xét `uint32_t counter = 5;`. Giá trị `5` phải *tồn tại khi cắm điện*, nên nằm trong flash (không mất khi tắt nguồn), nhưng biến cần *ghi được* khi chạy nên địa chỉ chạy phải ở RAM. Linker vì thế gán hai địa chỉ: **VMA** (Virtual/Run address, nơi code dùng) = `0x2000_0000` và **LMA** (Load address, nơi dữ liệu được lưu trong ảnh nạp) = vị trí ngay sau `.text` trong flash. Reset_Handler chép từ LMA sang VMA trước `main`. Kết quả đo thực tế từ build mẫu (arm-none-eabi-gcc 13.3.1):

```text
  Idx Name     Size      VMA       LMA
  0 .isr_vector 00000010  08000000  08000000
  1 .text       00000088  08000010  08000010
  2 .data       00000004  20000000  08000098   ← VMA ở RAM, LMA ở flash
  3 .bss        00000190  20000004  0800009c   (NOLOAD: không chiếm chỗ trong ảnh)
  4 ._user_heap_stack 00000c04 20000194 ...
```

**Hệ quả:** (1) kích thước ảnh flash = `text + data` (156 B ở ví dụ), không tính `.bss`; (2) `.bss` không tốn flash: mảng 400 byte khởi tạo 0 chỉ tốn RAM; (3) mảng `{1,2,3,4}` không `const` sẽ vào `.data` và tốn *cả hai*: flash để lưu và RAM để chạy; thêm `const` đưa nó vào `.rodata` (chỉ flash) và đây là tối ưu RAM đơn giản nhất.

**Quy tắc xếp vào section.** Biến toàn cục/static khởi tạo ≠ 0 → `.data`; khởi tạo 0 hoặc không khởi tạo → `.bss`; hằng `const` → `.rodata`; hàm → `.text`; biến cục bộ → stack (không có section). Khởi tạo ≠ 0 nhưng *giá trị chỉ là 0 ở đa số byte* vẫn là `.data`: compiler không đoán.

### 3.3. Quá trình boot Cortex-M

1. Phần cứng đọc word0 tại địa chỉ vector (qua alias 0x0) → nạp vào MSP.
2. Đọc word1 → PC (Reset_Handler).
3. Reset_Handler: bật FPU (nếu dùng), copy `.data`, xóa `.bss`, khởi tạo clock, gọi constructors, rồi `main`.

**Reset_Handler làm gì, từng bước.**

1. *Phần cứng*: sau reset, lấy `MSP = [0x0000_0000]` và `PC = [0x0000_0004]`. Alias 0x0 trỏ flash (BOOT0 = 0), nên là `[0x0800_0000]` và `[0x0800_0004]`. Giá trị PC đọc ra là địa chỉ hàm *với bit 0 = 1* (xem ví dụ bên dưới: `Reset_Handler` ở `0x0800_0014`, ô vector chứa `0x0800_0015`).
2. *Chép `.data`* từ `_sidata` (LMA) tới `_sdata`..`_edata` (VMA) theo từ 32 bit.
3. *Xóa `.bss`* từ `_sbss` tới `_ebss`.
4. *(Với bản ST)* `SystemInit()`: bật FPU (CPACR), đặt lại RCC về trạng thái mặc định, đặt `VTOR`; sau đó `__libc_init_array()` chạy hàm khởi tạo C++/`constructor`; rồi `main`.

**Thứ tự quan trọng.** Trước bước 2–3, *mọi biến toàn cục đều chưa hợp lệ*: không gọi hàm dùng biến toàn cục (kể cả `SystemInit` nếu nó dùng `static`) trước khi chép `.data`, nếu không sẽ đọc rác. Đó là lý do bản mẫu sau chỉ dùng thanh ghi và con trỏ tới ký hiệu của linker.

**Ký hiệu của linker là *địa chỉ*, không phải biến.** `extern uint32_t _sdata;` nghĩa là "tại địa chỉ `_sdata` có một uint32_t" nhưng thực chất không có biến nào ở đó, linker chỉ gán giá trị địa chỉ cho tên. Vì vậy phải dùng `&_sdata` (con trỏ). Viết `_sdata` (không `&`) đọc ô nhớ đầu `.data` thay vì lấy địa chỉ: lỗi rất phổ biến. Khi tự viết, kiểm tra bằng `p &_sdata` trong GDB (Mục 5).

### 3.4. Vector table

Tối thiểu 16 mục đầu: MSP khởi tạo, Reset, NMI, HardFault, MemManage, BusFault, UsageFault, (reserved ×4), SVC, DebugMon, (reserved), PendSV, SysTick; sau đó là IRQ của STM32 (97 với F446). Khi đổi `VTOR`, địa chỉ phải căn theo lũy thừa 2 không nhỏ hơn kích thước bảng. F446 có 16 + 97 mục × 4 byte ≈ 452 byte nên cần căn 512 byte (0x200); vì vậy offset của application (Module 19) nên là bội của 0x200, thực tế dùng biên sector.

**Ví dụ thực: bốn ô đầu bảng vector.** Từ build mẫu (4 mục: MSP, Reset, NMI, HardFault), `objdump -s -j .isr_vector` cho `00000220 15000008 11000008 11000008`. Đảo little-endian: ô 0 = `0x20020000` (MSP = đỉnh RAM), ô 1 = `0x08000015` (Reset_Handler `0x08000014 | 1`), ô 2 và 3 = `0x08000011` (cả hai là `Default_Handler` ở `0x08000010`, bit 0 = 1) vì NMI và HardFault chưa được định nghĩa lại, thế là cơ chế *weak alias*. Với bảng vector đầy đủ của F446, tạo từ file startup của ST và xem bằng `x/20wx 0x08000000` (lab 07.3).

**Điều gì xảy ra nếu bảng sai.** Thiếu bit 0 → CPU nhảy vào chế độ ARM không tồn tại → HardFault ngay khi chạy `Reset_Handler`. Đặt `KEEP(*(.isr_vector))` và `used` để linker không bỏ bảng khi `--gc-sections` (vì không có ai tham chiếu nó trong code). Quên đặt `.isr_vector` *đầu tiên* trong flash → MSP/PC đọc ra rác; chip hiện như "chết" ngay sau nạp.

**Về căn lề VTOR.** Với bảng 113 mục (452 byte), căn lề tối thiểu là lũy thừa 2 ≥ kích thước bảng nên là 512 byte (0x200); các tài liệu ST thường yêu cầu mức rộng hơn (bội của 0x200 hoặc cao hơn), nên đặt application ở biên sector để an toàn (ví dụ 0x0800_8000 với bootloader 32 KB: đó là sector 2 của F446 (sector 0–3 là 16 KB mỗi cái, mỗi sector 0x4000) nên `0x0800_8000` đúng là biên sector 2).

## 4. Deep Dive

### 4.1. Linker script tối thiểu

```ld
ENTRY(Reset_Handler)

MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 128K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);
_Min_Heap_Size  = 0x400;
_Min_Stack_Size = 0x800;

SECTIONS
{
  .isr_vector : { . = ALIGN(4); KEEP(*(.isr_vector)) . = ALIGN(4); } > FLASH

  .text : { . = ALIGN(4); *(.text*) *(.rodata*) KEEP(*(.init)) KEEP(*(.fini)) . = ALIGN(4); _etext = .; } > FLASH

  _sidata = LOADADDR(.data);

  .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH

  .bss : { . = ALIGN(4); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM

  ._user_heap_stack : {
    . = ALIGN(8); PROVIDE(end = .); PROVIDE(_end = .);
    . = . + _Min_Heap_Size; . = . + _Min_Stack_Size; . = ALIGN(8);
  } > RAM
}
```

Kiểm tra: thêm `ASSERT(_estack - _Min_Stack_Size >= _ebss, "RAM overflow")`.

**Giải thích từng dòng linker script.**

- `ENTRY(Reset_Handler)`: điểm vào cho debugger và để `--gc-sections` biết bắt đầu giữ từ đâu.
- `MEMORY { FLASH (rx) ... RAM (xrw) ... }`: khai báo vùng. Cờ `rx`/`rwx` giúp linker báo lỗi nếu đặt section ghi được vào vùng chỉ đọc.
- `_estack = ORIGIN(RAM) + LENGTH(RAM)`: định nghĩa ký hiệu bằng biểu thức; mã startup tham chiếu `&_estack`.
- `.isr_vector ... > FLASH`: đặt bảng ở đầu flash (vì là section đầu tiên).
- `.data : {...} > RAM AT > FLASH`: *VMA ở RAM, LMA ở FLASH* (`AT >`); đây chính là dòng tạo ra LMA ≠ VMA. `_sidata = LOADADDR(.data)` ghi lại LMA để startup dùng làm nguồn chép.
- `. = ALIGN(4)`: bộ đếm vị trí `.` làm tròn lên bội 4 để startup chép theo từ 32 bit mà không dư byte.
- `*(.text*)`: mọi section tên bắt đầu `.text` từ mọi file; với `-ffunction-sections` mỗi hàm một section riêng (`.text.ten_ham`), cho phép `--gc-sections` loại hàm không dùng.
- `._user_heap_stack`: không chứa gì thật, chỉ *dành chỗ* `_Min_Heap_Size + _Min_Stack_Size` sau `.bss` để linker *báo lỗi nếu RAM không đủ* (thay vì đến lúc chạy mới hỏng).
- `ASSERT(...)`: phép kiểm khi link. Đã kiểm: tăng `zeros[]` lên 40 000 phần tử (160 000 byte) → link dừng với `section '.bss' will not fit in region 'RAM'` và `region 'RAM' overflowed by 32008 bytes`.

**Bố cục RAM kinh điển** (địa chỉ thấp → cao): `.data` → `.bss` → heap (tăng lên) → ... khoảng trống ... ← stack (giảm xuống từ `_estack`). Ở build mẫu: `.data` `0x2000_0000`, `.bss` `0x2000_0004`–`0x2000_0194`, vùng dành `0x2000_0194`–`0x2000_0D98`, stack đỉnh `0x2002_0000`. Lưu ý: vùng `._user_heap_stack` chỉ giữ chỗ *cuối* RAM dùng được tại link-time; stack thật sự bắt đầu ở `_estack` (đỉnh RAM) và phát triển xuống, nên vùng giữ chỗ này là ước lượng tối thiểu, không phải vị trí stack.

### 4.2. Startup code bằng C

```c
extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
extern int main(void);
void Reset_Handler(void);
void Default_Handler(void) { for (;;) { } }

#define WEAK_ALIAS __attribute__((weak, alias("Default_Handler")))
void NMI_Handler(void)        WEAK_ALIAS;
void HardFault_Handler(void)  WEAK_ALIAS;
void SysTick_Handler(void)    WEAK_ALIAS;
/* ...các handler khác... */

__attribute__((section(".isr_vector"), used))
void (* const vector_table[])(void) = {
    (void (*)(void))&_estack,   /* MSP */
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    /* ... */
};

void Reset_Handler(void)
{
    uint32_t *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;           /* copy .data */
    for (dst = &_sbss; dst < &_ebss; ) *dst++ = 0;   /* zero .bss */
    main();
    for (;;) { }
}
```

Hàm định nghĩa lại (không `weak`) trong code của bạn sẽ thay thế `Default_Handler` — đó là cơ chế weak symbol.

**Mẫu ra đời thật.** Quy trình dưới đây đã được thử bằng arm-none-eabi-gcc 13.3.1 với `link.ld` + `startup.c` rút gọn (4 mục vector) và một `main.c` có `counter = 5`, `zeros[100]`, `table[4]`:

```text
$ arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -O2 -ffreestanding -nostartfiles \
      -T link.ld -Wl,-Map=o.map -Wl,--print-memory-usage s.o m.o -o o.elf
FLASH: 156 B / 512 KB (0.03%)    RAM: 3480 B / 128 KB (2.66%)
$ arm-none-eabi-nm -n o.elf
08000000 R vector_table      08000014 T Reset_Handler    08000070 T main
08000098 A _sidata           20000000 D counter          20000004 B zeros
20000004 B _sbss             20000194 B _ebss            20020000 R _estack
```

Chú ý: `Default_Handler` là `for(;;){}`, nên khi gặp ngắt chưa định nghĩa chip *treo im lặng*. Trong sản phẩm, thường để nó ghi nhớ nguyên nhân (đặt breakpoint hoặc lưu số IPSR vào `.noinit`) rồi reset. Bản mẫu này **thiếu** vài việc so với startup của ST (xem Mục 7): bật FPU (`CPACR`), `SystemInit`/clock, `__libc_init_array`, và các handler cho ~100 IRQ; nếu dùng `float` hay C++ sẽ hỏng.

### 4.3. `.map` file

Xem: mỗi section bắt đầu ở đâu, input object nào đóng góp, symbol nào chiếm nhiều nhất, vùng bị loại bỏ bởi `--gc-sections`. Bật bằng `-Wl,-Map=firmware.map` (và `-Wl,--print-memory-usage`).

**Đọc `.map`.** Ba chỗ cần xem: (1) *Memory Configuration* và *Memory region usage* (nhờ `--print-memory-usage`: `FLASH 156 B / 512 KB 0.03%`, `RAM 3480 B / 128 KB 2.66%`); (2) *Linker script and memory map* cho mỗi section, địa chỉ, kích thước và *file `.o` nào đóng góp*; (3) *Discarded input sections* cho những gì `--gc-sections` loại bỏ. Để tìm "ai chiếm nhiều flash": `arm-none-eabi-nm --size-sort -S -r firmware.elf | head` (symbol lớn nhất đầu tiên); `arm-none-eabi-size -A firmware.elf` cho từng section. Một lỗi thường gặp là `printf` kéo cả newlib (~20–30 KB), mảng `const` lớn nằm nhầm trong `.data`, hoặc `float` printf (`-u _printf_float`) làm tăng đáng kể kích thước.

### 4.4. Stack và heap

- Stack giảm dần từ `_estack`; heap tăng dần từ `end`; chạm nhau → hỏng dữ liệu.
- Phát hiện tràn stack: canary (ghi mẫu 0xDEADBEEF vào đáy stack, kiểm tra định kỳ), MPU guard region, `-fstack-usage` + `-Wstack-usage=N`, kiểm tra high-water mark bằng cách tô mẫu và đo.
- Bare-metal nên tránh `malloc`; nếu dùng newlib, cần `_sbrk` kiểm tra giới hạn.

**Phát hiện và đo stack.** Hai kỹ thuật bổ sung: *tô mẫu* (paint): lúc khởi động ghi `0xDEADBEEF` vào toàn bộ vùng giữa `_ebss` và con trỏ stack hiện tại; sau một thời gian chạy, đếm từ vùng thấp lên số từ còn nguyên mẫu; đó là *dung lượng stack chưa từng dùng* (high-water mark). Dùng `-fstack-usage` (file `.su` cho biết mỗi hàm dùng bao nhiêu byte frame) cộng theo đường gọi sâu nhất để dự đoán trường hợp xấu nhất; ISR lồng nhau cộng thêm 32 byte (8 từ) mỗi mức, và 104 byte với FPU frame (26 từ). Cảnh giác với hàm đệ quy, mảng cục bộ lớn (`char buf[1024]`) và `printf` trên stack nhỏ.

**Vì sao heap nguy hiểm trong firmware.** `malloc/free` lặp lại gây *phân mảnh*: tổng bộ nhớ trống đủ nhưng không có mảnh liền đủ lớn; thời gian chạy không tất định; và lỗi chỉ xuất hiện sau nhiều giờ. Quy tắc: cấp phát tĩnh (mảng toàn cục, pool kích thước cố định, ring buffer); nếu bắt buộc dùng heap, chỉ cấp phát lúc khởi động và không bao giờ giải phóng.

### 4.5. Chuyển vector table (VTOR) và boot memory

`SCB->VTOR = addr` đổi vị trí vector table (cần cho bootloader/application, Module 19). Pin BOOT0 chọn nguồn boot: Flash chính, System memory (bootloader ST), SRAM.

### 4.6. Flash

Erase theo sector (F446: 4×16K, 1×64K, 3×128K), program theo word/halfword/byte sau khi mở khóa (FLASH_KEYR), chu kỳ xóa giới hạn (~10k lần). Wait state tăng theo tần số/VDD (Module 09).

**Chi tiết về flash.** Flash chỉ có thể *đổi bit 1 thành 0* khi lập trình; muốn đổi 0 thành 1 phải xóa cả sector (đưa mọi bit về 1). Vì thế không thể "ghi đè" một ô đã khác `0xFF` mà không xóa. Quy trình ghi: mở khóa (`FLASH_KEYR` hai khóa), chờ `BSY` = 0, bật `PG` hoặc `SER`, ghi, chờ `BSY`, kiểm lỗi, khóa lại. Khi flash đang xóa, **CPU bị treo nếu đang lấy lệnh từ flash** (sector xóa kéo dài vài trăm ms với sector 128 KB), nên khi vừa xóa vừa phải chạy, đặt code ghi flash vào RAM (`.ramfunc`, lab 07.4) hoặc chấp nhận dừng. Số lần xóa chỉ cỡ 10k lần/sector: dữ liệu cấu hình thay đổi thường xuyên phải được *cân bằng mòn* (wear leveling) giữa nhiều sector. Con số wait state: Module 05, Mục 3.3.

## 5. STM32 Implementation

Quy trình:
1. Viết `startup.c`, `link.ld`, `main.c` (chưa dùng CMSIS system file của ST).
2. Build bằng CMake với `-nostartfiles`, `-T link.ld`.
3. Nạp, break tại `Reset_Handler`, step đến `main`.
4. Kiểm tra: `x/4wx 0x08000000`, `p &_sdata`, `p &_ebss`.

## 6. Register-level Implementation

Đặt biến vào section tùy chọn:

```c
__attribute__((section(".noinit"))) volatile uint32_t boot_reason;   // sống qua reset mềm
```

Trong linker script thêm `.noinit (NOLOAD) : { *(.noinit*) } > RAM`.

**Giải thích `.noinit`.** `.bss` bị xóa trong startup nên biến ở đó mất khi reset. `.noinit (NOLOAD)` là vùng *không được startup chạm vào*, nên giá trị còn nguyên qua reset mềm (nguồn vẫn có điện): dùng lưu nguyên nhân reset, bộ đếm khởi động, cờ "vào bootloader". Hạn chế: sau mất điện nội dung ngẫu nhiên, nên cần *magic number* (ví dụ `0xB007C0DE`) để biết dữ liệu có hợp lệ; sau reset do `IWDG`/`NVIC_SystemReset` thì SRAM còn giữ nguyên (nhưng reset do nguồn thì không).

## 7. HAL/LL Comparison

So sánh file startup (`startup_stm32f446xx.s`) và `system_stm32f4xx.c` của ST với bản tự viết: ST gọi `SystemInit` (bật FPU, đặt VTOR, đặt lại RCC) trước `__libc_init_array` và `main`. Ghi lại 3 việc bản tự viết còn thiếu.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 07.1 | Viết linker script đơn giản | Build qua; `ASSERT` kích hoạt khi thêm mảng quá lớn |
| 07.2 | Startup code tối thiểu | Chip boot, `main` chạy; `.data`/`.bss` đúng |
| 07.3 | Quan sát vector table bằng GDB | Giải thích từng mục 0–15 |
| 07.4 | Đặt hàm vào RAM (`.ramfunc`) và chạy từ RAM | Địa chỉ hàm trong 0x2000_xxxx; đo tốc độ so với Flash |
| 07.5 | Phân tích map file | Danh sách 5 symbol lớn nhất + giải thích |
| 07.6 | Kiểm tra stack/heap: canary và high-water mark | In ra stack còn dư tối thiểu sau 1 phút chạy |

**Gợi ý thực hiện từng lab:**

- *07.1:* bắt đầu từ linker script ở Mục 4.1; thêm `ASSERT`; để kiểm chứng, tạo mảng `uint32_t big[40000];` toàn cục rồi xác nhận link lỗi "will not fit in region RAM".
- *07.2:* viết startup tối giản (Mục 4.2), nạp, đặt breakpoint ở `Reset_Handler`, `stepi`/`next` tới `main`; kiểm bằng GDB `p counter` (phải bằng giá trị khởi tạo, chứng tỏ `.data` đã chép) và `p zeros[0]` (0, chứng tỏ `.bss` đã xóa).
- *07.3:* `x/16wx 0x08000000` rồi giải mã: ô 0 = MSP, ô 1 = Reset (bit 0 = 1), 2–15 = NMI…SysTick; `info symbol <địa chỉ>` để tra tên hàm cho mỗi ô.
- *07.4:* thêm `.ramfunc : { *(.ramfunc*) } > RAM AT > FLASH` rồi chép nó trong startup như `.data`; gắn `__attribute__((section(".ramfunc"), noinline))` cho hàm; xác nhận địa chỉ ở `0x2000_xxxx` bằng `p &ham`. Đo bằng DWT CYCCNT (Module 05) với ART bật/tắt.
- *07.5:* dùng `nm --size-sort -S -r` hoặc script đọc `.map`; ghi 5 symbol lớn nhất, section, file nguồn và lý do (ví dụ bảng `const`, `printf`).
- *07.6:* tô mẫu stack lúc khởi động, chạy 1 phút với tải điển hình (kể cả ISR), rồi tính khoảng chưa đụng; yêu cầu còn ≥ 25% dư.

## 9. Engineering Challenges

1. Chia RAM thành vùng riêng cho DMA buffer (`.dma_buf`) và bảo đảm căn 32 byte.
2. Viết script Python đọc `.map` và vẽ biểu đồ sử dụng Flash/RAM theo module.
3. Chuyển application sang địa chỉ 0x0800_8000 (chừa 32 KB cho bootloader) và boot đúng bằng VTOR. (Đây là bản đơn giản; layout đầy đủ ở Module 19 đặt application ở 0x0801_0000 sau vùng config/metadata và chừa header 512 byte, nên vector table ở 0x0801_0200.)
4. Thêm `-fstack-usage` và tính đường đi stack sâu nhất của call graph.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích LMA vs VMA, boot sequence, vai trò từng section |
| L2 | Tự viết linker script và startup chạy được |
| L3 | Tìm nguyên nhân biến sai giá trị khởi tạo / tràn RAM từ map file |
| L4 | Template linker + startup tái sử dụng, có ASSERT và tài liệu |

Yêu cầu qua module: L4 (module trọng tâm).

### Câu hỏi tự kiểm tra

1. *`uint32_t a = 7;`, `uint32_t b;`, `const uint32_t c = 7;` nằm ở section nào và tốn gì?* `a` → `.data` (flash + RAM); `b` → `.bss` (RAM); `c` → `.rodata` (chỉ flash).
2. *Vì sao phải viết `&_sdata` thay vì `_sdata`?* Ký hiệu linker là địa chỉ chứ không phải biến.
3. *Giá trị `0x08000015` ở ô thứ 2 của bảng vector nghĩa là gì?* `Reset_Handler` ở `0x08000014`, bit 0 = 1 để chỉ Thumb.
4. *Chip "chết im lặng" sau nạp, nghi ngờ gì?* Bảng vector không ở đầu flash, MSP không hợp lệ, hoặc ô Reset thiếu bit Thumb; HardFault ở `Default_Handler` cũng trông như treo.
5. *Biến `.noinit` còn giữ giá trị qua reset nào, mất ở reset nào?* Còn: reset mềm/IWDG khi nguồn vẫn có; mất: mất nguồn (BOR/POR).
6. *Muốn ghi flash đang chạy code từ flash cần chú ý gì?* CPU treo trong lúc xóa/ghi nếu lệnh lấy từ flash; chạy hàm ghi từ RAM hoặc ngắt tắt.

