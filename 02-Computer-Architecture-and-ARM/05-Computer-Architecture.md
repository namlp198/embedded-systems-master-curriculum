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

**Vì sao phân biệt Von Neumann và Harvard.** Với Von Neumann thuần, mỗi chu kỳ chỉ một truy cập (hoặc lấy lệnh, hoặc đọc/ghi dữ liệu), nên lệnh `LDR` phải chờ lấy lệnh kế. Harvard tách hai đường, cho phép *vừa lấy lệnh vừa đọc dữ liệu*. Cortex-M3/M4 đi giữa: ba bus chính trong lõi: **I-Code** (lấy lệnh từ vùng code, 0x0000_0000–0x1FFF_FFFF, tức flash), **D-Code** (đọc dữ liệu hằng, literal pool, từ vùng code), **System** (SRAM, ngoại vi, mọi vùng còn lại). Tất cả vẫn thuộc *một* không gian địa chỉ 4 GiB; con trỏ trong C không phân biệt. Hệ quả thực tế: code chạy từ flash có thể lấy lệnh qua I-Code trong khi `LDR` đọc biến từ SRAM qua System bus ở cùng chu kỳ; còn code chạy từ SRAM (qua System bus) cạnh tranh với dữ liệu trên cùng bus nên không chắc nhanh hơn.

Lưu ý: *literal pool*: hằng 32 bit (địa chỉ ngoại vi, hằng lớn) nằm ngay sau hàm trong flash và được `LDR r3, [pc, #offset]` đọc qua D-Code, như ví dụ `.word 0x40020000` ở Mục 6.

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

**Kiến trúc nạp-lưu (load/store).** Cortex-M (như mọi ARM) chỉ cho phép phép toán trên *thanh ghi*; muốn cộng hai giá trị trong bộ nhớ phải `LDR` hai lần, `ADD`, rồi `STR` kết quả. x86 thì có lệnh cộng trực tiếp với toán hạng bộ nhớ. Vì thế assembly ARM có hình dạng đều: nạp → tính → lưu.

**Một lệnh làm gì với cờ.** `ADDS r0, r1, r2` (hậu tố `S`) cộng và cập nhật cờ APSR: **N** (kết quả âm), **Z** (bằng 0), **C** (có nhớ ra/không mượn), **V** (tràn có dấu), như bảng ở Module 01. `CMP r0, r1` là phép trừ chỉ đặt cờ. Lệnh có điều kiện dùng cờ: `BEQ` (Z = 1), `BNE` (Z = 0), `BCC/BLO` (C = 0, nhỏ hơn không dấu), `BGE/BLT` (so có dấu dựa N, V), `BHI/BLS` (không dấu cao hơn/thấp hơn hoặc bằng). Lỗi hay gặp: so sánh có dấu với biến không dấu hoặc ngược lại; compiler chọn điều kiện khác nhau (`BCC` vs `BLT`).

**Quy ước gọi hàm (AAPCS).** Bốn tham số đầu vào `R0–R3` (còn lại lên stack), kết quả trả ở `R0` (`R0:R1` nếu 64 bit). `R0–R3`, `R12` là *scratch*: hàm được tự do làm hỏng. `R4–R11` là *callee-saved*: hàm nào dùng phải `PUSH` ở đầu và `POP` ở cuối. `LR` giữ địa chỉ trả về (`BL` ghi vào LR, hàm lá thoát bằng `BX LR`); `SP` luôn căn 8 byte tại biên giới hàm. Đây là lý do `fib` biên dịch ở -O2 mở đầu bằng `stmdb sp!, {r4–r9, sl, fp, lr}`: dùng nhiều thanh ghi callee-saved.

**Pipeline 3 tầng và chi phí lệnh (Cortex-M4, theo Technical Reference Manual):** `ADD/AND/MOV...` 1 chu kỳ; `LDR/STR` 2 chu kỳ (1 nếu các lệnh nạp/lưu liền kề được pipeline); `MUL` 1; `SDIV/UDIV` 2–12 chu kỳ tùy giá trị; nhánh *không* rẽ 1 chu kỳ, nhánh *rẽ* `1 + P` với P (1–3) là phí nạp lại pipeline. Các con số này chỉ cho biết bậc độ lớn; thời gian thật còn phụ thuộc wait state flash và cache (Mục 3.3). Cách đúng để biết là *đo* bằng DWT.

### 3.3. Phân cấp bộ nhớ

| Cấp | Tốc độ | Dung lượng | Ví dụ STM32F446 |
|---|---|---|---|
| Register | 1 chu kỳ | ~16 từ | R0–R12 |
| Cache / TCM | 1–2 chu kỳ | KB | M7 có I/D-cache, TCM; F446 (M4) không có cache trong lõi nhưng có ART Accelerator (prefetch + bộ đệm lệnh/dữ liệu nhỏ cho flash) |
| SRAM | 1+ chu kỳ | 128 KB | SRAM1/SRAM2 |
| Flash | nhiều wait state | 512 KB | Có ART + wait state theo tần số |
| Ngoài (QSPI, FMC) | chậm | MB–GB | |

**Chi phí truy cập bộ nhớ thực tế trên F446.** CPU có thể chạy tới 180 MHz nhưng flash chỉ đọc nhanh hơn 30 MHz mỗi bước nếu thêm **wait state**: ở 2.7–3.6 V, 0 WS tới 30 MHz, 1 WS tới 60 MHz, 2 WS tới 90 MHz, 3 WS tới 120 MHz, 4 WS tới 150 MHz, 5 WS tới 180 MHz (đọc bảng chính xác trong RM0390). Nghĩa là ở 180 MHz mỗi lần đọc flash tốn 6 chu kỳ nếu không có gì bù. **ART Accelerator** (Adaptive Real-Time) bù lại: *prefetch* lệnh kế, *bộ đệm lệnh* (~1 KB) giữ các vòng lặp, và bộ đệm dữ liệu rất nhỏ cho hằng. Nhờ đó vòng lặp nhỏ chạy gần 0 WS. Bật/tắt qua `FLASH->ACR` (`PRFTEN`, `ICEN`, `DCEN`); quên bật là một nguyên nhân làm firmware chạy chậm hơn 3–6 lần mà không báo lỗi.

Do đó **thời gian chạy một đoạn code F4 không cố định**: khác nhau tùy code ở đâu trong flash (trúng/trượt ART), vòng lặp có nằm trọn trong cache hay không, và DMA có tranh bus hay không. Với yêu cầu tất định (vòng điều khiển), người ta chạy hàm quan trọng từ SRAM hoặc dùng TCM (chip M7), và luôn đo ở trường hợp xấu nhất (Module 16).

**Bộ nhớ F446:** Flash 512 KiB ở 0x0800_0000; SRAM 128 KiB: SRAM1 112 KiB ở 0x2000_0000 và SRAM2 16 KiB ở 0x2001_C000 (liền nhau). Không có CCM RAM (khác F405/407) nên không có vùng riêng cho core.

### 3.4. Bus và memory-mapped I/O

- **Address bus** chọn ô nhớ; **data bus** mang dữ liệu; **control bus** (đọc/ghi, clock).
- **Memory-mapped I/O:** thanh ghi ngoại vi nằm trong cùng không gian địa chỉ với RAM; đọc/ghi địa chỉ đó là điều khiển phần cứng. Cortex-M không có lệnh I/O riêng như x86 (`IN/OUT`).

**Bản đồ bộ nhớ F446 (rút gọn).**

| Vùng | Địa chỉ | Ghi chú |
|---|---|---|
| Code/alias boot | 0x0000_0000 | tùy chân BOOT: gương của flash, system memory hoặc SRAM |
| Flash | 0x0800_0000 – 0x0807_FFFF | 512 KiB |
| SRAM1 / SRAM2 | 0x2000_0000 / 0x2001_C000 | 112 + 16 KiB |
| APB1 | 0x4000_0000 | TIM2–7, USART2/3, I2C, SPI2/3... |
| APB2 | 0x4001_0000 | TIM1/8, USART1/6, ADC, SPI1... |
| AHB1 | 0x4002_0000 | GPIOA = 0x4002_0000, RCC = 0x4002_3800, DMA1/2 |
| AHB2 | 0x5000_0000 | USB OTG FS |
| Cortex-M4 private | 0xE000_0000 | SysTick 0xE000_E010, NVIC 0xE000_E100, SCB 0xE000_ED00, DWT 0xE000_1000 |

Địa chỉ có thể lấy từ `stm32f446xx.h` (ví dụ `GPIOA_BASE`). Tính nhanh địa chỉ thanh ghi: `base + offset` (ODR = 0x4002_0000 + 0x14 = 0x4002_0014).

**Khác với RAM, thanh ghi có tác dụng phụ.** Đọc thanh ghi trạng thái có thể *xóa cờ* (ví dụ đọc `USART->SR` rồi `DR` xóa cờ lỗi); ghi `1` vào vài bit để *xóa* (write-1-to-clear), ghi `0` không làm gì; một số bit chỉ đọc, một số ghi một lần. Hệ quả: (1) debugger "đọc thử" thanh ghi trong lúc debug có thể làm mất cờ và đổi hành vi chương trình; (2) `reg |= bit` (đọc-sửa-ghi) có thể vô tình ghi `1` vào các bit w1c khác đang bật và xóa chúng; (3) không dùng thanh ghi như biến nhớ thông thường.

**Bit-banding** (Cortex-M3/M4): vùng 0x2200_0000 (SRAM) và 0x4200_0000 (ngoại vi) ánh xạ *từng bit* sang một từ 32 bit; ghi 0/1 vào địa chỉ alias thay đổi đúng một bit một cách nguyên tử. Hữu ích để tránh đọc-sửa-ghi, nhưng không có trên M7 và M0, nên code portable dùng BSRR (Module 09) hoặc lệnh nguyên tử.

### 3.5. Polling và interrupt

| | Polling | Interrupt |
|---|---|---|
| Cách làm | CPU liên tục hỏi cờ trạng thái | Phần cứng báo CPU khi có sự kiện |
| Latency | Phụ thuộc chu kỳ hỏi | Vài chục chu kỳ (Module 10) |
| CPU load | Cao, lãng phí | Chỉ khi có sự kiện |
| Độ phức tạp | Đơn giản | Phải xử lý race, shared data |

**Con số cho thấy vì sao polling thường quá đắt.** UART 115200 baud, 10 bit/byte: một byte mỗi 86.8 µs; CPU 180 MHz có 15 600 chu kỳ giữa hai byte. Polling bận chiếm 100% CPU chỉ để đợi; ngắt tốn chừng 12–16 chu kỳ vào và ra cộng thân hàm (vài trăm chu kỳ mỗi byte → vài % CPU); DMA (Module 11A) xử lý không cần CPU cho từng byte. Ở 3 Mbaud, ngắt mỗi byte đã tiêu hơn nửa CPU, nên phải dùng DMA.

**Polling không xấu.** Ví dụ chờ cờ sẵn sàng sau khi ghi một thanh ghi (vài chu kỳ), đọc ADC một mẫu duy nhất, hoặc khởi động khi chưa bật ngắt, đều dùng polling hợp lý; luôn kèm **timeout** để không treo mãi. Mô hình phổ biến nhất: ISR ngắn gom dữ liệu vào buffer và đặt cờ, vòng lặp chính/task xử lý (Module 10, 14). Khi rảnh, CPU vào `WFI` (chờ ngắt) để tiết kiệm điện (Module 18).

## 4. Deep Dive

### 4.1. Pipeline và hazard

Khi lệnh sau cần kết quả của lệnh trước (data hazard) hoặc rẽ nhánh đổi PC (control hazard) pipeline phải đợi hoặc xả. Cortex-M có dự đoán nhánh đơn giản; M7 có dự đoán nhánh động. Hệ quả cho firmware: thời gian chạy của đoạn code phụ thuộc vào flash wait state, cache, nhánh; đo bằng chu kỳ thật (DWT, Module 16).

**Ví dụ hazard.** `LDR r1,[r0]` rồi ngay sau là `ADD r2,r1,r1`: lệnh cộng cần `r1` mà dữ liệu chưa về. Với pipeline đơn giản của M4, `LDR` mất thêm chu kỳ nên `ADD` phải đợi (stall); xếp lệnh độc lập chen vào giữa (compiler làm tự động ở `-O2`) che được độ trễ. *Rẽ nhánh:* khi `BNE` rẽ, các lệnh đã nạp sẵn phía sau bị bỏ, pipeline nạp lại từ địa chỉ mới, mất 1–3 chu kỳ. Vòng lặp càng ngắn thì phí nhánh càng chiếm tỉ lệ lớn: vòng 4 lệnh có phí nhánh vào cỡ 1/3 thời gian. Giải pháp: *unroll* (mở vòng lặp, tốn code) hoặc dùng lệnh điều kiện `IT` thay nhánh ngắn.

**Hệ quả với firmware:** bài toán "chu kỳ mỗi vòng lặp" không có đáp án một số; luôn là khoảng, phụ thuộc vào wait state, cache và nhánh. Vì vậy so sánh hiệu năng phải đo trên cùng điều kiện và lặp nhiều lần (lab 05.5).

### 4.2. Bus matrix và tranh chấp

CPU và DMA cùng truy cập RAM/ngoại vi qua bus matrix; arbitration (round-robin theo master) làm chậm CPU khi DMA hoạt động mạnh (Module 18).

**Cấu trúc bus matrix và cách tranh chấp.** Trên F446 có nhiều *master* (CPU qua I-Code/D-Code/System, DMA1, DMA2, ...) và nhiều *slave* (flash, SRAM1, SRAM2, AHB/APB bridges). Matrix cho phép các cặp master–slave *khác nhau* chạy song song (CPU lấy lệnh từ flash trong khi DMA chép vào SRAM); khi hai master cùng đến một slave thì **trọng tài (round-robin)** luân phiên, nên CPU chậm đi vài chu kỳ mỗi lần. Hệ quả thực tế: đặt buffer DMA ở SRAM2 và biến CPU hay dùng ở SRAM1 giúp giảm xung đột.

**Cầu APB.** Ngoại vi nằm sau cầu AHB→APB với xung chậm hơn (APB1 ≤ 45 MHz, APB2 ≤ 90 MHz trên F446). Một lệnh `STR` vào thanh ghi ngoại vi tốn nhiều chu kỳ hơn ghi SRAM, và lệnh ghi có thể được *đưa vào bộ đệm ghi* (posted write): CPU chạy tiếp trước khi giá trị thật sự tới ngoại vi. Bẫy kinh điển: trong ISR, xóa cờ ngắt của ngoại vi rồi thoát ngay; vì ghi chưa xong, CPU thấy cờ vẫn còn và vào lại ISR một lần nữa. Cách khắc phục: đọc lại thanh ghi sau khi xóa, hoặc thêm `__DSB()` (Module 06, 10).

### 4.3. Bảo vệ bộ nhớ

MPU cho phép chia vùng với quyền (read/write/execute, privileged/unprivileged); lỗi truy cập sinh MemManage fault (Module 06, 10).

**MPU ở mức khái niệm.** MPU của Cortex-M4 chia bộ nhớ thành tối đa 8 vùng, mỗi vùng có địa chỉ cơ sở, kích thước (lũy thừa của 2), quyền (đọc/ghi/thực thi; privileged/unprivileged) và thuộc tính. Truy cập vi phạm gây *MemManage fault*. Công dụng: chặn ghi vào flash/code, chặn thực thi từ SRAM (an toàn), phát hiện tràn stack bằng một "vùng cấm" ở đáy stack, cô lập task trong RTOS. MPU không có sẵn ở mọi chip (M0 thường không có), và mặc định tắt.

### 4.4. Đọc assembly: ví dụ

C:

```c
uint32_t sum(const uint8_t *a, uint32_t n) { uint32_t s = 0; for (uint32_t i = 0; i < n; i++) s += a[i]; return s; }
```

`-O0` (rút gọn): lưu tham số vào stack, mỗi vòng nạp lại `i`, `n` từ stack. `-O2`: giữ trong register, vòng lặp ~4 lệnh (`LDRB`, `ADD`, `CMP`, `BNE`) và có thể unroll. Dùng `arm-none-eabi-objdump -d -S` để xem.

**Bản dịch thực tế (arm-none-eabi-gcc 13, `-mcpu=cortex-m4 -mthumb`).** `-O0`: vòng lặp bên trong gồm 15 lệnh, trong đó 8 lệnh `ldr/str` truy cập stack (cho `a`, `i`, `s`, `n`) cộng 1 lệnh đọc `a[i]`, vì mỗi biến sống trong bộ nhớ.

```asm
sum:                           ; -O0 (đoạn thân vòng lặp)
  14: ldr  r2, [r7, #4]        ; nạp con trỏ a
  16: ldr  r3, [r7, #8]        ; nạp i
  18: add  r3, r2              ; a + i
  1a: ldrb r3, [r3, #0]        ; a[i]
  1c: mov  r2, r3
  1e: ldr  r3, [r7, #12]       ; nạp s
  20: add  r3, r2              ; s + a[i]
  22: str  r3, [r7, #12]       ; lưu s
  24: ldr  r3, [r7, #8]
  26: adds r3, #1              ; i++
  28: str  r3, [r7, #8]
  2a: ldr  r2, [r7, #8]        ; điều kiện: i < n
  2c: ldr  r3, [r7, #0]
  2e: cmp  r2, r3
  30: bcc.n 14
```

`-O2`: thân vòng lặp còn đúng 4 lệnh, mọi biến nằm trong thanh ghi, con trỏ tự tăng (`ldrb.w r2, [r3, #1]!`: nạp byte *và* tăng địa chỉ):

```asm
sum:                           ; -O2
   0: cbz  r1, 14              ; n == 0 → trả 0
   2: subs r3, r0, #1          ; r3 = a - 1 (bù cho tăng trước)
   4: add  r1, r3              ; r1 = địa chỉ kết thúc
   6: movs r0, #0              ; s = 0
   8: ldrb.w r2, [r3, #1]!     ; r2 = *++p
   c: cmp  r3, r1
   e: add  r0, r2              ; s += r2
  10: bne.n 8
  12: bx   lr
```

Ước lượng thô: `-O0` mất khoảng 9 truy cập bộ nhớ và ~20 chu kỳ mỗi phần tử; `-O2` chỉ ~5–6 chu kỳ mỗi phần tử (1 `LDRB` 2 chu kỳ + 3 lệnh + phí nhánh). Giải thích "vì sao -O2 nhanh hơn" trong lab 05.1 nên dựa vào hai bảng này: ít truy cập bộ nhớ, giữ biến trong thanh ghi, bỏ prologue/epilogue (hàm lá không cần `push r7`/`mov r7, sp`).

**Prologue/epilogue.** `-O0`: `push {r7}; sub sp, #20; add r7, sp, #0` mở khung stack, `r7` làm frame pointer, rồi `adds r7, #20; mov sp, r7; pop {r7}; bx lr` dọn dẹp. `-O2` bỏ hết vì hàm không cần stack. Hàm lớn hơn như `fib` ở `-O2` đẩy 9 thanh ghi (`stmdb sp!, {r4-r9, sl, fp, lr}`) và có thể *lớn hơn* bản `-O0` (compiler mở rộng đệ quy); nên `-O2` không chắc nhỏ hơn: dùng `-Os` khi quan tâm kích thước.

## 5. STM32 Implementation

Chạy trên F446 qua GDB:

```gdb
(gdb) monitor reset halt
(gdb) layout asm            # hoặc: disassemble /s main
(gdb) stepi                 # đi từng lệnh máy
(gdb) info registers r0 r1 sp lr pc xpsr
(gdb) x/8i $pc
```

**Cách đọc phiên GDB:** `stepi` chạy đúng một lệnh máy; sau mỗi bước `info registers` cho thấy `pc` tăng 2 hoặc 4 (lệnh Thumb 16 hoặc 32 bit), `lr` đổi sau `bl`, `sp` giảm sau `push`/`sub sp`. Bit 0 của `pc`/`lr` luôn là 1 trong địa chỉ hàm (cờ Thumb); GDB hiển thị địa chỉ đã bỏ bit này nhưng `bx` cần bit đó. Nếu `xpsr` bit 24 (T) bằng 0, CPU đang cố vào chế độ ARM và sẽ HardFault (Module 06, 10).

## 6. Register-level Implementation

Ghi thanh ghi ngoại vi bằng con trỏ volatile và xem lệnh sinh ra:

```c
#define GPIOA_ODR (*(volatile uint32_t *)0x40020014u)
void led_on(void) { GPIOA_ODR |= (1u << 5); }
```

Assembly (xấp xỉ): `LDR r3,=0x40020014; LDR r2,[r3]; ORR r2,r2,#32; STR r2,[r3]` — đọc-sửa-ghi, **không atomic**. Dùng BSRR để ghi atomic (Module 09).

Biên dịch đoạn trên ở `-O2` cho đúng ba lệnh đọc-sửa-ghi như đã nêu, trong khi dùng BSRR chỉ cần một lệnh ghi:

```asm
led_on:        ; GPIOA_ODR |= (1u << 5)         led_on_bsrr:   ; GPIOA_BSRR = (1u << 5)
  ldr  r2, =0x40020000                          ldr  r3, =0x40020000
  ldr  r3, [r2, #20]   ; đọc ODR                movs r2, #32
  orr  r3, r3, #32     ; sửa                    str  r2, [r3, #24]   ; ghi BSRR
  str  r3, [r2, #20]   ; ghi ODR                bx   lr
  bx   lr
```

Nếu ngắt chen giữa `ldr` và `str` và ISR đổi một chân khác trên cùng GPIO, thay đổi đó bị ghi đè khi `str` hoàn tất. `BSRR` là thanh ghi chỉ ghi, mỗi bit 1 tác động đúng một chân (bit 0–15 set, 16–31 reset) nên *không có đọc-sửa-ghi* và an toàn với ngắt.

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

**Gợi ý thực hiện từng lab:**

- *05.1:* biên dịch với `arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -O0 -c` rồi `-O2`, xem bằng `arm-none-eabi-objdump -d`. Đếm: số lệnh, số truy cập bộ nhớ, kích thước (`size`). Ví dụ `sum`: 15 lệnh trong vòng lặp ở `-O0`, 4 ở `-O2`.
- *05.2:* trước mỗi `stepi`, viết dự đoán `r0`, `sp`, `lr`, `pc`; sau đó so với `info registers`. Chú ý `bl` ghi `lr = địa chỉ lệnh kế | 1`, `push` giảm `sp` 4 byte mỗi thanh ghi.
- *05.3:* điền bảng bản đồ bộ nhớ từ RM0390 (mục Memory map) và đối chiếu với `stm32f446xx.h`; kiểm bằng `x/wx` địa chỉ GPIOA->ODR.
- *05.4:* trên host dùng `fake_gpioa` (Module 02); trên board `monitor mww 0x40020014 0x20` hoặc `set *(uint32_t*)0x40020014 = 0x20` rồi xem LED. Bật clock GPIOA (`RCC->AHB1ENR`) và đặt PA5 là output *trước*, nếu không ghi ODR không có tác dụng.
- *05.5:* mỗi cấu hình đo ≥ 10 lần, ghi min/max; so sánh `-O0` với `-O2` và bật/tắt ART (`FLASH->ACR`). Số chu kỳ tất định trên bản chạy từ SRAM; chênh lệch giữa các lần đo trên flash cho thấy ảnh hưởng của cache và nhánh.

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

### Câu hỏi tự kiểm tra

1. *Vì sao `ADDS r0, r1, r2` khác `ADD r0, r1, r2` ở Cortex-M?* `ADDS` cập nhật cờ N,Z,C,V; `ADD` (bản 32 bit Thumb-2) không.
2. *Hàm nhận bốn tham số `a, b, c, d` và trả `uint32_t`. Chúng nằm ở đâu?* `a`–`d` ở `R0`–`R3`; trả ở `R0`.
3. *F446 chạy 180 MHz. Đọc flash không ART mỗi lần mất bao nhiêu chu kỳ?* 6 (5 wait state + 1).
4. *Địa chỉ `GPIOA->BSRR`?* `0x4002_0000 + 0x18 = 0x4002_0018`.
5. *Vì sao `PORT |= bit` không an toàn nếu ISR cũng ghi PORT?* Đọc-sửa-ghi 3 lệnh; ngắt xen giữa làm mất thay đổi của ISR.
6. *ISR xóa cờ ngắt rồi thoát, nhưng ISR bị gọi lại ngay. Nghi ngờ gì?* Ghi vào ngoại vi (qua APB) đến trễ nên cờ chưa xóa khi thoát; thêm `__DSB()` hoặc đọc lại thanh ghi.

