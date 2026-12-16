# Module 06. ARM Architecture – Cortex-M

> **Track:** Core · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 05

## 0. Module Info

**Deliverable:** sơ đồ stack frame khi xảy ra exception (xác minh bằng GDB); 3 hàm assembly có unit test gọi từ C.

**Tiêu chí đạt:**
- Vẽ đúng 8 từ của stack frame tự động (R0–R3, R12, LR, PC, xPSR) và địa chỉ của từng từ so với SP trong GDB.
- Giải thích giá trị EXC_RETURN quan sát được (0xFFFFFFF9, 0xFFFFFFFD, 0xFFFFFFE9…).
- 3 hàm assembly (ví dụ `add3`, `memcpy_words`, `count_ones`) gọi từ C đúng ABI (AAPCS), test pass.

## 1. Learning Objectives

1. Mô tả họ Cortex-M, chọn lõi theo yêu cầu.
2. Biết các register và vai trò: R0–R12, SP (MSP/PSP), LR, PC, xPSR, PRIMASK, FAULTMASK, BASEPRI, CONTROL.
3. Đọc assembly Thumb-2 và viết hàm assembly đơn giản theo AAPCS.
4. Giải thích exception model: entry, return, stacking, priority.
5. Hiểu chế độ privileged/unprivileged, MPU.

## 2. Prerequisites

Module 05 (CPU, assembly cơ bản, GDB).

## 3. Core Theory

### 3.1. Họ Cortex-M

| Core | Kiến trúc | Đặc điểm chính | Dòng STM32 tiêu biểu |
|---|---|---|---|
| Cortex-M0/M0+ | ARMv6-M | Tập lệnh tối giản, chi phí và công suất thấp | C0, F0, G0, L0 |
| Cortex-M3 | ARMv7-M | Thumb-2 đầy đủ, chia phần cứng, bit-banding | F1, F2, L1 |
| Cortex-M4 | ARMv7E-M | Lệnh DSP/SIMD, FPU tùy chọn | F3, F4, G4, L4, WB |
| Cortex-M7 | ARMv7E-M | Pipeline 6 tầng superscalar, cache, TCM, FPU | F7, H7 |
| Cortex-M23 | ARMv8-M Baseline | Như M0+, thêm TrustZone tùy chọn | Ít gặp |
| Cortex-M33 | ARMv8-M Mainline | DSP, FPU, TrustZone tùy chọn | L5, U5, H5 |
| Cortex-M55 | ARMv8.1-M | Helium (MVE) | N6 |
| Cortex-M85 | ARMv8.1-M | Hiệu năng cao nhất dòng M | Tham khảo |

**Chọn core nào, vì sao khác nhau.** Khác biệt lớn nhất quyết định code của bạn: (1) *tập lệnh*: M0/M0+ chỉ có Thumb-1 (phần lớn lệnh 16 bit, ít lệnh phức tạp, không có lệnh chia phần cứng); M3/M4/M7 có Thumb-2 đầy đủ, `SDIV/UDIV`, bit-field (`UBFX`, `BFI`), `IT` block; (2) *DSP/SIMD*: M4/M7 có lệnh nhân-cộng 16 bit song song và số học bão hòa (`SMLAD`, `QADD`, `SSAT`), tốt cho lọc (Module 12A); (3) *FPU*: M4F có FPU single precision (FPv4-SP); M7 có thể có double (FPv5); (4) *bộ nhớ nhanh*: M7 có cache và TCM, M4/M3 không có; (5) *ARMv8-M*: thêm TrustZone (tách thế giới Secure/Non-secure) và lệnh mới.

Hiệu năng tham khảo do ARM công bố (DMIPS/MHz): M0+ ≈ 0.9, M3 ≈ 1.25, M4 ≈ 1.25, M7 ≈ 2.1. Nghĩa là M7 ở cùng xung nhanh gấp ~1.7 lần M4 nhờ superscalar (xử lý hai lệnh một chu kỳ khi có thể) và cache. Nhưng với dòng điều khiển I/O đơn giản, M0+ ở 48 MHz đã dư; chọn core theo *bài toán*: DSP/điều khiển động cơ → M4F; xử lý nặng, đồ họa, mã hóa → M7; IoT tiết kiệm → M0+/M33; cần bảo mật phần cứng → M33.

**Compile theo core.** `-mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16` cho F446. Dùng sai (ví dụ build cho M0 rồi chạy lên M4) vẫn chạy nhưng không dùng lệnh nhanh; ngược lại (build lệnh M4 chạy trên M0) gây HardFault vì lệnh không tồn tại.

### 3.2. Register

| Register | Vai trò |
|---|---|
| R0–R3 | Đối số/giá trị trả về, caller-saved (AAPCS) |
| R4–R11 | Callee-saved: hàm phải lưu và khôi phục nếu dùng |
| R12 (IP) | Scratch |
| R13 (SP) | MSP (main) hoặc PSP (process); chọn bằng CONTROL.SPSEL |
| R14 (LR) | Địa chỉ trả về; trong exception chứa EXC_RETURN |
| R15 (PC) | Địa chỉ lệnh kế |
| xPSR | APSR (cờ N,Z,C,V,Q) + IPSR (số exception đang chạy) + EPSR (bit T) |
| PRIMASK / FAULTMASK / BASEPRI | Che ngắt (Module 10) |
| CONTROL | nPRIV (đặc quyền), SPSEL (chọn stack) |

Bit T luôn = 1 trên Cortex-M (chỉ có Thumb). Địa chỉ nhảy phải có bit 0 = 1 (Thumb); vì vậy giá trị trong vector table là địa chỉ hàm | 1.

**Hai chế độ và hai stack.** Cortex-M có hai *chế độ thực thi*: **Thread** (code bình thường) và **Handler** (đang xử lý exception, luôn privileged); và hai *mức quyền* ở Thread mode (privileged/unprivileged, bit `CONTROL.nPRIV`). Có hai con trỏ stack cho `R13`: **MSP** (Main) và **PSP** (Process); bit `CONTROL.SPSEL` chọn cái nào dùng ở Thread mode (Handler mode luôn dùng MSP). Ghép lại thành bảng:

| CONTROL | Thread mode | Handler mode |
|---|---|---|
| `0b00` (mặc định sau reset) | privileged, dùng MSP | privileged, MSP |
| `0b10` | privileged, dùng PSP | privileged, MSP |
| `0b11` | unprivileged, dùng PSP | privileged, MSP |

Lý do có PSP: RTOS cho mỗi task một stack riêng qua PSP (mỗi lần đổi task chỉ thay giá trị PSP), còn kernel và ISR luôn dùng MSP; nhờ đó tràn stack của một task không làm hỏng stack ISR, và dung lượng MSP cần ít hơn.

**Thanh ghi đặc biệt và cách truy cập.** Truy cập bằng `MRS Rd, SPECREG` / `MSR SPECREG, Rn`, hoặc CMSIS (`__get_PRIMASK()`, `__set_BASEPRI(x)`, `__get_xPSR()`).

- **PRIMASK** bit 0 = 1 che mọi ngắt có thể che (trừ NMI, HardFault): `__disable_irq()` ghi vào đây.
- **BASEPRI** che các ngắt có ưu tiên *số ≥ giá trị* (tức ưu tiên thấp hơn hoặc bằng); đặt 0 để tắt cơ chế. Dùng cho đoạn găng cần chặn một số ngắt nhưng vẫn cho ngắt khẩn cấp (RTOS dùng để bảo vệ cấu trúc kernel).
- **FAULTMASK** che luôn cả HardFault (trừ NMI); dùng rất hạn chế.
- **xPSR** gồm ba phần chồng nhau: `APSR` (bit 31–27: N, Z, C, V, Q; Q là cờ bão hòa dính của lệnh DSP), `IPSR` (bit 8–0: số exception đang xử lý, 0 nếu ở Thread mode), `EPSR` (bit 24 = T). `IPSR ≠ 0` cho biết đang ở trong ISR; nhưng cũng là cách đáng tin để một hàm hỏi "tôi có đang trong ngắt không".

### 3.3. Thumb-2

Lệnh 16 bit và 32 bit trộn lẫn, mật độ code cao. Ví dụ: `MOVS r0,#1`, `LDR r1,[r0,#4]`, `ADDS`, `B`, `BL`, `PUSH {r4,lr}`, `POP {r4,pc}`. Hậu tố `S` cập nhật cờ.

**Những điểm đáng biết để đọc assembly M4.**

- **Toán hạng dịch bit "miễn phí"**: `add r0, r1, r2, lsl #2` làm `r0 = r1 + (r2 << 2)` trong một lệnh; compiler dùng cho truy cập mảng 32 bit (`ldr r0, [r0, r1, lsl #2]` = `a[i]`).
- **Chế độ địa chỉ có tự tăng**: `ldr r3, [r1], #4` (nạp rồi tăng r1 thêm 4) là cách duyệt mảng một lệnh; `ldrb.w r2, [r3, #1]!` tăng *trước* rồi nạp (đã gặp ở Module 05).
- **Hằng số lớn**: không nhét vừa lệnh 16/32 bit thì dùng `MOVW/MOVT` (hai nửa 16 bit) hoặc literal pool (`ldr r3, =0x40020000`).
- **Lệnh trường bit**: `UBFX r0, r0, #5, #3` trích 3 bit từ vị trí 5; `BFI r0, r1, #5, #3` chèn 3 bit; `RBIT`, `CLZ`, `REV` đảo bit/đếm số 0 đầu/đảo byte. Đã kiểm: GCC biên dịch `(x >> 5) & 7` thành đúng một `ubfx`, `(r & ~(7<<5)) | ((v&7)<<5)` thành một `bfi`, `__builtin_clz` thành một `clz`, và phép nhân 32×32→64 thành một `umull`. Đây là lý do code C viết sạch cho thanh ghi thường sinh ra mã gọn.
- **`IT` block**: `cmp r0, r1; it cc; movcc r0, r1` thay một nhánh bằng thực thi có điều kiện; không có phí xả pipeline (ví dụ `max(a,b)`).
- **Hậu tố `S` và `.w`**: `adds` (16 bit) đặt cờ; `add` 16 bit giữa các thanh ghi cao không đặt cờ; `.w` ép dạng 32 bit khi giá trị không vừa.

### 3.4. Exception model

Khi một exception/ngắt được chấp nhận, phần cứng tự động đẩy 8 từ lên stack đang dùng:

```
  địa chỉ cao
  [SP+28] xPSR
  [SP+24] PC (địa chỉ lệnh quay lại)
  [SP+20] LR
  [SP+16] R12
  [SP+12] R3
  [SP+ 8] R2
  [SP+ 4] R1
  [SP+ 0] R0   ← SP sau khi stacking
  địa chỉ thấp
```

Rồi nạp LR = EXC_RETURN, PC = vector, bật chế độ Handler, dùng MSP. Với FPU và lazy stacking, frame mở rộng thêm S0–S15, FPSCR (26 từ).

| EXC_RETURN | Quay về |
|---|---|
| 0xFFFFFFF1 | Handler mode, dùng MSP |
| 0xFFFFFFF9 | Thread mode, dùng MSP |
| 0xFFFFFFFD | Thread mode, dùng PSP |
| 0xFFFFFFE1/E9/ED | Như trên nhưng có frame FPU mở rộng |

Return = nạp EXC_RETURN vào PC (qua `BX LR` hoặc `POP {pc}`); phần cứng pop frame.

**Chuỗi sự kiện khi một ngắt xảy ra** (M3/M4, bộ nhớ zero wait state):

1. *Pending:* ngoại vi đặt cờ, NVIC đặt bit pending cho ngắt tương ứng.
2. *Chấp nhận:* nếu ưu tiên cao hơn mức đang chạy và không bị che (`PRIMASK/BASEPRI`), CPU hoàn tất (hoặc hủy) lệnh hiện tại.
3. *Stacking:* phần cứng đẩy 8 từ (xPSR, PC, LR, R12, R3–R0) vào stack đang dùng, *song song* với việc đọc địa chỉ handler từ bảng vector.
4. *Vào handler:* `LR = EXC_RETURN`, `PC = địa chỉ handler`, chuyển sang Handler mode, dùng MSP; xPSR.IPSR = số exception.
5. *Chạy handler:* là hàm C bình thường. Vì phần cứng đã lưu `R0–R3, R12, LR, PC, xPSR` đúng theo AAPCS, compiler chỉ cần lưu `R4–R11` nếu dùng: **không cần `__attribute__((interrupt))` đặc biệt trên Cortex-M** (khác ARM7/AVR).
6. *Thoát:* `BX LR` hoặc `POP {..., PC}` với giá trị `EXC_RETURN` kích hoạt unstacking: phần cứng nạp lại 8 từ và quay về đúng chế độ/stack.

Tổng độ trễ vào ngắt là **12 chu kỳ** (cố định khi bộ nhớ không wait state), thoát khoảng 10–12 chu kỳ; ở 180 MHz đó là ~67 ns. Thực tế dài hơn khi flash có wait state hoặc handler nằm ngoài cache, nên latency tồi nhất phải đo (Module 10, 16).

**Giải mã `EXC_RETURN`.** `0xFFFFFFF9`: các bit cao toàn 1 đánh dấu "đây là mã quay về exception, không phải địa chỉ"; bit 4 = 1 (không có frame FPU); bit 3 = 1 (quay về Thread mode); bit 2 = 0 (dùng MSP); bit 0 = 1 (Thumb). Đổi bit 2 thành 1 (`0xFFFFFFFD`) quay về dùng PSP: đó là cơ sở của chuyển ngữ cảnh RTOS (Module 17). Bit 4 = 0 (`...E1/E9/ED`) báo frame mở rộng của FPU.

**Frame mở rộng (FPU).** Nếu FPU đang được dùng, frame thành 26 từ (thêm `S0–S15`, `FPSCR` và một ô đệm), chi phí thêm 16–17 chu kỳ. **Lazy stacking** (`FPCCR.LSPEN`) chỉ *dành chỗ* cho phần FPU và chỉ thực sự ghi `S0–S15` khi ISR dùng lệnh FPU lần đầu; vì thế ISR không dùng float không phải trả giá. Quy tắc thực tế: tránh float trong ISR thời gian thực, hoặc giữ ISR ngắn.

**Đọc frame trong GDB.** Ở `SysTick_Handler`, `x/8wx $sp` in theo thứ tự `R0, R1, R2, R3, R12, LR, PC, xPSR` (từ địa chỉ thấp lên cao). Từ thứ 7 (`SP+24`) là *địa chỉ lệnh bị ngắt* (bit 0 đã bị bỏ; có thể `info line *0x...`); từ thứ 8 là xPSR với bit 24 (T) = 1 nên giá trị thường có dạng `0x61000000` hoặc `0x21000000` (cờ N/Z/C/V khác nhau ở bit 31–28).

### 3.5. Privilege và MPU

- Thread mode có thể là privileged hoặc unprivileged (CONTROL.nPRIV); Handler mode luôn privileged.
- MPU (M3/M4: 8 vùng; M7: 8 hoặc 16): quyền truy cập theo vùng; vi phạm → MemManage fault. Dùng để bảo vệ stack (vùng guard), cấm thực thi từ RAM, cô lập task (Module 17, 23).

**Dùng MPU, ví dụ vùng guard.** Đặt một vùng 32 byte ở đáy stack, quyền *không truy cập*; khi stack tràn xuống vùng này, CPU phát MemManage fault thay vì lặng lẽ ghi đè biến. Các tham số cần chọn cho mỗi vùng: địa chỉ cơ sở (phải căn theo kích thước), kích thước (32 B đến 4 GB, lũy thừa của 2), quyền truy cập (`AP`: ví dụ privileged read/write và không truy cập cho unprivileged), thuộc tính bộ nhớ (cacheable/bufferable cho M7, device cho ngoại vi) và cờ `XN` (cấm thực thi). Bit-field chính xác của `MPU->RBAR/RASR` nằm trong PM0214 (Programming manual STM32 Cortex-M4). Bật MPU với `MPU->CTRL = ENABLE | PRIVDEFENA` (cho phép privileged dùng bản đồ mặc định ngoài các vùng đã cấu hình) và kết thúc bằng `__DSB(); __ISB();`.

**Hai cách tách quyền.** Chạy task ở unprivileged: không ghi được `SCB`, `NVIC`, `MPU`, SysTick; nếu cần dịch vụ hệ thống thì dùng `SVC` để vào Handler mode (privileged) rồi quay lại. Đây là nền tảng cho các RTOS an toàn (Module 17, 23).

## 4. Deep Dive

### 4.1. AAPCS (Procedure Call Standard)

- Đối số 1–4 trong R0–R3, còn lại trên stack; trả về trong R0 (R0:R1 nếu 64 bit).
- Stack căn 8 byte tại giao diện hàm công khai.
- Hàm dùng R4–R11 phải lưu/khôi phục.

**Ghép bốn bảng: ví dụ AAPCS khi gọi `foo(a, b, c, d, e)`** với tất cả `uint32_t`: `a→R0, b→R1, c→R2, d→R3`, `e` đẩy lên stack tại `[SP]` trước `BL`. Với tham số 64 bit, nó chiếm cặp thanh ghi *bắt đầu ở thanh ghi chẵn* (R0:R1 hoặc R2:R3); nếu `R1` còn trống thì bị bỏ qua. Cấu trúc nhỏ (≤ 4 byte) truyền qua thanh ghi, lớn hơn truyền con trỏ tới bản sao. Với `-mfloat-abi=hard`, tham số `float` đi vào `S0–S15` và kết quả `float` trả ở `S0` (không qua R0).

**Hàm lá và hàm không lá.** Hàm không gọi hàm khác (leaf) không cần lưu `LR`, kết thúc bằng `BX LR`. Hàm gọi hàm khác phải `PUSH {..., LR}` ở đầu và `POP {..., PC}` ở cuối (nạp luôn LR vào PC để quay về), nếu không `BL` bên trong sẽ ghi đè địa chỉ trả về và hàm quay sai chỗ.

### 4.2. Ví dụ hàm assembly

```asm
    .syntax unified
    .thumb
    .global add3
    .thumb_func
add3:                   @ uint32_t add3(uint32_t a, uint32_t b, uint32_t c)
    add r0, r0, r1
    add r0, r0, r2
    bx  lr

    .global count_ones
    .thumb_func
count_ones:             @ uint32_t count_ones(uint32_t x)
    movs r1, #0
1:  cbz  r0, 2f
    subs r2, r0, #1
    ands r0, r0, r2     @ xóa bit 1 thấp nhất (Kernighan)
    adds r1, r1, #1
    b    1b
2:  mov  r0, r1
    bx   lr
```

**Giải thích `count_ones` và các chỉ thị.** `.syntax unified` chọn cú pháp thống nhất ARM/Thumb; `.thumb` báo tập lệnh Thumb; `.global` xuất symbol để linker thấy; `.thumb_func` đánh dấu symbol là hàm Thumb nên địa chỉ của nó có bit 0 = 1 (nếu thiếu, `BL` tới hàm này làm CPU cố chuyển sang chế độ ARM và HardFault). Nhãn số `1:`/`2:` là nhãn cục bộ: `1b` là nhãn `1` *phía trước* (backward), `2f` là nhãn `2` *phía sau* (forward).

Thuật toán Kernighan: `x & (x − 1)` xóa bit 1 thấp nhất, nên số vòng lặp bằng số bit 1. Chạy tay `x = 0b1011`: vòng 1: `r2 = 0b1010`, `x = 0b1010`, đếm 1; vòng 2: `r2 = 0b1001`, `x = 0b1000`, đếm 2; vòng 3: `r2 = 0b0111`, `x = 0`, đếm 3; vòng 4: `cbz` thấy `r0 = 0` nhảy ra, `r0 = 3`. Dùng đúng thanh ghi scratch (`R0–R2`) nên không phá `R4–R11`, thỏa AAPCS. `cbz` chỉ nhảy *tiến* và chỉ dùng thanh ghi thấp. Đã kiểm: cả ba hàm (`add3`, `count_ones`, `memcpy_words`) biên dịch bằng `arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb`; `add3` thành hai lệnh 16 bit.

**`memcpy_words(dst, src, n)`** (gợi ý cho lab 06.3):

```asm
memcpy_words:
    cbz  r2, 2f              @ n == 0
1:  ldr  r3, [r1], #4        @ nạp, tăng src
    str  r3, [r0], #4        @ lưu, tăng dst
    subs r2, r2, #1
    bne  1b
2:  bx   lr
```

Có thể nhanh hơn với `LDMIA/STMIA` chép nhiều từ mỗi lệnh (dùng `R3–R6` nếu push/pop các thanh ghi callee-saved nó cần). Chú ý `dst` và `src` không được chồng nhau theo cách làm hỏng dữ liệu (khác `memmove`), và phải căn 4 byte.

**Chạy test cho assembly.** Hàm ARM không chạy được trên PC; test trên board bằng cách gọi từ `main`, ghi kết quả vào biến toàn cục và đọc bằng GDB, hoặc dùng QEMU (`qemu-system-arm`) nếu đã cài. Dù thế, logic của từng thuật toán nên được kiểm trước bằng bản C tương đương trên host để biết giá trị mong đợi.

### 4.3. Tail-chaining, late arrival (tóm tắt, chi tiết Module 10)

Cortex-M giảm latency bằng cách không pop/push lại frame khi có ngắt khác chờ (tail-chaining) và nhận ngắt ưu tiên cao hơn đến muộn trong lúc stacking (late arrival).

### 4.4. Hệ thống ngắt: NVIC và SysTick

NVIC nằm trong lõi; M3/M4 hỗ trợ tới 240 ngắt ngoài, mức ưu tiên 3–8 bit (STM32 dùng 4 bit = 16 mức). SysTick: bộ đếm 24 bit giảm dần, dùng làm tick hệ thống.

**Cấu hình ưu tiên (priority).** Mỗi ngắt có một byte ưu tiên nhưng STM32 chỉ cài 4 bit *cao*; giá trị `p` (0–15) nằm ở bit 7–4, nên `NVIC->IP[n] = p << 4` (CMSIS `NVIC_SetPriority` làm sẵn). **Số nhỏ = ưu tiên cao.** `PRIGROUP` chia 4 bit thành *preemption* (ngắt này có cắt ngang ngắt kia không) và *sub-priority* (chỉ phân xử khi cùng pending); đặt `NVIC_PRIORITYGROUP_4` (toàn bộ 4 bit là preemption, không sub) và giữ nguyên để tránh nhầm lẫn, như RTOS yêu cầu.

**SysTick cho tick 1 ms.** Bộ đếm 24 bit giảm dần từ `LOAD` về 0 rồi nạp lại và phát ngắt (exception số 15). Với `SystemCoreClock = 180 MHz`: `LOAD = 180000000/1000 − 1 = 179 999` (nhỏ hơn 2²⁴ = 16 777 216; giá trị lớn nhất cho chu kỳ ≈ 93 ms ở 180 MHz). Cấu hình bằng `SysTick_Config(SystemCoreClock / 1000)`, hàm đặt `LOAD`, ưu tiên thấp nhất và bật ngắt. Handler `SysTick_Handler` tăng một biến `volatile uint32_t tick`; đo khoảng thời gian bằng `(uint32_t)(now − start)` an toàn khi tràn (Module 01).

## 5. STM32 Implementation

Quan sát exception trên F446 bằng GDB:

```gdb
(gdb) break SysTick_Handler
(gdb) continue
(gdb) info registers sp lr pc xpsr
(gdb) x/8wx $sp        # stack frame tự động
(gdb) p/x $lr          # EXC_RETURN
```

## 6. Register-level Implementation

Đọc special register từ C bằng CMSIS:

```c
uint32_t sp = __get_MSP();
uint32_t ctrl = __get_CONTROL();
__set_PSP((uint32_t)task_stack_top);
__set_CONTROL(0x02);      // Thread mode dùng PSP
__ISB();
```

**Cẩn thận khi chuyển sang PSP.** Đoạn `__set_PSP(...); __set_CONTROL(0x02); __ISB();` đổi `SP` ngay giữa hàm. Mọi biến cục bộ mà compiler đã đặt trên MSP bây giờ *không thấy được* qua `SP` nữa; nếu hàm sau đó còn tham chiếu chúng theo `SP`, sẽ đọc sai. Cách an toàn: thực hiện trong một hàm riêng hoặc hàm `naked`/asm rồi gọi hàm entry mới (không quay lại), hoặc đảm bảo hàm này không dùng biến cục bộ sau lệnh. Phải đặt `PSP` trước (và `PSP` phải 8 byte căn, trỏ tới vùng RAM hợp lệ) rồi mới đổi `CONTROL`, và luôn kèm `ISB` để lệnh sau thấy `SP` mới.

Đọc ngược: để biết đang dùng stack nào, `__get_CONTROL() & 2`; để biết có đang trong ISR, `__get_IPSR() != 0`. Lệnh in ra (lab 06.4): `CONTROL`, `SP` (so với `MSP`/`PSP`), `IPSR` ở Thread mode và bên trong `SysTick_Handler`, và giải thích ba sự khác biệt.

Gọi hàm assembly từ C:

```c
extern uint32_t add3(uint32_t, uint32_t, uint32_t);
TEST_ASSERT_EQUAL_UINT32(6u, add3(1u, 2u, 3u));   // chạy test trên target hoặc QEMU
```

## 7. HAL/LL Comparison

Không áp dụng trực tiếp. So sánh: `NVIC_SetPriority` trong CMSIS với việc ghi trực tiếp vào `NVIC->IP[]`; kiểm tra số bit ưu tiên thực (`__NVIC_PRIO_BITS = 4`).

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 06.1 | Đọc assembly của 5 hàm C, gắn nhãn prologue/epilogue/AAPCS | Chú thích đầy đủ trên bản in objdump |
| 06.2 | Phân tích stack frame trong SysTick_Handler bằng GDB | Sơ đồ 8 từ khớp giá trị thật |
| 06.3 | Viết 3 hàm assembly (`add3`, `memcpy_words`, `count_ones`) | Test C pass, không phá R4–R11 |
| 06.4 | Chuyển Thread mode sang PSP; đo Handler vs Thread | In ra CONTROL, SP, IPSR |
| 06.5 | Thực hành debugger Cortex-M: breakpoint, watchpoint DWT, xem NVIC | Watchpoint dừng khi ghi biến, chụp màn hình |

**Gợi ý thực hiện từng lab:**

- *06.1:* in `objdump -d -S`, tô bốn màu: prologue (`push`, `sub sp`), epilogue (`pop`, `bx lr`), tham số (`R0–R3` lúc vào) và giá trị trả (`R0` trước khi thoát); đánh dấu thanh ghi callee-saved nào được lưu.
- *06.2:* đặt breakpoint ở dòng đầu `SysTick_Handler`, chạy `x/8wx $sp`, đối chiếu với `info registers` của *trước* ngắt (chạy lại và dừng ở main, ghi giá trị `r0–r3`, `r12`, `lr`); `PC` trong frame phải là địa chỉ lệnh sau chỗ bị ngắt.
- *06.3:* viết ba hàm trên, viết test C gọi chúng với ≥ 5 giá trị (kể cả 0 và `0xFFFFFFFF` cho `count_ones`), và kiểm tra các thanh ghi callee-saved không đổi (so `R4–R11` trước/sau bằng GDB).
- *06.4:* chuyển sang PSP trong một hàm riêng, in `CONTROL`, `SP`, `IPSR` ở Thread mode và trong ISR; kỳ vọng `CONTROL = 2` (hoặc 3 nếu hạ quyền), `IPSR = 0` ở Thread mode và 15 trong SysTick.
- *06.5:* `watch g_counter` đặt DWT comparator; kiểm tra bằng `info watchpoints`; xem `NVIC->ISER/ISPR/IABR` qua `x/4wx 0xE000E100` để thấy ngắt nào bật, pending, active.

## 9. Engineering Challenges

1. Viết trình in backtrace thô: duyệt stack tìm giá trị giống địa chỉ trong `.text` (giả sử không có frame pointer).
2. Chứng minh bằng thực nghiệm lazy stacking: đo thời gian vào ngắt khi FPU đã được dùng và chưa dùng.
3. Cấu hình MPU vùng guard dưới stack và gây tràn stack có chủ đích để sinh MemManage fault.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích register, EXC_RETURN, stack frame |
| L2 | Viết hàm assembly đúng ABI |
| L3 | Dùng GDB phân tích stack frame và trạng thái lõi |
| L4 | Bộ hàm assembly có test, tài liệu, tái sử dụng được |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *Trong ISR, `LR` thường bằng giá trị nào và nó nghĩa là gì?* `0xFFFFFFF9` (Thread mode, MSP) khi ngắt xảy ra lúc chương trình chính; `0xFFFFFFFD` nếu bị ngắt lúc đang dùng PSP.
2. *Phần cứng tự lưu những thanh ghi nào khi vào ngắt, và vì sao ISR là hàm C thường?* `R0–R3, R12, LR, PC, xPSR`; đúng phần caller-saved của AAPCS, còn `R4–R11` do compiler lưu nếu dùng.
3. *Vì sao địa chỉ trong bảng vector phải lẻ?* Bit 0 = 1 báo trạng thái Thumb; Cortex-M chỉ có Thumb, bit 0 = 0 gây HardFault.
4. *`BASEPRI = 0x40` che các ngắt nào (STM32, 4 bit ưu tiên)?* Các ngắt có priority số ≥ 4 (giá trị trong thanh ghi ≥ 0x40), tức ưu tiên thấp hơn hoặc bằng mức 4.
5. *SysTick 24 bit, SystemCoreClock 84 MHz. Chu kỳ tối đa?* `2²⁴/84e6 ≈ 0.2 s`.
6. *Gọi `f(uint64_t a, uint32_t b)`. `a` và `b` ở đâu?* `a` ở `R0:R1`, `b` ở `R2`.

