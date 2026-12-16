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

### 3.2. Số bù hai (two's complement)

Với N bit, giá trị của số có dấu: `-b[N-1]·2^(N-1) + Σ b[i]·2^i`.
- Dải biểu diễn N bit: `-2^(N-1) … 2^(N-1)-1`. Ví dụ int8_t: −128…127.
- Đảo dấu: đảo mọi bit rồi cộng 1.
- Cộng/trừ dùng cùng mạch cho có dấu và không dấu; khác nhau ở cách diễn giải cờ **C** (carry, tràn không dấu) và **V** (overflow, tràn có dấu) của APSR.

### 3.3. Bitwise

| Thao tác | Biểu thức C |
|---|---|
| Đặt bit n | `r \|= (1u << n)` |
| Xóa bit n | `r &= ~(1u << n)` |
| Đảo bit n | `r ^= (1u << n)` |
| Đọc bit n | `(r >> n) & 1u` |
| Ghi trường (pos, width) | `r = (r & ~(M << pos)) \| ((v & M) << pos)` với `M = (1u<<width)-1` |

Dùng hậu tố `u` (hoặc `UL`) để tránh dịch bit trên số có dấu (undefined behavior khi dịch vào bit dấu).

### 3.4. Fixed-point

Qm.n: m bit nguyên, n bit phân số; giá trị thực = số nguyên / 2^n.
- Q15 (int16_t): dải [−1, 1−2^-15], độ phân giải 2^-15 ≈ 3.05e-5.
- Cộng: cộng thẳng. Nhân Q15×Q15 → Q30 (int32_t), dịch phải 15 để về Q15.
- Cần **saturation** thay cho tràn vòng.

### 3.5. Timer

```
f_counter = f_timer / (PSC + 1)
f_update  = f_timer / ((PSC + 1) · (ARR + 1))
duty      = CCR / (ARR + 1)         (PWM mode 1, tính theo (ARR+1))
```

Độ phân giải PWM (số mức) = ARR + 1. Chọn PSC nhỏ nhất thỏa ARR ≤ 65535 (timer 16 bit) để có độ phân giải cao nhất.

### 3.6. Lấy mẫu và lượng tử hóa

- **Nyquist:** f_s > 2·f_max của tín hiệu, nếu không sẽ aliasing.
- **Lượng tử hóa ADC N bit, tham chiếu Vref:** LSB = Vref / 2^N; sai số lượng tử ±½ LSB; SNR lý tưởng ≈ 6.02·N + 1.76 dB.
- Ví dụ 12 bit, Vref 3.3 V: LSB ≈ 0.806 mV.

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
