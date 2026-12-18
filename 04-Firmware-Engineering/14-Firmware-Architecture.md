# Module 14. Firmware Architecture

> **Track:** Core · **Thời lượng:** ~43 giờ · **Tiên quyết:** Module 13

## 0. Module Info

**Deliverable:** một firmware có kiến trúc phân tầng chạy trên **cả** NUCLEO-F446RE và NUCLEO-H755ZI-Q; tài liệu requirement + architecture; script kiểm tra phụ thuộc giữa các tầng.

**Tiêu chí đạt:**
- Cùng một Application (và Middleware) chạy trên hai board; chỉ BSP và Driver khác nhau.
- BSP có giao diện `board.h` riêng, mọi chân/clock/thiết bị trên board đi qua đó, và có test host kiểm bảng chân (Mục 3.6, Lab 14.7).
- Script kiểm tra: tầng Application/Middleware **không** `#include` header HAL/CMSIS device/register.
- Tài liệu: requirement đo được, block diagram, interface của từng tầng, quyền sở hữu tài nguyên.

## 1. Learning Objectives

1. Chọn kiến trúc: super loop, event-driven, interrupt-driven, layered.
2. Thiết kế tầng BSP / Driver / Middleware / Application với phụ thuộc một chiều.
3. Định nghĩa BSP (Board Support Package): gồm gì, không gồm gì, và đưa một board mới lên theo quy trình có kiểm tra.
4. Áp dụng state machine, observer, command, producer-consumer, event dispatcher.
5. Viết requirement, architecture document, ICD; dùng Doxygen và code review.
6. Làm cho firmware test được trên host.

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

**Phân tích độ trễ của super loop, ví dụ.** Vòng lặp gồm `adc` (0.2 ms), `filter` (0.5 ms), `uart` (1.2 ms), `display` (8 ms): chu kỳ xấu nhất 9.9 ms. Nghĩa là nút bấm hay lệnh UART có thể phải chờ tới ~9.9 ms mới được xử lý, và mọi tác vụ bị trễ theo tác vụ chậm nhất; nếu `display` tăng lên 50 ms, phản hồi của *cả hệ thống* chậm theo. Cách cứu (giữ super loop): chia việc dài thành các bước nhỏ chạy từng phần (state machine), dùng ngắt/DMA để việc nặng chạy nền, hoặc chuyển sang event-driven/RTOS. Quy tắc ngón tay cái: super loop tốt cho hệ nhỏ có yêu cầu độ trễ ≥ 10× thời gian vòng lặp xấu nhất; vượt quá thì cần kiến trúc khác.

**Chọn kiến trúc, một bảng quyết định.**

| Câu hỏi | Nếu có → hướng |
|---|---|
| Deadline cứng ≤ vài µs | Xử lý trong ISR/phần cứng (DMA, timer), phần còn lại event-driven |
| Nhiều hoạt động độc lập với chu kỳ khác nhau | Event-driven hoặc RTOS |
| Cần chờ (I/O) kéo dài, nhiều giao thức đồng thời | RTOS (task chặn khi đợi) |
| Hệ rất nhỏ, ít chức năng | Super loop + ISR ngắn |

Không có kiến trúc "tốt nhất": chọn bằng *yêu cầu đo được* (Mục 4.4) rồi ghi quyết định vào ADR.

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

**Ví dụ vi phạm tầng và cách sửa.** Giả sử `Application/logger.c` gọi `HAL_UART_Transmit(&huart2, ...)`. Vi phạm vì Application biết chip. Sửa: Application gọi `log_write()` (Middleware), Middleware gọi `uart_write()` (Driver API), Driver implementation mới gọi HAL hoặc register. Lợi ích đo được: test logger trên host chỉ cần `uart_mock.c`; port sang H755 chỉ thay `uart_h755.c`. Nếu cần ngược chiều (driver báo xong), dùng *callback* đăng ký lúc init, không `#include` ngược tầng trên.

**Số lượng tầng không quan trọng bằng chiều phụ thuộc.** Hệ nhỏ có thể gộp Middleware vào Application; điều quan trọng là mũi tên phụ thuộc đi *xuống* và tầng chạm phần cứng ở dưới cùng. Lỗi hay gặp: "God header" (`board.h` include mọi thứ) khiến mọi module kéo theo mọi phụ thuộc; mỗi module chỉ include những gì nó thật sự dùng.

### 3.3. Dependency inversion

Module cấp cao không phụ thuộc module cấp thấp; cả hai phụ thuộc vào **abstraction**. Trong C: interface = struct chứa function pointer (xem Module 02), hoặc header với cùng prototype và nhiều implementation chọn lúc link.

**Hai cách cài interface trong C, so sánh.** (1) *Chọn lúc link:* cùng header `uart.h`, hai file nguồn (`uart_f446.c`, `uart_mock.c`); CMake chọn file: không tốn RAM/CPU, nhưng một build chỉ có một implementation. (2) *Chọn lúc chạy:* struct con trỏ hàm `const uart_ops_t { int (*write)(...); ... }` có thể tráo (mock, UART thật, ITM); tốn 1 lần gián tiếp mỗi lời gọi (vài chu kỳ) và các bảng nằm ở flash nếu khai `const`. Dùng (1) cho driver cố định theo board, (2) cho thứ cần thay đổi khi chạy (logger).

```c
typedef struct { int (*write)(void *ctx, const uint8_t *p, size_t n); void *ctx; } sink_t;
/* logger.c chỉ biết sink_t; ở main: sink_t s = { uart_sink_write, &uart2 }; */
```

### 3.4. State machine

FSM gồm trạng thái, sự kiện, chuyển trạng thái, hành động vào/ra. Cài bằng bảng chuyển hoặc `switch`:

```c
typedef enum { ST_IDLE, ST_RUN, ST_FAULT, ST_ESTOP } state_t;
typedef enum { EV_START, EV_STOP, EV_FAULT, EV_RESET, EV_ESTOP } event_t;

state_t fsm_step(state_t s, event_t e)
{
    if (e == EV_ESTOP) return ST_ESTOP;                 // ưu tiên tuyệt đối
    switch (s) {
    case ST_IDLE:
        if (e == EV_START) { return ST_RUN; }
        break;
    case ST_RUN:
        if (e == EV_STOP)  { return ST_IDLE; }
        if (e == EV_FAULT) { return ST_FAULT; }
        break;
    case ST_FAULT:
    case ST_ESTOP:
        if (e == EV_RESET) { return ST_IDLE; }
        break;
    default:
        break;
    }
    return s;
}
```

Test host: duyệt mọi cặp (trạng thái, sự kiện) và so với bảng kỳ vọng. HSM (hierarchical) giảm trùng lặp khi nhiều trạng thái chia sẻ xử lý.

**Kiểm thử đầy đủ FSM (đã chạy).** Với 4 trạng thái × 5 sự kiện = 20 cặp, tập chuyển trạng thái làm đổi trạng thái là 8 (IDLE→RUN, RUN→IDLE, RUN→FAULT, FAULT→IDLE, ESTOP→IDLE và ba mũi tên `ESTOP` về ESTOP từ IDLE/RUN/FAULT); 12 cặp còn lại phải *giữ nguyên* trạng thái. Test duyệt toàn bộ 20 cặp và so với bảng kỳ vọng, nên phát hiện cả sự kiện "vô tình" làm đổi trạng thái. Hai điều chỉnh khi cài đặt: (1) khai báo `default:` trong `switch` và thêm `ST_N` để vòng lặp test; (2) bật `-Wextra`: bản viết dồn dòng (`if (...) return X; break;` cùng dòng) bị `-Wmisleading-indentation` phản đối nên nên dùng ngoặc `{}` như bản đã sửa trong tài liệu. 

**Hành động vào/ra và nhớ trạng thái trước.** FSM thực tế còn có *entry/exit action* (bật/tắt PWM khi vào/ra RUN) và dữ liệu mở rộng (cờ lỗi). Cách làm: hàm chuyển trạng thái `fsm_step` thuần (chỉ tính `next`), sau đó `if (next != s) { on_exit(s); on_enter(next); }` ở chỗ gọi: tách logic quyết định khỏi tác dụng phụ nên test được trên host.

**Cạm bẫy:** (a) sự kiện đến *trong lúc* đang xử lý chuyển trạng thái (race) → dùng hàng đợi sự kiện, không gọi `fsm_step` từ ISR; (b) `EV_ESTOP` ưu tiên tuyệt đối nhưng phải có đường thoát rõ ràng và không tự khởi động lại (tự `RESET` nguy hiểm); (c) quá nhiều `if` lồng nhau: chuyển sang bảng chuyển trạng thái (mảng 2 chiều `next[state][event]`) để dễ xem và kiểm.

### 3.5. Pattern thường dùng

- **Producer–Consumer:** ISR/driver là producer, task/main là consumer, qua ring buffer hoặc queue.
- **Observer:** module đăng ký callback để nhận thông báo.
- **Command:** gói lệnh thành struct đưa vào hàng đợi, thực hiện sau.
- **Strategy:** thay thuật toán (bộ lọc, điều khiển) bằng con trỏ hàm.
- **Event dispatcher:** vòng lặp lấy sự kiện từ queue và gọi handler đã đăng ký.

**Hàng đợi sự kiện tối thiểu (event-driven).** ISR gọi `evt_post(EV_BTN)` (ghi vào ring buffer SPSC, không chặn), vòng chính `while(1){ evt_t e; while (evt_get(&e)) dispatch(e); __WFI(); }`. Hàng đợi đầy → *đếm số sự kiện bị mất*, không âm thầm bỏ (và đừng tăng bộ đệm mà không biết nguyên nhân). Dùng `WFI` để ngủ khi hết việc (Module 05). Khi chuyển sang RTOS (Thử thách 1), `evt_post` đổi thành `xQueueSendFromISR`, Application không đổi.

### 3.6. Board Support Package (BSP)

**BSP là gì.** BSP (Board Support Package) là phần firmware *chỉ phụ thuộc vào bảng mạch*: những gì thay đổi khi bạn đổi board mà vẫn dùng cùng một chip, hoặc cùng ứng dụng trên chip khác. Nó trả lời câu hỏi "board này nối gì vào đâu và phải đưa nó về trạng thái an toàn thế nào lúc khởi động", còn *cách điều khiển ngoại vi* thì thuộc về driver.

| Thuộc BSP | Không thuộc BSP |
|---|---|
| Bảng ánh xạ chân: `LED_LD2` là PA5, `BTN_B1` là PC13, UART2 TX/RX ở PA2/PA3 | Cấu hình thanh ghi UART, tính baud (driver) |
| Nguồn xung nhịp theo phần cứng: thạch anh/ngoại bộ bao nhiêu MHz, có HSE hay không, mục tiêu SYSCLK | Thuật toán lọc, giao thức, state machine (Middleware/Application) |
| Thiết bị gắn trên board: cảm biến ở bus nào, địa chỉ I²C, chân chọn chip, chân enable nguồn | Logic đọc cảm biến và đổi đơn vị (driver thiết bị hoặc Middleware) |
| Mức logic và trạng thái an toàn của chân ngõ ra lúc reset (cầu H tắt, DE của RS-485 không phát) | Quyết định khi nào bật/tắt tải trong lúc chạy (Application) |
| Thứ tự khởi tạo cấp board: clock → chân → ngoại vi cần sớm | Khởi tạo từng ngoại vi theo yêu cầu ứng dụng |
| Đặc tính phần cứng dạng hằng: dải ADC, hệ số chia điện áp, điện trở shunt | Hiệu chuẩn lúc chạy (lưu trong flash) |

Ranh giới dễ nhầm: **HAL/LL** là thư viện điều khiển *chip* (cùng chip dùng cho mọi board), còn **BSP** biết *board*. Một board tùy biến dùng STM32F446 và một NUCLEO-F446RE dùng chung driver F446 nhưng khác BSP. Ngược lại hai board dùng chip khác dòng có thể giữ nguyên Application nếu BSP và driver cùng thỏa giao diện.

**Giao diện BSP.** Application và Driver chỉ `#include "board.h"`; không bao giờ viết `GPIOA` hay `5` cho một chân có tên chức năng.

```c
/* bsp/include/board.h */
typedef struct { uint8_t port; uint8_t pin; } pin_t;           /* port: 0 = A, 1 = B, ... */
typedef struct { const char *name; pin_t pin; uint8_t safe_level; } board_out_t;

extern const board_out_t BOARD_OUTPUTS[];                      /* mọi ngõ ra có trạng thái an toàn */
extern const size_t      BOARD_OUTPUTS_N;

void     board_init(void);            /* clock, chân, trạng thái an toàn; gọi đầu main() */
uint32_t board_sysclk_hz(void);       /* để driver tính baud/timer, không hard-code */
pin_t    board_pin_led(void);         /* hoặc macro LED_LD2 trong board_<tên>.h */
```

```c
/* bsp/f446/board_f446.c: mỗi board một file; CMake chọn theo BOARD */
const board_out_t BOARD_OUTPUTS[] = {
    { "LED_LD2",  {0, 5}, 0 },   /* PA5, tắt LED */
    { "RS485_DE", {1, 1}, 0 },   /* PB1, không phát */
    { "PWM_EN",   {2, 8}, 0 },   /* PC8, tắt cầu H */
};
const size_t BOARD_OUTPUTS_N = sizeof BOARD_OUTPUTS / sizeof BOARD_OUTPUTS[0];
```

Hai điều làm BSP hữu ích hơn một đống `#define`: (1) mọi thứ nằm trong **bảng `const`** nên compiler kiểm được kiểu và test host đọc được; (2) giao diện nhỏ, nên thêm board mới là thêm *một thư mục*, không sửa tầng trên.

**Thứ tự `board_init()`.** (1) Đưa các ngõ ra nguy hiểm về trạng thái an toàn *trước hết* (bật clock GPIO, ghi mức an toàn rồi mới đặt chế độ output, để chân không giật trong lúc khởi tạo). (2) Cấu hình clock (HSE/PLL, wait state của flash, kiểm tra clock đã ổn định, có đường lùi về HSI nếu HSE hỏng). (3) Cấu hình chân còn lại (AF, pull). (4) Bật các ngoại vi cấp board cần sớm (nguồn cảm biến, watchdog nếu chính sách yêu cầu). Ngoại vi theo ứng dụng do ứng dụng gọi `uart_init()`, `adc_init()`... sau đó. Lỗi hay gặp: đặt chân PWM là output rồi mới ghi mức an toàn, tạo xung ngắn trên cầu H lúc reset.

**Test BSP trên host.** Bảng chân là dữ liệu nên test được mà không cần board: không có hai ngõ ra trùng chân; mọi ngõ ra có mức an toàn; không có chân trùng với thiết bị debug (SWDIO/SWCLK). Ví dụ (đã biên dịch và chạy với `gcc -std=c11 -Wall -Wextra -Werror`):

```c
static int board_pins_unique(void)
{
    for (size_t i = 0; i < BOARD_OUTPUTS_N; i++)
        for (size_t j = i + 1; j < BOARD_OUTPUTS_N; j++)
            if (BOARD_OUTPUTS[i].pin.port == BOARD_OUTPUTS[j].pin.port &&
                BOARD_OUTPUTS[i].pin.pin  == BOARD_OUTPUTS[j].pin.pin) return 0;
    return 1;
}
/* test: assert(board_pins_unique()); chạy trong CI cho mọi BOARD */
```

**Đưa một board mới lên, danh sách việc.**

1. Sơ đồ nguyên lý → bảng chân (tên chức năng, chân, AF, mức active, mức an toàn). Đây là *tài liệu nguồn*; bảng trong code phải khớp.
2. Clock: loại và tần số thạch anh (hoặc xung từ ST-LINK trên NUCLEO), điện áp cấp quyết định wait state flash và tần số tối đa.
3. Linker script nếu bộ nhớ khác (kích thước flash/RAM, vùng bootloader, Module 07 và 19).
4. `board_init()` theo thứ tự trên, kiểm bằng oscilloscope/analyzer rằng ngõ ra không giật lúc reset.
5. Chạy *blinky* và một ngoại vi mỗi loại (UART echo, ADC đọc điện áp biết trước, CAN loopback) trước khi chạy Application.
6. Test host cho bảng chân; thêm board vào CI với `-DBOARD=<tên>`.
7. Ghi quyết định khác biệt (ví dụ HSE bypass thay vì thạch anh) vào ADR.

**BSP của hãng, của RTOS và của Linux là gì.** Cùng một chữ nhưng không cùng một thứ, nên đọc tài liệu cần biết đang nói về cái nào.

| Ngữ cảnh | "BSP" là | Ghi chú |
|---|---|---|
| Chương trình này (bare-metal/FreeRTOS) | Thư mục `BSP/<board>` tự viết: bảng chân, clock, `board_init()` | Nhỏ, đọc hết được |
| STM32Cube | `Drivers/BSP/STM32F4xx_Nucleo/stm32f4xx_nucleo.c` và các BSP linh kiện (LED, nút, LCD...) của ST | Tiện để chạy nhanh; kiểm tra phiên bản và giấy phép trước khi đưa vào sản phẩm |
| Zephyr | Thư mục `boards/` với mô tả phần cứng (devicetree `.dts`) và cấu hình mặc định (Kconfig) | Phần cứng nằm ngoài code driver (Mục 4.6) |
| Linux nhúng (Yocto, Buildroot) | Tập hợp bootloader, kernel, device tree, driver cho một board | Lớn hơn nhiều; nằm ngoài chương trình này |

**Cạm bẫy.** (a) *BSP phình thành "board.c thần thánh"* chứa cả logic điều khiển: BSP chỉ có dữ liệu và khởi tạo; logic đi lên Application. (b) *`#ifdef BOARD_X` trong Driver* thay vì khai báo khác biệt trong BSP. (c) *Tên chân không nhất quán* giữa hai board (`LED_LD2` ở một board, `LED_STATUS` ở board kia): đặt tên theo **chức năng**, không theo nhãn trên PCB. (d) *Quên đưa chân về an toàn* vì giả định "reset đã làm", trong khi chân thả nổi có thể bật tải. (e) *Sửa file CubeMX sinh ra rồi sinh lại*, mất thay đổi: giữ phần tự viết ngoài các vùng `USER CODE`.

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

Driver F4 → H7: khác IP (DMA/DMAMUX, I2C, CAN→FDCAN, cache). **Interface giữ nguyên, implementation viết lại.** Đó là mục đích của tầng driver; BSP chỉ chứa pin map, clock và khởi tạo cấp board (Mục 3.6).

### 4.3. Cấu hình và build

`board_config.h` do CMake sinh theo `BOARD`; không rải `#ifdef BOARD_X` khắp nơi — mỗi `#ifdef` là một mối nợ. Dùng macro/enum trong BSP thay vì kiểm tra chip trong Application.

### 4.4. Requirement và tài liệu

- Requirement dạng đo được: "Hệ thống phải gửi trạng thái qua CAN mỗi 10 ms ±1 ms."
- **ICD** (Interface Control Document): bảng ID/payload của mọi message.
- Doxygen cho API công khai; sơ đồ kiến trúc (Mermaid/PlantUML) trong repo.
- **Code review:** checklist (UB, tràn, ISR an toàn, thứ tự khóa, kích thước stack), pull request nhỏ, ít nhất một người đọc.
- Semantic versioning: `MAJOR.MINOR.PATCH`, tag trong Git, nhúng version vào firmware (header, Module 19).

**Cách đo tốt "Requirement đo được".** Mỗi requirement có: ID (`REQ-CAN-001`), nội dung có số, phương pháp kiểm, và vết tới test. Ví dụ: `REQ-CAN-001: gửi trạng thái qua CAN ID 0x100 mỗi 10 ms ±1 ms; kiểm bằng analyzer: 1000 frame liên tiếp, 100% thỏa`. Sai lầm hay gặp: "hệ thống phải nhanh" (không đo được), hoặc trộn *làm gì* với *làm thế nào*.

**ADR (Architecture Decision Record) mẫu, 6 dòng.** `Tiêu đề`, `Bối cảnh` (vấn đề và ràng buộc), `Phương án` (≥ 2), `Quyết định`, `Hệ quả` (được/mất), `Trạng thái` (đề xuất/chấp nhận/thay thế). Ví dụ: "ADR-003: dùng register cho UART, ST middleware cho USB: vì UART cần kiểm soát latency và kích thước, USB quá phức tạp để tự viết".

### 4.5. Test được trên host

Thư viện thuần (parser, FSM, filter, control) build bằng GCC host với mock driver. Mục tiêu coverage logic ≥ 80% (đo bằng gcov, Module 22).

### 4.6. Cấu hình phần cứng và C++ nhúng [Awareness]

**Mô tả phần cứng ở đâu?** (1) Bảng `const` trong BSP: đơn giản, compiler kiểm được kiểu, dùng trong chương trình này. (2) Sinh code (CubeMX): nhanh khi dựng mới, khó review khi file sinh bị sửa tay. (3) **DeviceTree + Kconfig** (Zephyr, Linux): mô tả phần cứng và tùy chọn nằm ngoài code driver; mạnh khi nhiều board, đổi lại phải học thêm một hệ công cụ.

**C++ nhúng.** Chương trình dùng C để thấy rõ bộ nhớ và ABI. Dự án lớn có thể dùng C++17/20 theo tập con kỷ luật: `constexpr`, strong type, `std::span` (C++20), RAII cho khóa/tài nguyên, đa hình lúc biên dịch; thường tắt `-fno-exceptions -fno-rtti` và không cấp phát động sau khởi tạo. Thư viện container cấp phát tĩnh như ETL là một lựa chọn. Luôn đo flash/RAM thay vì giả định "miễn phí".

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
        for i, l in enumerate(f.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
            if bad.search(l): print(f"{f}:{i}: {l}"); sys.exit(1)
```

**Kiểm tra phụ thuộc tầng: lưu ý khi chạy.** Script trên *chỉ bắt chuỗi include*; không bắt gọi hàm chip qua extern, nhưng đủ để chặn lỗi phổ biến nhất. Đọc file bằng `read_text(encoding="utf-8")` (đã đặt trong tài liệu) vì trên Windows mặc định cp1252 sẽ lỗi `UnicodeDecodeError` với comment tiếng Việt. Mở rộng: duyệt cả thư mục `Drivers/include` để cấm include `stm32*`, và tạo đồ thị `#include` để phát hiện vòng (DFS, Thử thách 3). Chạy script trong CI với mã thoát khác 0 khi có vi phạm; đã kiểm trên cây thử: báo `Application/a.c:1: #include "stm32f4xx.h"` rồi thoát với mã 1.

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
| 14.7 | Viết BSP cho một board thứ ba (board tùy biến hoặc `host_mock`): `board.h`, bảng chân, `board_init()`, test host | Application không đổi; test bảng chân chạy trong CI; có đo/giả lập chứng minh ngõ ra không giật lúc reset |

**Gợi ý thực hiện từng lab:**

- *14.1:* viết 8–12 requirement cho bộ ghi dữ liệu: chu kỳ lấy mẫu (10 ms ±0.1 ms), định dạng gói (SOF, LEN, CRC), tốc độ UART, hành vi khi mất nguồn, mức tiêu thụ... Mỗi cái có phương pháp kiểm.
- *14.2:* CMake `option(BOARD "f446|h755")` và `if(BOARD STREQUAL "f446")` chọn nguồn; một lệnh `cmake -DBOARD=f446 && cmake -DBOARD=h755` build hai cấu hình (nếu không có toolchain H755, chỉ build phần host + tạo cấu hình giả).
- *14.3:* dùng bảng kỳ vọng 4×5 như trên; thêm test cho chuỗi sự kiện (`START, FAULT, RESET`) và kiểm `ESTOP` ưu tiên.
- *14.4:* nếu chưa có H755, port sang `host_mock` rồi mô tả phần phải viết lại cho H755 (DMA→DMAMUX, I2C IP mới).
- *14.5:* thêm vào CI/`tools/check_labs.py` như một bước; kiểm trên một vi phạm cố ý rồi xóa.
- *14.6:* review chéo bằng checklist ở Mục 4.4; đo số nhận xét và xử lý từng cái (commit riêng).
- *14.7:* bắt đầu bằng bảng chân từ sơ đồ nguyên lý (hoặc từ tài liệu NUCLEO), viết `board_<tên>.c` và test `board_pins_unique`. Nếu không có phần cứng: dùng `host_mock` với `board_init()` ghi log thứ tự thao tác, rồi kiểm *các ngõ ra an toàn xuất hiện trước mọi lệnh đặt chế độ*. Nếu có logic analyzer: bắt chân ngõ ra trong lúc reset.

## 9. Engineering Challenges

1. Thay hàng đợi sự kiện bằng RTOS queue mà không đổi Application (chuẩn bị Module 17).
2. Thêm "logger" middleware ghi qua UART/ITM/RAM buffer, chọn lúc runtime.
3. Tính biểu đồ phụ thuộc include và phát hiện vòng lặp phụ thuộc bằng script.
4. Sinh `board_<tên>.c` và tài liệu bảng chân từ **một** tệp mô tả (YAML/CSV), có kiểm tra khớp với sơ đồ nguyên lý.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích các kiểu kiến trúc và dependency inversion |
| L2 | Tự dựng firmware phân tầng chạy được |
| L3 | Phát hiện vi phạm tầng, vòng phụ thuộc, race trong thiết kế |
| L4 | Kiến trúc port được giữa hai dòng chip, có tài liệu và test |

Yêu cầu qua module: L4 (module trọng tâm).

### Câu hỏi tự kiểm tra

1. *Vì sao không gọi `fsm_step` trực tiếp từ ISR?* Race với vòng chính; dùng hàng đợi sự kiện rồi xử lý ở một ngữ cảnh.
2. *Application cần ghi log mà không biết UART: thiết kế thế nào?* Application → `log_write()` (middleware) → sink/driver API; sink tráo được.
3. *Hai cách chọn implementation của một interface, đánh đổi gì?* Lúc link: không tốn runtime nhưng một implementation mỗi build; lúc chạy (con trỏ hàm): linh hoạt, tốn gián tiếp.
4. *Requirement nào đo được?* "Gửi mỗi 10 ms ±1 ms" (có số, có phương pháp kiểm).
5. *Vì sao mỗi `#ifdef BOARD_X` là mối nợ?* Tăng tổ hợp cấu hình phải kiểm, khó test, rải kiến thức chip vào logic.
6. *Super loop với tác vụ chậm nhất 8 ms: lệnh khẩn cấp được xử lý trong bao lâu?* Tới ~tổng chu kỳ vòng lặp (ở ví dụ 9.9 ms): đó là lý do cần ngắt/event-driven cho tác vụ có deadline ngắn.
7. *HAL và BSP khác nhau thế nào?* HAL/LL điều khiển chip, dùng chung cho mọi board dùng chip đó; BSP chứa những gì phụ thuộc board: bảng chân, clock theo thạch anh, thiết bị gắn trên board, trạng thái an toàn.
8. *Vì sao `board_init()` ghi mức an toàn trước khi đặt chân là output?* Để chân không phát xung ngắn (ví dụ bật cầu H) trong khoảng giữa lúc chuyển chế độ và lúc ghi mức.
9. *Nên đặt tên chân theo nhãn PCB hay theo chức năng?* Theo chức năng (`LED_STATUS`), để Application không đổi khi đổi board.
