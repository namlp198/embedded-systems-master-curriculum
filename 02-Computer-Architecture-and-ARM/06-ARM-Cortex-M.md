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

### 3.3. Thumb-2

Lệnh 16 bit và 32 bit trộn lẫn, mật độ code cao. Ví dụ: `MOVS r0,#1`, `LDR r1,[r0,#4]`, `ADDS`, `B`, `BL`, `PUSH {r4,lr}`, `POP {r4,pc}`. Hậu tố `S` cập nhật cờ.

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

### 3.5. Privilege và MPU

- Thread mode có thể là privileged hoặc unprivileged (CONTROL.nPRIV); Handler mode luôn privileged.
- MPU (M3/M4: 8 vùng; M7: 8 hoặc 16): quyền truy cập theo vùng; vi phạm → MemManage fault. Dùng để bảo vệ stack (vùng guard), cấm thực thi từ RAM, cô lập task (Module 17, 23).

## 4. Deep Dive

### 4.1. AAPCS (Procedure Call Standard)

- Đối số 1–4 trong R0–R3, còn lại trên stack; trả về trong R0 (R0:R1 nếu 64 bit).
- Stack căn 8 byte tại giao diện hàm công khai.
- Hàm dùng R4–R11 phải lưu/khôi phục.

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

### 4.3. Tail-chaining, late arrival (tóm tắt, chi tiết Module 10)

Cortex-M giảm latency bằng cách không pop/push lại frame khi có ngắt khác chờ (tail-chaining) và nhận ngắt ưu tiên cao hơn đến muộn trong lúc stacking (late arrival).

### 4.4. Hệ thống ngắt: NVIC và SysTick

NVIC nằm trong lõi; M3/M4 hỗ trợ tới 240 ngắt ngoài, mức ưu tiên 3–8 bit (STM32 dùng 4 bit = 16 mức). SysTick: bộ đếm 24 bit giảm dần, dùng làm tick hệ thống.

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
