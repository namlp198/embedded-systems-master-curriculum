# Module 12A. Digital Signal Processing & Control for Embedded

> **Track:** Core · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 01, 11, 12

## 0. Module Info

**Deliverable:** thư viện filter và PID có unit test trên host, so với dữ liệu tham chiếu sinh bằng Python; đồ thị đáp ứng bước của vòng điều khiển tốc độ.

**Tiêu chí đạt:**
- Bộ lọc FIR/IIR fixed-point khớp bản `double` Python với sai số ≤ 2 LSB (Q15) trên tín hiệu thử.
- PID rời rạc chạy trong ISR với chu kỳ cố định, jitter ≤ 2 µs, không windup (kiểm chứng bằng bão hòa có chủ đích).
- Vòng điều khiển tốc độ DC motor: overshoot ≤ 15%, thời gian xác lập ≤ 200 ms (hoặc theo requirement bạn đặt).

Module này là nền tảng cho Module 17 (điều khiển động cơ đa nhiệm), Project 04 (BLDC) và Project 09 (Robot DCU).

## 1. Learning Objectives

1. Hiểu tín hiệu rời rạc, Nyquist, aliasing, đáp ứng tần số.
2. Thiết kế và triển khai FIR/IIR (biquad) fixed-point và float.
3. Dùng CMSIS-DSP và so sánh với code tự viết.
4. Triển khai PID rời rạc với anti-windup, lọc thành phần D, tần số cố định.
5. Hiểu cascade control; nắm khái niệm FOC (mức awareness).

## 2. Prerequisites

Module 01 (fixed-point, sampling), Module 11 (encoder, PWM), Module 12 (ADC lấy mẫu đều).

## 3. Core Theory

### 3.1. DSP căn bản

- Tín hiệu rời rạc `x[n]`; tần số chuẩn hóa `ω = 2π·f/f_s`; Nyquist `f < f_s/2`.
- **LTI:** đầu ra = tích chập đầu vào với đáp ứng xung `h[n]`.
- **FIR:** `y[n] = Σ b_k·x[n−k]` — luôn ổn định, pha tuyến tính nếu đối xứng, cần nhiều hệ số.
- **IIR:** `y[n] = Σ b_k·x[n−k] − Σ a_k·y[n−k]` — ít hệ số, có thể mất ổn định; triển khai bằng các biquad cascade.

### 3.2. Bộ lọc đơn giản

- Moving average N điểm: FIR đều; tần số cắt ≈ `0.443·f_s/N`.
- **EMA:** `y[n] = y[n−1] + α·(x[n] − y[n−1])`, `α = 1 − e^(−2π·f_c/f_s)` ≈ `2π·f_c/f_s`.
- **Median N điểm:** loại outlier (xung nhọn) mà không làm tròn cạnh.

### 3.3. Biquad (Direct Form II Transposed)

```
y[n] = b0·x[n] + z1
z1   = b1·x[n] − a1·y[n] + z2
z2   = b2·x[n] − a2·y[n]
```

Hệ số thiết kế bằng Python (`scipy.signal.butter(2, fc/(fs/2), output='sos')`), chuyển sang Q-format (Q14/Q29 với dịch hệ số khi |a| > 1).

### 3.4. PID rời rạc

```
e[k] = r[k] − y[k]
u[k] = Kp·e[k] + Ki·Ts·Σe + Kd·(e[k] − e[k−1]) / Ts
```

- **Anti-windup:** kẹp tích phân (clamp) hoặc back-calculation khi `u` bão hòa.
- **Derivative on measurement** (không trên error) để tránh đột biến khi đổi setpoint; lọc thành phần D bằng EMA.
- Chu kỳ `Ts` cố định (timer ISR) — jitter của Ts làm sai Ki, Kd.

### 3.5. Cascade control

Vòng trong nhanh (dòng, ~10–20 kHz) → vòng giữa (tốc độ, ~1 kHz) → vòng ngoài (vị trí, ~100–200 Hz). Mỗi vòng ngoài nhanh hơn vòng trong ≥ 5–10 lần băng thông.

### 3.6. Mô hình DC motor (tóm tắt)

`J·dω/dt = Kt·i − B·ω − τ_load`; `L·di/dt = V − R·i − Ke·ω`. Thường xấp xỉ bậc 1 cho vòng tốc độ: `G(s) ≈ K/(τs + 1)`. Nhận dạng bằng đáp ứng bước.

## 4. Deep Dive

### 4.1. Fixed-point Q15

```c
typedef struct { q15_t b0,b1,b2,a1,a2; int32_t z1,z2; } biquad_q15_t;

q15_t biquad_q15(biquad_q15_t *f, q15_t x)
{
    int32_t y = ((int32_t)f->b0 * x + f->z1) >> 15;
    f->z1 = (int32_t)f->b1 * x - (int32_t)f->a1 * y + f->z2;
    f->z2 = (int32_t)f->b2 * x - (int32_t)f->a2 * y;
    return q15_sat(y);
}
```

Hệ số lớn hơn 1 cần định dạng Q2.13 hoặc dịch hệ số (post-shift như `arm_biquad_cascade_df1_q15`). Dùng bộ tích lũy 32 bit hoặc 64 bit để tránh tràn.

### 4.2. CMSIS-DSP

`arm_fir_f32`, `arm_biquad_cascade_df2T_f32`, `arm_pid_f32`, `arm_rfft_fast_f32`. Tận dụng FPU và lệnh SIMD/MAC của M4. Đo chu kỳ bằng DWT để so với C thuần.

### 4.3. Tuning PID

1. Đặt Ki = Kd = 0, tăng Kp đến khi dao động nhẹ (Ku, chu kỳ Tu).
2. Ziegler–Nichols: `Kp = 0.6·Ku`, `Ti = Tu/2`, `Td = Tu/8` — điểm khởi đầu, thường cần chỉnh lại.
3. Đo đáp ứng bước: overshoot, rise time, settling time, steady-state error.

### 4.4. Jitter và độ trễ

Độ trễ tính toán + độ trễ cập nhật PWM = **độ trễ vòng điều khiển**, làm giảm biên pha. Thiết kế: đọc ADC/encoder → tính → cập nhật PWM đều đặn trong cùng ISR timer; ghi lại thời gian thực thi (WCET) < 50% chu kỳ.

### 4.5. FOC (awareness)

Clarke (abc→αβ), Park (αβ→dq theo góc rotor), PI cho `i_d`, `i_q`, Park⁻¹, SVPWM. Cần đo dòng pha đồng bộ PWM và góc rotor (encoder/Hall/observer). Học sâu ở Project 04 hoặc dùng ST Motor Control SDK để tham khảo.

## 5. STM32 Implementation

- ISR TIM6 1 kHz: đọc tốc độ từ encoder (TIM3), chạy PID, ghi CCR của TIM2/TIM1.
- Đo thời gian ISR bằng DWT và GPIO.
- Lọc tốc độ bằng EMA hoặc biquad; so sánh nhiễu.

## 6. Register-level Implementation

```c
typedef struct { float kp, ki, kd, ts, i_term, prev_meas, out_min, out_max, d_filt, d_alpha; } pid_ctrl_t;

float pid_update(pid_ctrl_t *p, float setpoint, float meas)
{
    float e = setpoint - meas;
    p->i_term += p->ki * p->ts * e;
    p->i_term = CLAMP(p->i_term, p->out_min, p->out_max);              // anti-windup (clamp)
    float d_raw = -(meas - p->prev_meas) / p->ts;                      // D trên đo lường
    p->d_filt += p->d_alpha * (d_raw - p->d_filt);
    p->prev_meas = meas;
    float u = p->kp * e + p->i_term + p->kd * p->d_filt;
    return CLAMP(u, p->out_min, p->out_max);
}
```

`CLAMP(x, lo, hi)` định nghĩa bằng `static inline` (tránh macro đánh giá hai lần). Tên kiểu `pid_ctrl_t` thay vì `pid_t` để không trùng POSIX khi test trên host. Triển khai trong ISR timer; setpoint và tham số dùng chung với main phải được bảo vệ (Module 10).

## 7. HAL/LL Comparison

Không có HAL cho DSP/PID; so sánh với CMSIS-DSP (`arm_pid_f32`, `arm_fir_f32`): độ chính xác, số chu kỳ, kích thước code. ST Motor Control SDK là tham khảo kiến trúc.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 12A.1 | Thiết kế FIR/IIR bằng Python, triển khai fixed-point trên MCU | Sai số ≤ 2 LSB so với Python trên cùng bộ dữ liệu |
| 12A.2 | Đo thời gian: C thuần vs CMSIS-DSP | Bảng chu kỳ/mẫu cho FIR 32 tap, biquad ×4 |
| 12A.3 | PID tốc độ DC motor với encoder | Overshoot ≤ 15%, settling ≤ 200 ms |
| 12A.4 | Ảnh hưởng jitter chu kỳ điều khiển | Đồ thị đáp ứng với Ts ổn định và có jitter cố ý |
| 12A.5 | Median + EMA cho dữ liệu cảm biến nhiễu | Giảm σ ≥ 4× mà không làm trễ quá 20 ms |
| 12A.6 | (Tùy chọn) cascade dòng → tốc độ | Giới hạn dòng hoạt động khi kẹt motor |

## 9. Engineering Challenges

1. Đo đáp ứng tần số của bộ lọc thực (quét sin bằng DAC → ADC) và so với lý thuyết.
2. Viết bộ nhận dạng đơn giản: từ đáp ứng bước tự tính K và τ, gợi ý Kp/Ki ban đầu.
3. Cài PID gain scheduling theo tốc độ; xử lý chuyển chế độ (bumpless transfer).
4. Kết hợp gia tốc kế + con quay bằng complementary filter, so sánh với dữ liệu tham chiếu.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích FIR/IIR, aliasing, anti-windup, cascade |
| L2 | Tự triển khai filter và PID chạy đúng chu kỳ |
| L3 | Tìm nguyên nhân dao động/windup/jitter bằng đo |
| L4 | Thư viện filter/PID có test, API, tài liệu, dùng trong Project 04 |

Yêu cầu qua module: L3.
