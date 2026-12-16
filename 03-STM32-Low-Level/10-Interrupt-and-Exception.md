# Module 10. Interrupt & Exception Handling

> **Track:** Core · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 09

## 0. Module Info

**Deliverable:** module event flag ISR → main có test race condition; HardFault handler lưu stacked PC/LR và các fault status register, đọc lại bằng GDB và chỉ ra đúng dòng code gây lỗi.

**Tiêu chí đạt:**
- Dự đoán đúng thứ tự thực thi của 3 ISR lồng nhau với priority group cho trước (bằng đo GPIO).
- Không mất sự kiện và không hỏng dữ liệu trong 10⁶ sự kiện ISR→main (kiểm tra bằng bộ đếm).
- Từ dump HardFault xác định đúng loại lỗi (UNDEFINSTR, IBUSERR, PRECISERR, DIVBYZERO...) và địa chỉ lệnh gây lỗi.

## 1. Learning Objectives

1. Phân biệt interrupt, exception, polling; hiểu vòng đời của một ngắt.
2. Cấu hình NVIC: enable, priority, grouping, pending.
3. Viết ISR đúng: ngắn, xóa cờ ngắt, không chặn.
4. Bảo vệ dữ liệu dùng chung giữa ISR và main (critical section, atomic, ring buffer).
5. Giải thích tail-chaining, late arrival, nested interrupt.
6. Chẩn đoán HardFault/MemManage/BusFault/UsageFault.

## 2. Prerequisites

Module 06 (exception model, stack frame), Module 09 (GPIO/EXTI).

## 3. Core Theory

### 3.1. Vòng đời của một ngắt

```
Sự kiện phần cứng → cờ pending (peripheral) → NVIC pending → (đủ priority) → CPU stacking 8 từ
→ nạp vector → ISR chạy → return (EXC_RETURN) → unstacking → tiếp tục
```

Latency tối thiểu Cortex-M4 ≈ 12 chu kỳ (stack + nạp vector), cộng wait state của flash/bus và thời gian chờ lệnh đang chạy (multi-cycle) hoàn tất.

### 3.2. Priority

- STM32 dùng 4 bit ưu tiên (16 mức), số **nhỏ = ưu tiên cao**.
- `AIRCR.PRIGROUP` chia 4 bit thành **preemption priority** (so sánh để lồng) và **subpriority** (chỉ phân xử khi cùng lúc pending).
- Chỉ preemption priority cao hơn mới ngắt được ISR đang chạy.
- Exception hệ thống: Reset −3, NMI −2, HardFault −1 (cố định); các exception còn lại cấu hình được.

| PRIGROUP (Cortex-M4, 4 bit) | Preemption | Sub |
|---|---|---|
| 3 (NVIC_PRIORITYGROUP_4) | 16 mức (4 bit) | 0 bit |
| 4 | 8 mức | 2 mức |
| 5 | 4 mức | 4 mức |

Khuyến nghị cho RTOS: dùng group 4 (toàn bộ preemption), không dùng subpriority (Module 17).

### 3.3. Che ngắt

| Register | Tác dụng |
|---|---|
| PRIMASK | Chặn mọi ngắt cấu hình được (`__disable_irq`) |
| FAULTMASK | Chặn cả HardFault (trừ NMI) |
| BASEPRI | Chặn ngắt có priority ≥ giá trị (số lớn hơn); FreeRTOS dùng |

### 3.4. Shared data và race condition

Race condition xảy ra khi kết quả phụ thuộc thứ tự thực thi: main đọc biến 32 bit trong khi ISR ghi dở (với biến 64 bit hoặc struct), hoặc `counter++` bị ngắt giữa đọc và ghi.

Giải pháp theo mức:
1. Biến 32 bit căn hàng, một bên ghi, một bên đọc: atomic (kèm `volatile`).
2. Struct/biến 64 bit: critical section (tắt ngắt ngắn) hoặc double-buffer với cờ.
3. Hàng đợi SPSC (ring buffer) giữa ISR và main.
4. Lệnh exclusive `LDREX/STREX` cho read-modify-write atomic.

### 3.5. Reentrancy

Hàm reentrant không giữ trạng thái toàn cục (hoặc bảo vệ nó); hàm thư viện như `printf`, `malloc` không reentrant → không gọi trong ISR.

## 4. Deep Dive

### 4.1. Tail-chaining, late arrival, nesting

- **Tail-chaining:** khi ISR kết thúc mà có ngắt khác pending, bỏ qua unstack/restack, vào ISR kế sau ≈ 6 chu kỳ.
- **Late arrival:** ngắt ưu tiên cao đến trong lúc đang stacking cho ngắt khác → nhận ngắt ưu tiên cao trước, không phải stack lại.
- **Nested:** ngắt ưu tiên cao hơn (preemption) có thể ngắt ISR đang chạy.

### 4.2. SVC và PendSV

- `SVC`: system call do phần mềm gọi (`svc #n`), đồng bộ.
- `PendSV`: ngắt ưu tiên **thấp nhất**, đặt pending bằng phần mềm; RTOS dùng để chuyển ngữ cảnh sau khi mọi ISR khác xong.

### 4.3. Fault

| Fault | Nguyên nhân thường gặp | Thanh ghi |
|---|---|---|
| HardFault | Fault không xử lý được hoặc fault bị vô hiệu | HFSR (FORCED, VECTTBL) |
| MemManage | Vi phạm MPU, XN | MMFSR trong CFSR, MMFAR |
| BusFault | Truy cập địa chỉ không hợp lệ | BFSR trong CFSR, BFAR |
| UsageFault | Lệnh không hợp lệ, chia 0 (nếu bật), truy cập không căn (nếu bật), ARM state | UFSR trong CFSR |

`CFSR` tại 0xE000ED28; `HFSR` 0xE000ED2C; `MMFAR` 0xE000ED34; `BFAR` 0xE000ED38. Cho phép các fault riêng và bẫy chia 0:

```c
SCB->SHCSR |= SCB_SHCSR_USGFAULTENA_Msk | SCB_SHCSR_BUSFAULTENA_Msk | SCB_SHCSR_MEMFAULTENA_Msk;
SCB->CCR   |= SCB_CCR_DIV_0_TRP_Msk;
```

### 4.4. Đọc stacked frame trong HardFault

```c
typedef struct { uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr; } stack_frame_t;

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "tst lr, #4      \n"      /* bit2 của EXC_RETURN: stack nào đã dùng */
        "ite eq          \n"
        "mrseq r0, msp   \n"
        "mrsne r0, psp   \n"
        "b hardfault_c   \n");
}

volatile uint32_t g_cfsr, g_hfsr, g_mmfar, g_bfar;
void hardfault_c(stack_frame_t *f)
{
    g_cfsr = SCB->CFSR; g_hfsr = SCB->HFSR; g_mmfar = SCB->MMFAR; g_bfar = SCB->BFAR;
    volatile uint32_t pc = f->pc, lr = f->lr;      /* đặt breakpoint ở đây */
    (void)pc; (void)lr;
    for (;;) { __BKPT(0); }
}
```

Trong GDB: `p/x g_cfsr`, `info symbol f->pc` hoặc `addr2line -e firmware.elf <pc>` để ra dòng code.

## 5. STM32 Implementation

EXTI trên PC13 (nút B1), ngắt cạnh xuống:

```c
RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
SYSCFG->EXTICR[3] = (SYSCFG->EXTICR[3] & ~SYSCFG_EXTICR4_EXTI13) | SYSCFG_EXTICR4_EXTI13_PC;
EXTI->IMR  |= EXTI_IMR_MR13;
EXTI->FTSR |= EXTI_FTSR_TR13;
NVIC_SetPriorityGrouping(3);                       // 4 bit preemption
NVIC_SetPriority(EXTI15_10_IRQn, 5);
NVIC_EnableIRQ(EXTI15_10_IRQn);

void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & EXTI_PR_PR13) {
        EXTI->PR = EXTI_PR_PR13;                    // xóa cờ bằng cách ghi 1
        event_set(EVT_BUTTON);
    }
}
```

## 6. Register-level Implementation

Event flag ISR → main:

```c
static volatile uint32_t s_events;

static inline void event_set(uint32_t mask)
{
    uint32_t p = __get_PRIMASK(); __disable_irq();
    s_events |= mask;
    __set_PRIMASK(p);
}
static inline uint32_t event_take(uint32_t mask)      /* đọc và xóa nguyên tử */
{
    uint32_t p = __get_PRIMASK(); __disable_irq();
    uint32_t e = s_events & mask; s_events &= ~mask;
    __set_PRIMASK(p);
    return e;
}
```

Lưu lại `PRIMASK` trước khi tắt để critical section lồng nhau không bật lại ngắt sớm. Phiên bản lock-free dùng `LDREX/STREX` hoặc `__atomic_fetch_or`.

Cách đo ISR latency: ISR đặt chân GPIO lên ngay lệnh đầu; kích bằng tín hiệu ngoài/Timer; đo chênh bằng logic analyzer; hoặc ghi `DWT->CYCCNT` ở thời điểm đặt cờ pending bằng phần mềm (`NVIC_SetPendingIRQ`) và lúc vào ISR.

## 7. HAL/LL Comparison

HAL dùng `HAL_NVIC_SetPriority`, và callback `HAL_GPIO_EXTI_Callback` được gọi từ `HAL_GPIO_EXTI_IRQHandler`. Đo thêm độ trễ do lớp HAL (số chu kỳ từ cạnh tín hiệu đến callback) so với ISR tự viết.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 10.1 | External interrupt (B1) + đếm số lần nhấn | Đúng 100/100 lần nhấn có chống dội |
| 10.2 | Timer interrupt (TIM6 1 kHz) tạo tick | Đo chu kỳ 1000 ± 1 µs bằng logic analyzer |
| 10.3 | Nested interrupts: 3 ISR với priority khác nhau | Đo bằng 3 GPIO, dự đoán và đo khớp |
| 10.4 | Event flag ISR → main | Không mất sự kiện trong 10⁶ lần; có test race (bỏ bảo vệ để thấy lỗi) |
| 10.5 | Gây HardFault có chủ đích (chia 0 khi đã bật `DIV_0_TRP`, đọc địa chỉ không ánh xạ như `0x30000000`, gọi hàm qua địa chỉ **chẵn**) | Từ dump xác định đúng dòng code, loại lỗi |
| 10.6 | Đo ISR latency (tối thiểu, trung bình, tối đa) | Bảng số chu kỳ, giải thích chênh lệch |

Ghi chú cho lab 10.5:
- Trên Cortex-M, bit 0 của địa chỉ nhảy là bit Thumb và **phải bằng 1**. Địa chỉ lẻ là bình thường; nhảy tới địa chỉ chẵn mới sinh UsageFault `INVSTATE`.
- Đọc con trỏ NULL trên STM32 thường **không** gây fault, vì 0x00000000 là alias của Flash khi boot từ Flash. Muốn bẫy NULL phải dùng MPU.

## 9. Engineering Challenges

1. Chứng minh `counter++` trong main và ISR gây mất đếm; so sánh các cách sửa: tắt ngắt, `LDREX/STREX`, SPSC queue.
2. Lập bảng priority cho hệ thống có UART, timer điều khiển 10 kHz, ADC DMA, EXTI; giải thích thứ tự.
3. Viết fault logger ghi dump (PC, LR, CFSR...) vào vùng `.noinit` và in ra sau reset.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích preemption/sub priority, tail-chaining, PRIMASK/BASEPRI |
| L2 | Tự viết ISR và cấu hình NVIC đúng |
| L3 | Tìm race condition và nguyên nhân HardFault từ dump |
| L4 | Cơ chế event/fault logger tái sử dụng, có test và tài liệu |

Yêu cầu qua module: L4 (module trọng tâm).
