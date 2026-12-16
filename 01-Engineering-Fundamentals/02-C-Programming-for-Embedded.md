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

### 3.2. Bộ nhớ của một chương trình C

| Vùng | Chứa | Vòng đời |
|---|---|---|
| `.text` | Code | Toàn chương trình |
| `.rodata` | Hằng (`const` toàn cục, chuỗi literal) | Toàn chương trình |
| `.data` | Biến toàn cục/static đã khởi tạo ≠ 0 | Toàn chương trình |
| `.bss` | Biến toàn cục/static khởi tạo 0 hoặc không khởi tạo | Toàn chương trình |
| Stack | Biến cục bộ, địa chỉ trả về | Theo lời gọi hàm |
| Heap | `malloc` | Đến khi `free` |

### 3.3. Con trỏ

- `T *p`: p lưu địa chỉ; `p + 1` tiến `sizeof(T)` byte.
- `const T *p` (dữ liệu hằng), `T *const p` (con trỏ hằng), `const T *const p`.
- Mảng truyền vào hàm suy biến thành con trỏ: luôn truyền kèm độ dài.

### 3.4. Struct, alignment, padding

```c
struct A { uint8_t a; uint32_t b; uint8_t c; };  // sizeof = 12 (padding)
struct B { uint32_t b; uint8_t a; uint8_t c; };  // sizeof = 8
```

Truy cập `uint32_t` không căn 4 byte: Cortex-M3/M4 cho phép với một số lệnh nhưng chậm và có thể fault (LDM/LDRD, M0). Dùng `memcpy` để đọc dữ liệu từ buffer byte thay vì ép kiểu con trỏ.

### 3.5. Endianness

Cortex-M chạy little-endian. Protocol mạng thường big-endian. Chuyển bằng dịch bit, không bằng ép kiểu:

```c
static inline uint32_t load_be32(const uint8_t *p)
{ return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]; }
```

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

### 4.2. `static`, `extern`, linkage

- `static` ở cấp file: biến/hàm chỉ thấy trong translation unit (internal linkage).
- `static` trong hàm: sống toàn chương trình, vị trí `.data`/`.bss`.
- `extern`: khai báo, định nghĩa ở nơi khác. Header chỉ nên chứa khai báo.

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

### 4.4. Function pointer và callback

```c
typedef struct { int (*init)(void); int (*write)(const uint8_t *, size_t); } uart_ops_t;
extern const uart_ops_t uart_hw_ops;      // implement bằng register
extern const uart_ops_t uart_mock_ops;    // dùng trong unit test
```

Đây là cơ chế để driver không phụ thuộc phần cứng và để test trên host (Module 14).

### 4.5. Macro an toàn

```c
#define ARRAY_LEN(a)  (sizeof(a) / sizeof((a)[0]))
#define MIN(a,b)      ((a) < (b) ? (a) : (b))   // đánh giá đối số hai lần → tránh side effect
```

Ưu tiên `static inline` hơn macro hàm; dùng `enum`/`static const` thay `#define` hằng khi có thể.

### 4.6. Coding standard và static analysis

- **MISRA C:2012/2023:** tập quy tắc cho C an toàn; mỗi rule có phân loại Mandatory/Required/Advisory; vi phạm có chủ đích phải ghi *deviation*.
- **SEI CERT C:** quy tắc về integer, array, string, memory.
- Công cụ: `cppcheck` (có addon MISRA), `clang-tidy`, GCC `-fanalyzer`.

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
