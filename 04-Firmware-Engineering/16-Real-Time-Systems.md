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

### 3.2. Mô hình task

| Ký hiệu | Ý nghĩa |
|---|---|
| T | Chu kỳ (hoặc khoảng cách tối thiểu giữa hai lần kích với sporadic) |
| C | WCET |
| D | Deadline tương đối (thường D = T) |
| P | Độ ưu tiên |
| U = C/T | Utilization của task; tổng U = ΣCi/Ti |

Loại: **periodic** (chu kỳ cố định), **sporadic** (khoảng cách tối thiểu), **aperiodic** (ngẫu nhiên).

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

### 3.4. Chia sẻ tài nguyên

- **Priority inversion:** task L giữ mutex, H cần mutex bị chặn, M (ưu tiên giữa) chiếm CPU → H bị trễ vô hạn định bởi M (sự cố Mars Pathfinder 1997).
- **Priority inheritance:** L tạm thời thừa hưởng ưu tiên của H khi giữ mutex mà H đang chờ → chặn bị giới hạn.
- **Priority ceiling:** mutex có ceiling = ưu tiên cao nhất của task dùng nó.
- **Deadlock:** hai task giữ khóa A và B và chờ khóa còn lại; tránh bằng thứ tự khóa cố định, timeout, giữ ít khóa.
- **Livelock:** liên tục phản ứng với nhau mà không tiến triển.

## 4. Deep Dive

### 4.1. Nguồn jitter trong MCU

Ngắt bị che (critical section dài), ISR ưu tiên cao, wait state flash/cache miss, bus contention với DMA, tick RTOS, thời gian chuyển ngữ cảnh. Đo bằng GPIO + logic analyzer: đặt chân lên khi bắt đầu, xuống khi kết thúc task; thống kê min/max chu kỳ bắt đầu.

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

### 4.3. Fixed-priority preemptive scheduler đơn giản

Mỗi task có stack riêng; chuyển ngữ cảnh trong `PendSV` (lưu R4–R11 và PSP, chọn task tiếp, nạp lại). Đây là phần cốt lõi của mọi RTOS (Module 17). Tự viết bản nhỏ cho 2–3 task để hiểu cơ chế.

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
        "stmdb r0!, {r4-r11}      \n"   /* lưu callee-saved */
        "ldr   r1, =cur_task      \n"
        "ldr   r2, [r1]           \n"
        "str   r0, [r2]           \n"   /* lưu SP vào TCB hiện tại */
        "bl    pick_next          \n"   /* chọn task tiếp theo, cập nhật cur_task */
        "ldr   r1, =cur_task      \n"
        "ldr   r2, [r1]           \n"
        "ldr   r0, [r2]           \n"
        "ldmia r0!, {r4-r11}      \n"
        "msr   psp, r0            \n"
        "bx    lr                 \n");
}
```

Khung phải khởi tạo stack ban đầu của mỗi task bằng frame giả (xPSR=0x01000000 bit T, PC=entry, LR=hàm thoát, R0=tham số) và `LR = 0xFFFFFFFD` khi vào thread dùng PSP. Đặt PendSV ở **priority thấp nhất** (0xF0 khi 4 bit).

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
