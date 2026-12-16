# Module 14. Firmware Architecture

> **Track:** Core · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 13

## 0. Module Info

**Deliverable:** một firmware có kiến trúc phân tầng chạy trên **cả** NUCLEO-F446RE và NUCLEO-H755ZI-Q; tài liệu requirement + architecture; script kiểm tra phụ thuộc giữa các tầng.

**Tiêu chí đạt:**
- Cùng một Application (và Middleware) chạy trên hai board; chỉ BSP và Driver khác nhau.
- Script kiểm tra: tầng Application/Middleware **không** `#include` header HAL/CMSIS device/register.
- Tài liệu: requirement đo được, block diagram, interface của từng tầng, quyền sở hữu tài nguyên.

## 1. Learning Objectives

1. Chọn kiến trúc: super loop, event-driven, interrupt-driven, layered.
2. Thiết kế tầng BSP / Driver / Middleware / Application với phụ thuộc một chiều.
3. Áp dụng state machine, observer, command, producer-consumer, event dispatcher.
4. Viết requirement, architecture document, ICD; dùng Doxygen và code review.
5. Làm cho firmware test được trên host.

## 2. Prerequisites

Module 02 (function pointer, module C), Module 13 (driver ngoại vi).

## 3. Core Theory

### 3.1. Các kiểu kiến trúc

| Kiểu | Mô tả | Ưu | Nhược |
|---|---|---|---|
| Super loop | `while(1){ a(); b(); c(); }` | Đơn giản | Thời gian phản hồi = tổng thời gian vòng lặp |
| Interrupt-driven | Việc chính trong ISR | Phản hồi nhanh | ISR dài, khó test, race |
| Event-driven | ISR đẩy sự kiện vào hàng đợi, main xử lý | Tách thời gian thực khỏi logic | Cần thiết kế sự kiện/hàng đợi |
| RTOS | Nhiều task có priority | Mô-đun hóa, đảm bảo deadline | Tốn RAM, độ phức tạp đồng bộ (Module 17) |

### 3.2. Kiến trúc phân tầng

```
┌───────────────────────────────────────────┐
│ Application  (state machine, control)     │  ← không biết chip
├───────────────────────────────────────────┤
│ Middleware (protocol, ring buffer, log)   │  ← không biết chip
├───────────────────────────────────────────┤
│ Driver API (uart.h, spi.h, can.h, adc.h)  │  ← interface ổn định
├───────────────────────────────────────────┤
│ Driver impl / HAL / LL / register         │  ← phụ thuộc chip
├───────────────────────────────────────────┤
│ BSP (pin map, clock, board init)          │  ← phụ thuộc board
└───────────────────────────────────────────┘
```

Quy tắc: tầng trên chỉ gọi tầng dưới qua **interface**; không gọi ngược (dùng callback/event).

### 3.3. Dependency inversion

Module cấp cao không phụ thuộc module cấp thấp; cả hai phụ thuộc vào **abstraction**. Trong C: interface = struct chứa function pointer (xem Module 02), hoặc header với cùng prototype và nhiều implementation chọn lúc link.

### 3.4. State machine

FSM gồm trạng thái, sự kiện, chuyển trạng thái, hành động vào/ra. Cài bằng bảng chuyển hoặc `switch`:

```c
typedef enum { ST_IDLE, ST_RUN, ST_FAULT, ST_ESTOP } state_t;
typedef enum { EV_START, EV_STOP, EV_FAULT, EV_RESET, EV_ESTOP } event_t;

state_t fsm_step(state_t s, event_t e)
{
    if (e == EV_ESTOP) return ST_ESTOP;                 // ưu tiên tuyệt đối
    switch (s) {
    case ST_IDLE:  if (e == EV_START) return ST_RUN;   break;
    case ST_RUN:   if (e == EV_STOP)  return ST_IDLE;
                   if (e == EV_FAULT) return ST_FAULT; break;
    case ST_FAULT: if (e == EV_RESET) return ST_IDLE;  break;
    case ST_ESTOP: if (e == EV_RESET) return ST_IDLE;  break;
    }
    return s;
}
```

Test host: duyệt mọi cặp (trạng thái, sự kiện) và so với bảng kỳ vọng. HSM (hierarchical) giảm trùng lặp khi nhiều trạng thái chia sẻ xử lý.

### 3.5. Pattern thường dùng

- **Producer–Consumer:** ISR/driver là producer, task/main là consumer, qua ring buffer hoặc queue.
- **Observer:** module đăng ký callback để nhận thông báo.
- **Command:** gói lệnh thành struct đưa vào hàng đợi, thực hiện sau.
- **Strategy:** thay thuật toán (bộ lọc, điều khiển) bằng con trỏ hàm.
- **Event dispatcher:** vòng lặp lấy sự kiện từ queue và gọi handler đã đăng ký.

## 4. Deep Dive

### 4.1. Cấu trúc thư mục

```
Firmware/
├── Core/      Startup/  System/  Interrupts/
├── BSP/       GPIO/  Clock/  Board/
├── Drivers/   UART/  SPI/  I2C/  CAN/  ADC/
├── Middleware/ Protocol/  RingBuffer/  Logger/
├── Application/ StateMachine/  Control/  Services/
└── Tests/
```

Mỗi driver có `include/` (API công khai) và `src/<chip>/` (implementation), build chọn bằng `-DBOARD=f446|h755`.

### 4.2. Portability thực tế

Driver F4 → H7: khác IP (DMA/DMAMUX, I2C, CAN→FDCAN, cache). **Interface giữ nguyên, implementation viết lại.** Đó là mục đích của tầng driver; BSP chỉ chứa pin map và init clock.

### 4.3. Cấu hình và build

`board_config.h` do CMake sinh theo `BOARD`; không rải `#ifdef BOARD_X` khắp nơi — mỗi `#ifdef` là một mối nợ. Dùng macro/enum trong BSP thay vì kiểm tra chip trong Application.

### 4.4. Requirement và tài liệu

- Requirement dạng đo được: "Hệ thống phải gửi trạng thái qua CAN mỗi 10 ms ±1 ms."
- **ICD** (Interface Control Document): bảng ID/payload của mọi message.
- Doxygen cho API công khai; sơ đồ kiến trúc (Mermaid/PlantUML) trong repo.
- **Code review:** checklist (UB, tràn, ISR an toàn, thứ tự khóa, kích thước stack), pull request nhỏ, ít nhất một người đọc.
- Semantic versioning: `MAJOR.MINOR.PATCH`, tag trong Git, nhúng version vào firmware (header, Module 19).

### 4.5. Test được trên host

Thư viện thuần (parser, FSM, filter, control) build bằng GCC host với mock driver. Mục tiêu coverage logic ≥ 80% (đo bằng gcov, Module 22).

## 5. STM32 Implementation

- Board 1: NUCLEO-F446RE → `BSP/f446`, driver dùng register.
- Board 2: NUCLEO-H755ZI-Q (chạy core M7) → `BSP/h755`, driver viết lại phần khác biệt.
- Ứng dụng mẫu: bộ ghi dữ liệu: đọc ADC mỗi 10 ms, đóng gói, gửi UART/CAN, nút B1 bắt đầu/dừng, LED báo trạng thái.

## 6. Register-level Implementation

Interface UART + hai implementation:

```c
/* drivers/uart/include/uart.h */
typedef struct uart uart_t;
int    uart_init(uart_t *u, const uart_cfg_t *cfg);
size_t uart_write(uart_t *u, const uint8_t *p, size_t n);
size_t uart_read(uart_t *u, uint8_t *p, size_t max);

/* drivers/uart/src/f446/uart_f446.c  và  src/host/uart_mock.c  cùng định nghĩa các hàm trên;
   CMake chọn file theo BOARD. */
```

Script kiểm tra phụ thuộc (Python):

```python
import pathlib, re, sys
bad = re.compile(r'#include\s+[<"](stm32|core_cm|cmsis)')
for d in ("Application", "Middleware"):
    for f in pathlib.Path(d).rglob("*.[ch]"):
        for i, l in enumerate(f.read_text().splitlines(), 1):
            if bad.search(l): print(f"{f}:{i}: {l}"); sys.exit(1)
```

## 7. HAL/LL Comparison

Đặt HAL/LL ở **dưới** tầng Driver như một implementation khả dĩ: `uart_hal.c` cạnh `uart_reg.c`. So sánh: kích thước, tốc độ, độ dễ port, hành vi khi lỗi. Quyết định dùng cái nào cho từng ngoại vi (ví dụ USB và Ethernet dùng middleware của ST, GPIO/UART/Timer dùng register) và ghi vào Architecture Decision Record (ADR).

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 14.1 | Viết requirement và block diagram cho ứng dụng ghi dữ liệu | Mọi requirement đo được, có ID |
| 14.2 | Dựng cấu trúc thư mục + CMake chọn `BOARD` | Build được cho cả hai board từ một lệnh |
| 14.3 | FSM của ứng dụng + test host mọi cặp (state, event) | 100% bảng chuyển được test |
| 14.4 | Port Driver UART/GPIO/ADC từ F446 sang H755 | Application không đổi dòng nào |
| 14.5 | Script kiểm tra phụ thuộc tầng chạy trong CI | Fail khi Application include header chip |
| 14.6 | Doxygen + ADR + code review chéo | Review ≥ 10 nhận xét có xử lý |

## 9. Engineering Challenges

1. Thay hàng đợi sự kiện bằng RTOS queue mà không đổi Application (chuẩn bị Module 17).
2. Thêm "logger" middleware ghi qua UART/ITM/RAM buffer, chọn lúc runtime.
3. Tính biểu đồ phụ thuộc include và phát hiện vòng lặp phụ thuộc bằng script.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích các kiểu kiến trúc và dependency inversion |
| L2 | Tự dựng firmware phân tầng chạy được |
| L3 | Phát hiện vi phạm tầng, vòng phụ thuộc, race trong thiết kế |
| L4 | Kiến trúc port được giữa hai dòng chip, có tài liệu và test |

Yêu cầu qua module: L4 (module trọng tâm).
