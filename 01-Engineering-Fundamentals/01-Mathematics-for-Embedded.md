# Module 01. Mathematics for Embedded Systems

> **Track:** Core · **Thời lượng:** ~20 giờ · **Tiên quyết:** —

## 0. Module Info

**Deliverable:** thư viện bit manipulation và fixed-point (Q15, Q16.16) có unit test trên host; bảng tính timer cho ba tần số clock, kiểm tra chéo bằng script Python.

**Tiêu chí đạt:**
- Chuyển đổi nhị phân/thập phân/hex và số bù hai bằng tay đúng 10/10 bài kiểm tra.
- Thư viện fixed-point pass test với sai số ≤ 1 LSB so với tham chiếu `double` trên 1000 mẫu ngẫu nhiên.
- Với clock 16, 84 và 180 MHz, bảng PSC/ARR cho PWM 1 kHz, 20 kHz, 50 Hz (servo) khớp script Python.

## 1. Learning Objectives

1. Biểu diễn và tính toán với số nguyên có dấu/không dấu, hiểu overflow.
2. Dùng bitwise operator để đọc, ghi, đảo từng bit và trường bit.
3. Dùng fixed-point thay cho float khi cần, biết sai số và dải biểu diễn.
4. Tính tần số, chu kỳ, duty cycle, prescaler và auto-reload của timer.
5. Giải thích sampling, Nyquist và quantization (nền tảng cho Module 12, 12A).
6. Đánh giá nhiễu cảm biến bằng trung bình, phương sai, độ lệch chuẩn.

## 2. Prerequisites

Đại số cơ bản, hàm số, lượng giác mức phổ thông. Không yêu cầu kiến thức embedded.

## 3. Core Theory

### 3.1. Hệ cơ số

| Thập phân | Nhị phân | Hex |
|---|---|---|
| 10 | 0b1010 | 0xA |
| 255 | 0b1111_1111 | 0xFF |
| 4096 | 0b1_0000_0000_0000 | 0x1000 |

Mỗi chữ số hex là đúng 4 bit, nên hex là cách viết gọn của nhị phân (thanh ghi 32 bit = 8 chữ số hex).

**Đổi cơ số bằng tay.**

- *Thập phân → nhị phân:* chia liên tiếp cho 2, ghi phần dư từ dưới lên. Cách nhanh hơn khi đã thuộc lũy thừa của 2: trừ dần lũy thừa lớn nhất còn vừa. Ví dụ 173 = 128 + 32 + 8 + 4 + 1 → `1010_1101` → nhóm 4 bit `1010 | 1101` → `0xAD`.
- *Hex → nhị phân:* thay từng chữ số bằng 4 bit. `0xDEAD` = `1101 1110 1010 1101`.
- *Nhị phân → thập phân:* cộng các lũy thừa của 2 ở vị trí bit 1. `0b1101_0110` = 128 + 64 + 16 + 4 + 2 = 214.

Thuộc lòng các mốc `2^8 = 256`, `2^10 = 1024`, `2^12 = 4096`, `2^16 = 65536`, `2^32 ≈ 4.29·10^9` để ước lượng nhanh dải của một thanh ghi hay bộ đếm. Chú ý "KB" trong datasheet STM32 thường là 1024 byte (KiB); F446RE có 512 KiB flash và 128 KiB SRAM.

**Thứ tự byte (endianness).** Cortex-M là **little-endian**: byte có trọng số thấp nằm ở địa chỉ thấp. Giá trị `0x12345678` lưu tại địa chỉ `A` thành `A: 78  A+1: 56  A+2: 34  A+3: 12`. Khi đọc một gói tin nhiều byte từ dây, hoặc dump bộ nhớ trong GDB (`x/4xb`), phải nhớ điều này; giao thức mạng lại thường dùng big-endian (network order), nên cần chuyển đổi (`__REV`, `htonl`) hoặc ghép byte bằng dịch bit.

### 3.2. Số bù hai (two's complement)

Với N bit, giá trị của số có dấu: `-b[N-1]·2^(N-1) + Σ b[i]·2^i`.
- Dải biểu diễn N bit: `-2^(N-1) … 2^(N-1)-1`. Ví dụ int8_t: −128…127.
- Đảo dấu: đảo mọi bit rồi cộng 1.
- Cộng/trừ dùng cùng mạch cho có dấu và không dấu; khác nhau ở cách diễn giải cờ **C** (carry, tràn không dấu) và **V** (overflow, tràn có dấu) của APSR.

**Vì sao bù hai?** Với cách này, một mạch cộng duy nhất xử lý cả số không dấu và số có dấu, vì các bit kết quả giống hệt nhau; chỉ cách diễn giải khác. Và chỉ có một biểu diễn của số 0.

*Ví dụ 8 bit.* −5: `5 = 0000_0101` → đảo `1111_1010` → +1 = `1111_1011` = `0xFB`. Kiểm tra: `−128 + 64 + 32 + 16 + 8 + 2 + 1 = −5`. Cộng thử `5 + (−5)`: `0000_0101 + 1111_1011 = 1_0000_0000`; bit thứ 9 (carry) bị bỏ, còn `0`. ✓

*Mở rộng dấu (sign extension):* khi đổi `int8_t` thành `int16_t`, nhân bản bit dấu: `0xFB` → `0xFFFB` (vẫn là −5). Đổi `uint8_t 0xFB` (251) thành 16 bit thì thêm số 0: `0x00FB`. Nhầm hai cách là nguồn lỗi kinh điển khi đọc dữ liệu cảm biến 12/16 bit có dấu.

*Cờ C và V (APSR):* cùng một phép cộng, hai cờ cho hai câu hỏi khác nhau.

| Phép cộng 8 bit | Kết quả | C (tràn không dấu) | V (tràn có dấu) | Giải thích |
|---|---|---|---|---|
| `0x7F + 0x01` | `0x80` | 0 | **1** | 127 + 1 = 128, ngoài dải có dấu (thành −128) nhưng vẫn là 128 hợp lệ nếu không dấu |
| `0xFF + 0x01` | `0x00` | **1** | 0 | 255 + 1 = 256 tràn không dấu; có dấu thì −1 + 1 = 0 hoàn toàn đúng |
| `0x80 + 0x80` | `0x00` | **1** | **1** | tràn ở cả hai cách diễn giải |

*Giá trị đặc biệt:* `−2^(N−1)` (ví dụ −128) không có đối dấu trong cùng độ rộng, nên `-INT_MIN` và `abs(INT_MIN)` là tràn có dấu (undefined behavior). *Phép chia và `%` có dấu:* C99 cắt về 0, nên `-7 / 2 = -3` và `-7 % 2 = -1` (khác với Python cho −4 và 1); khi tính chỉ số vòng với số âm phải cẩn thận.

### 3.3. Bitwise

| Thao tác | Biểu thức C |
|---|---|
| Đặt bit n | `r \|= (1u << n)` |
| Xóa bit n | `r &= ~(1u << n)` |
| Đảo bit n | `r ^= (1u << n)` |
| Đọc bit n | `(r >> n) & 1u` |
| Ghi trường (pos, width) | `r = (r & ~(M << pos)) \| ((v & M) << pos)` với `M = (1u<<width)-1` |

Dùng hậu tố `u` (hoặc `UL`) để tránh dịch bit trên số có dấu (undefined behavior khi dịch vào bit dấu).

**Thực hành với thanh ghi thật.** `GPIOA->MODER` dành 2 bit mỗi chân; để đặt PA5 thành output (`01`): trường nằm ở `pos = 5·2 = 10`, `width = 2`, `M = 0b11`.

```c
reg = (reg & ~(0x3u << 10)) | ((0x1u & 0x3u) << 10);   // xóa 2 bit rồi ghi 01
```

Ghi `reg |= (1u << 10)` đơn thuần *sai* nếu trường đã có giá trị khác (ví dụ `11` rồi OR `01` vẫn là `11`). Phải *xóa trước, ghi sau*. Đây chính là hàm `bits_set_field`.

**Những bẫy hay gặp của toán tử bit.**

- **Độ ưu tiên:** `==` mạnh hơn `&`, nên `if (r & 0x4 == 0x4)` được hiểu là `r & (0x4 == 0x4)` = `r & 1`. Luôn thêm ngoặc: `if ((r & 0x4u) == 0x4u)`.
- **Dịch quá độ rộng:** `x << 32` (với `x` 32 bit) là undefined behavior, không phải "bằng 0". Gặp khi `width = 32` trong công thức mặt nạ `(1u << width) - 1`. Xử lý riêng trường hợp này.
- **Dịch vào bit dấu:** `1 << 31` với `int` là UB; viết `1u << 31`.
- **Dịch phải số có dấu** do compiler quyết định (thường là dịch số học, giữ bit dấu). Muốn dịch logic, chuyển sang kiểu không dấu trước.
- **Phủ định trong mặt nạ:** `~(1u << n)` đúng; `~(1 << n)` vô tình dùng `int`, dễ gây cảnh báo và lỗi khi mở rộng sang 64 bit.
- **Đếm bit, đảo bit:** GCC có `__builtin_popcount`, `__builtin_clz`; Cortex-M3/M4 có lệnh `RBIT`, `CLZ` cho đảo bit và đếm số 0 đứng đầu (Module 06).

### 3.4. Fixed-point

Qm.n: m bit nguyên, n bit phân số; giá trị thực = số nguyên / 2^n.
- Q15 (int16_t): dải [−1, 1−2^-15], độ phân giải 2^-15 ≈ 3.05e-5.
- Cộng: cộng thẳng. Nhân Q15×Q15 → Q30 (int32_t), dịch phải 15 để về Q15.
- Cần **saturation** thay cho tràn vòng.

**Ví dụ Q15 từng bước.** Đổi 0.5: `0.5 · 32768 = 16384`. Đổi 0.25: `8192`. Nhân: `16384 · 8192 = 134 217 728` (Q30). Cộng `1 << 14 = 16384` để làm tròn rồi dịch phải 15: `134 234 112 >> 15 = 4096`, tức `4096 / 32768 = 0.125` ✓. Nếu bỏ bước cộng nửa-LSB thì kết quả bị **cắt** (thiên về −∞), sai số trung bình lệch về một phía; làm tròn cho sai số đối xứng ±½ LSB.

**Vì sao bão hòa là bắt buộc.** `(−1.0)·(−1.0)`: `−32768 · −32768 = 2^30`; dịch 15 bit ra `32768`, không biểu diễn được trong `int16_t` (tối đa 32767). Không saturation thì kết quả quấn thành −1.0 (đổi dấu hoàn toàn), thảm họa trong bộ lọc/điều khiển. Tương tự `q15_from_float(1.0f)` cho 32768 → phải kẹp về 32767.

**Cộng, trừ, nhân, chia với các định dạng khác nhau.**

- Cộng/trừ chỉ đúng khi hai số cùng Q; khác Q thì dịch về chung trước (Q15 + Q12: dịch Q12 trái 3 bit).
- Nhân hai số `Qa.b` và `Qc.d` cho `Q(a+c).(b+d)`; sau đó dịch để về Q mong muốn. Dùng tích trung gian 32 bit (hoặc 64 bit cho Q31) để không mất bit.
- Chia: `(a << 15) / b` cho Q15, chú ý chia 0 và kết quả tràn khi `|a| ≥ |b|`.

**Q16.16 (`int32_t`).** Dải ±32768, độ phân giải `2^-16 ≈ 1.53·10^-5`. Tích Q16.16 × Q16.16 cần `int64_t`: `(int32_t)(((int64_t)a * b) >> 16)`. Lệnh `SMULL` của Cortex-M4 làm điều này một lệnh.

**Chọn float hay fixed-point?**

| | float32 (có FPU) | fixed-point |
|---|---|---|
| Tốc độ trên F446 | 1 chu kỳ cho `VMUL`/`VADD` | 1 chu kỳ số nguyên; không hơn nhiều so với FPU |
| Dải động | rất rộng | cố định, phải tự chọn Q |
| Độ chính xác | 24 bit định trị; mất chính xác khi cộng số rất khác độ lớn | đều ở mọi giá trị |
| Tính tất định/bit-exact | phụ thuộc compiler/thư viện | hoàn toàn tất định |
| Khi dùng | MCU có FPU, thuật toán phức tạp | MCU không FPU (M0/M3), cần bit-exact (CRC, codec, kiểm chứng), tiết kiệm RAM (int16) |

Quy tắc thực dụng: *trên F4 có FPU, dùng float32 trừ khi có lý do cụ thể*; dùng fixed-point khi chip không có FPU hoặc cần kết quả giống hệt giữa các nền tảng.

### 3.5. Timer

```
f_counter = f_timer / (PSC + 1)
f_update  = f_timer / ((PSC + 1) · (ARR + 1))
duty      = CCR / (ARR + 1)         (PWM mode 1, tính theo (ARR+1))
```

Độ phân giải PWM (số mức) = ARR + 1. Chọn PSC nhỏ nhất thỏa ARR ≤ 65535 (timer 16 bit) để có độ phân giải cao nhất.

**Suy ra công thức và độ phân giải.** Bộ đếm tăng 0, 1, …, ARR rồi quay về 0 (sự kiện update), nên một chu kỳ có `ARR + 1` nhịp đếm, mỗi nhịp dài `(PSC + 1) / f_timer`. Vì thế `f_update = f_timer / ((PSC+1)(ARR+1))`. Ở PWM mode 1, chân ra mức 1 khi `CNT < CCR`, nên duty = `CCR / (ARR + 1)`, từ 0% (CCR = 0) đến 100% (CCR ≥ ARR + 1).

**Ví dụ có số, đã kiểm bằng script.**

| f_timer | Mục tiêu | PSC | ARR | Số mức duty (ARR+1) | Ghi chú |
|---|---|---|---|---|---|
| 84 MHz | 1 kHz | 1 | 41999 | 42000 | `84e6 / (2 · 42000) = 1000` đúng tuyệt đối |
| 84 MHz | 20 kHz | 0 | 4199 | 4200 | ≈ 12 bit; PWM nhanh thì độ phân giải thấp |
| 16 MHz | 50 Hz (servo) | 4 | 63999 | 64000 | nhịp đếm 3.2 MHz = 0.3125 µs |

*Servo:* xung 1–2 ms trong chu kỳ 20 ms. Với nhịp 3.2 MHz, 1 ms = 3200 nhịp, 2 ms = 6400 nhịp, nên điều khiển được ~3200 vị trí; với PSC khác thì số này thay đổi. Điều này chứng tỏ "chọn PSC nhỏ nhất" không cần cho servo, vì ARR 16 bit đã đủ; cái cần là *tần số đúng* và *đủ độ phân giải*.

**Thuật toán trong tài liệu chọn PSC nhỏ nhất, chưa chắc sai số nhỏ nhất.** Nó dừng ở PSC đầu tiên cho ARR ≤ 65535, có thể sai số tần số vài phần trăm trong khi PSC lớn hơn cho đúng tuyệt đối. Luôn in sai số và kiểm tra (bản tham khảo trong `labs/module-01` duyệt hết và chọn nghiệm sai số nhỏ nhất, ưu tiên độ phân giải).

**Xung nhịp timer ≠ SYSCLK.** Trên F4, nếu hệ số chia APB ≠ 1 thì timer chạy ở **2 × PCLK**. Với SYSCLK = 180 MHz, APB1 = 45 MHz thì timer APB1 chạy 90 MHz, APB2 = 90 MHz thì timer APB2 chạy 180 MHz. Đây là lý do bảng tính phải lấy `f_timer` từ cây clock (Module 09), không phải tần số lõi.

**Thanh ghi preload.** Ghi `ARR`/`CCR` khi timer đang chạy có thể tạo xung lỗi nếu giá trị mới có hiệu lực giữa chu kỳ; bật `ARPE`/`OC1PE` để giá trị mới chỉ được áp ở sự kiện update tiếp theo (Module 11).

### 3.6. Lấy mẫu và lượng tử hóa

- **Nyquist:** f_s > 2·f_max của tín hiệu, nếu không sẽ aliasing.
- **Lượng tử hóa ADC N bit, tham chiếu Vref:** LSB = Vref / 2^N; sai số lượng tử ±½ LSB; SNR lý tưởng ≈ 6.02·N + 1.76 dB.
- Ví dụ 12 bit, Vref 3.3 V: LSB ≈ 0.806 mV.

**Aliasing bằng số.** Lấy mẫu `f_s = 1000 Hz` một tín hiệu 900 Hz: tần số biểu kiến là `|900 − 1000| = 100 Hz`, dữ liệu sau lấy mẫu không phân biệt được với một sóng 100 Hz thật. Không có cách phục hồi bằng phần mềm; phải lọc anti-alias *trước* ADC (Module 04) hoặc lấy mẫu nhanh hơn.

**Lượng tử hóa.** Với 12 bit, Vref 3.3 V: LSB = 3.3/4096 = 0.8057 mV. SNR lý tưởng = 6.02·12 + 1.76 ≈ 74 dB. Thực tế nhiễu mạch làm giảm số bit hiệu dụng (ENOB, Module 04). Lấy trung bình 4 mẫu có nhiễu độc lập, đủ lớn (≳ 1 LSB) thì tăng thêm khoảng 1 bit (σ giảm 2 lần): *oversampling*.

**Ví dụ thống kê.** Mẫu `[10, 12, 11, 13, 9]`: μ = 11; Σ(x−μ)² = 1+1+0+4+4 = 10; với mẫu dùng `N−1 = 4` (hiệu chỉnh Bessel, vì μ cũng ước lượng từ mẫu): σ = √(10/4) = 1.58. (Chia cho N cho 1.41, thấp hơn thực.) Giảm nhiễu `√N` chỉ đúng với nhiễu **độc lập** (trắng); nhiễu chậm như trôi nhiệt hoặc 50 Hz tương quan giữa các mẫu nên trung bình gần như vô ích. Với xung đột biến (spike) dùng **median** thay vì trung bình.

### 3.7. Thống kê cho cảm biến

- Trung bình: `μ = (1/N)·Σx`.
- Độ lệch chuẩn: `σ = sqrt((1/(N-1))·Σ(x-μ)²)`.
- Trung bình N mẫu độc lập giảm nhiễu ngẫu nhiên đi `√N` lần.

## 4. Deep Dive

### 4.1. Integer promotion và ép kiểu

```c
uint8_t a = 200, b = 100;
uint8_t c = a + b;        // a, b được promote lên int → 300 → bị cắt còn 44
int16_t x = -1;
uint32_t y = x;           // 0xFFFFFFFF: mở rộng dấu rồi diễn giải không dấu
```

Hệ quả: so sánh `int` với `unsigned` đưa `int` về unsigned; `-1 < 1u` là **false**.

### 4.2. Tràn số

- Tràn số **không dấu**: định nghĩa rõ (modulo 2^N). Dùng được cho bộ đếm thời gian: `(uint32_t)(now - start) >= timeout` đúng cả khi `now` đã quay vòng.
- Tràn số **có dấu**: undefined behavior trong C. Compiler được phép giả định không xảy ra.

### 4.3. Floating-point trên MCU

- IEEE 754 single: 1 bit dấu, 8 bit mũ, 23 bit định trị (≈7 chữ số thập phân).
- F446 có FPU single precision: `float` nhanh, `double` chạy bằng phần mềm (chậm hàng chục lần). Hằng `1.0` là double, `1.0f` là float.
- Sai số làm tròn tích lũy: không so sánh `==` giữa hai float.

### 4.4. Tính PSC/ARR bằng thuật toán

Với f_timer, f_target và ARR_max = 65535: duyệt PSC từ 0, `ARR = round(f_timer / ((PSC+1)·f_target)) - 1`, dừng khi ARR ≤ ARR_max; kiểm tra sai số tần số `|f_thực - f_target| / f_target`.

### 4.5. Bảng lỗi toán thường gặp

| Đoạn code | Vấn đề | Cách đúng |
|---|---|---|
| `uint16_t a=60000,b=60000; uint32_t p=a*b;` | `a*b` tính ở `int` 32 bit có dấu: 3.6·10^9 > INT_MAX → tràn có dấu (UB) | `(uint32_t)a * b` |
| `if (x == 0.1f)` | 0.1 không biểu diễn chính xác (0.100000001490…) | `fabsf(x - 0.1f) < eps` |
| `float f = 16777217;` | float chỉ có 24 bit định trị, 2^24 + 1 → 16777216 | dùng `uint32_t`/`double` cho bộ đếm lớn |
| `int avg = (a + b) / 2;` | `a + b` có thể tràn | `a + (b - a) / 2` |
| `int idx = (i - 1) % N;` với `i = 0` | `-1 % N` = −1 trong C → chỉ số âm | `(i + N - 1) % N` |
| `1 << 31` | UB | `1u << 31` |
| `abs(INT_MIN)` | UB | kiểm tra trước, hoặc dùng kiểu rộng hơn |
| `x / 1000` rồi `* 1000` | chia nguyên làm mất phần dư | nhân trước chia sau (cẩn thận tràn) hoặc dùng fixed-point |

### 4.6. Cách tự kiểm tra kết quả

Luôn có "bản tham chiếu" độc lập: trong lab, so thư viện C với `double` Python hoặc NumPy trên cùng đầu vào (≥ 1000 mẫu ngẫu nhiên), đặt `seed` cố định để tái lập, và in **sai số tối đa** chứ không chỉ "pass". Với số nguyên, thêm kiểm tra biên (0, 1, giá trị lớn nhất, −1, giá trị nhỏ nhất) trước khi thử ngẫu nhiên: lỗi thường nằm ở biên.

## 5. STM32 Implementation

Module này chưa dùng phần cứng. Chạy trên host (xem `starter/host-test`). Các hàm sau sẽ được dùng lại ở Module 09–12A.

## 6. Register-level Implementation

Thư viện host `bits` (xem `starter/host-test/src/bits.c`) mô phỏng cách thao tác thanh ghi. Mở rộng thành:

```c
/* fixed_q15.h */
typedef int16_t q15_t;
static inline q15_t q15_sat(int32_t x) { return (x > 32767) ? 32767 : (x < -32768) ? -32768 : (q15_t)x; }
static inline q15_t q15_add(q15_t a, q15_t b) { return q15_sat((int32_t)a + b); }
static inline q15_t q15_mul(q15_t a, q15_t b) { return q15_sat(((int32_t)a * b + (1 << 14)) >> 15); }
static inline q15_t q15_from_float(float f) { return q15_sat((int32_t)(f * 32768.0f)); }
static inline float q15_to_float(q15_t q)   { return (float)q / 32768.0f; }
```

Script kiểm tra PSC/ARR bằng Python:

```python
def timer_cfg(f_timer, f_target, arr_max=65535):
    for psc in range(0, 65536):
        arr = round(f_timer / ((psc + 1) * f_target)) - 1
        if 0 < arr <= arr_max:
            f = f_timer / ((psc + 1) * (arr + 1))
            return psc, arr, f, abs(f - f_target) / f_target
    return None

for ft in (16e6, 84e6, 180e6):
    for target in (1e3, 20e3, 50):
        print(int(ft), target, timer_cfg(ft, target))
```

## 7. HAL/LL Comparison

- `__HAL_TIM_SET_AUTORELOAD`, `LL_TIM_SetPrescaler`: ghi đúng giá trị PSC/ARR; chúng **không** tính hộ. So kết quả script với giá trị CubeMX sinh ra cho cùng tần số.
- CMSIS-DSP có `arm_float_to_q15`, `arm_mult_q15` (saturating). So sánh kết quả và độ chính xác với bản tự viết (Module 12A).

## 8. Laboratory Exercises

> Bộ lab chạy được trên PC (spec, test, lời giải): [`labs/module-01`](../labs/module-01/README.md).

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 01.1 | Thư viện bit manipulation (set/clear/toggle/field) | Unit test pass, kể cả `width = 32` và `pos = 31` |
| 01.2 | CLI chuyển đổi Binary/Decimal/Hex, nhận số có dấu | Đúng với 20 test vector, báo lỗi khi tràn |
| 01.3 | Thư viện Q15 và Q16.16 (add, sub, mul, div, saturate) | Sai số ≤ 1 LSB trên 1000 mẫu so với `double` |
| 01.4 | Script tính PSC/ARR/CCR cho 3 clock × 3 tần số | Khớp bảng; ghi sai số tần số từng ô |
| 01.5 | Mô phỏng lấy mẫu sin 1 kHz với f_s = 1.5, 2.5, 10 kHz, vẽ đồ thị | Chỉ ra aliasing khi f_s < 2 kHz |

## 9. Engineering Challenges

1. Viết hàm đo thời gian trôi qua an toàn khi bộ đếm 32 bit quay vòng; chứng minh bằng test tại biên 0xFFFFFFFF.
2. Tính độ phân giải hiệu dụng (ENOB) của một chuỗi dữ liệu ADC giả lập có nhiễu Gauss σ = 2 LSB, rồi kiểm tra oversampling 16× tăng được bao nhiêu bit.
3. Cài đặt CRC-8 bằng bitwise rồi bằng bảng tra; so sánh số lệnh.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích bù hai, Nyquist, LSB của ADC |
| L2 | Tự viết thư viện bit và fixed-point |
| L3 | Tìm ra lỗi tràn/promotion trong đoạn code cho trước |
| L4 | Thư viện có API, test, tài liệu, dùng lại được ở module sau |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *Giá trị `int8_t` của `0xC3`?* `0xC3 = 1100_0011`; −128 + 64 + 2 + 1 = −61.
2. *Vì sao `-1 < 1u` là false?* So sánh `int` với `unsigned` chuyển `int` thành unsigned: `-1` thành `0xFFFFFFFF` > 1.
3. *Với f_timer = 72 MHz, muốn PWM 10 kHz và ≥ 1000 mức duty. PSC và ARR?* PSC = 0, `ARR + 1 = 72e6 / 10e3 = 7200` → ARR = 7199, 7200 mức ✓.
4. *`q15_mul(0x8000, 0x8000)` ra gì nếu không bão hòa?* `2^30 >> 15 = 32768` → ép sang `int16_t` thành −32768 (sai dấu); có bão hòa cho 32767.
5. *ADC 12 bit Vref 3.3 V cho mã 2048. Điện áp xấp xỉ?* `2048 · 3.3 / 4096 = 1.65 V` (± ½ LSB ≈ 0.4 mV).
6. *Vì sao `(uint32_t)(now - start) >= timeout` đúng cả khi `now` quay vòng?* Phép trừ không dấu là modulo 2^32, cho đúng khoảng thời gian trôi qua miễn là khoảng đó < 2^31 ms.

