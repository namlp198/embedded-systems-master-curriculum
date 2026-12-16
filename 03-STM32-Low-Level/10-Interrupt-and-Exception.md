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

**Phân biệt ba khái niệm hay bị lẫn.** *Exception* là thuật ngữ rộng của Cortex-M: mọi sự kiện làm CPU rời luồng thường (Reset, NMI, HardFault, SVC, SysTick, các IRQ ngoại vi). *Interrupt* (IRQ) là exception do ngoại vi sinh ra (số hiệu từ 16 trở lên trong vector table; trên F446 có 97 IRQ, đánh số 0–96, đã kiểm trong `stm32f446xx.h`). *Fault* là exception do chính CPU phát hiện lỗi khi thực thi lệnh (đồng bộ, gắn với một lệnh cụ thể). Polling là CPU tự hỏi; ngắt là phần cứng báo (Module 05, Mục 3.5).

**Ba tầng cờ.** Một sự kiện ngoại vi cần qua *ba* điều kiện mới vào ISR: (1) cờ trạng thái trong ngoại vi (ví dụ `TIMx->SR.UIF`); (2) bit *enable* của ngoại vi (ví dụ `TIMx->DIER.UIE`); (3) NVIC *enable* và ưu tiên đủ cao, không bị che bởi `PRIMASK/BASEPRI`. Khi ngắt "không xảy ra", kiểm từng tầng theo thứ tự. Trong NVIC còn có bit *pending* (đã chờ) và *active* (đang chạy ISR); đọc được bằng `NVIC->ISPR[]`, `NVIC->IABR[]`. Lỗi kinh điển: ISR không xóa cờ ở *ngoại vi* (tầng 1) nên NVIC pending lại ngay khi thoát, ISR chạy lặp vô hạn và chương trình chính "chết".

**Số liệu độ trễ.** 12 chu kỳ vào ngắt ở 180 MHz là 67 ns; tail-chaining 6 chu kỳ là 33 ns. Nhưng độ trễ *thực* gồm cả: lệnh đang chạy phải xong (một lệnh chia hoặc `LDM/STM` nhiều thanh ghi có thể mất đến 12+ chu kỳ), wait state flash, và việc *ngắt khác có ưu tiên bằng hoặc cao hơn* đang chạy hoặc bị che. Vì thế worst-case latency của ngắt ưu tiên thấp có thể lên hàng chục µs.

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

**Quy tắc vàng.** *Số nhỏ = ưu tiên cao*, và chỉ **preemption priority** quyết định ngắt có lồng nhau hay không. Hai ngắt cùng preemption priority *không* ngắt nhau; nếu cùng pending, sub-priority rồi số IRQ nhỏ hơn thắng. Priority 4 bit nằm ở bit 7–4 của byte, nên `NVIC_SetPriority(irq, 5)` ghi `0x50`; nếu ghi trực tiếp `NVIC->IP[n] = 5` thành `0x05` sẽ rơi vào các bit không cài và trở thành priority 0 (cao nhất): lỗi phổ biến khi tự ghi thanh ghi.

**Ví dụ lồng ngắt.** Ba ISR: A (preemption 1), B (2), C (3). C đang chạy, B đến: B ngắt C (2 < 3). A đến trong B: A ngắt B. Khi A xong → B tiếp tục → xong → C tiếp tục. Thứ tự hoàn thành: A, B, C, nghịch thứ tự đến. Nếu hai ISR cùng preemption 2 (B1, B2): B2 đến khi B1 đang chạy thì *phải đợi* B1 xong rồi mới vào (tail-chain).

**Cách chọn ưu tiên cho hệ thống thật (Thử thách 2):** theo *hạn chót (deadline)* chứ không theo "tầm quan trọng". Ưu tiên cao nhất cho ngắt có deadline ngắn nhất và chạy ngắn nhất (vòng điều khiển 10 kHz: chu kỳ 100 µs, ISR vài µs; DMA hoàn tất ADC), tiếp theo là sự kiện không được mất (UART nhận với buffer nhỏ: ở 115200 baud mỗi byte 86.8 µs; nếu không có FIFO/DMA phải xử lý trong vòng một byte), rồi các sự kiện người dùng (EXTI nút), cuối cùng SysTick/PendSV (thấp nhất, nhất là khi dùng RTOS). Dùng *tổng thời gian ISR / chu kỳ* để kiểm tra tải: ISR 20 µs ở 10 kHz chiếm 20% CPU.

**Với RTOS:** các ngắt gọi API RTOS (`...FromISR`) phải có priority *không cao hơn* ngưỡng `configMAX_SYSCALL_INTERRUPT_PRIORITY`; ngắt cao hơn ngưỡng đó không được gọi RTOS nhưng không bao giờ bị kernel che (Module 17). Dùng group 4 để không có sub-priority gây nhầm.

### 3.3. Che ngắt

| Register | Tác dụng |
|---|---|
| PRIMASK | Chặn mọi ngắt cấu hình được (`__disable_irq`) |
| FAULTMASK | Chặn cả HardFault (trừ NMI) |
| BASEPRI | Chặn ngắt có priority ≥ giá trị (số lớn hơn); FreeRTOS dùng |

**`BASEPRI` ví dụ.** `__set_BASEPRI(0x30)` che mọi ngắt có giá trị priority ≥ `0x30` (tức priority cấu hình ≥ 3 vì `3 << 4 = 0x30`); ngắt priority 0–2 vẫn chạy được. Giá trị 0 tắt cơ chế che. RTOS dùng `BASEPRI` để bảo vệ cấu trúc kernel mà vẫn cho phép ngắt khẩn cấp (đo xung, bảo vệ quá dòng) chạy không bị trễ. `PRIMASK` che hết (trừ NMI/HardFault) nên chỉ dùng cho đoạn rất ngắn (vài chục chu kỳ). Mỗi chu kỳ ngắt bị che làm tăng *jitter* của mọi ngắt khác, vì vậy thời gian che là một thông số thiết kế cần đo.

### 3.4. Shared data và race condition

Race condition xảy ra khi kết quả phụ thuộc thứ tự thực thi: main đọc biến 32 bit trong khi ISR ghi dở (với biến 64 bit hoặc struct), hoặc `counter++` bị ngắt giữa đọc và ghi.

Giải pháp theo mức:
1. Biến 32 bit căn hàng, một bên ghi, một bên đọc: atomic (kèm `volatile`).
2. Struct/biến 64 bit: critical section (tắt ngắt ngắn) hoặc double-buffer với cờ.
3. Hàng đợi SPSC (ring buffer) giữa ISR và main.
4. Lệnh exclusive `LDREX/STREX` cho read-modify-write atomic.

**Vì sao `counter++` không atomic.** Đã kiểm ở Module 02: nó biên dịch thành `ldr / adds / str`. Kịch bản mất đếm: main `ldr` ra 5; ngắt xảy ra, ISR đọc 5, tăng, ghi 6; về main, `adds` ra 6, `str` ghi 6 → hai lần tăng chỉ thành một. Xác suất thấp nhưng cộng dồn theo thời gian chạy: nếu `counter++` chạy 100 000 lần/s và ISR 1 kHz, vẫn mất đều đặn.

**Chọn giải pháp theo tình huống:**

| Tình huống | Giải pháp | Chú ý |
|---|---|---|
| 1 ghi, 1 đọc, biến 32 bit căn hàng | `volatile`; không cần khóa | Chỉ khi *một* bên ghi; không dùng cho struct hay đa biến liên quan nhau |
| Nhiều biến phải nhất quán (ví dụ `x, y, timestamp`) | Critical section ngắn, hoặc double-buffer + cờ sẵn sàng | Giữ PRIMASK ít chu kỳ nhất |
| Bộ đếm/cờ nhiều bên ghi | `__atomic_fetch_or/add` (sinh `LDREX/STREX`, đã kiểm) | Không khả dụng trên M0; vòng thử lại hiếm |
| Dòng dữ liệu ISR → main | Ring buffer SPSC | Chỉ một bên ghi `head`, một bên ghi `tail` (Module 14) |

**Biến 64 bit** (`uint64_t`) và `float` trên M4: ghi hai từ 32 bit, nên đọc ở main có thể thấy nửa cũ nửa mới ("tearing"). Ví dụ `uint64_t ticks` do SysTick cập nhật: main đọc phải bọc trong critical section hoặc dùng kỹ thuật đọc hai lần (đọc high, low, high; nếu high đổi thì đọc lại).

**`volatile` không phải khóa.** `volatile` chỉ buộc compiler không tối ưu mất truy cập; không tạo rào chắn thứ tự giữa nhiều biến, và không làm phép đọc-sửa-ghi thành nguyên tử (đã kiểm với `while(!flag)` biên dịch thành `b .` khi thiếu `volatile`).

### 3.5. Reentrancy

Hàm reentrant không giữ trạng thái toàn cục (hoặc bảo vệ nó); hàm thư viện như `printf`, `malloc` không reentrant → không gọi trong ISR.

**Quy tắc viết ISR (và lý do).** (1) *Ngắn:* làm tối thiểu (chép dữ liệu, đặt cờ), để xử lý nặng ở main/task, vì thời gian ISR cộng vào latency của mọi ngắt thấp hơn. (2) *Xóa cờ nguồn* đúng cách; sau khi xóa cờ ở ngoại vi sau cầu APB, ghi có thể đến trễ (Module 05, Mục 4.2); nếu ISR thoát ngay sau đó, đôi khi thấy chạy lặp: đọc lại thanh ghi vừa xóa hoặc `__DSB()`. (3) *Không chặn:* không `HAL_Delay`, không chờ cờ, không `printf`/`malloc`. (4) *Biến chia sẻ là `volatile`.* (5) *Không dùng float* trong ISR nếu tránh được (lazy stacking tốn chu kỳ, Module 06). (6) *Chọn priority hợp lý.* (7) Tên hàm phải *đúng* với tên trong bảng vector (`EXTI15_10_IRQHandler`), nếu sai chính tả ISR không được gọi và `Default_Handler` chạy lặp vô hạn (Module 07); trong C++ phải khai báo `extern "C"`.

**Một ví dụ cụ thể của lỗi "ISR chạy lặp":** dùng EXTI cho PC13 nhưng quên ghi `EXTI->PR = EXTI_PR_PR13` → cờ pending EXTI còn 1 → NVIC pending lại ngay → ISR chạy lại vô hạn, CPU đứng ở ISR. Dấu hiệu: chương trình chính không chạy, debug thấy PC luôn trong ISR.

## 4. Deep Dive

### 4.1. Tail-chaining, late arrival, nesting

- **Tail-chaining:** khi ISR kết thúc mà có ngắt khác pending, bỏ qua unstack/restack, vào ISR kế sau ≈ 6 chu kỳ.
- **Late arrival:** ngắt ưu tiên cao đến trong lúc đang stacking cho ngắt khác → nhận ngắt ưu tiên cao trước, không phải stack lại.
- **Nested:** ngắt ưu tiên cao hơn (preemption) có thể ngắt ISR đang chạy.

**Giải mã các số liệu.** *Tail-chaining* 6 chu kỳ so với 12 + 12 chu kỳ (thoát + vào) nếu làm tuần tự: tiết kiệm khoảng 18 chu kỳ. *Late arrival:* ngắt A (thấp) đang stacking, ngắt B (cao hơn) đến → phần cứng nạp vector của B (không lãng phí stacking đã làm), sau B xong tail-chain vào A. Ý nghĩa với kỹ sư: *không cần tối ưu thủ công*, nhưng đo latency luôn gồm các hiệu ứng này nên kết quả thay đổi giữa các lần đo; báo cáo min/avg/max (lab 10.6).

**Exception number và vector.** `IPSR` chứa số exception: 2 NMI, 3 HardFault, 4 MemManage, 5 BusFault, 6 UsageFault, 11 SVC, 14 PendSV, 15 SysTick, 16+ IRQ ngoại vi (IRQ n có số `16 + n`). Vector table theo thứ tự đó, nên vector của IRQ n nằm ở `VTOR + 4·(16 + n)` (ví dụ `EXTI15_10_IRQn = 40` → offset `4·56 = 0xE0`).

### 4.2. SVC và PendSV

- `SVC`: system call do phần mềm gọi (`svc #n`), đồng bộ.
- `PendSV`: ngắt ưu tiên **thấp nhất**, đặt pending bằng phần mềm; RTOS dùng để chuyển ngữ cảnh sau khi mọi ISR khác xong.

**SVC và PendSV, ví dụ.** `SVC` đồng bộ: `svc #0` ở code unprivileged sinh exception ngay, handler (privileged) đọc số `n` từ lệnh `SVC` (lấy từ `PC` đã stack: `*(uint8_t*)(stacked_pc − 2)`) và thực hiện dịch vụ; dùng để RTOS khởi động task đầu tiên hoặc cho unprivileged xin đặc quyền có kiểm soát. `PendSV` bất đồng bộ nhưng *được chọn lúc nào chạy*: đặt `SCB->ICSR = SCB_ICSR_PENDSVSET_Msk`; vì priority thấp nhất, nó chỉ chạy sau khi *mọi ISR khác kết thúc*, nên là chỗ lý tưởng để đổi ngữ cảnh mà không cắt ngang ISR (Module 17). Cũng dùng được để "hoãn việc nặng khỏi ISR": ISR đặt PendSV, việc nặng chạy ở mức priority thấp nhất.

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

**Giải mã `CFSR` (ba nhóm trong 32 bit).**

| Bit | Tên | Ý nghĩa |
|---|---|---|
| 0 | IACCVIOL | MemManage: lấy lệnh vi phạm MPU/XN |
| 1 | DACCVIOL | MemManage: truy cập dữ liệu vi phạm MPU (xem `MMFAR` nếu bit 7 `MMARVALID`) |
| 8 | IBUSERR | BusFault khi lấy lệnh |
| 9 | PRECISERR | BusFault chính xác (`BFAR` hợp lệ nếu bit 15) |
| 10 | IMPRECISERR | BusFault không chính xác (do write buffer, PC có thể *sau* lệnh gây lỗi vài lệnh) |
| 11/12 | UNSTKERR/STKERR | Lỗi khi unstack/stack (thường do SP hỏng/tràn stack) |
| 16 | UNDEFINSTR | Lệnh không hợp lệ (bao gồm lệnh FPU khi chưa bật FPU) |
| 17 | INVSTATE | Cố chạy ở trạng thái ARM, địa chỉ nhảy bit 0 = 0 |
| 18 | INVPC | EXC_RETURN/PC không hợp lệ khi thoát exception |
| 19 | NOCP | Dùng coprocessor chưa bật (FPU chưa bật: ghi `CPACR`) |
| 24 | UNALIGNED | Truy cập không căn khi `UNALIGN_TRP` bật, hoặc `LDM/LDRD` không căn |
| 25 | DIVBYZERO | Chia 0 khi `DIV_0_TRP` bật |

`HFSR.FORCED` (bit 30) nghĩa là một fault cấu hình được đã leo thang lên HardFault vì chưa được bật hoặc xảy ra trong handler của fault; khi đó hãy xem `CFSR` để biết lý do gốc. `HFSR.VECTTBL` (bit 1): lỗi đọc bảng vector.

**Các lỗi hay gặp và nguyên nhân thường gặp nhất (kinh nghiệm):** (1) `NOCP`/`UNDEFINSTR` ngay sau reset: quên bật FPU (`SCB->CPACR |= 0xF << 20`) khi biên dịch `-mfloat-abi=hard`; (2) `INVSTATE`: con trỏ hàm hoặc vector thiếu bit 0 (thường do viết asm thiếu `.thumb_func`, Module 06); (3) `PRECISERR` với `BFAR` lạ: con trỏ chưa khởi tạo hoặc truy cập ngoại vi chưa bật clock (bus lỗi, không phải đọc ra 0 trên mọi chip); (4) `STKERR`: tràn stack, SP chui xuống vùng không hợp lệ; (5) `DIVBYZERO`: chỉ xảy ra nếu bật `DIV_0_TRP`; mặc định `UDIV/SDIV` trả 0 (nên bật bẫy khi phát triển); (6) `IMPRECISERR`: tắt write buffer tạm thời (`ACTLR.DISDEFWBUF`) để biến nó thành chính xác khi cần định vị.

**Cạm bẫy hay gặp khi xử lý fault trong `hardfault_c`.** Khi fault xảy ra do tràn stack, dùng stack hiện tại để gọi hàm C có thể gây fault tiếp. Mẫu `naked` + `b hardfault_c` ở trên đã tránh thêm frame; compile đã kiểm: `tst.w lr,#4; ite eq; mrseq r0, MSP; mrsne r0, PSP; b.w hardfault_c`. Nếu MSP đã hỏng, nên chuyển SP sang vùng dự phòng trước khi gọi C. Ghi dump vào `.noinit` (Module 07) rồi reset để có thể xem sau.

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

**Giải thích đoạn EXTI.** `SYSCFG->EXTICR[3]` gồm 4 trường 4 bit cho line 12–15: line 13 là bit `[7:4]` (đã kiểm macro `SYSCFG_EXTICR4_EXTI13` có `Pos = 4`); giá trị chọn port: `0 = PA, 1 = PB, 2 = PC...`, nên `PC13` → 2. Đã có sẵn macro `SYSCFG_EXTICR4_EXTI13_PC`. `EXTI->IMR` mở mặt nạ line; `FTSR` chọn cạnh xuống (nút B1 kéo lên, nhấn = xuống). Các line 10–15 dùng chung vector `EXTI15_10_IRQn` (IRQ 40, đã kiểm), nên ISR phải kiểm từng bit `PR` để biết line nào; line 5–9 chung `EXTI9_5`; line 0–4 mỗi line một vector riêng. `PR` là thanh ghi *write-1-to-clear* (`rc_w1`): ghi `EXTI->PR = (1u << 13)` xóa đúng bit 13; **đừng** dùng `PR |= ...` vì đọc-sửa-ghi sẽ xóa luôn các line khác đang pending.

**Một cạm bẫy khác:** thứ tự đúng là *cấu hình ngoại vi trước, bật NVIC sau*, và xóa cờ pending cũ (`EXTI->PR`, `NVIC_ClearPendingIRQ`) trước khi bật để tránh ngắt "ma" do sự kiện cũ.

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

**Về hai hàm critical section.** `__disable_irq()` của CMSIS có `memory` clobber nên compiler không dời truy cập bộ nhớ qua nó; nếu tự viết bằng `asm` phải thêm clobber này, nếu không biến chia sẻ có thể bị tối ưu ra ngoài vùng bảo vệ. Hàm `event_take` đọc-và-xóa trong một critical section nên không mất sự kiện đến giữa hai thao tác. Phiên bản không khóa: `__atomic_fetch_or(&s_events, mask, __ATOMIC_RELAXED)` (compile ở `-O2`: vòng `ldrex/orrs/strex/bne`, đã kiểm) và `__atomic_fetch_and`/`__atomic_exchange_n` cho lấy-và-xóa. Cẩn thận: `LDREX/STREX` có thể thử lại nhiều lần nếu có ngắt; đúng và nhanh với ISR ngắn.

**Đo latency (lab 10.6) chi tiết.** Cách chính xác: DWT `CYCCNT` đọc *ngay trước* khi kích sự kiện (ví dụ `NVIC_SetPendingIRQ`) và đọc *lệnh đầu tiên của ISR*; hiệu là latency thực (chưa tính lệnh đang chạy dở). Lặp ≥ 1000 lần với *nhiều điều kiện* (đang ở vòng lặp rỗng, đang chạy `DIV`, đang chạy flash vs RAM, ART bật/tắt), báo cáo min/avg/max. Giá trị min có thể gần 12 chu kỳ (+ vài để thấy vector); max thể hiện hiệu ứng wait state và lệnh dài.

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

**Gợi ý thực hiện từng lab:**

- *10.1:* bật `RCC->APB2ENR.SYSCFGEN`, chọn port cho line 13 bằng `SYSCFG->EXTICR`, đặt cạnh xuống và xóa cờ pending trong ISR. ISR chỉ đặt cờ; main lọc dội bằng bộ lọc thời gian (Module 03) rồi đếm. Đừng đếm trong ISR nếu cạnh dội chưa được lọc, hoặc đếm cả ngắt thô và đã lọc để *thấy* tỉ lệ dội.
- *10.2:* TIM6 nằm trên APB1, clock timer 90 MHz (Module 08). Muốn 1 kHz: `PSC = 8999` (tick 10 kHz) và `ARR = 9` (10 tick/chu kỳ) → `90e6 / 9000 / 10 = 1 kHz`. Đo bằng cách đảo một chân trong ISR: một chu kỳ sóng vuông trên chân là 2 ms.
- *10.3:* ba ISR dùng cờ pending bằng phần mềm (`NVIC_SetPendingIRQ`) để kích đồng thời, mỗi ISR đặt/xóa một GPIO (BSRR) và busy-wait ~20 µs. Dự đoán trên giấy thứ tự lên/xuống của ba chân rồi đo bằng logic analyzer.
- *10.4:* chạy 10⁶ sự kiện từ timer ISR, đếm cả bên gửi và nhận, so sánh; thử bản không bảo vệ (`s_events |= mask` ở main và ISR) để *thấy mất sự kiện*, đo tỉ lệ.
- *10.5:* mỗi kịch bản một build riêng; ghi `CFSR/HFSR/BFAR/MMFAR` và `PC` rồi tra `addr2line -e firmware.elf 0x...`; điền bảng: kịch bản → bit CFSR → lý do. Nhớ rằng `0x30000000` có thể gây `PRECISERR` trên F446 (vùng không ánh xạ; kiểm tra thực tế). **Cẩn thận với trình biên dịch:** `x = 1 / z` thường bị GCC đổi thành phép so sánh (không có lệnh `sdiv`), nên không bao giờ fault; hãy để *cả hai toán hạng* là `volatile` và xem assembly. Các bẫy tương tự (đệ quy đuôi, buffer bị loại bỏ, truy cập không căn hàng đổi theo `-O0/-O2`) được kiểm tra ở Module 22, Mục 6.
- *10.6:* xem mục 6; lưu CSV và vẽ histogram.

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

### Câu hỏi tự kiểm tra

1. *`NVIC_SetPriority(EXTI15_10_IRQn, 5)` ghi giá trị thanh ghi nào?* `NVIC->IP[40] = 0x50`.
2. *Hai ISR cùng preemption priority, B đến khi A đang chạy: chuyện gì xảy ra?* B chờ A xong (không lồng), rồi tail-chain.
3. *ISR chạy lặp vô hạn sau EXTI; nghi ngờ gì?* Chưa xóa `EXTI->PR` (ghi 1).
4. *Vì sao `EXTI->PR |= bit` sai?* Là thanh ghi rc_w1; đọc-sửa-ghi xóa luôn các line khác đang pending.
5. *`CFSR.UNDEFINSTR` ngay sau khi dùng `float`. Nguyên nhân?* FPU chưa được bật (`CPACR`).
6. *Trong ISR gọi `printf` có vấn đề gì?* Không reentrant, có thể chặn, dùng stack lớn; thay bằng ghi vào buffer rồi in ở main.

