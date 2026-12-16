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

**Ý nghĩa thực tế.** Một bộ lọc số là phép tính chạy mỗi khi có mẫu mới: `y[n]` tính từ vài mẫu gần nhất. *Nyquist*: để tái dựng được tín hiệu tần số `f`, cần `f_s > 2f`; thành phần tần số cao hơn `f_s/2` không biến mất mà *gập về* tần số thấp (aliasing, ví dụ 900 Hz ở `f_s = 1 kHz` thành 100 Hz, Module 01); nên anti-alias analog *trước* ADC là bắt buộc, lọc số không sửa được.

**FIR hay IIR.** FIR: ổn định tuyệt đối, pha tuyến tính (đối xứng hệ số), nhưng cần nhiều hệ số: FIR 32 tap = 32 phép nhân-cộng mỗi mẫu. IIR (biquad): rất ít hệ số cho cùng độ dốc (một biquad bậc 2 ≈ 5 phép nhân) nhưng có phản hồi nên có thể mất ổn định khi lượng tử hóa hệ số sai và pha phi tuyến. Quy tắc chọn: cần pha tuyến tính (đo lường, âm thanh) hoặc ổn định tuyệt đối → FIR; cần nhẹ và đáp ứng nhanh cho điều khiển → IIR bậc thấp (biquad), *không bao giờ* đặt IIR bậc cao ở dạng trực tiếp (dùng cascade biquad/SOS).

### 3.2. Bộ lọc đơn giản

- Moving average N điểm: FIR đều; tần số cắt ≈ `0.443·f_s/N`.
- **EMA:** `y[n] = y[n−1] + α·(x[n] − y[n−1])`, `α = 1 − e^(−2π·f_c/f_s)` ≈ `2π·f_c/f_s`.
- **Median N điểm:** loại outlier (xung nhọn) mà không làm tròn cạnh.

**Số liệu đã tính.** Moving average N điểm: tần số cắt −3 dB ≈ `0.443·f_s/N`. Ở `f_s = 1 kHz`: N = 4 → 111 Hz, N = 8 → 55 Hz, N = 16 → 28 Hz. Độ trễ nhóm của MA là `(N−1)/2` mẫu (N = 16 trễ 7.5 ms): đánh đổi trực tiếp giữa nhiễu và độ trễ (Lab 12A.5 yêu cầu trễ < 20 ms).

EMA: `α = 1 − e^(−2π f_c/f_s)`; với `f_s = 1 kHz`: `f_c = 10 Hz → α = 0.0609`, `50 Hz → 0.2696`, `100 Hz → 0.4665`. Công thức xấp xỉ `α ≈ 2π f_c/f_s` đúng khi `f_c ≪ f_s` (cho 0.0628 ở 10 Hz nhưng 0.628 ở 100 Hz: sai lớn). EMA chỉ cần một biến trạng thái và một phép nhân: lý tưởng cho MCU, nhưng *đáp ứng bước* không phẳng như MA (dư lượng giảm theo mũ). Median 3–5 điểm loại gai đơn (nhiễu xung) mà MA/EMA chỉ làm mờ đi: xếp trước EMA khi cảm biến có gai.

### 3.3. Biquad (Direct Form II Transposed)

```
y[n] = b0·x[n] + z1
z1   = b1·x[n] − a1·y[n] + z2
z2   = b2·x[n] − a2·y[n]
```

Hệ số thiết kế bằng Python (`scipy.signal.butter(2, fc/(fs/2), output='sos')`), chuyển sang Q-format (Q14, hoặc Q20 với bộ tích lũy 64 bit; dùng dịch hệ số khi |a| > 1).

**Ví dụ thiết kế biquad Butterworth 100 Hz ở 1 kHz (đã tính bằng biến đổi song tuyến).** Với `K = tan(π·fc/fs)`, `Q = 1/√2`, `n = 1/(1 + K/Q + K²)`: `b0 = K²·n = 0.06746`, `b1 = 2·b0 = 0.13491`, `b2 = b0`, `a1 = 2(K²−1)·n = −1.14298`, `a2 = (1 − K/Q + K²)·n = 0.41280`. Độ lợi DC `(b0+b1+b2)/(1+a1+a2) = 1.000` ✓. Lưu ý `|a1| > 1`: **Q15 (−1…1) không biểu diễn được** (`a1` sẽ là −37453 > giới hạn int16); dùng Q14 (−2…2) hoặc chia hệ số.

**Quy ước dấu.** Công thức trên dùng `y[n] = b0x + z1; z1 = b1x − a1y + z2; z2 = b2x − a2y` (dấu trừ trước `a`), khớp `scipy.signal.sosfilt`. `arm_biquad_cascade_df1_q15` của CMSIS dùng quy ước *cộng* `+a1·y`: nên *đổi dấu* `a1, a2` khi chuyển hệ số; đây là lỗi hay gặp khiến bộ lọc nổ (không ổn định).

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

**Giải thích đoạn PID.** Số hạng I tích lũy `ki·Ts·e` (nhân sẵn `ki·Ts` nên đổi `ki` khi chạy không làm nhảy `i_term`), kẹp trong giới hạn đầu ra. D tính trên *đo lường* với dấu trừ (`d_raw = −Δmeas/Ts`) nên đổi setpoint không sinh gai; lọc EMA `d_alpha`. Dạng này tương đương PID chuẩn `Kp(e + (1/Ti)∫e + Td·de/dt)` với `ki = Kp/Ti`, `kd = Kp·Td` (khác nhau ở cách chia, cần nhớ khi chỉnh theo Ziegler–Nichols).

**Anti-windup: chứng minh bằng mô phỏng.** Mô hình bậc 1 (`τ = 0.1 s`, độ lợi 1), `Kp = 2`, `Ki = 20`, đầu ra bị chặn ±1. Setpoint 2.0 (không đạt được) trong 1 s rồi hạ về 0.5. *Không kẹp tích phân:* `i_term` tăng không giới hạn trong giai đoạn bão hòa nên sau khi hạ setpoint, đầu ra vẫn *kẹt ở 1.0* hơn 2 s (tích phân phải "xả" hết). *Có kẹp:* về 0.5 trong khoảng 148 ms. Đây là lý do cơ bản của anti-windup (kết quả từ mô phỏng của tôi, không phải đo thật). Cách khác: back-calculation (`i_term += Kb·(u_sat − u)·Ts`) cho phản ứng mượt hơn clamp đơn giản.

**Ziegler–Nichols: ví dụ.** Giả sử đo `Ku = 8`, `Tu = 50 ms`: `Kp = 4.8`, `Ti = 25 ms`, `Td = 6.25 ms` → `Ki = Kp/Ti = 192`, `Kd = Kp·Td = 0.03`. Đây là *điểm xuất phát*, thường cho overshoot 25–50%: giảm `Kp`/tăng `Td` rồi chỉnh. Với encoder lượng tử hóa thô, D khuếch đại nhiễu nên giữ `Kd` nhỏ hoặc lọc mạnh.

**Cascade: chọn tốc độ vòng.** Mỗi vòng ngoài phải chậm hơn vòng trong ≥ 5–10 lần băng thông để vòng trong có thể coi như "đạt ngay": ví dụ dòng 10 kHz (băng thông ~1 kHz), tốc độ 1 kHz (băng thông ~100 Hz), vị trí 100 Hz (băng thông ~10 Hz).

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

**Lượng tử hóa biquad: số liệu thật.** Mô phỏng bộ lọc Butterworth ở trên với sin 50 Hz biên độ 8000 cộng nhiễu ±500 (đầu vào int16), so sánh với bản float. *Triển khai như đoạn ở trên*: `y` cắt về số nguyên rồi đưa vào phản hồi `a1·y`: sai số cực đại ≈ **4.4 LSB** ở hệ số Q14 và ≈ **3.6 LSB** ngay cả khi hệ số Q20 hoặc Q29 (sai số do `y` bị cắt, không phải do hệ số). *Giữ độ chính xác trong phản hồi* (dùng `yq = b0·x + z1` còn nguyên bit phân số trong `z`): sai số còn ≈ 2.1 LSB ở Q14, ≈ 1.06 LSB ở Q16 và **≈ 1.0 LSB từ Q18 đến Q24**. Chọn Q20 làm điểm cân bằng: tích `a·yq` lớn nhất vào cỡ 2⁵³ (vừa `int64_t`); *Q29 sẽ tràn* (≈ 2⁷¹). Hệ quả cho Lab 12A.1 (tiêu chí ≤ 2 LSB): dùng hệ số khoảng Q20, bộ tích lũy 64 bit và giữ phần phân số của `y` trong phản hồi; hoặc dùng `arm_biquad_cascade_df1_q31`/float32. Đây cũng là lý do float32 thường là mặc định trên M4F: chính xác và đủ nhanh nhờ FPU.

**Đường dẫn mã sửa:** 

```c
/* S = 20; yq = b0*x + z1 giữ ở Q(S) trong int64; chỉ cắt khi xuất */
int64_t yq = (int64_t)f->b0 * x + f->z1;
int32_t y  = (int32_t)(yq >> S);
f->z1 = (int64_t)f->b1 * x - ((f->a1 * yq) >> S) + f->z2;
f->z2 = (int64_t)f->b2 * x - ((f->a2 * yq) >> S);
```

(Ý tưởng đã kiểm bằng mô phỏng Python với `S = 20`; bản C bằng `int64_t` chưa được biên dịch/chạy trong tài liệu này: chạy test host so với float trước khi dùng.)

### 4.2. CMSIS-DSP

`arm_fir_f32`, `arm_biquad_cascade_df2T_f32`, `arm_pid_f32`, `arm_rfft_fast_f32`. Tận dụng FPU và lệnh SIMD/MAC của M4. Đo chu kỳ bằng DWT để so với C thuần.

**Chọn CMSIS-DSP hay tự viết.** CMSIS-DSP tối ưu bằng lệnh DSP/SIMD của M4 (`SMLAD`: hai phép nhân-cộng 16 bit trong một lệnh) nên thường nhanh hơn C thuần vài lần, đã được kiểm chứng kỹ và có sẵn FFT. Tự viết có lợi để *hiểu* và khi cần kiểm soát bộ nhớ/độ chính xác. Quy trình đo công bằng (Lab 12A.2): cùng dữ liệu, cùng `-O2`, đo bằng DWT nhiều lần, ghi chu kỳ/mẫu cho FIR 32 tap và 4 biquad; thử cả float32 và Q15/Q31; đừng giả định số liệu của thư viện cho chip khác.

### 4.3. Tuning PID

1. Đặt Ki = Kd = 0, tăng Kp đến khi dao động nhẹ (Ku, chu kỳ Tu).
2. Ziegler–Nichols: `Kp = 0.6·Ku`, `Ti = Tu/2`, `Td = Tu/8` — điểm khởi đầu, thường cần chỉnh lại.
3. Đo đáp ứng bước: overshoot, rise time, settling time, steady-state error.

### 4.4. Jitter và độ trễ

Độ trễ tính toán + độ trễ cập nhật PWM = **độ trễ vòng điều khiển**, làm giảm biên pha. Thiết kế: đọc ADC/encoder → tính → cập nhật PWM đều đặn trong cùng ISR timer; ghi lại thời gian thực thi (WCET) < 50% chu kỳ.

**Độ trễ của vòng điều khiển, ví dụ.** Vòng tốc độ 1 kHz: đọc encoder lúc đầu ISR (tại `t0`), tính PID (WCET ví dụ 20 µs), ghi CCR; do *preload*, giá trị mới chỉ có hiệu lực ở UEV kế (tối đa 1 chu kỳ PWM ≈ 50 µs ở 20 kHz). Tổng trễ ≈ `20 µs + ≤ 50 µs` so với chu kỳ 1000 µs: nhỏ, nhưng với vòng dòng 10–20 kHz (chu kỳ 50–100 µs) trễ này *chiếm đáng kể*, nên cần kỹ thuật như tính trước (feed-forward), cập nhật hai lần/chu kỳ center-aligned (Module 11 Mục 4.4). Quy tắc thực nghiệm: đo WCET (DWT) và giữ dưới 50% chu kỳ.

**Jitter của `Ts`.** PID giả định `Ts` cố định. Nếu ISR bị trễ ngẫu nhiên (ngắt khác) thì `ki·Ts·e` và `kd/Ts` sai lệch; với jitter ±5% thường chấp nhận được, ±30% gây dao động (Lab 12A.4). Luôn kích vòng điều khiển bằng timer phần cứng ưu tiên cao, đừng bằng `HAL_Delay`.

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

**Lưu ý khi chuyển PID sang host test.** Hàm `pid_update` thuần (không dùng thanh ghi) nên chạy được trên PC: viết test với *mô hình plant giả* (bậc 1: `y += Ts/τ·(K·u − y)`) để kiểm: (1) đáp ứng bước đạt setpoint, sai số tĩnh ≈ 0; (2) overshoot/ settling trong giới hạn; (3) bão hòa không gây windup (so sánh trước/sau khi hạ setpoint); (4) đầu ra luôn trong [min, max]; (5) hành vi với `ts` biên. Dùng đúng các test này làm tiêu chí L3/L4. Cẩn thận với `float` bằng nhau: so sánh có dung sai (`TEST_ASSERT_FLOAT_WITHIN`).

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

**Gợi ý thực hiện từng lab:**

- *12A.1:* thiết kế bằng Python (scipy nếu có, hoặc công thức song tuyến như trên), xuất hệ số, chạy cùng bộ dữ liệu bằng Python float (chuẩn) và trên MCU; so sánh từng mẫu (tối đa trị tuyệt đối sai khác). Nếu sai số > 2 LSB, xem phần "Lượng tử hóa biquad".
- *12A.2:* khung đo DWT như Module 05; lặp 1000 lần và lấy trung bình; ghi cả kích thước code.
- *12A.3:* nhận dạng bước trước (Thử thách 2) để chọn `Kp, Ki` khởi đầu; đo overshoot/ settling bằng dữ liệu UART (CSV) và Python.
- *12A.4:* thêm trễ ngẫu nhiên có chủ đích (ví dụ busy-wait ngẫu nhiên trong ISR) để tạo jitter ±10%, ±30%, ±50% và vẽ đáp ứng.
- *12A.5:* so sánh σ trước/sau; đo độ trễ bằng đáp ứng bước (thời điểm đạt 50%); báo cáo `σ_reduction` và `delay`.
- *12A.6:* giới hạn dòng bằng cách kẹp đầu ra của vòng trong và/hoặc setpoint dòng của vòng tốc độ khi `|i| > i_max`; thử kẹt motor bằng tay (cẩn thận quá nhiệt).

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

### Câu hỏi tự kiểm tra

1. *EMA `f_c = 20 Hz`, `f_s = 1 kHz`: `α` chính xác?* `1 − e^(−2π·0.02) = 0.118`.
2. *Moving average 16 điểm ở `f_s = 1 kHz`: tần số cắt và độ trễ nhóm?* ≈ 27.7 Hz; 7.5 ms.
3. *Vì sao `a1 = −1.14` không dùng được ở Q15?* Q15 biểu diễn |x| < 1; cần Q14 hoặc Q2.13.
4. *PID bão hòa 3 giây rồi setpoint đổi: đầu ra vẫn kẹt. Nguyên nhân?* Windup tích phân; dùng clamp/back-calculation.
5. *Vì sao D tính trên đo lường?* Tránh gai khi setpoint đổi bước.
6. *Vòng ngoài cần chậm hơn vòng trong bao nhiêu?* ≥ 5–10 lần băng thông.

