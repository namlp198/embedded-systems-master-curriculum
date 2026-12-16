# Module 02. C Programming for Embedded Systems

> **Track:** Core · **Thời lượng:** ~70 giờ · **Tiên quyết:** Module 00, 01

## 0. Module Info

**Deliverable:** thư viện C độc lập (không Arduino, không STM32 HAL) gồm ring buffer, memory pool, packet parser, bit library, có unit test host cho mọi hàm public.

**Tiêu chí đạt:**
- Build sạch với `-Wall -Wextra -Wconversion -Werror` và `cppcheck` không cảnh báo mới.
- Mỗi hàm public có ≥ 1 test bình thường và ≥ 1 test biên (đầy, rỗng, độ dài 0, con trỏ NULL).
- Giải thích đúng vị trí bộ nhớ (stack/heap/.data/.bss/.rodata) của 8 biến trong đề kiểm tra.

## 1. Learning Objectives

1. Dùng con trỏ, struct, union, enum, function pointer đúng và an toàn.
2. Giải thích memory layout, alignment, padding, endianness.
3. Dùng `const`, `volatile`, `static`, `extern`, `restrict` đúng nghĩa.
4. Nhận diện undefined behavior (UB) và các lỗi tràn số, aliasing.
5. Thiết kế module C có header rõ ràng, tách interface và implementation.
6. Áp dụng coding standard (MISRA/CERT mức cơ bản) và static analysis.

## 2. Prerequisites

Module 00 (build, unit test), Module 01 (số nguyên, bitwise).

## 3. Core Theory

### 3.1. Kiểu dữ liệu có kích thước cố định

Dùng `<stdint.h>`: `uint8_t`, `int16_t`, `uint32_t`... và `size_t` cho kích thước. Tránh `int`/`long` khi quan tâm độ rộng (trên Cortex-M `int` là 32 bit, nhưng trên PC khác).

**Vì sao phải dùng kiểu có kích thước.** Chuẩn C chỉ đảm bảo `char` ≥ 8 bit, `int` ≥ 16 bit, `long` ≥ 32 bit. Trên Cortex-M, `int` và `long` đều 32 bit; trên PC 64 bit Linux `long` là 64 bit, trên Windows lại 32 bit. Một cấu trúc dữ liệu dùng `long` sẽ có kích thước khác nhau giữa test host và firmware, làm test "xanh" nhưng board sai. Quy tắc: mọi thứ chạm thanh ghi, giao thức, lưu trữ dùng `uint8_t/uint16_t/uint32_t`; bộ đếm và chỉ số dùng `size_t` hoặc `uint32_t`; `int` chỉ cho biến tạm không quan tâm độ rộng.

Một số điểm dễ vấp:

- `char` **có dấu hay không là do compiler** (ARM GCC mặc định là *không dấu*, x86 GCC là có dấu). Với dữ liệu byte luôn dùng `uint8_t`; với văn bản dùng `char`, và đừng so sánh `char` với giá trị ≥ 128.
- `bool` từ `<stdbool.h>`; không dùng `int` làm cờ nếu chỉ có hai giá trị. Gán giá trị khác 0 cho `bool` luôn ra `true`, còn gán cho `uint8_t` thì không.
- Hậu tố hằng: `1u`, `1UL`, `1.0f` quyết định kiểu của phép tính (bài học Module 01).
- `enum` trong C có kiểu nền là `int` (kích thước compiler quyết định). Trong cấu trúc truyền qua dây hoặc lưu flash, dùng `uint8_t` và đặt giá trị enum thành hằng, đừng lưu thẳng `enum`.
- `uint_fast8_t` có thể 32 bit trên ARM (nhanh hơn); chỉ dùng khi không quan tâm kích thước lưu trữ.

### 3.2. Bộ nhớ của một chương trình C

| Vùng | Chứa | Vòng đời |
|---|---|---|
| `.text` | Code | Toàn chương trình |
| `.rodata` | Hằng (`const` toàn cục, chuỗi literal) | Toàn chương trình |
| `.data` | Biến toàn cục/static đã khởi tạo ≠ 0 | Toàn chương trình |
| `.bss` | Biến toàn cục/static khởi tạo 0 hoặc không khởi tạo | Toàn chương trình |
| Stack | Biến cục bộ, địa chỉ trả về | Theo lời gọi hàm |
| Heap | `malloc` | Đến khi `free` |

**Ví dụ phân loại biến.** Xét đoạn mã:

```c
const uint16_t kTable[4] = {1, 2, 3, 4};   // .rodata (flash) vì const toàn cục
uint32_t g_count = 5;                      // .data   (RAM, giá trị ban đầu 5 lưu trong flash)
uint32_t g_total;                          // .bss    (RAM, xóa về 0 lúc khởi động)
static uint8_t s_buf[256];                 // .bss
void f(void) {
    static uint32_t calls;                 // .bss, nhưng chỉ nhìn thấy trong f
    uint32_t local;                        // stack (hoặc thanh ghi)
    char *msg = "hello";                   // msg ở stack/thanh ghi; chuỗi "hello" ở .rodata
    uint8_t *p = malloc(16);               // p ở stack; 16 byte ở heap
}
```

**Khởi động chương trình** (Module 07): trước `main`, startup code copy `.data` từ flash sang RAM và xóa `.bss`. Vì vậy biến toàn cục `= 5` mới có giá trị 5 khi vào `main`, và biến `static` không khởi tạo mặc định bằng 0. Biến cục bộ **không** được khởi tạo: đọc trước khi gán là UB (Mục 4.3).

**Stack.** Mỗi lần gọi hàm, CPU đẩy địa chỉ trả về và hàm đẩy biến cục bộ lên stack; stack lớn dần về địa chỉ thấp trên ARM. Tràn stack không báo lỗi: nó ghi đè `.bss`/`.data` hoặc heap ngay bên dưới, gây lỗi kỳ quặc cách xa chỗ gây ra. Cách phòng: tránh mảng cục bộ lớn (`char buf[1024]` trong ISR), không đệ quy, đo bằng `-fstack-usage` (file `.su` cho mỗi hàm) và tô màu stack bằng mẫu `0xDEADBEEF` rồi tìm mức tô còn lại (Module 22).

**Heap trên MCU.** `malloc` có thời gian chạy không xác định, gây **phân mảnh** (đủ tổng dung lượng nhưng không còn khối liền kề đủ lớn), và có thể thất bại lúc chạy sau nhiều ngày. Vì thế firmware sản phẩm cấp phát *tĩnh* hoặc dùng *memory pool* khối cố định (lab 04): cấp phát/giải phóng O(1), không phân mảnh vì mọi khối cùng kích thước.

### 3.3. Con trỏ

- `T *p`: p lưu địa chỉ; `p + 1` tiến `sizeof(T)` byte.
- `const T *p` (dữ liệu hằng), `T *const p` (con trỏ hằng), `const T *const p`.
- Mảng truyền vào hàm suy biến thành con trỏ: luôn truyền kèm độ dài.

**Số học con trỏ và mảng.** `uint32_t arr[4]` ở địa chỉ `0x2000_0100`: `arr + 1` là `0x2000_0104` (tiến theo `sizeof(T)`), và `arr[i]` định nghĩa chính xác là `*(arr + i)`. Trừ hai con trỏ cùng mảng cho số phần tử (`ptrdiff_t`). Chỉ so sánh/trừ con trỏ cùng một mảng; ngoài ra là UB.

**Mảng khác con trỏ.** `sizeof(arr)` là 16 (cả mảng) nhưng khi truyền vào hàm, tham số chỉ còn là con trỏ nên `sizeof` trong hàm là 4. Đó là lý do mọi hàm nhận mảng phải nhận thêm độ dài và vì sao `ARRAY_LEN(a)` (4.5) dùng sai trên tham số hàm cho kết quả vô nghĩa.

**`const` đọc từ phải sang trái.** `const uint8_t *p`: "p là con trỏ tới uint8_t hằng": không sửa được `*p`, đổi được `p`. `uint8_t *const p`: không đổi được `p`. `const uint8_t *const p`: cả hai. Ghi `const` cho mọi tham số con trỏ chỉ để đọc là tài liệu tốt nhất cho người dùng hàm và cho phép compiler cảnh báo khi vô tình ghi.

**`void *`.** Con trỏ "không kiểu", dùng cho callback chứa ngữ cảnh (`void *ctx`). Chuyển lại sang `T *` đúng kiểu mới được dùng; chuyển sai kiểu là lỗi thầm lặng.

**Con trỏ tới thanh ghi.** `#define GPIOA_ODR (*(volatile uint32_t *)0x40020014u)`: ép số thành địa chỉ, `volatile` để compiler không bỏ truy cập. Cấu trúc `gpio_regs_t` cho phép viết `GPIOA->ODR`; offset từng trường phải khớp reference manual (ODR = 0x14, BSRR = 0x18, AFR[0] = 0x20; kiểm bằng `_Static_assert(offsetof(...))`).

**Lỗi con trỏ hay gặp.** Dùng sau khi hết vòng đời (con trỏ tới biến cục bộ đã return), con trỏ chưa khởi tạo, lệch 1 phần tử (`i <= n` thay vì `i < n`), và quên rằng `sizeof(p)` của con trỏ là 4, không phải kích thước vùng nó trỏ tới.

### 3.4. Struct, alignment, padding

```c
struct A { uint8_t a; uint32_t b; uint8_t c; };  // sizeof = 12 (padding)
struct B { uint32_t b; uint8_t a; uint8_t c; };  // sizeof = 8
```

Truy cập `uint32_t` không căn 4 byte: Cortex-M3/M4 cho phép với một số lệnh nhưng chậm và có thể fault (LDM/LDRD, M0). Dùng `memcpy` để đọc dữ liệu từ buffer byte thay vì ép kiểu con trỏ.

**Quy tắc căn hàng.** Mỗi kiểu có yêu cầu căn hàng = kích thước của nó (với kiểu ≤ 4 byte). Compiler chèn *padding* để mỗi trường nằm đúng địa chỉ, và đệm thêm cuối để mảng struct vẫn căn đúng. Đã kiểm với GCC: `struct A { uint8_t a; uint32_t b; uint8_t c; }` có `sizeof = 12`, `offsetof(b) = 4` (3 byte đệm sau `a`, 3 byte đệm cuối), còn `struct B` đổi chỗ chỉ còn 8. Quy tắc tiết kiệm RAM: sắp trường từ lớn đến nhỏ.

**`__attribute__((packed))`** bỏ padding (`struct P` ở trên có `sizeof = 6`), cần khi khớp bố cục byte trên dây hoặc trong flash. Cái giá:

- Truy cập `P.b` thành truy cập không căn hàng: chậm, và trên Cortex-M0 là HardFault; trên M4 một số lệnh (LDM, LDRD, các lệnh exclusive) vẫn fault.
- Lấy địa chỉ trường packed (`&p.b`) rồi dùng như `uint32_t *` là UB; GCC cảnh báo `-Waddress-of-packed-member`.
- Cách an toàn: *đừng* ép con trỏ. Đọc bằng `memcpy` hoặc ghép byte (`load_be32`), hoặc để compiler tự xử lý khi truy cập trường qua biến struct (nó sinh code đúng).

**Bit-field** (`uint8_t mode:2;`) có thứ tự bit và padding do compiler quyết định (implementation-defined), nên *không* dùng để khớp thanh ghi hay giao thức. Dùng mặt nạ và dịch bit, hoặc các macro `_Pos/_Msk` như CMSIS.

**Kiểm tra bố cục lúc biên dịch:** `_Static_assert(sizeof(pkt_hdr_t) == 6, "header");` và `_Static_assert(offsetof(pkt_hdr_t, len) == 4, "len");`. Nếu ai đó thêm trường hoặc đổi packed, build thất bại thay vì hỏng dữ liệu im lặng.

**Union và type punning.** Trong C (không phải C++), đọc `union` bằng thành viên khác với lần ghi là được định nghĩa, nên dùng khi cần xem bit của float. Cách an toàn khác là `memcpy(&u, &f, 4)`. Ép con trỏ `*(uint32_t*)&f` vi phạm strict aliasing (Mục 4.3).

### 3.5. Endianness

Cortex-M chạy little-endian. Protocol mạng thường big-endian. Chuyển bằng dịch bit, không bằng ép kiểu:

```c
static inline uint32_t load_be32(const uint8_t *p)
{ return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]; }
```

**Quy tắc vàng:** đừng bao giờ ép con trỏ buffer byte sang `uint32_t *` rồi đọc, vì (1) sai căn hàng, (2) sai thứ tự byte nếu giao thức big-endian, (3) vi phạm aliasing. `load_be32` ở trên giải quyết cả ba: nó ghép theo trọng số byte, không phụ thuộc endianness của CPU.

Ví dụ: gói chứa `0x12 0x34 0x56 0x78`. `load_be32` trả `0x12345678` trên *mọi* CPU. Còn `*(uint32_t*)p` trả `0x78563412` trên Cortex-M. Chiều ngược lại (ghi) tương tự: `p[0] = v >> 24; p[1] = v >> 16; ...`. Cortex-M có lệnh `REV` đảo byte nhanh (`__REV(x)` của CMSIS), nhưng dịch bit đủ nhanh và portable; compiler thường nhận ra mẫu này và dùng `REV`.

## 4. Deep Dive

### 4.1. `volatile`

Báo compiler: mỗi lần đọc/ghi trong source là một truy cập thật, không được bỏ, gộp, đổi thứ tự **so với các truy cập volatile khác**.

```c
#define GPIOA_ODR (*(volatile uint32_t *)0x40020014u)

volatile uint8_t flag;     // ISR đặt, main đọc
while (!flag) { }          // không có volatile → compiler có thể biến thành vòng lặp vô hạn
```

Giới hạn: `volatile` **không** đảm bảo atomic (đọc 32 bit trên bus 16 bit, `x++` là đọc-sửa-ghi), **không** là memory barrier giữa volatile và không volatile, **không** thay mutex.

Lưu ý: nếu ISR và main chạy trên MỘT lõi, `volatile` kèm thứ tự truy cập đúng thường đủ cho cờ/ring buffer đơn giản. Nhưng theo C11, truy cập `volatile` giữa hai luồng thực thi (hoặc lõi) khác nhau là data race; bản reference của lab 02.2 dùng `_Atomic` với acquire/release.

**Bằng chứng từ assembly.** Biên dịch `arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -O2` hai vòng chờ giống hệt nhau, chỉ khác `volatile`:

```asm
wait_plain:                 wait_vol:
    ldr  r3, .L11               ldr  r2, .L17
    ldr  r3, [r3]           .L14:
    cbnz r3, .L8                ldr  r3, [r2]      @ đọc lại mỗi vòng
.L10:                           cmp  r3, #0
    b    .L10   @ lặp vô hạn    beq  .L14
.L8: bx lr                      bx   lr
```

Không `volatile`, compiler đọc `flag` *một lần*, thấy bằng 0 và chứng minh được "không ai trong chương trình này thay đổi nó", nên biến vòng lặp thành `b .` vĩnh viễn. ISR sửa `flag` nằm *ngoài* hiểu biết của nó; `volatile` là cách nói "đừng tin vào giả định đó".

**Ba chỗ dùng `volatile` đúng:** (1) thanh ghi ngoại vi ánh xạ bộ nhớ; (2) biến chia sẻ giữa ISR và chương trình chính; (3) biến thay đổi bởi DMA hoặc debugger. *Không* dùng `volatile` để "làm cho thread-safe" hay làm delay.

**`volatile` không làm cho phép tính nguyên tử.** `counter++` ở trên biên dịch thành *ba* lệnh:

```asm
ldr r3, [r2]     @ đọc
adds r3, r3, #1  @ cộng
str r3, [r2]     @ ghi
```

Nếu ISR cũng tăng `counter` và ngắt xảy ra giữa `ldr` và `str`, một lần tăng bị mất. Cách xử lý (từ nhẹ đến nặng): chỉ một bên được ghi một biến (SPSC); tắt ngắt quanh đoạn găng (`__disable_irq()`/`__enable_irq()` hoặc lưu-khôi phục `PRIMASK`); lệnh độc quyền `LDREX/STREX` hay `_Atomic` của C11; hoặc dùng RTOS mutex nếu có nhiều task. Truy cập 64 bit (`uint64_t`) trên Cortex-M cũng *không* nguyên tử vì cần hai lệnh 32 bit.

**Thứ tự (ordering).** `volatile` chỉ giữ thứ tự giữa các truy cập `volatile` với nhau. Trên một lõi, việc compiler sắp xếp lại ghi dữ liệu thường vẫn sao đúng ý khi chỉ có một ISR, nhưng để chắc chắn khi "ghi dữ liệu rồi mới báo cờ", chặn compiler bằng `__asm volatile("" ::: "memory")` hoặc `atomic_signal_fence`; trên đa lõi hoặc có cache phải dùng barrier phần cứng (`__DMB`, Module 06, 18, 21).

**Vì sao ring buffer SPSC an toàn?** `head` chỉ do bên ghi sửa, `tail` chỉ do bên đọc sửa; mỗi bên chỉ *đọc* chỉ số của bên kia. Ghi dữ liệu vào `buf[h]` xảy ra trước khi cập nhật `head`; nên bên đọc thấy `head` mới thì dữ liệu đã nằm trong buffer. Vì thế cần đúng thứ tự ghi `buf` → `head` (release) và đọc `head` → `buf` (acquire), và đó là điều bản C11 atomic trong lab 02 đảm bảo.

### 4.2. `static`, `extern`, linkage

- `static` ở cấp file: biến/hàm chỉ thấy trong translation unit (internal linkage).
- `static` trong hàm: sống toàn chương trình, vị trí `.data`/`.bss`.
- `extern`: khai báo, định nghĩa ở nơi khác. Header chỉ nên chứa khai báo.

**Cấu trúc file chuẩn.**

```c
/* uart.h: giao diện công khai, chỉ khai báo */
#ifndef UART_H
#define UART_H
#include <stdint.h>
int uart_init(uint32_t baud);
#endif

/* uart.c */
#include "uart.h"
static uint8_t s_rx[128];            // dữ liệu nội bộ: static
static void rx_isr_common(void) {}   // hàm nội bộ: static
int uart_init(uint32_t baud) { ... } // hàm công khai: không static
```

Quy ước: mọi thứ không cần cho người khác thì `static` (giảm xung đột tên, cho compiler tối ưu inline); header có include guard (hoặc `#pragma once`); không định nghĩa biến trong header (mỗi `.c` include sẽ tạo một bản, gây `multiple definition`). Hàm nhỏ định nghĩa trong header phải là `static inline`.

### 4.3. Undefined behavior thường gặp

| UB | Ví dụ |
|---|---|
| Tràn số có dấu | `INT_MAX + 1` |
| Dịch quá độ rộng | `1u << 32` |
| Truy cập ngoài mảng | `a[n]` với mảng n phần tử |
| Con trỏ NULL, dangling | dùng sau `free`, trả về địa chỉ biến cục bộ |
| Strict aliasing | `*(uint32_t*)&f` với `float f` |
| Dùng biến chưa khởi tạo | đọc biến cục bộ chưa gán |

Compiler tối ưu dựa trên giả định "không có UB", nên lỗi thường chỉ xuất hiện ở `-O2`.

**Vì sao UB nguy hiểm: compiler dùng nó để tối ưu.** Ví dụ thực (đã biên dịch ARM `-O2`):

```c
int sat_check(int a) { return a + 1 > a; }   // → movs r0, #1 ; bx lr
```

Compiler biết tràn số có dấu là UB nên giả định `a + 1 > a` *luôn đúng*, và trả hằng 1; kiểm tra tràn của bạn bị xóa. Cách viết đúng: `return a < INT_MAX;`, hoặc dùng số không dấu, hoặc `__builtin_add_overflow`. Tương tự, `if (p == NULL)` đặt *sau* khi đã dùng `*p` có thể bị xóa vì compiler suy ra `p` không NULL.

**Phân biệt ba khái niệm.** *Undefined*: chuẩn không đặt yêu cầu nào, chương trình có thể làm bất cứ gì. *Unspecified*: có nhiều kết quả hợp lệ, không phải ghi lại (thứ tự đánh giá đối số hàm). *Implementation-defined*: compiler phải ghi tài liệu (dịch phải số âm, kích thước `int`, `char` có dấu hay không).

**Phát hiện:** `-fsanitize=undefined,address` trên host (chạy test với nó thường xuyên), cảnh báo `-Wall -Wextra -Wconversion`, phân tích tĩnh `-fanalyzer`, và đọc assembly khi nghi ngờ. Bộ 10 ví dụ ở `labs/module-02/spec/ub` kèm đáp án đo thật; chú ý hai lỗi (aliasing, biến chưa khởi tạo) mà sanitizer *không* thấy, nên phải dựa vào cảnh báo trình biên dịch và review.

**Phân biệt lỗi.** Nếu bản `-O0` chạy đúng nhưng `-O2` sai, 95% là UB hoặc thiếu `volatile` trong code của bạn, không phải lỗi compiler.

### 4.4. Function pointer và callback

```c
typedef struct { int (*init)(void); int (*write)(const uint8_t *, size_t); } uart_ops_t;
extern const uart_ops_t uart_hw_ops;      // implement bằng register
extern const uart_ops_t uart_mock_ops;    // dùng trong unit test
```

Đây là cơ chế để driver không phụ thuộc phần cứng và để test trên host (Module 14).

**Mẫu "ngữ cảnh + hàm".** Callback thật cần mang theo dữ liệu của người đăng ký; C không có closure nên dùng `void *ctx`:

```c
typedef void (*event_cb_t)(void *ctx, uint32_t flags);
typedef struct { event_cb_t cb; void *ctx; } listener_t;

void on_rx(void *ctx, uint32_t flags) {
    uart_t *u = (uart_t *)ctx;            // ép lại đúng kiểu đã đăng ký
    u->rx_events |= flags;
}
// khi ISR xong: if (l->cb) l->cb(l->ctx, FLAG_RX);
```

**Vì sao cần.** (1) *Tách phần cứng*: driver nhận `const uart_ops_t *ops` thay vì gọi thanh ghi trực tiếp; thử trên host bằng `uart_mock_ops` ghi vào buffer và có thể "gài" lỗi (ghi dở, hết chỗ), điều khó tạo trên board (lab 03). (2) *Mở rộng*: thêm thiết bị mới là thêm một bảng ops, không sửa logic chung. Chi phí: một lần gọi gián tiếp (vài chu kỳ) và con trỏ hàm trong flash nếu bảng khai báo `const`.

**Cẩn thận trong ISR:** callback chạy trong ngữ cảnh ngắt; không được gọi hàm chặn, không `malloc`, thời gian ngắn. Khi cần việc nặng, callback chỉ đặt cờ/đẩy vào queue cho vòng lặp chính xử lý (đúng mẫu của `consumer_on_dma` trong lab 07).

### 4.5. Macro an toàn

```c
#define ARRAY_LEN(a)  (sizeof(a) / sizeof((a)[0]))
#define MIN(a,b)      ((a) < (b) ? (a) : (b))   // đánh giá đối số hai lần → tránh side effect
```

Ưu tiên `static inline` hơn macro hàm; dùng `enum`/`static const` thay `#define` hằng khi có thể.

**Bẫy của macro.**

- **Đánh giá đối số nhiều lần:** `MIN(a++, b)` mở rộng thành `((a++) < (b) ? (a++) : (b))`, tăng `a` hai lần. (Tài liệu gốc ghi "tránh side effect" nghĩa là cần tránh truyền biểu thức có side effect vào macro.) Dùng `static inline` để đối số được tính đúng một lần.
- **`ARRAY_LEN` chỉ đúng với mảng thật,** không đúng với tham số hàm hay con trỏ: nó chia `sizeof(con trỏ)` (4) cho kích thước phần tử và cho kết quả sai mà không báo lỗi. GCC có `-Wsizeof-pointer-div` bắt lỗi này.
- **Macro nhiều câu lệnh** phải bọc `do { ... } while (0)` để dùng an toàn dưới `if` không ngoặc.
- **Dấu ngoặc:** bọc mỗi tham số và cả biểu thức; `#define SQ(x) x*x` cho `SQ(a+1) = a+1*a+1`.

**X-macro**: một bảng định nghĩa cho nhiều mục đích, tránh lệch giữa enum và chuỗi tên.

```c
#define ERROR_LIST(X) X(OK, "ok") X(TIMEOUT, "timeout") X(CRC, "crc error")
typedef enum {
#define X(n, s) ERR_##n,
    ERROR_LIST(X)
#undef X
} err_t;
static const char *const err_str[] = {
#define X(n, s) s,
    ERROR_LIST(X)
#undef X
};
```

### 4.6. Coding standard và static analysis

- **MISRA C:2012/2023:** tập quy tắc cho C an toàn; mỗi rule có phân loại Mandatory/Required/Advisory; vi phạm có chủ đích phải ghi *deviation*.
- **SEI CERT C:** quy tắc về integer, array, string, memory.
- Công cụ: `cppcheck` (có addon MISRA), `clang-tidy`, GCC `-fanalyzer`.

**Ví dụ các quy tắc MISRA C:2012 hay gặp** (chỉ minh họa; luôn đọc bản chính thức): cấm đệ quy (Rule 17.2); không dùng cấp phát động của `<stdlib.h>` (Rule 21.3, Dir 4.12); mọi `switch` có `default` (Rule 16.4); không ép ngầm giữa các "kiểu cơ bản" khác loại (nhóm Rule 10.x, nhắc lại bài học integer promotion). Hãy xem MISRA như danh sách lỗi thật đã từng gây sự cố, chứ không phải thủ tục.

**Mẫu xử lý lỗi.** Chọn *một* quy ước toàn dự án: hàm trả `enum` trạng thái (như `line_send` trong lab 03: `LINE_OK = 0`, mã âm cho từng loại lỗi), kết quả đưa qua tham số con trỏ ra, và kiểm tra mọi giá trị trả về. `assert` (chỉ bật ở debug) cho giả định nội bộ *không bao giờ* sai; kiểm tra tham số bằng `if` và trả lỗi cho dữ liệu đến từ bên ngoài (từ dây, người dùng, cảm biến). Không dùng `errno` trong ISR hay RTOS vì chia sẻ toàn cục.

**Static analysis là bước build, không phải "việc làm sau".** Chạy `-Wall -Wextra -Wconversion -Werror` và `-fanalyzer` ngay trong CMake (như `labs/CMakeLists.txt` với `LABS_STRICT`). `cppcheck`/`clang-tidy` bổ sung các luật mà compiler không kiểm.

### 4.7. Mocking, faking và CI cơ bản

**Test seam.** Muốn test logic mà không có phần cứng, code dưới test phải có "khe" để thay phần phụ thuộc: (1) truyền con trỏ hàm hoặc bảng `ops` (mục 4.4); (2) thay lúc link (link file fake thay cho driver thật, API giữ nguyên, hợp với code không muốn đổi chữ ký); (3) thay header khi build test. Chọn (1) khi cần nhiều bản cài đặt lúc chạy, (2) khi chỉ cần thay lúc test.

**Stub, fake, mock.** *Stub* chỉ trả giá trị cố định. *Fake* có hành vi đơn giản và ghi lại lời gọi để test kiểm tra sau. *Mock* khai báo trước kỳ vọng (gọi gì, mấy lần, thứ tự) và tự báo lỗi (ví dụ CMock sinh từ header). Fake thường đủ; mock kiểm tra chi tiết lời gọi dễ làm test vỡ khi đổi cách cài đặt mà hành vi vẫn đúng.

**Fake viết tay** (đã biên dịch bằng gcc host với `-Wall -Wextra -Wconversion -Wshadow -Wpedantic -Werror` và chạy đạt):

```c
typedef int (*i2c_read_fn)(uint8_t addr, uint8_t reg, uint8_t *buf, size_t n);

static int temp_read_centi(i2c_read_fn rd, int32_t *out)
{
    uint8_t b[2];
    if (rd(0x48u, 0x00u, b, sizeof b) != 0) return -1;
    int16_t raw = (int16_t)(((uint16_t)b[0] << 8) | b[1]);
    *out = ((int32_t)(raw / 16) * 625) / 100;      /* 12 bit, 0.0625 °C/LSB */
    return 0;
}

/* fake: ghi lại lời gọi và trả dữ liệu do test cài đặt */
static struct { unsigned calls; uint8_t addr, reg; int ret; uint8_t data[2]; } fake;
static int fake_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, size_t n)
{
    fake.calls++; fake.addr = addr; fake.reg = reg;
    for (size_t i = 0; i < n && i < sizeof fake.data; i++) buf[i] = fake.data[i];
    return fake.ret;
}
```

Test cần có: giá trị dương, giá trị âm (`0xE7 0x00` → −25.00 °C) và lỗi bus (hàm trả −1). Lỗi bus khó tạo trên board nhưng tạo bằng fake chỉ cần một dòng.

**FFF (Fake Function Framework)** là một header sinh sẵn các fake kiểu này. Ví dụ dưới đây *chưa biên dịch ở đây* (repo không kèm `fff.h`; tải từ dự án `meekrosoft/fff`):

```c
#include "fff.h"
DEFINE_FFF_GLOBALS;
FAKE_VALUE_FUNC(int, i2c_read, uint8_t, uint8_t, uint8_t *, size_t);

void setUp(void) { RESET_FAKE(i2c_read); FFF_RESET_HISTORY(); }

void test_bus_error(void) {
    int32_t t = 0;
    i2c_read_fake.return_val = -5;
    TEST_ASSERT_EQUAL_INT(-1, temp_read_centi(i2c_read, &t));   // đưa fake vào qua test seam
    TEST_ASSERT_EQUAL_UINT(1, i2c_read_fake.call_count);
}
```

**CI cơ bản (làm ngay từ module này).** Mỗi lần push, máy sạch tự build và test: phát hiện "chỉ chạy được trên máy tôi" từ sớm. Bốn bước, theo thứ tự: build host với `-Werror`; chạy unit test; static analysis (`-fanalyzer`, `cppcheck`); kiểm định dạng (`clang-format --dry-run --Werror` sau khi đã có file `.clang-format`). Ví dụ tối giản cho GitHub Actions (đặt ở `.github/workflows/ci.yml`); repo này có workflow của chính nó ở cùng đường dẫn:

```yaml
name: ci
on: [push, pull_request]
jobs:
  host:
    runs-on: ubuntu-24.04
    steps:
      - uses: actions/checkout@v4
      - run: sudo apt-get update && sudo apt-get install -y cmake ninja-build cppcheck
      - run: cmake -S . -B build -G Ninja && cmake --build build
      - run: ctest --test-dir build --output-on-failure --no-tests=error
      - run: cppcheck --enable=warning,style --error-exitcode=1 src/
```

Một pipeline chưa từng đỏ thì chưa chứng minh gì: cố ý làm hỏng một test, xác nhận nó đỏ, rồi sửa. Cross-compile, ngưỡng kích thước, coverage và HIL thuộc Module 22.

## 5. STM32 Implementation

Module này chạy trên host, nhưng dùng tư duy MCU:
- Không `malloc` sau khởi tạo; dùng cấp phát tĩnh/memory pool.
- Mọi buffer có kích thước compile-time, độ dài lũy thừa của 2 (mask thay `%`).
- Không dùng `printf` float trong ISR; không đệ quy.

## 6. Register-level Implementation

Mô phỏng thanh ghi trên host để test driver:

```c
/* gpio_regs.h */
typedef struct { volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2]; } gpio_regs_t;

#ifdef HOST_TEST
extern gpio_regs_t fake_gpioa;
#define GPIOA ((gpio_regs_t *)&fake_gpioa)
#else
#define GPIOA ((gpio_regs_t *)0x40020000u)
#endif
```

Ring buffer (SPSC, lock-free khi một ISR ghi, main đọc, độ dài lũy thừa 2):

```c
typedef struct { uint8_t *buf; uint32_t mask; volatile uint32_t head, tail; } rb_t;

bool rb_put(rb_t *r, uint8_t b) {
    uint32_t h = r->head;
    if (((h + 1u) & r->mask) == r->tail) return false;   // đầy
    r->buf[h] = b;
    r->head = (h + 1u) & r->mask;                        // ghi head sau cùng
    return true;
}
bool rb_get(rb_t *r, uint8_t *b) {
    uint32_t t = r->tail;
    if (t == r->head) return false;                      // rỗng
    *b = r->buf[t];
    r->tail = (t + 1u) & r->mask;
    return true;
}
```

Lưu ý: SPSC an toàn trên Cortex-M vì ghi 32 bit là atomic và chỉ một bên sửa mỗi chỉ số; khi nhiều producer hoặc có cache/đa lõi cần barrier (Module 18, 21).

## 7. HAL/LL Comparison

Chưa áp dụng. Chuẩn bị: đọc `stm32f4xx_hal_uart.c` tìm cách HAL xử lý buffer nhận (`pRxBuffPtr`, `RxXferCount`); đối chiếu với ring buffer tự viết ở lab 02 và ghi lại 3 khác biệt.

## 8. Laboratory Exercises

> Bộ lab chạy được trên PC (spec, test, lời giải, 10 ví dụ UB): [`labs/module-02`](../labs/module-02/README.md).

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 01 | Bit manipulation library | Xem Module 01.1; thêm `bits_count`, `bits_reverse` |
| 02 | Ring buffer SPSC | Test đầy/rỗng/quay vòng; test đồng thời hai thread (pthread) không mất byte trong 10⁷ lần |
| 03 | Generic driver bằng function pointer + mock | Cùng test chạy với `uart_mock_ops` |
| 04 | Memory pool allocator (khối cố định) | `alloc/free` O(1); phát hiện double-free; không phân mảnh |
| 05 | Register simulation (`fake_gpioa`) | Driver GPIO host-test đọc/ghi đúng thanh ghi giả |
| 06 | UART packet parser (SOF, LEN, PAYLOAD, CRC) | Chịu được byte rác, gói bị cắt, 2 gói liền nhau |
| 07 | Circular DMA buffer simulation (half/full callback) | Không mất/trùng dữ liệu khi "DMA" chạy luồng riêng |
| 08 | Chạy `cppcheck` + `clang-tidy` trên lab 01–07 | Không còn cảnh báo, hoặc có ghi deviation |
| 09 | Fake cho driver ở lab 03 (viết tay hoặc FFF) và bật CI cơ bản cho repo portfolio | Test được ca lỗi bus và short write; CI xanh, và đã thử làm đỏ một lần |

**Gợi ý thực hiện từng lab** (test và lời giải chạy được nằm trong `labs/module-02`):

1. *Bit:* `bits_rotl(x, n)` phải đúng với `n = 0` và `n ≥ 32`; chỉ cần `n &= 31` và `(x << n) | (x >> ((0u - n) & 31u))`. Công thức ngây thơ `x >> (32 - n)` là UB khi `n = 0`.
2. *Ring buffer:* sức chứa là `size − 1` (chừa một ô để phân biệt đầy/rỗng). Test hai luồng 10⁷ byte chạy được trong chưa tới một giây trên PC. Lưu ý: đổi `release` thành `relaxed` vẫn qua trên x86 (bộ nhớ mạnh), nên test này *không* chứng minh thứ tự bộ nhớ đúng; cần ARM hoặc ThreadSanitizer.
3. *Driver + mock:* điểm khó là `write` trả về ít hơn yêu cầu ("short write") và trả 0 mãi (phải báo lỗi, không lặp vô hạn).
4. *Pool:* lưu chỉ số khối kế tiếp ngay trong khối rỗng (danh sách tự do) và bitmap "đang dùng" để bắt double-free và con trỏ ngoài vùng/lệch khối.
5. *GPIO giả:* mọi thao tác xóa-rồi-ghi trên trường 2 bit (`MODER`, `PUPDR`...) chỉ được đổi đúng chân đó; kiểm tra bằng cách đặt thanh ghi toàn 1 rồi so sánh phần còn lại. `set/clear/toggle` chỉ ghi `BSRR`, không đọc-sửa-ghi `ODR`.
6. *Parser:* khi ứng viên gói hỏng (CRC sai, LEN > max), bỏ **một** byte đầu rồi quét lại, đừng bỏ cả cụm; nếu không, gói tốt nằm ngay sau gói hỏng sẽ bị nuốt.
7. *DMA mô phỏng:* callback chỉ đặt cờ (`atomic_fetch_or`); xử lý trong vòng lặp chính. Phát hiện overrun khi cờ cũ chưa được xử lý mà cờ mới về.
8. *Phân tích tĩnh:* nếu chưa cài cppcheck/clang-tidy, dùng `-DLABS_STRICT=ON` (`-fanalyzer`) và sanitizer qua WSL; ghi rõ công cụ đã dùng.

9. *Mock và CI:* bắt đầu từ pipeline chỉ build + test, thêm từng bước một; ghim phiên bản công cụ (ảnh runner, tag của Unity) để kết quả không đổi theo thời gian.

## 9. Engineering Challenges

1. Tìm UB trong 10 đoạn code cho sẵn; chứng minh bằng `-fsanitize=undefined,address`.
2. Viết `printf` tối giản (chỉ `%d %u %x %s`) không dùng heap.
3. So sánh `memcpy`, vòng lặp byte, vòng lặp word về số chu kỳ (mô phỏng bằng `-O2` assembly).
4. Thêm kiểm tra `static_assert(sizeof(pkt_hdr_t) == 6)` và dùng `__attribute__((packed))` đúng chỗ; giải thích rủi ro của packed.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích volatile, alignment, endianness, linkage |
| L2 | Tự viết ring buffer, pool, parser |
| L3 | Tìm và sửa UB, lỗi tràn, lỗi aliasing trong code cho trước |
| L4 | Thư viện có API ổn định, test, tài liệu, qua static analysis |

Yêu cầu qua module: L4 (module trọng tâm).

### Câu hỏi tự kiểm tra

1. *`uint8_t a = 200, b = 100; uint8_t c = a + b;` ra bao nhiêu và vì sao?* 44: `a + b` tính ở `int` = 300, ép về 8 bit giữ `300 mod 256`.
2. *Struct `{uint8_t a; uint16_t b; uint8_t c;}` có `sizeof` bao nhiêu và đổi thứ tự thế nào để nhỏ nhất?* 6 (1 + 1 đệm + 2 + 1 + 1 đệm); đổi thành `{uint16_t b; uint8_t a; uint8_t c;}` còn 4.
3. *Vì sao `counter++` trong ISR và main có thể mất lần đếm dù `counter` là `volatile`?* Phép `++` là đọc-cộng-ghi 3 lệnh; ISR xen giữa thì bản ghi sau đè kết quả của ISR.
4. *Một hàm nhận `uint8_t buf[]`. Trong thân hàm `sizeof(buf)` bằng bao nhiêu?* Bằng kích thước con trỏ (4 trên Cortex-M), vì mảng suy biến thành con trỏ; phải truyền độ dài riêng.
5. *Cho 4 byte `{0x00, 0x00, 0x01, 0x02}` từ giao thức big-endian. Giá trị `uint32_t`?* `0x00000102` = 258, đọc bằng `load_be32`, không ép con trỏ.
6. *Vì sao `if (a + 1 < a)` không bắt được tràn của `int a`?* Tràn có dấu là UB; compiler suy ra biểu thức luôn sai và có thể xóa nhánh.

