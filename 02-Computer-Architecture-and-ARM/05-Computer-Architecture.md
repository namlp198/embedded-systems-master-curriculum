# Module 05. Computer Architecture

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** Module 00, 02

## 0. Module Info

**Deliverable:** báo cáo phân tích assembly của 5 hàm C ở `-O0` và `-O2`, giải thích khác biệt, kèm một bản đồ bộ nhớ (memory map) của STM32F446 do bạn tự vẽ.

**Tiêu chí đạt:**
- Dự đoán đúng giá trị `pc`, `sp`, một register sau khi step N lệnh (kiểm chứng bằng GDB) trong 5/5 bài.
- Chỉ ra trong assembly: prologue/epilogue, truyền đối số (R0–R3), giá trị trả về (R0), vòng lặp, rẽ nhánh có điều kiện.
- Giải thích tại sao `*(volatile uint32_t*)0x40020014 = 0x20;` thành một lệnh `STR`.

## 1. Learning Objectives

1. Mô tả chu trình fetch – decode – execute và các thành phần CPU (ALU, control unit, register).
2. Phân biệt Von Neumann và Harvard; hiểu Cortex-M dùng Harvard ở mức bus nhưng không gian địa chỉ thống nhất.
3. Giải thích phân cấp bộ nhớ, bus, memory-mapped I/O.
4. So sánh polling với interrupt-driven I/O.
5. Đọc assembly do compiler sinh ra cho các cấu trúc C cơ bản.
6. Dùng debugger xem register và disassembly.

## 2. Prerequisites

Module 00 (GDB, objdump), Module 02 (con trỏ, volatile, memory layout).

## 3. Core Theory

### 3.1. Kiến trúc máy tính

- **Von Neumann:** lệnh và dữ liệu chung một bộ nhớ và một bus → nghẽn cổ chai.
- **Harvard:** bus lệnh và bus dữ liệu tách biệt → fetch lệnh song song với truy cập dữ liệu.
- Cortex-M3/M4: Harvard modified: bus **I-Code**, **D-Code**, **System** riêng, nhưng một không gian địa chỉ 4 GiB.

### 3.2. CPU

```
        ┌──────────────── Control Unit (decode, sequencing) ───────────────┐
 PC ──► │ Fetch ──► Decode ──► Execute ──► (Memory) ──► Write-back        │
        └───────────────┬───────────────┬──────────────────────────────────┘
                        │               │
                 Register file ◄──► ALU (cộng, logic, dịch, nhân)
```

- **Register:** bộ nhớ nhanh nhất trong CPU (Cortex-M có R0–R12, SP, LR, PC, xPSR).
- **ALU:** thực hiện phép toán số học/logic, cập nhật cờ N, Z, C, V.
- **Instruction cycle:** mỗi lệnh đi qua fetch, decode, execute; pipeline chồng các giai đoạn lên nhau (Cortex-M3/M4 3 tầng, M7 6 tầng).

### 3.3. Phân cấp bộ nhớ

| Cấp | Tốc độ | Dung lượng | Ví dụ STM32F446 |
|---|---|---|---|
| Register | 1 chu kỳ | ~16 từ | R0–R12 |
| Cache / TCM | 1–2 chu kỳ | KB | M7 có I/D-cache, TCM; F446 (M4) không có cache nhưng có ART Accelerator |
| SRAM | 1+ chu kỳ | 128 KB | SRAM1/SRAM2 |
| Flash | nhiều wait state | 512 KB | Có ART + wait state theo tần số |
| Ngoài (QSPI, FMC) | chậm | MB–GB | |

### 3.4. Bus và memory-mapped I/O

- **Address bus** chọn ô nhớ; **data bus** mang dữ liệu; **control bus** (đọc/ghi, clock).
- **Memory-mapped I/O:** thanh ghi ngoại vi nằm trong cùng không gian địa chỉ với RAM; đọc/ghi địa chỉ đó là điều khiển phần cứng. Cortex-M không có lệnh I/O riêng như x86 (`IN/OUT`).

### 3.5. Polling và interrupt

| | Polling | Interrupt |
|---|---|---|
| Cách làm | CPU liên tục hỏi cờ trạng thái | Phần cứng báo CPU khi có sự kiện |
| Latency | Phụ thuộc chu kỳ hỏi | Vài chục chu kỳ (Module 10) |
| CPU load | Cao, lãng phí | Chỉ khi có sự kiện |
| Độ phức tạp | Đơn giản | Phải xử lý race, shared data |

## 4. Deep Dive

### 4.1. Pipeline và hazard

Khi lệnh sau cần kết quả của lệnh trước (data hazard) hoặc rẽ nhánh đổi PC (control hazard) pipeline phải đợi hoặc xả. Cortex-M có dự đoán nhánh đơn giản; M7 có dự đoán nhánh động. Hệ quả cho firmware: thời gian chạy của đoạn code phụ thuộc vào flash wait state, cache, nhánh; đo bằng chu kỳ thật (DWT, Module 16).

### 4.2. Bus matrix và tranh chấp

CPU và DMA cùng truy cập RAM/ngoại vi qua bus matrix; arbitration (round-robin theo master) làm chậm CPU khi DMA hoạt động mạnh (Module 18).

### 4.3. Bảo vệ bộ nhớ

MPU cho phép chia vùng với quyền (read/write/execute, privileged/unprivileged); lỗi truy cập sinh MemManage fault (Module 06, 10).

### 4.4. Đọc assembly: ví dụ

C:

```c
uint32_t sum(const uint8_t *a, uint32_t n) { uint32_t s = 0; for (uint32_t i = 0; i < n; i++) s += a[i]; return s; }
```

`-O0` (rút gọn): lưu tham số vào stack, mỗi vòng nạp lại `i`, `n` từ stack. `-O2`: giữ trong register, vòng lặp ~4 lệnh (`LDRB`, `ADD`, `CMP`, `BNE`) và có thể unroll. Dùng `arm-none-eabi-objdump -d -S` để xem.

## 5. STM32 Implementation

Chạy trên F446 qua GDB:

```gdb
(gdb) monitor reset halt
(gdb) layout asm            # hoặc: disassemble /s main
(gdb) stepi                 # đi từng lệnh máy
(gdb) info registers r0 r1 sp lr pc xpsr
(gdb) x/8i $pc
```

## 6. Register-level Implementation

Ghi thanh ghi ngoại vi bằng con trỏ volatile và xem lệnh sinh ra:

```c
#define GPIOA_ODR (*(volatile uint32_t *)0x40020014u)
void led_on(void) { GPIOA_ODR |= (1u << 5); }
```

Assembly (xấp xỉ): `LDR r3,=0x40020014; LDR r2,[r3]; ORR r2,r2,#32; STR r2,[r3]` — đọc-sửa-ghi, **không atomic**. Dùng BSRR để ghi atomic (Module 09).

## 7. HAL/LL Comparison

Không áp dụng. Đối chiếu: số lệnh máy của `HAL_GPIO_WritePin` so với ghi trực tiếp BSRR ở `-Os` (xem bằng `objdump`).

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 05.1 | Biên dịch 5 hàm C (`sum`, `max`, `fib`, `bubble`, `strlen`), phân tích assembly `-O0` vs `-O2` | Giải thích prologue/epilogue, số lệnh, vì sao `-O2` nhanh hơn |
| 05.2 | Dùng GDB xem R0–R12, SP, LR, PC khi step vào/ra hàm | Dự đoán đúng giá trị trước khi step |
| 05.3 | Phân tích memory map STM32F446 (Flash, SRAM, APB1/2, AHB1/2) | Bản đồ có địa chỉ base, kích thước |
| 05.4 | Đọc/ghi vùng nhớ giả lập thanh ghi trên host và trên MCU (GPIOA.ODR) | Ghi 0x20 vào ODR làm LED đổi trạng thái, xem trong GDB |
| 05.5 | Đo thời gian vòng lặp bằng DWT CYCCNT ở `-O0`/`-O2` | Bảng chu kỳ/lần lặp |

Đoạn đo chu kỳ:

```c
CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
DWT->CYCCNT = 0; DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
uint32_t t0 = DWT->CYCCNT; work(); uint32_t cycles = DWT->CYCCNT - t0;
```

## 9. Engineering Challenges

1. Viết hàm C có `volatile` và không có `volatile`, chứng minh khác biệt assembly.
2. Giải thích vì sao đọc 32 bit không căn hàng có thể fault trên Cortex-M0 nhưng chạy được (chậm hơn) trên M4.
3. Đo ảnh hưởng của flash wait state và ART (bật/tắt prefetch, I-cache, D-cache của F446) lên thời gian chạy vòng lặp.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích fetch–decode–execute, Harvard, memory-mapped I/O |
| L2 | Đọc assembly, dự đoán chạy của đoạn code ngắn |
| L3 | Dùng GDB lần ra nguyên nhân kết quả bất ngờ từ assembly |
| L4 | Báo cáo hiệu năng có đo (chu kỳ), tái lập được |

Yêu cầu qua module: L3.
