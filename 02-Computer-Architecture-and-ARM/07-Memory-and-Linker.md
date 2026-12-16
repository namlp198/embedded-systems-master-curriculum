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

### 3.3. Quá trình boot Cortex-M

1. Phần cứng đọc word0 tại địa chỉ vector (qua alias 0x0) → nạp vào MSP.
2. Đọc word1 → PC (Reset_Handler).
3. Reset_Handler: bật FPU (nếu dùng), copy `.data`, xóa `.bss`, khởi tạo clock, gọi constructors, rồi `main`.

### 3.4. Vector table

Tối thiểu 16 mục đầu: MSP khởi tạo, Reset, NMI, HardFault, MemManage, BusFault, UsageFault, (reserved ×4), SVC, DebugMon, (reserved), PendSV, SysTick; sau đó là IRQ của STM32 (97 với F446). Khi đổi `VTOR`, địa chỉ phải căn theo lũy thừa 2 không nhỏ hơn kích thước bảng. F446 có 16 + 97 mục × 4 byte ≈ 452 byte nên cần căn 512 byte (0x200); vì vậy offset của application (Module 19) nên là bội của 0x200, thực tế dùng biên sector.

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

### 4.3. `.map` file

Xem: mỗi section bắt đầu ở đâu, input object nào đóng góp, symbol nào chiếm nhiều nhất, vùng bị loại bỏ bởi `--gc-sections`. Bật bằng `-Wl,-Map=firmware.map` (và `-Wl,--print-memory-usage`).

### 4.4. Stack và heap

- Stack giảm dần từ `_estack`; heap tăng dần từ `end`; chạm nhau → hỏng dữ liệu.
- Phát hiện tràn stack: canary (ghi mẫu 0xDEADBEEF vào đáy stack, kiểm tra định kỳ), MPU guard region, `-fstack-usage` + `-Wstack-usage=N`, kiểm tra high-water mark bằng cách tô mẫu và đo.
- Bare-metal nên tránh `malloc`; nếu dùng newlib, cần `_sbrk` kiểm tra giới hạn.

### 4.5. Chuyển vector table (VTOR) và boot memory

`SCB->VTOR = addr` đổi vị trí vector table (cần cho bootloader/application, Module 19). Pin BOOT0 chọn nguồn boot: Flash chính, System memory (bootloader ST), SRAM.

### 4.6. Flash

Erase theo sector (F446: 4×16K, 1×64K, 3×128K), program theo word/halfword/byte sau khi mở khóa (FLASH_KEYR), chu kỳ xóa giới hạn (~10k lần). Wait state tăng theo tần số/VDD (Module 09).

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

## 9. Engineering Challenges

1. Chia RAM thành vùng riêng cho DMA buffer (`.dma_buf`) và bảo đảm căn 32 byte.
2. Viết script Python đọc `.map` và vẽ biểu đồ sử dụng Flash/RAM theo module.
3. Chuyển application sang địa chỉ 0x0800_8000 (chừa 32 KB cho bootloader) và boot đúng bằng VTOR.
4. Thêm `-fstack-usage` và tính đường đi stack sâu nhất của call graph.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích LMA vs VMA, boot sequence, vai trò từng section |
| L2 | Tự viết linker script và startup chạy được |
| L3 | Tìm nguyên nhân biến sai giá trị khởi tạo / tràn RAM từ map file |
| L4 | Template linker + startup tái sử dụng, có ASSERT và tài liệu |

Yêu cầu qua module: L4 (module trọng tâm).
