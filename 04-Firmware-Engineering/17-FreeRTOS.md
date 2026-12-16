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

**Bốn trạng thái của task, bằng ví dụ.** `sensor_task` gọi `vTaskDelayUntil` → *Blocked* (không tốn CPU) → hết 10 ms → *Ready* → nếu không có task ưu tiên cao hơn đang chạy thì thành *Running*. Task chờ queue ở `xQueueReceive(..., portMAX_DELAY)` cũng *Blocked*; khi ISR gửi dữ liệu, nó thành *Ready* ngay. *Suspended* chỉ thoát bằng `vTaskResume`, không có timeout. Quy tắc: task *luôn Ready/Running* mà không chặn (vòng lặp bận) sẽ **bỏ đói** (starve) mọi task ưu tiên thấp hơn; đó là lỗi thiết kế phổ biến nhất của người mới.

**Chiều ưu tiên đảo ngược.** *FreeRTOS:* số lớn = ưu tiên cao (task `idle` = 0). *NVIC:* số nhỏ = ưu tiên cao. Hai thang đối nghịch nên dễ nhầm. Ví dụ `configMAX_SYSCALL_INTERRUPT_PRIORITY = 5` (thang NVIC): ngưỡng ghi vào BASEPRI là `5 << 4 = 0x50` (đã tính), nghĩa là kernel che ngắt có số ≥ 5, ngắt ưu tiên 0–4 vẫn chạy. Tick và PendSV đặt ở `15` (`0xF0`, ưu tiên thấp nhất).

**Tick và độ chính xác thời gian.** Tick 1 kHz nghĩa là độ phân giải 1 ms. `vTaskDelay(10)` gọi giữa hai tick nên thực tế trễ *9–10 ms*, không phải đúng 10 ms; muốn chu kỳ đều dùng `vTaskDelayUntil` (chu kỳ tuyệt đối, không trôi). Cảnh giác `pdMS_TO_TICKS(ms)`: nếu `configTICK_RATE_HZ = 100`, `pdMS_TO_TICKS(5) = 0` → trễ 0 tick (task chạy vòng bận). Bộ đếm tick 32 bit tràn sau ~49.7 ngày ở 1 kHz (đã tính); API RTOS xử lý đúng, còn code tự so sánh tick phải dùng phép trừ modulo (Module 15).

### 3.2. Cấu hình ngắt trên Cortex-M

- STM32: 4 bit ưu tiên; dùng `NVIC_PRIORITYGROUP_4` (toàn bộ preemption, Module 10).
- `configLIBRARY_LOWEST_INTERRUPT_PRIORITY = 15`; `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY = 5` (ví dụ).
- ISR gọi API FreeRTOS (`...FromISR`) phải có priority **số ≥ 5** (ưu tiên thấp hơn hoặc bằng ngưỡng); ISR ưu tiên cao hơn (số < 5) **không** được gọi API FreeRTOS nhưng không bị critical section của kernel che (dùng cho điều khiển động cơ nhanh). Kernel che ngắt bằng **BASEPRI**, không phải PRIMASK.

**Chia ngưỡng ISR, ví dụ cụ thể.** Dùng thang NVIC: PWM/điều khiển dòng 20 kHz → priority 1 (không gọi RTOS, ghi biến chia sẻ lock-free); ADC DMA complete → 3; ngắt UART/CAN/EXTI (gọi `...FromISR`) → 6–8; tick/PendSV → 15. Ngắt ở 6–8 *được phép* gọi API vì ≥ 5; ngắt ở 1 và 3 *không* được. Khi vô tình đặt ngắt UART ở priority 2, lỗi lộ ra rất ngẫu nhiên (hỏng cấu trúc kernel): bật `configASSERT` để `vPortValidateInterruptPriority` bắt ngay lúc gọi API từ ISR sai ngưỡng (kiểm tra có sẵn trong cổng Cortex-M của FreeRTOS khi bật assert).

**Đặt group.** Nhớ gọi `NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4)` *một lần trước khi* bắt đầu scheduler; FreeRTOS giả định toàn bộ bit là preemption. Nếu HAL được dùng, `HAL_Init()` đặt group 4 theo mặc định (kiểm tra bản của bạn).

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

**Chọn công cụ đồng bộ bằng bảng quyết định.**

| Bạn cần | Dùng | Vì sao |
|---|---|---|
| ISR báo "có dữ liệu" cho đúng một task | Task notification | Nhẹ nhất, không cấp phát đối tượng |
| Chuyển *nhiều* mẫu từ ISR/task sang task | Queue (copy) hoặc stream buffer (byte) | Có đệm và timeout |
| Bảo vệ tài nguyên dùng chung | Mutex | Có priority inheritance |
| Đếm sự kiện | Counting semaphore hoặc notification (đếm) | |
| Task đợi nhiều điều kiện cùng lúc | Event group | AND/OR theo bit (24 bit khi tick 32 bit) |
| Chạy việc định kỳ nhẹ | Software timer | Callback không được chặn |

**Chi phí và giới hạn.** Queue *sao chép* dữ liệu: với phần tử lớn (vài trăm byte) chuyển con trỏ tới pool (zero-copy, Module 15) thay vì copy. Queue đầy → `xQueueSend(..., 0)` trả `errQUEUE_FULL`: *phải xử lý* (đếm, báo lỗi), không bỏ qua. Software timer callback chạy trong *timer service task* (priority `configTIMER_TASK_PRIORITY`), nên việc nặng trong callback làm trễ mọi timer; không gọi API chặn trong callback.

**Mutex dùng sai kinh điển:** (1) lấy mutex trong ISR (không hỗ trợ); (2) giữ mutex rồi `vTaskDelay`; (3) hai mutex theo hai thứ tự khác nhau ở hai task (deadlock); (4) quên `xSemaphoreGive` ở đường lỗi (dùng `goto cleanup` hoặc cấu trúc một điểm thoát).

### 3.4. Cấp phát bộ nhớ

`heap_1` (chỉ cấp phát), `heap_2` (không gộp khối), `heap_3` (bọc `malloc`), `heap_4` (gộp khối kề nhau, khuyến nghị), `heap_5` (nhiều vùng RAM không liền kề, ví dụ H7). **Static allocation** (`xTaskCreateStatic`, `xQueueCreateStatic`) bỏ hẳn heap: kích thước và địa chỉ biết lúc build; khuyến nghị cho sản phẩm.

**Heap hay static, quyết định có số liệu.** Đo `sizeof(StaticTask_t)` và `sizeof(StaticQueue_t)` trên build của bạn (phụ thuộc cấu hình); mỗi task tĩnh = TCB + stack (ví dụ 256 từ = 1 KiB). Cộng toàn bộ lúc build: `size` cho thấy `.bss`; lỗi thiếu RAM xuất hiện *lúc link* thay vì lúc chạy. Với heap_4, theo dõi `xPortGetFreeHeapSize()` và `xPortGetMinimumEverFreeHeapSize()`; giá trị nhỏ nhất từng đạt cho biết bạn *đã suýt* hết heap bao nhiêu. Với `configSUPPORT_DYNAMIC_ALLOCATION = 0` (như cấu hình mẫu), mọi đối tượng phải tạo bằng hàm `...CreateStatic`.

### 3.5. Stack và phát hiện tràn

- Mỗi task có stack riêng (đơn vị **word**, 4 byte, trong `xTaskCreate`).
- `configCHECK_FOR_STACK_OVERFLOW = 2` + `vApplicationStackOverflowHook`: kiểm tra mẫu tô đáy stack.
- `uxTaskGetStackHighWaterMark()` cho biết mức stack còn dư thấp nhất (word).
- Trên M4 có FPU: task dùng float có stack frame lớn hơn (lazy stacking); bật `portUSING_MPU_WRAPPERS` + MPU cho vùng guard khi cần.

**Cỡ stack: quy trình đo-tăng.** (1) Bắt đầu với 256 từ cho task thường, 512 cho task gọi `printf`/float; (2) chạy tải xấu nhất ≥ vài phút (kể cả lỗi và đường hiếm); (3) đọc `uxTaskGetStackHighWaterMark()` (số *từ* còn trống nhỏ nhất). Ví dụ stack 256 từ, HWM = 60 từ → đã dùng 196 từ = 784 byte (76.6%), dư 23.4% < 25% → tăng: để dư 30% cần `196/0.7 = 280` từ → làm tròn 320. (4) Lặp lại sau mỗi thay đổi lớn. `configCHECK_FOR_STACK_OVERFLOW = 2` chỉ bắt tràn *sau khi xảy ra* và có thể trượt khi tràn xuyên qua vùng mẫu; bổ sung guard region bằng MPU (Module 06) cho task quan trọng.

**Lỗi stack hay gặp:** mảng cục bộ lớn (`char buf[512]` trong task stack 256 từ = 1 KiB đã chiếm một nửa); đệ quy; hàm thư viện nặng (`printf` có thể cần 1–2 KiB, kèm float nhiều hơn); ISR dùng stack MSP (không thuộc task) → xem `_estack` (Module 07).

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

**Task theo chu kỳ vs sự kiện: ví dụ phân công và tải CPU.** Bốn task: `sensor` (T = 10 ms, C = 0.3 ms: 3%), `control` (T = 2 ms, C = 0.8 ms: 40%), `comm` (T = 10 ms, C = 1.2 ms: 12%), `log` (T = 100 ms, C = 5 ms: 5%); tổng 60%. Ưu tiên theo RMS: `control` (3) > `sensor` = `comm` (2, cùng T; nếu cần thì tách bằng độ quan trọng) > `log` (1). Kiểm tra bằng RTA (Module 16) rồi đối chiếu với `vTaskGetRunTimeStats` trên chip; chấp nhận khi sai lệch nhỏ và dư biên lớn (CPU < 70–80%).

**Time slicing.** Với `configUSE_TIME_SLICING = 1`, các task *cùng priority* chia lát bằng tick; task *khác priority* không chia lát (cao chạy cho tới khi chặn). Đừng dựa vào time slicing để "công bằng" giữa task quan trọng; đặt priority khác nhau.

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

**Giải thích mẫu ISR→task bằng số.** UART 921600 baud = 92 160 byte/s; stream buffer 1024 byte đầy sau `1024/92160 = 11.1 ms`. Task nhận phải được lập lịch trong vòng ≈ 11 ms *trong trường hợp xấu nhất*: có nghĩa là ưu tiên đủ cao và không bị chặn bởi critical section/ISR dài hơn thế. `xStreamBufferSendFromISR` trong mỗi ngắt byte vẫn tốn 92k ISR/s: dùng DMA circular + IDLE (Module 13) rồi đẩy *cả đoạn* vào stream buffer bằng một lần gọi. Lệnh `portYIELD_FROM_ISR(woken)` yêu cầu chuyển ngữ cảnh ngay khi ISR thoát nếu có task ưu tiên cao hơn được đánh thức (đặt PendSV pending): không có nó, task chỉ chạy ở tick kế (trễ tới 1 ms).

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

**Supervisor watchdog, thiết kế cụ thể.** Mỗi task quan trọng có một bit trong event group; sau mỗi vòng thành công nó `xEventGroupSetBits(eg, MY_BIT)`. `supervisor` chạy mỗi 100 ms: `bits = xEventGroupWaitBits(eg, ALL_BITS, pdTRUE /*clear*/, pdTRUE /*all*/, 0)`; nếu đủ bit → nạp IWDG; không đủ → ghi nhật ký task nào thiếu (vào `.noinit`) rồi để IWDG reset. Đặt timeout IWDG ≥ 3× chu kỳ supervisor và bao gồm thời gian khởi động. Chú ý: task bị *bỏ đói* do priority thấp cũng gây reset — đó là hành vi mong muốn (nó cho thấy hệ thống quá tải).

### 4.5. Đo hiệu năng

`configGENERATE_RUN_TIME_STATS` với timer 10–100× tick → CPU% từng task (`vTaskGetRunTimeStats`). Tracealyzer/SEGGER SystemView hiển thị timeline (tùy chọn).

### 4.6. Hệ sinh thái RTOS [Awareness]

| Lựa chọn | Đặc điểm | Cân nhắc khi |
|---|---|---|
| FreeRTOS (API gốc) | Kernel nhỏ, tự ghép BSP/driver | Muốn kiểm soát rõ, dự án MCU thuần |
| Eclipse ThreadX (trước đây Azure RTOS) | Kernel kèm các middleware riêng | Hệ sinh thái/khách hàng đã dùng; kiểm tra chứng nhận an toàn và giấy phép trên trang dự án |
| Zephyr | Nền tảng đầy đủ: `west`, DeviceTree, Kconfig, driver model, nhiều stack | Nhiều board, cần BLE/mạng tích hợp, chấp nhận học hệ build |
| CMSIS-RTOS2 | Lớp API, không phải kernel | Middleware cần chạy trên nhiều kernel; đổi lại khó dùng tính năng riêng như task notification |

Kiến thức scheduler, priority inversion và quy tắc ISR ở module này áp dụng cho tất cả; khác nhau chủ yếu ở API, công cụ build và hệ driver. Chú ý quy ước số ưu tiên khác nhau giữa các RTOS (FreeRTOS: số lớn là ưu tiên cao; Zephyr và ThreadX: số nhỏ là ưu tiên cao).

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

**Gợi ý thực hiện từng lab:**

- *17.1:* ghi *bảng task* (tên, priority, stack, chu kỳ, WCET) trước khi code; mỗi task một chân GPIO để quan sát; so hành vi với bản super loop (cùng đầu ra).
- *17.2:* đo jitter khởi động mỗi chu kỳ (bằng GPIO + logic analyzer); thử đặt `sensor` thấp hơn `control` rồi cao hơn để thấy tác động.
- *17.3:* thử queue đầy bằng producer nhanh hơn consumer; bắt `errQUEUE_FULL` và đếm; thử timeout.
- *17.4:* dùng DMA circular + IDLE; kiểm bằng script Python gửi bộ đếm ở 921600 baud trong ≥ 10 phút.
- *17.5:* với bxCAN dùng ngắt RX FIFO → queue; kiểm tải bus bằng hai node.
- *17.6:* cố tình `while(1)` trong một task và xem IWDG reset sau thời gian xác định (đo bằng oscilloscope tại chân reset hoặc UART log trước/sau).
- *17.7:* in HWM mỗi 10 s; kích thích đường xấu nhất (lỗi, đầy buffer) để HWM phản ánh thực tế.
- *17.8:* hai task tăng một biến chung 10⁶ lần mỗi task không bảo vệ → tổng < 2·10⁶ (mất cập nhật); thêm mutex → đúng.
- *17.9:* đặt vòng điều khiển trong ISR timer (priority < 5, không gọi RTOS) và cập nhật tham số từ task qua biến *atomic/double buffer*.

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

### Câu hỏi tự kiểm tra

1. *ISR UART ở NVIC priority 2 gọi `xQueueSendFromISR` với `configMAX_SYSCALL_INTERRUPT_PRIORITY = 5`: có vấn đề gì?* Ưu tiên cao hơn ngưỡng nên không được gọi API RTOS (có thể làm hỏng cấu trúc kernel); đặt ≥ 5.
2. *BASEPRI cho ngưỡng 5 trên STM32 4 bit?* `0x50`.
3. *`vTaskDelay(10)` khác `vTaskDelayUntil` thế nào?* Delay tương đối (trôi, ±1 tick); Until là chu kỳ tuyệt đối không trôi.
4. *Task stack 512 từ có HWM = 100 từ. Đã dùng bao nhiêu và margin?* 412 từ = 1648 byte; margin 19.5% (cần tăng).
5. *Tại sao không dùng binary semaphore bảo vệ tài nguyên?* Không có priority inheritance.
6. *Hai task cùng priority, một task chạy vòng lặp bận. Điều gì xảy ra nếu tắt time slicing?* Task bận chiếm CPU mãi, task kia không chạy trừ khi task bận nhường hoặc chặn.

