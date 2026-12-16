# Module 17. FreeRTOS & RTOS Engineering

> **Track:** Core · **Thời lượng:** ~60 giờ · **Tiên quyết:** Module 16

## 0. Module Info

**Deliverable:** ứng dụng Super Loop chuyển sang FreeRTOS, có bảng task (priority, chu kỳ, WCET, stack high-water mark đo được), chạy 24 giờ không lỗi.

**Tiêu chí đạt:**
- Mọi task có ý nghĩa thiết kế (priority, stack) được ghi và **đo** (stack high-water mark, CPU load).
- Không có `malloc` bất thường: dùng cấp phát tĩnh (`configSUPPORT_STATIC_ALLOCATION`) cho task/queue/semaphore.
- Phát hiện và xử lý được: stack overflow (hook), priority inversion (mutex), deadlock (timeout).
- Chạy 24 giờ không reset ngoài ý muốn; heap/stack ổn định.

## 1. Learning Objectives

1. Giải thích kernel, task, state, scheduler, context switch, tick.
2. Cấu hình FreeRTOS cho Cortex-M4 (ISR priority, `configMAX_SYSCALL_INTERRUPT_PRIORITY`).
3. Chọn đúng cơ chế đồng bộ/giao tiếp: notification, queue, semaphore, mutex, event group, stream/message buffer.
4. Dùng API an toàn trong ISR (`...FromISR`).
5. Thiết kế task, priority, stack có lý do; đo và tối ưu.
6. Chẩn đoán lỗi RTOS: stack overflow, deadlock, priority inversion, race.

## 2. Prerequisites

Module 16 (scheduling, priority inversion), Module 10 (priority NVIC, PendSV), Module 14 (kiến trúc).

## 3. Core Theory

### 3.1. Kernel và task

Task = một "chương trình" riêng với stack riêng, TCB (Task Control Block: SP, priority, state, tên...). Trạng thái: **Running, Ready, Blocked** (chờ thời gian/sự kiện), **Suspended**. Scheduler (preemptive, fixed priority, round-robin trong cùng priority nếu bật time slicing) chọn task Ready ưu tiên cao nhất.

Tick: SysTick sinh ngắt (thường 1 kHz) để tính timeout/delay; context switch chạy trong **PendSV** (priority thấp nhất). **Idle task** chạy khi không có task Ready (nơi đưa CPU vào sleep, dọn dẹp).

### 3.2. Cấu hình ngắt trên Cortex-M

- STM32: 4 bit ưu tiên; dùng `NVIC_PRIORITYGROUP_4` (toàn bộ preemption, Module 10).
- `configLIBRARY_LOWEST_INTERRUPT_PRIORITY = 15`; `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY = 5` (ví dụ).
- ISR gọi API FreeRTOS (`...FromISR`) phải có priority **số ≥ 5** (ưu tiên thấp hơn hoặc bằng ngưỡng); ISR ưu tiên cao hơn (số < 5) **không** được gọi API FreeRTOS nhưng không bị critical section của kernel che (dùng cho điều khiển động cơ nhanh). Kernel che ngắt bằng **BASEPRI**, không phải PRIMASK.

### 3.3. Cơ chế giao tiếp và đồng bộ

| Cơ chế | Dùng cho | Ghi chú |
|---|---|---|
| Task notification | Tín hiệu 1–1 nhanh, nhẹ | Nhanh hơn và ít RAM hơn semaphore/queue; một task đích |
| Queue | Truyền dữ liệu (copy) giữa task/ISR | Có timeout, nhiều producer/consumer |
| Binary semaphore | Đồng bộ ISR → task | Không có priority inheritance |
| Counting semaphore | Đếm sự kiện/tài nguyên | |
| **Mutex** | Bảo vệ tài nguyên dùng chung | **Có priority inheritance**; chỉ task, không ISR |
| Recursive mutex | Khóa lồng cùng task | |
| Event group | Đợi tổ hợp cờ (AND/OR) | Không dùng cho đếm |
| Stream buffer | Luồng byte 1 reader/1 writer | Phù hợp UART RX |
| Message buffer | Gói có độ dài biến đổi | Dựa trên stream buffer |
| Software timer | Callback sau thời gian/chu kỳ | Chạy trong **timer service task**, không phải ISR |

### 3.4. Cấp phát bộ nhớ

`heap_1` (chỉ cấp phát), `heap_2` (không gộp khối), `heap_3` (bọc `malloc`), `heap_4` (gộp khối kề nhau, khuyến nghị), `heap_5` (nhiều vùng RAM không liền kề, ví dụ H7). **Static allocation** (`xTaskCreateStatic`, `xQueueCreateStatic`) bỏ hẳn heap: kích thước và địa chỉ biết lúc build; khuyến nghị cho sản phẩm.

### 3.5. Stack và phát hiện tràn

- Mỗi task có stack riêng (đơn vị **word**, 4 byte, trong `xTaskCreate`).
- `configCHECK_FOR_STACK_OVERFLOW = 2` + `vApplicationStackOverflowHook`: kiểm tra mẫu tô đáy stack.
- `uxTaskGetStackHighWaterMark()` cho biết mức stack còn dư thấp nhất (word).
- Trên M4 có FPU: task dùng float có stack frame lớn hơn (lazy stacking); bật `portUSING_MPU_WRAPPERS` + MPU cho vùng guard khi cần.

### 3.6. Tickless idle

Khi không có việc, tắt SysTick và đưa CPU vào sleep/stop đến sự kiện kế (`configUSE_TICKLESS_IDLE`), giảm công suất (Module 18).

## 4. Deep Dive

### 4.1. Quy tắc thiết kế task

1. Một task = một trách nhiệm; tránh "task thần thánh".
2. Task phản ứng sự kiện: **chặn** trên queue/notification, không polling vòng lặp bận.
3. Task chu kỳ: `vTaskDelayUntil` (chu kỳ tuyệt đối, không trôi) thay vì `vTaskDelay`.
4. Priority theo **tần suất/độ trễ** (RMS): ISR xử lý tối thiểu → đẩy sự kiện cho task.
5. Không gọi API chặn trong critical section; không giữ mutex qua lệnh chặn dài.
6. Dùng `taskENTER_CRITICAL` ngắn nhất có thể (cắt mọi ngắt ≤ ngưỡng).

### 4.2. Pattern ISR → task

```c
void USART2_IRQHandler(void)
{
    BaseType_t woken = pdFALSE;
    /* ...đọc dữ liệu vào stream buffer... */
    xStreamBufferSendFromISR(rx_sb, &b, 1, &woken);
    portYIELD_FROM_ISR(woken);            // chuyển ngay sang task ưu tiên cao hơn nếu được đánh thức
}
```

### 4.3. Tránh các lỗi phổ biến

| Lỗi | Triệu chứng | Cách tránh |
|---|---|---|
| Gọi API không `FromISR` trong ISR | Assert, HardFault | `configASSERT`; kiểm tra priority ISR |
| ISR priority ưu tiên hơn ngưỡng nhưng gọi API | Hỏng ngẫu nhiên | Đặt priority đúng; đọc `configMAX_SYSCALL_INTERRUPT_PRIORITY` |
| Stack quá nhỏ | HardFault ngẫu nhiên | Hook tràn stack; đo high-water mark; chừa margin ≥ 25–30% |
| Dùng semaphore thay mutex | Priority inversion | Mutex cho tài nguyên |
| Deadlock | Task đứng im | Thứ tự khóa, timeout `xSemaphoreTake(..., ms)`, watchdog |
| Heap cạn/phân mảnh | `pvPortMalloc` trả NULL | Static allocation, `heap_4` + theo dõi `xPortGetMinimumEverFreeHeapSize` |
| `printf` trong nhiều task | Hỏng đầu ra/stack | Một logger task |

### 4.4. Watchdog giám sát (task watchdog)

Mỗi task quan trọng "báo cáo" bằng cờ trong event group; **supervisor task** kiểm tra đủ cờ trong chu kỳ rồi mới nạp IWDG. Một task treo → thiếu cờ → không nạp → reset (Module 23).

### 4.5. Đo hiệu năng

`configGENERATE_RUN_TIME_STATS` với timer 10–100× tick → CPU% từng task (`vTaskGetRunTimeStats`). Tracealyzer/SEGGER SystemView hiển thị timeline (tùy chọn).

## 5. STM32 Implementation

`FreeRTOSConfig.h` (trích, F446 @ 180 MHz):

```c
#define configCPU_CLOCK_HZ                 180000000UL
#define configTICK_RATE_HZ                 1000
#define configMAX_PRIORITIES               8
#define configMINIMAL_STACK_SIZE           128
#define configSUPPORT_STATIC_ALLOCATION    1
#define configSUPPORT_DYNAMIC_ALLOCATION   0
#define configCHECK_FOR_STACK_OVERFLOW     2
#define configUSE_MUTEXES                  1
#define configUSE_TASK_NOTIFICATIONS       1
#define configUSE_TIMERS                   1
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configPRIO_BITS                    4
#define configKERNEL_INTERRUPT_PRIORITY    (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define vPortSVCHandler     SVC_Handler
#define xPortPendSVHandler  PendSV_Handler
#define xPortSysTickHandler SysTick_Handler
```

Port: dùng `portable/GCC/ARM_CM4F`. Với STM32CubeIDE, CMSIS-RTOS v2 là lớp bọc; ở đây dùng API FreeRTOS gốc.

## 6. Register-level Implementation

Task tĩnh + queue tĩnh:

```c
static StaticTask_t   sensor_tcb;   static StackType_t sensor_stack[256];
static StaticQueue_t  q_tcb;        static uint8_t q_storage[16 * sizeof(sample_t)];
static QueueHandle_t  q_samples;

static void sensor_task(void *arg)
{
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        sample_t s = read_sensors();
        xQueueSend(q_samples, &s, 0);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(10));
    }
}

void app_start(void)
{
    q_samples = xQueueCreateStatic(16, sizeof(sample_t), q_storage, &q_tcb);
    xTaskCreateStatic(sensor_task, "sensor", 256, NULL, 3, sensor_stack, &sensor_tcb);
    vTaskStartScheduler();
}
```

Hook bắt buộc khi static allocation: `vApplicationGetIdleTaskMemory`, `vApplicationGetTimerTaskMemory`.

## 7. HAL/LL Comparison

STM32CubeMX sinh FreeRTOS qua CMSIS-RTOS v2 (`osThreadNew`, `osMessageQueueNew`) và dùng SysTick làm tick, TIMx làm timebase cho HAL (`HAL_GetTick`) — tránh xung đột SysTick. So sánh: kích thước, độ trễ API CMSIS-RTOS v2 so với API gốc, cách đặt priority.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 17.1 | Chuyển ứng dụng Super Loop sang FreeRTOS | Hành vi chức năng giữ nguyên; bảng task có số liệu |
| 17.2 | Task cho nhiều cảm biến (ADC, IMU, encoder) | Chu kỳ lấy mẫu giữ đúng, jitter ghi nhận |
| 17.3 | Giao tiếp giữa task bằng Queue | Không mất dữ liệu; xử lý queue đầy/rỗng |
| 17.4 | UART communication task (stream buffer + DMA) | 921600 baud không mất byte |
| 17.5 | CAN communication task | Gửi/nhận không chặn các task khác |
| 17.6 | Watchdog supervisor | Task treo có chủ đích → reset trong thời gian xác định |
| 17.7 | Phân tích stack usage | Bảng high-water mark, margin ≥ 25% |
| 17.8 | Kiểm tra race condition (cố ý bỏ mutex, rồi sửa) | Chứng minh hỏng dữ liệu, rồi hết sau sửa |
| 17.9 | Ứng dụng điều khiển động cơ đa nhiệm (PID Module 12A) | Vòng điều khiển trong ISR/task ưu tiên cao, jitter đo được |

## 9. Engineering Challenges

1. Tái hiện priority inversion với binary semaphore, rồi sửa bằng mutex; đo thời gian bị chặn.
2. Phân tích khả năng lập lịch của hệ thống bằng RTA (Module 16) và so với `vTaskGetRunTimeStats`.
3. Port FreeRTOS lên H755 (M7, cache): đặt buffer DMA và stack đúng vùng; xử lý cache (Module 18).
4. Triển khai tickless idle và đo dòng giảm bao nhiêu (Module 18).

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích task state, tick, PendSV, priority inheritance, BASEPRI |
| L2 | Tự dựng hệ thống nhiều task, queue, mutex chạy đúng |
| L3 | Chẩn đoán stack overflow, deadlock, priority inversion, race bằng đo |
| L4 | Kiến trúc RTOS có tài liệu, phân tích lập lịch, chạy 24 giờ ổn định |

Yêu cầu qua module: L4 (module trọng tâm).
