# Module 16. Real-Time Systems Fundamentals

> **Track:** Core · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 10, 14

## 0. Module Info

**Deliverable:** cooperative scheduler và fixed-priority scheduler tự viết; báo cáo jitter đo bằng oscilloscope so sánh với phân tích lý thuyết.

**Tiêu chí đạt:**
- Với tập 3 task chu kỳ cho trước, tính trước **response time** (RTA) và **utilization**; đo thực tế khớp trong ± 10% hoặc giải thích lệch.
- Scheduler cooperative chạy 3 task chu kỳ 1, 5, 20 ms; jitter đo được và ghi lại.
- Chứng minh được một deadline miss bằng đo và chỉ ra nguyên nhân (priority/blocking/WCET).

Phải hiểu Real-Time Systems trước khi học FreeRTOS (Module 17).

## 1. Learning Objectives

1. Định nghĩa hard/firm/soft real-time, determinism, deadline, latency, jitter.
2. Mô hình hóa task: chu kỳ T, WCET C, deadline D, độ ưu tiên.
3. Phân tích khả năng lập lịch: utilization bound, response-time analysis.
4. Hiểu priority inversion, priority inheritance, deadlock, livelock.
5. Tự viết scheduler đơn giản; đo latency, jitter.

## 2. Prerequisites

Module 10 (ngắt, latency), Module 14 (kiến trúc, FSM), Module 15 (WCET).

## 3. Core Theory

### 3.1. Định nghĩa

- **Real-time ≠ nhanh.** Đúng đắn phụ thuộc cả giá trị lẫn **thời điểm** có kết quả.
- **Hard:** lỡ deadline = hỏng hệ thống (phanh, điều khiển động cơ, airbag). **Firm:** lỡ deadline = kết quả vô dụng nhưng không nguy hiểm. **Soft:** lỡ deadline làm giảm chất lượng (audio, UI).
- **Latency:** từ sự kiện đến bắt đầu xử lý. **Response time:** từ sự kiện đến xử lý xong. **Jitter:** biến thiên của latency/chu kỳ.

**Ví dụ phân biệt hard/firm/soft.** Vòng điều khiển dòng động cơ 20 kHz: lỡ một chu kỳ có thể làm quá dòng, hỏng MOSFET → *hard*. Một frame video bị trễ: bỏ frame → *firm*. Cập nhật màn hình trễ 100 ms: giảm trải nghiệm → *soft*. Một hệ thống thường *trộn* cả ba: tách phần hard (ISR/phần cứng) khỏi phần soft và đảm bảo phần soft không thể làm trễ phần hard (ưu tiên, che ngắt tối thiểu).

**Ba đại lượng đo được.** *Latency* (sự kiện → bắt đầu xử lý), *response time* (sự kiện → xử lý xong), *jitter* (độ thay đổi). Với chu kỳ điều khiển 1 ms, jitter ±10 µs là 1%: thường ổn; jitter ±300 µs là 30%: PID gain sai (Module 12A). Luôn báo cáo *min/avg/max* và phân phối, không chỉ trung bình; "đuôi dài" mới là chỗ deadline miss.

### 3.2. Mô hình task

| Ký hiệu | Ý nghĩa |
|---|---|
| T | Chu kỳ (hoặc khoảng cách tối thiểu giữa hai lần kích với sporadic) |
| C | WCET |
| D | Deadline tương đối (thường D = T) |
| P | Độ ưu tiên |
| U = C/T | Utilization của task; tổng U = ΣCi/Ti |

Loại: **periodic** (chu kỳ cố định), **sporadic** (khoảng cách tối thiểu), **aperiodic** (ngẫu nhiên).

**Ví dụ tập task cho lab 16.6 (số minh họa; đo WCET thật trên chip của bạn).** `adc`: T = 1 ms, C = 0.2 ms; `ctrl`: T = 2 ms, C = 0.6 ms; `log`: T = 100 ms, C = 15 ms. Tổng `U = 0.2/1 + 0.6/2 + 15/100 = 0.65`. Hạn chế của mô hình: giả định WCET *đã biết*; WCET thật chỉ là ước lượng (Module 15), kèm biên; giả định `D = T`; giả định không có tranh chấp bus.

### 3.3. Scheduling

| Thuật toán | Mô tả | Điều kiện |
|---|---|---|
| Cooperative | Task tự nhường CPU; không preempt | Đơn giản, không race giữa task, nhưng một task chậm làm hỏng tất cả |
| Round-robin | Quay vòng theo lát thời gian | Công bằng, không đảm bảo deadline |
| Fixed-priority preemptive | Task ưu tiên cao nhất chạy | Chuẩn của RTOS |
| **Rate Monotonic (RMS)** | Chu kỳ càng ngắn → ưu tiên càng cao | Tối ưu trong nhóm fixed-priority với D = T |
| **EDF** | Deadline gần nhất chạy trước | Khả thi nếu U ≤ 1 (preemptive) |

**RMS utilization bound (Liu–Layland):** `U ≤ n·(2^(1/n) − 1)` (n = 3: 0.780; n → ∞: ln 2 ≈ 0.693). Điều kiện đủ, không cần; vượt bound chưa chắc không lập lịch được → dùng RTA.

**Response-time analysis (fixed priority):**

```
R_i = C_i + B_i + Σ_{j ∈ hp(i)} ceil(R_i / T_j) · C_j       (lặp đến hội tụ; kiểm tra R_i ≤ D_i)
```

`B_i` là thời gian bị chặn (blocking) bởi task ưu tiên thấp giữ tài nguyên.

**Số liệu đã tính cho RMS.** Cận Liu–Layland `n(2^(1/n) − 1)`: n=1 → 1.000; n=2 → 0.828; n=3 → 0.780; n=4 → 0.757; n=5 → 0.744; n=10 → 0.718; n→∞ → 0.693. Tập ví dụ ở trên có `U = 0.65 < 0.780` → *chắc chắn* lập lịch được theo RMS (điều kiện đủ).

**RTA cho ví dụ ở trên** (ưu tiên theo chu kỳ ngắn hơn cao hơn): `adc`: `R = 0.2 ms ≤ 1` ✓; `ctrl`: `R = 0.6 + ceil(R/1)·0.2` → hội tụ `R = 0.8 ms ≤ 2` ✓; `log`: `R = 15 + ceil(R/1)·0.2 + ceil(R/2)·0.6` → hội tụ ở `R = 30 ms ≤ 100` ✓ (cùng giá trị kiểm bằng lặp: `30 = 15 + 30·0.2 + 15·0.6`). Nếu `ctrl` có thể bị chặn 0.3 ms bởi `log` giữ mutex (B = 0.3), `R_ctrl = 1.3 ms` vẫn ≤ 2. Ngược lại, **cooperative scheduler**: `adc` có thể phải chờ `log` chạy xong 15 ms → `R_adc = 0.2 + 15 = 15.2 ms ≫ 1 ms`: lỡ deadline dù `U` chỉ 0.65. Đây là bằng chứng định lượng cho nhận xét "task dài chặn task ngắn" (Lab 16.5).

**Cận chỉ là điều kiện đủ, ví dụ phản chứng.** Tập `(C,T)` = (1,4), (2,6), (3,12): `U = 0.833 > 0.780` nhưng RTA cho `R = 1, 3, 10 ≤ 4, 6, 12` → *vẫn lập lịch được*. Ngược lại tập (2,5), (4,7): `U = 0.971 > 0.828`; RMS cho `R_b = 8 > 7` *lỡ deadline*, nhưng EDF lập lịch được vì `U ≤ 1`. Kết luận: dùng bound để loại nhanh, dùng RTA để kết luận; EDF khai thác CPU tốt hơn nhưng phức tạp hơn và quá tải thì lỡ deadline *không đoán trước* (hiệu ứng domino), nên RTOS công nghiệp ưa fixed-priority.

### 3.4. Chia sẻ tài nguyên

- **Priority inversion:** task L giữ mutex, H cần mutex bị chặn, M (ưu tiên giữa) chiếm CPU → H bị trễ vô hạn định bởi M (sự cố Mars Pathfinder 1997).
- **Priority inheritance:** L tạm thời thừa hưởng ưu tiên của H khi giữ mutex mà H đang chờ → chặn bị giới hạn.
- **Priority ceiling:** mutex có ceiling = ưu tiên cao nhất của task dùng nó.
- **Deadlock:** hai task giữ khóa A và B và chờ khóa còn lại; tránh bằng thứ tự khóa cố định, timeout, giữ ít khóa.
- **Livelock:** liên tục phản ứng với nhau mà không tiến triển.

**Priority inversion bằng ví dụ có dòng thời gian.** t0: L (thấp) lấy mutex. t1: H (cao) sẵn sàng, preempt L, cần mutex → bị chặn, L chạy tiếp. t2: M (giữa) sẵn sàng, preempt L (vì M > L), chạy dài. H phải chờ L; L không chạy được vì M chiếm CPU → H bị trễ *không có cận* theo thời gian của M. Mars Pathfinder (1997) gặp đúng vấn đề: reset lặp lại do watchdog; sửa bằng bật priority inheritance trên mutex. Với *priority inheritance*: khi H chờ, L tạm có ưu tiên của H → L chạy trước M, nhả mutex nhanh, H tiếp tục; thời gian chặn của H bị giới hạn bởi một critical section của L (trường hợp đơn giản).

**Quy tắc thực tế.** Giữ critical section *ngắn nhất có thể*; không gọi hàm chặn khi giữ mutex; dùng mutex (có inheritance) cho tài nguyên chung, *không dùng semaphore nhị phân* thay mutex (không có inheritance); thứ tự khóa cố định để tránh deadlock; tránh khóa lồng. Trong ISR không dùng mutex (chỉ API `FromISR`). Với chương trình rất đơn giản, tắt ngắt ngắn hoặc dùng queue thay vì chia sẻ biến.

## 4. Deep Dive

### 4.1. Nguồn jitter trong MCU

Ngắt bị che (critical section dài), ISR ưu tiên cao, wait state flash/cache miss, bus contention với DMA, tick RTOS, thời gian chuyển ngữ cảnh. Đo bằng GPIO + logic analyzer: đặt chân lên khi bắt đầu, xuống khi kết thúc task; thống kê min/max chu kỳ bắt đầu.

**Phương pháp đo nguồn jitter có hệ thống.** (1) Thiết lập một tín hiệu chu kỳ chuẩn (timer 1 kHz phát ra chân A và kích task). (2) Task đặt chân B ở đầu/cuối. (3) Logic analyzer đo `A→B rising` (latency) 10⁴ lần, xuất histogram. (4) Thay đổi *từng nguồn* một: bật/tắt ART, DMA nền, ISR nền, critical section dài; xem đuôi thay đổi thế nào. Cách này chỉ ra nguồn nào gây đuôi dài thay vì đoán.

### 4.2. Cooperative scheduler tối giản

```c
typedef struct { void (*fn)(void); uint32_t period_ms, next_ms; } task_t;
static task_t tasks[] = { {task_1ms, 1, 0}, {task_5ms, 5, 0}, {task_20ms, 20, 0} };
volatile uint32_t g_ms;                               // tăng bởi SysTick

void sched_run(void)
{
    for (;;) {
        uint32_t now = g_ms;
        for (size_t i = 0; i < ARRAY_LEN(tasks); i++)
            if ((int32_t)(now - tasks[i].next_ms) >= 0) { tasks[i].next_ms += tasks[i].period_ms; tasks[i].fn(); }
        __WFI();                                       // ngủ đến ngắt kế (SysTick 1 ms)
    }
}
```

Hạn chế: task dài chặn task ngắn; deadline phụ thuộc WCET của **mọi** task (blocking = thời gian task dài nhất).

**Giải thích cooperative scheduler.** `next_ms` tăng bằng `period_ms` (không đặt lại bằng `now`) để tránh trôi tích lũy: nếu task chạy trễ 3 ms, lần sau vẫn đúng lưới 5 ms (nhưng nếu trễ nhiều chu kỳ sẽ chạy bù liên tiếp, nên cần quyết định có bỏ qua chu kỳ lỡ hay không). `(int32_t)(now − next_ms) >= 0` chịu tràn bộ đếm (Module 15). `__WFI()` ngủ đến ngắt kế: SysTick 1 ms đánh thức vòng lặp; nhưng task chạy lâu hơn 1 ms thì `g_ms` đã tăng nhiều lần, nên lần lặp sau thấy nhiều task "đến hạn" cùng lúc: đó là cách deadline miss lộ ra. Đo bằng GPIO: nếu độ rộng xung task `task_1ms` thay đổi theo task khác chạy trước nó, nghĩa là có blocking.

**`g_ms` là biến chia sẻ.** 32 bit căn hàng, một bên ghi (SysTick), một bên đọc (main): atomic trên M4, `volatile` là đủ (Module 10). Đọc một lần vào biến cục bộ `now` rồi dùng suốt vòng (đoạn mã đã làm).

### 4.3. Fixed-priority preemptive scheduler đơn giản

Mỗi task có stack riêng; chuyển ngữ cảnh trong `PendSV` (lưu R4–R11 và PSP, chọn task tiếp, nạp lại). Đây là phần cốt lõi của mọi RTOS (Module 17). Tự viết bản nhỏ cho 2–3 task để hiểu cơ chế.

**Các bước trong chuyển ngữ cảnh.** (1) Ngắt/SysTick đặt `PendSV` pending (priority thấp nhất, nên chạy sau mọi ISR). (2) Vào PendSV: phần cứng đã lưu 8 từ (R0–R3, R12, LR, PC, xPSR) vào PSP của task cũ. (3) Phần mềm lưu `R4–R11` + `LR` vào stack đó và ghi `SP` vào TCB (`tcb->sp`). (4) `pick_next` chọn task theo ưu tiên. (5) Nạp `SP` của task mới, `ldmia` `R4–R11, LR`, `msr psp`. (6) `bx lr` với `EXC_RETURN` quay về: phần cứng pop 8 từ và tiếp tục task mới. Tổng chi phí khoảng vài chục đến một trăm chu kỳ; với FPU thêm 16–32 từ nếu task dùng float (Module 06).

**Kiểm tra bằng debug.** Đặt breakpoint trong `PendSV_Handler`, xem `cur_task`, `psp` trước/sau, và dùng `x/17wx $psp` để kiểm cấu trúc frame của task mới (9 từ phần mềm + 8 từ phần cứng). Sai chỗ nào thì thường là HardFault `INVPC`/`INVSTATE` (Module 10): thiếu bit T trong xPSR (phải `0x01000000`) hoặc `EXC_RETURN` sai.

### 4.4. Đo ISR latency và response time

- Dùng `NVIC_SetPendingIRQ` + DWT để đo từ lúc đặt pending đến vào ISR.
- Response time end-to-end: tín hiệu ngoài (cạnh) → ISR → task → ngõ ra GPIO; đo hai cạnh bằng logic analyzer.

## 5. STM32 Implementation

- SysTick 1 kHz (`SysTick_Config(SystemCoreClock/1000)`), đếm `g_ms`.
- Mỗi task bật/tắt một GPIO riêng để quan sát bằng logic analyzer.
- DWT CYCCNT đo WCET từng task, ghi min/avg/max qua UART.

## 6. Register-level Implementation

Context switch tối giản (ý tưởng; chi tiết có trong RM và ARM application notes):

```c
__attribute__((naked)) void PendSV_Handler(void)
{
    __asm volatile(
        "mrs   r0, psp            \n"
        "stmdb r0!, {r4-r11, lr}  \n"   /* lưu callee-saved + EXC_RETURN (LR) */
        "ldr   r1, =cur_task      \n"
        "ldr   r2, [r1]           \n"
        "str   r0, [r2]           \n"   /* lưu SP vào TCB hiện tại */
        "bl    pick_next          \n"   /* chọn task tiếp theo; BL ghi đè LR nên LR đã được lưu ở trên */
        "ldr   r1, =cur_task      \n"
        "ldr   r2, [r1]           \n"
        "ldr   r0, [r2]           \n"
        "ldmia r0!, {r4-r11, lr}  \n"   /* nạp lại callee-saved + EXC_RETURN của task mới */
        "msr   psp, r0            \n"
        "bx    lr                 \n");
}
```

Khung phải khởi tạo stack ban đầu của mỗi task bằng frame giả: 8 từ phần cứng (xPSR=0x01000000 bit T, PC=entry, LR=hàm thoát, R12, R3–R0 với R0=tham số) *và* 9 từ phần mềm bên dưới (R4–R11 và `EXC_RETURN = 0xFFFFFFFD` để quay về thread dùng PSP). Bản mẫu trước đây không lưu `LR`: sau `bl pick_next`, `LR` bị ghi đè bằng địa chỉ trả về của chính `PendSV_Handler`, nên `bx lr` sẽ nhảy vào giữa handler thay vì thoát exception: đã sửa ở trên (đã kiểm chỉ ở mức biên dịch bằng `arm-none-eabi-gcc`; chưa chạy trên chip trong tài liệu này). Đặt PendSV ở **priority thấp nhất** (0xF0 khi 4 bit).

## 7. HAL/LL Comparison

HAL cung cấp `HAL_GetTick()` (SysTick 1 ms) và `HAL_Delay` (chặn). So sánh với scheduler tự viết về độ chính xác thời gian và blocking.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 16.1 | Cooperative scheduler với 3 task chu kỳ | Jitter đo được; không task nào lỡ deadline khi WCET < đề |
| 16.2 | Fixed-priority preemptive scheduler cho 3 task (PendSV) | Task ưu tiên cao preempt đúng, chuyển ngữ cảnh ổn định 1 giờ |
| 16.3 | Đo WCET từng task và ISR | Bảng min/avg/max chu kỳ |
| 16.4 | Đo interrupt latency | Phân phối latency, giải thích đuôi dài |
| 16.5 | Cố tình gây deadline miss (task dài chặn) và phân tích | Chỉ ra nguyên nhân bằng số liệu |
| 16.6 | Ứng dụng periodic: đọc ADC 1 kHz, điều khiển 500 Hz, log 10 Hz | RTA dự đoán trùng đo thực ± 10% |

**Gợi ý thực hiện từng lab:**

- *16.1:* dùng GPIO riêng cho mỗi task; đo độ rộng xung và khoảng giữa hai lần kích; thử chèn trễ 3 ms trong `task_20ms` để thấy `task_1ms` bị chặn.
- *16.2:* bắt đầu với hai task (đảo LED với chu kỳ khác nhau), sau đó thêm task thứ ba; kiểm `PendSV` priority thấp nhất; chạy 1 giờ không HardFault.
- *16.3:* ghi min/avg/max qua UART sau mỗi 10 s; đo cả "lần đầu" và "lần lặp" (cache lạnh/nóng).
- *16.4:* 10⁴ mẫu latency; vẽ histogram, đánh dấu p99 và max; thử thêm DMA nền hoặc critical section 20 µs để thấy đuôi.
- *16.5:* chèn một task 15 ms vào cooperative scheduler như ví dụ ở Mục 3.3 và xác nhận `R_adc ≈ 15.2 ms`.
- *16.6:* tính RTA bằng script (Thử thách 2) *trước khi* chạy; so với đo thực (±10%).

## 9. Engineering Challenges

1. Cài mutex có priority inheritance cho scheduler của bạn và tái hiện priority inversion (có/không inheritance).
2. Viết công cụ Python tính RTA/RMS từ bảng task (C, T, D, B) và so với đo.
3. Thêm task sporadic phản ứng sự kiện (EXTI) và xét ảnh hưởng đến response time của task chu kỳ.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích hard/soft, RMS/EDF, priority inversion |
| L2 | Tự viết scheduler chạy được |
| L3 | Dùng đo đạc và RTA tìm nguyên nhân deadline miss |
| L4 | Báo cáo phân tích lập lịch hoàn chỉnh cho một hệ thống thật |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *Ba task `(C,T)`: (1,5), (1,10), (2,20): `U` và bound RMS?* `U = 0.2 + 0.1 + 0.1 = 0.4 < 0.780` → lập lịch được.
2. *Vì sao semaphore nhị phân không thay được mutex trong ví dụ priority inversion?* Không có priority inheritance.
3. *Cooperative scheduler, task dài nhất 12 ms: task 1 ms có thể bị trễ tối đa bao nhiêu?* Khoảng 12 ms (thời gian của task dài nhất).
4. *Vì sao PendSV phải có priority thấp nhất?* Để chuyển ngữ cảnh chỉ xảy ra khi không còn ISR nào đang chạy.
5. *`LR` sau `bl` trong PendSV bị mất. Hậu quả và cách sửa?* `bx lr` nhảy sai; lưu `LR` (EXC_RETURN) cùng `R4–R11` trước khi gọi `bl`.
6. *Hai task (2,5), (4,7) có `U ≈ 0.97`: RMS lập lịch được không?* Không (`R_b = 8 > 7`), EDF thì có (U ≤ 1).

