# Module 11. Timer, PWM & Input Capture

> **Track:** Core · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 10

## 0. Module Info

**Deliverable:** Timer/PWM driver register-level; bảng so sánh giá trị đo với giá trị tính; ảnh chụp dead-time trên oscilloscope.

**Tiêu chí đạt:**
- PWM 20 kHz với độ phân giải ≥ 12 bit, duty chỉnh được 0–100%; tần số đo sai lệch ≤ 0.1%.
- Input capture đo tần số 1 Hz–100 kHz và duty cycle, báo cáo sai số theo tần số.
- Complementary PWM có dead-time 500 ns ± 10% (đo bằng oscilloscope).
- Encoder quadrature đếm đúng 1000/1000 xung khi quay tay có đánh dấu.

Module này quan trọng cho điều khiển động cơ BLDC/DC và robot.

## 1. Learning Objectives

1. Phân biệt timer cơ bản, đa dụng, advanced-control.
2. Tính và cấu hình PSC, ARR, CCR; chọn counter mode.
3. Tạo PWM (edge-aligned, center-aligned), đo bằng input capture.
4. Dùng encoder mode, one-pulse mode, timer synchronization.
5. Dùng complementary PWM với dead-time và break input an toàn.
6. Dùng DMA với timer (chi tiết ở Module 11A).

## 2. Prerequisites

Module 01 (công thức timer), Module 09 (GPIO, clock), Module 10 (ngắt).

## 3. Core Theory

### 3.1. Phân loại timer F446

| Loại | Timer | Đặc điểm |
|---|---|---|
| Basic | TIM6, TIM7 | 16 bit, chỉ đếm lên, dùng tạo tick/trigger DAC |
| General-purpose | TIM2 (32 bit), TIM3, TIM4, TIM5 (32 bit), TIM9–14 | PWM, capture, compare, encoder |
| Advanced | TIM1, TIM8 | Thêm complementary output, dead-time, break, repetition counter |

Clock timer: nếu prescaler APB ≠ 1 thì = 2 × PCLK (F446 cấu hình 180 MHz: TIM1/8–11 = 180 MHz; TIM2–7,12–14 = 90 MHz).

**Chọn loại timer theo việc.** TIM6/7 chỉ cần *tick định kỳ* (kích DAC, ngắt 1 kHz): đơn giản, không có chân. Timer đa dụng phục vụ PWM nhiều kênh, capture và encoder; **TIM2 và TIM5 là 32 bit** (đếm tới 4.29·10⁹), phù hợp đo khoảng thời gian dài hoặc tần số thấp mà không phải xử lý tràn: ở 90 MHz mất 47.7 s mới tràn (đã tính). TIM1/8 là timer *advanced* cho điều khiển động cơ ba pha: ngoài PWM còn có ngõ ra bù, dead-time, break và bộ đếm lặp. Khi hết kênh, kiểm bảng chân/AF trong datasheet: mỗi kênh timer có vài chân thay thế, nhưng không phải tổ hợp nào cũng khả dụng đồng thời.

**Clock timer là nơi hay sai nhất.** `TIMxCLK = 2 × PCLKx` *chỉ khi* prescaler APB ≠ 1. Với F446 180 MHz (APB1 /4 → 45 MHz; APB2 /2 → 90 MHz): TIM2–7 và TIM12–14 chạy 90 MHz, TIM1/8–11 chạy 180 MHz. Nếu đổi cấu hình (ví dụ chạy 84 MHz với APB1 /2) tần số timer đổi theo; luôn tính từ `SystemCoreClock` và prescaler thật, không gõ cứng.

### 3.2. Time base

```
CK_PSC ──► PSC (prescaler) ──► CNT (đếm) ──so sánh── ARR → Update Event (UEV)
f_update = f_timer / ((PSC+1)·(ARR+1))
```

Thanh ghi preload (`ARPE`, `OCxPE`) giúp thay đổi ARR/CCR an toàn: giá trị mới chỉ có hiệu lực ở update event kế tiếp, tránh PWM bị lỗi giữa chu kỳ.

**Đọc công thức, ví dụ.** `f_update = f_timer / ((PSC + 1)(ARR + 1))`. Cần 1 kHz từ 90 MHz: tích `(PSC+1)(ARR+1) = 90 000`. Với timer 16 bit có nhiều cách: `PSC = 0, ARR = 89 999` *không hợp lệ* (ARR > 65535); `PSC = 1, ARR = 44 999` hợp lệ nhưng *độ phân giải PWM* cũng chỉ ~15.5 bit; `PSC = 89, ARR = 999` cho tick 1 µs và 1000 mức, rất tiện cho tính toán nhưng độ phân giải duty chỉ 0.1%. Quy tắc: **dùng PSC nhỏ nhất** miễn `ARR ≤ 65535` (nhiều mức duty nhất), trừ khi cần tick "tròn" (1 µs) để dễ đọc.

**Preload là gì.** `ARR` và `CCRx` có thanh ghi *bóng* (shadow): khi `ARPE`/`OCxPE` = 1, giá trị bạn ghi vào chỉ được nạp sang thanh ghi hoạt động ở UEV tiếp theo. Nếu tắt preload, ghi `CCR1` giữa chu kỳ có thể làm *một* chu kỳ có độ rộng bất thường (một xung dài hoặc hai xung); với động cơ đây là gai dòng. Sau cấu hình lần đầu, dùng `EGR.UG` để nạp ngay giá trị ban đầu (như đoạn code ở Mục 6), kèm lưu ý nó cũng sinh cờ `UIF`: nếu bật ngắt update thì phải xóa `SR.UIF` trước khi bật ngắt, nếu không có một ngắt không mong muốn ngay lập tức.

### 3.3. PWM

- **PWM mode 1** (edge-aligned, đếm lên): ngõ ra = 1 khi `CNT < CCR`. `duty = CCR/(ARR+1)`.
- **Center-aligned:** đếm lên rồi xuống; tần số = f_timer/(2·(PSC+1)·ARR); xung đối xứng quanh tâm, giảm nhiễu hài và cho phép lấy mẫu dòng ở giữa chu kỳ (điều khiển động cơ).
- Độ phân giải (bit) ≈ log2(ARR+1). 20 kHz ở 90 MHz: ARR = 4499, ~12.1 bit.

**Edge-aligned: tính chính xác.** Đếm 0 → ARR rồi về 0, nên chu kỳ có `ARR + 1` tick. Ngõ ra (mode 1, cực tính thường) = 1 khi `CNT < CCR`, nên có đúng `CCR` tick ở mức 1: `duty = CCR / (ARR + 1)`. `CCR = 0` → 0%; `CCR = ARR + 1` → 100% (đặt `CCR > ARR`); `CCR = ARR` cho `ARR/(ARR+1)`, *không phải* 100%: tránh lỗi khi viết `duty_percent * ARR / 100`. Đã tính: 20 kHz từ 90 MHz → `ARR = 4499`, 4500 mức, bước duty 0.022% (≈ 12.1 bit).

**Độ phân giải thay đổi mạnh theo tần số.** Ở 90 MHz: PWM 1 kHz ~16.5 bit, 20 kHz ~12.1 bit, 100 kHz ~9.8 bit, 1 MHz chỉ ~6.5 bit (90 mức). Muốn PWM nhanh *và* mịn, cần timer clock cao hơn (TIM1/8 ở 180 MHz thêm 1 bit) hoặc kỹ thuật dithering.

**Chọn tần số PWM.** Quá thấp (< 1 kHz): động cơ rung/ù, LED nhấp nháy thấy được (cần ≥ 200 Hz cho mắt, > 20 kHz để vượt ngưỡng nghe với động cơ). Quá cao: tổn hao chuyển mạch MOSFET (`P_sw ∝ f`), nhiễu EMI, độ phân giải thấp. Giá trị điển hình: DC motor 20 kHz; LED dimming 1–5 kHz; servo 50 Hz (đặc biệt: độ rộng xung mang thông tin, xem Mục 4.3).

**Center-aligned.** Đếm lên đến `ARR` rồi xuống 0: chu kỳ = `2·ARR` tick. Ưu điểm: xung đối xứng quanh tâm, nên *trung bình dòng* trong nửa chu kỳ trùng với dòng ở giữa xung, cho phép lấy mẫu dòng ở đỉnh bộ đếm (UEV) mà không bị nhiễu chuyển mạch; hài bậc chẵn giảm. Với cùng tần số 20 kHz ở 90 MHz cần `ARR = 2250` (đã tính), tức độ phân giải thấp hơn một nửa so với edge-aligned.

### 3.4. Input capture

Khi có cạnh ở chân, `CNT` được chốt vào `CCRx`. Đo chu kỳ = hiệu hai lần capture liên tiếp (mod 2^N); đo duty bằng hai kênh (PWM input mode: một kênh bắt cạnh lên, kênh kia cạnh xuống, reset bằng slave mode). Sai số lượng tử ±1 tick; ở tần số cao đo chu kỳ kém chính xác, ở tần số thấp tràn bộ đếm → dùng timer 32 bit hoặc đếm overflow.

**Đo bằng capture, sai số theo tần số (90 MHz, bước 11.1 ns, sai số ±1 tick):**

| f tín hiệu | Số tick/chu kỳ | Sai số ±1 tick |
|---|---|---|
| 100 Hz | 900 000 | 0.0001% (cần timer 32 bit) |
| 1 kHz | 90 000 | 0.001% (32 bit hoặc đếm tràn) |
| 10 kHz | 9 000 | 0.011% |
| 100 kHz | 900 | 0.11% |
| 1 MHz | 90 | 1.1% |
| 10 MHz | 9 | 11% (không dùng) |

Kết luận: *đo chu kỳ* chính xác ở tần số thấp; ở tần số cao hơn nên *đếm số xung trong một cửa sổ cố định* (frequency measurement) hoặc dùng bộ lọc/prescaler đầu vào `ICPSC` (bắt mỗi 2/4/8 cạnh). Dùng bộ lọc số `ICxF` để loại gai nhiễu: đặt `ICxF` đủ để cạnh hợp lệ vẫn qua nhưng gai ngắn bị bỏ.

**Tính chu kỳ khi tràn.** Với timer 16 bit chạy 1 µs/tick, tràn sau 65.5 ms. Giải thuật: `period = (uint16_t)(now − last)` đúng nếu khoảng thời gian < 65.5 ms (nhờ số học không dấu 16 bit); nếu có thể dài hơn, đếm số lần tràn (ISR update) hoặc dùng timer 32 bit. Đây là cùng nguyên lý với `tick` (Module 01).

### 3.5. Encoder mode

Quadrature A/B → `SMCR.SMS = 011` đếm cả hai cạnh của cả hai kênh (×4). `CNT` tăng/giảm theo hướng. Tốc độ = Δ`CNT` theo chu kỳ lấy mẫu cố định; vị trí = `CNT` mở rộng bằng cách bắt overflow/underflow.

**Ví dụ số cho encoder.** Encoder 600 xung/vòng, đếm ×4 → 2400 đếm/vòng. Động cơ 3000 vòng/phút → 120 000 đếm/s; timer 16 bit tràn sau 0.546 s, nên **phải đọc `CNT` ít nhất mỗi vài trăm ms** (và cách dùng `int16_t delta = (int16_t)(CNT − last)` đúng khi |delta| < 32768 giữa hai lần đọc). Tốc độ tính bằng `delta / (cpr · Ts)`; ở `Ts = 10 ms` mỗi đếm tương ứng 2.5 vòng/phút: *độ phân giải tốc độ thô*. Tốc độ thấp thì dùng cách đo chu kỳ giữa hai cạnh (kết hợp capture), cao thì đếm trong cửa sổ (Thử thách 2). Dùng bộ lọc số `IC1F/IC2F` cho encoder (cạnh dội, cáp dài) và bắt đầu với giá trị nhỏ.

**Chế độ SMS.** `SMS = 001` đếm trên cạnh TI2 (×2), `010` trên cạnh TI1 (×2), `011` trên cả hai (×4, thường dùng). Mất xung ở tốc độ cao thường do: lọc quá mạnh, dây dài không chống nhiễu, hoặc mức logic (open-collector kéo lên 5 V: xem Module 04 Mục 4.4). Chân PA6/PA7 là TIM3_CH1/CH2 (AF2); PA7 cũng là TIM1_CH1N (AF1) nên *không dùng đồng thời* trong một thiết kế.

**Vị trí tuyệt đối.** Cộng dồn `delta` vào biến `int32_t position` mỗi lần đọc; nếu cần vị trí không mất chính xác, dùng timer 32 bit (TIM2/5) cho encoder với `ARR = 0xFFFFFFFF`. Xung chỉ mục Z (nếu có) dùng để chuẩn gốc.

### 3.6. Dead-time và break

Hai MOSFET cầu H/nửa cầu không được dẫn cùng lúc (shoot-through). Timer advanced chèn dead-time giữa cạnh tắt của ngõ ra này và cạnh bật của ngõ bổ sung. `BDTR.DTG[7:0]` mã hóa dead-time theo `t_DTS`:

| DTG[7:5] | Dead-time |
|---|---|
| 0xx | DTG[7:0] × t_DTS |
| 10x | (64 + DTG[5:0]) × 2 × t_DTS |
| 110 | (32 + DTG[4:0]) × 8 × t_DTS |
| 111 | (32 + DTG[4:0]) × 16 × t_DTS |

**Break input** (`BKIN`, hoặc CSS) đưa ngõ ra về trạng thái an toàn ngay bằng phần cứng — dùng cho quá dòng/E-stop; `MOE` (Main Output Enable) phải bật mới có ngõ ra.

**Dead-time: bảng các dải.** Ở `t_DTS = 5.56 ns` (180 MHz, CKD = 0): `0xx` cho 0–706 ns bước 5.56 ns; `10x` cho 0.71–1.41 µs bước 11.1 ns; `110` cho 1.42–2.8 µs bước 44.4 ns; `111` cho 2.8–5.6 µs bước 88.9 ns. Giá trị cần: dead-time ≥ thời gian tắt của MOSFET + sai lệch driver + biên an toàn (thường 200 ns–1 µs, tra datasheet MOSFET/driver). Dead-time quá dài làm méo dòng và giảm điện áp hiệu dụng; quá ngắn gây *shoot-through* (hai MOSFET dẫn chung → ngắn mạch nguồn, nóng và nổ). Đã kiểm: `DTG = 90` cho đúng `90 × 5.556 ns = 500 ns`.

**Break và an toàn.** `BKE` (break enable) + chân `BKIN` đưa ngõ ra về mức `OSSI/OSSR` định trước trong vài chu kỳ clock timer, *không qua phần mềm*; kết hợp với tín hiệu quá dòng (comparator) tạo bảo vệ phần cứng nhanh hơn ISR. `MOE` tự xóa khi break; muốn chạy lại phải xóa cờ `BIF` và đặt `MOE` (hoặc `AOE` đặt lại ở UEV kế). Bật bảo vệ *trước khi* cấp nguồn công suất, và kiểm thử break trên mạch chưa có tải. Đây là phần mà lỗi phần mềm trực tiếp phá hỏng phần cứng nên nên có hai lớp bảo vệ (break + giới hạn dòng của driver).

## 4. Deep Dive

### 4.1. Chọn PSC/ARR

Ưu tiên ARR lớn (độ phân giải cao) với tần số cần: PSC nhỏ nhất thỏa ARR ≤ 65535 (timer 16 bit). Dùng script Module 01.4.

### 4.2. Trigger và đồng bộ nhiều timer

TRGO (master): UEV, enable, compare... → TRGI (slave) của timer khác: reset, gated, trigger, external clock. Dùng để khởi động nhiều timer đồng thời, hoặc timer chính trigger ADC (Module 12).

**Cách dùng TRGO trong thực tế.** Ví dụ trigger ADC lấy mẫu đều: cấu hình TIM3 `CR2.MMS = 010` (TRGO = update event), ADC chọn nguồn trigger ngoài là TIM3 TRGO với cạnh lên; ADC lấy mẫu mỗi update event với *jitter bằng 0* so với ngắt phần mềm. Với PWM center-aligned, dùng `OC4REF` hoặc `UEV` làm TRGO để lấy mẫu dòng đúng giữa xung (Thử thách 3). Tên chính xác của các lựa chọn `TS`/`MMS` và bảng "TIMx internal trigger connection" nằm trong RM0390: kiểm tra *đúng timer* vì kết nối ITR khác nhau giữa các timer.

### 4.3. Jitter và độ chính xác

Tần số PWM chính xác bằng clock; nếu dùng HSI sai số ± vài %. PWM cho servo (50 Hz, xung 1–2 ms): ARR đủ lớn để độ phân giải ≤ 1 µs.

**Servo 50 Hz.** Chu kỳ 20 ms. Ở 90 MHz chọn `PSC = 89` (tick 1 µs), `ARR = 19 999` (đã tính), `CCR` = độ rộng xung theo µs (1000–2000 ↔ 1–2 ms; thực tế nhiều servo hiểu 500–2500 µs). Độ phân giải 1 µs cho 1000 bước trong dải 1–2 ms; jitter ≤ 5 µs đạt được nhờ phần cứng PWM, không phụ thuộc phần mềm. Cấp nguồn servo riêng (dòng đột biến lớn) và chung GND với MCU; không lấy nguồn servo từ chân 3.3 V của board.

### 4.4. Cập nhật duty không lỗi

Ghi CCR khi preload bật; giá trị mới hiệu lực ở UEV kế. Với center-aligned có thể cập nhật 2 lần/chu kỳ. Với điều khiển động cơ nên cập nhật trong ISR của update event hoặc bằng DMA burst.

## 5. STM32 Implementation

- **PWM:** TIM2_CH1 trên PA0 (AF1), clock 90 MHz.
- **Input capture:** TIM5 hoặc TIM2_CH2 trên PA1 (AF1).
- **Encoder:** TIM3 CH1/CH2 trên PA6/PA7 (AF2).
- **Complementary:** TIM1_CH1 (PA8, AF1) và TIM1_CH1N (PA7 hoặc PB13, AF1).

Lưu ý xung đột: PA5 là LED LD2 trên Nucleo; PA2/PA3 dùng UART2 cho ST-LINK VCP.

## 6. Register-level Implementation

PWM 20 kHz trên TIM2_CH1:

```c
RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
gpio_init_pin(GPIOA, 0, GPIO_AF, GPIO_PUSH_PULL, GPIO_PULL_NONE, GPIO_SPEED_HIGH, 1);

TIM2->PSC  = 0;
TIM2->ARR  = 4499;                                  // 90 MHz / 4500 = 20 kHz
TIM2->CCR1 = 1125;                                  // 25%
TIM2->CCMR1 = (6u << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;   // PWM mode 1, preload
TIM2->CCER |= TIM_CCER_CC1E;
TIM2->CR1  |= TIM_CR1_ARPE;
TIM2->EGR   = TIM_EGR_UG;                           // nạp thanh ghi preload
TIM2->CR1  |= TIM_CR1_CEN;
```

Input capture PWM-input mode (đo chu kỳ và duty):

```c
/* CH1 bắt cạnh lên (period), CH2 gián tiếp bắt cạnh xuống (duty); reset CNT mỗi cạnh lên */
TIM2->CCMR1 = (1u << TIM_CCMR1_CC1S_Pos) | (2u << TIM_CCMR1_CC2S_Pos);
TIM2->CCER  = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC2P;
TIM2->SMCR  = (5u << TIM_SMCR_TS_Pos) | (4u << TIM_SMCR_SMS_Pos);   // TI1FP1, reset mode
TIM2->DIER |= TIM_DIER_CC1IE;
/* ISR: period = CCR1 + 1 ticks; high = CCR2 + 1 ticks */
```

Encoder:

```c
TIM3->CCMR1 = (1u << TIM_CCMR1_CC1S_Pos) | (1u << TIM_CCMR1_CC2S_Pos);
TIM3->SMCR  = 3u;               // SMS=011: encoder mode 3 (đếm cả 2 kênh, 2 cạnh)
TIM3->ARR   = 0xFFFF;
TIM3->CR1  |= TIM_CR1_CEN;
int16_t delta = (int16_t)(TIM3->CNT - last); last = TIM3->CNT;      // an toàn khi quay vòng
```

Complementary + dead-time: ở 180 MHz (CKD = 0) t_DTS = 5.56 ns; DTG = 90 (0b010_11010, nhóm 0xx) cho dead-time = 90 × 5.56 ns ≈ 500 ns:

```c
TIM1->CCMR1 = (6u << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
TIM1->CCER  = TIM_CCER_CC1E | TIM_CCER_CC1NE;
TIM1->BDTR  = (90u << TIM_BDTR_DTG_Pos) | TIM_BDTR_MOE | TIM_BDTR_AOE;   // bật BKE nếu dùng break
```

Đặt `OSSR/OSSI` và polarity BKIN theo phần cứng; kiểm tra bằng oscilloscope **không có tải công suất** trước.

**Giải thích đoạn code PWM.** `OC1M = 6` (0b110) là PWM mode 1; `OC1PE` bật preload cho CCR1; `CC1E` mở ngõ ra; `ARPE` bật preload cho ARR; `EGR.UG` buộc nạp thanh ghi bóng và đặt lại `CNT`; cuối cùng `CEN` khởi động. Thứ tự này bảo đảm không có chu kỳ đầu sai. Điều không có trong đoạn: với *advanced timer* (TIM1/8) phải đặt thêm `BDTR.MOE` thì ngõ ra mới hoạt động; với timer thường thì không cần. Nếu PWM không ra: kiểm clock TIM2 (`APB1ENR`), clock GPIOA, chân AF1, `CC1E`, `CEN`, và `CCR1 ≤ ARR`.

**Lưu ý đoạn PWM-input.** Ở chế độ này tín hiệu đi vào **TI1 (PA0 trên TIM2)**: cả hai kênh đều lấy từ TI1 (kênh 1 trực tiếp, kênh 2 gián tiếp ở cạnh ngược), nên đừng nối vào PA1 như gợi ý ở Mục 5 nếu dùng đúng đoạn code này; nếu muốn dùng PA1 (TI2) hãy đổi vai trò kênh (`TS = TI2FP2`). Kết quả: `period_ticks = CCR1 + 1`, `high_ticks = CCR2 + 1` (cạnh bắt đầu nối với reset của `CNT`), `duty = high/period`. Phép đo duty sai nếu tần số < 1 chu kỳ tràn của timer: dùng 32 bit khi tần số thấp.

## 7. HAL/LL Comparison

- HAL: `HAL_TIM_PWM_Start`, `__HAL_TIM_SET_COMPARE`, `HAL_TIM_IC_Start_IT`, `HAL_TIM_Encoder_Start`, `HAL_TIMEx_ConfigDeadTime`.
- So sánh: độ trễ cập nhật CCR, kích thước code, cách HAL xử lý preload. Điền vào bảng so sánh của repo.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 11.1 | PWM điều khiển DC motor (qua cầu H/MOSFET) | 20 kHz, duty 0–100%, đo sóng và dòng |
| 11.2 | Đo tần số và duty bằng input capture | Đo tín hiệu từ máy phát hàm hoặc board thứ hai; báo cáo sai số theo tần số |
| 11.3 | Đọc encoder quadrature | Không mất xung ở tốc độ tối đa của motor; hiển thị vị trí/tốc độ |
| 11.4 | Đo khoảng thời gian giữa hai sự kiện bằng capture | Độ phân giải ≤ 100 ns, sai số ≤ 1 tick |
| 11.5 | Điều khiển servo 50 Hz (1–2 ms) | Góc lặp lại, jitter ≤ 5 µs |
| 11.6 | PWM đồng bộ nhiều kênh (cùng pha, lệch pha) | Đo lệch pha bằng logic analyzer |
| 11.7 | Complementary PWM + dead-time | Dead-time đo được 500 ns ±10%; break đưa ngõ ra về 0 trong < 1 µs |

**Gợi ý thực hiện từng lab:**

- *11.1:* *không* nối động cơ thẳng vào GPIO: dùng cầu H hoặc MOSFET có driver, diode flyback, nguồn động cơ riêng. Bắt đầu với duty thấp, kiểm sóng bằng oscilloscope trước khi nối tải; đo dòng bằng shunt (Module 04).
- *11.2:* tạo tín hiệu thử từ board thứ hai hoặc máy phát hàm; sweep 100 Hz–1 MHz và lập bảng sai số so với bảng ở Mục 3.4.
- *11.3:* dùng một encoder động cơ hoặc mô phỏng bằng hai chân PWM lệch 90° (TIM4 + TIM3) để kiểm thử mà không cần phần cứng thật; quay thuận và nghịch, so với giá trị kỳ vọng. Kiểm chạy ở tốc độ tối đa: mất xung nếu `delta` ngược hoặc nhảy.
- *11.4:* hai capture trên cùng timer 32 bit; hiệu mod 2³² là khoảng thời gian; kiểm trên xung chuẩn từ máy phát hàm.
- *11.5:* đo jitter bằng logic analyzer ở chế độ đo độ rộng xung nhiều mẫu.
- *11.6:* TIM2/TIM3 đồng bộ bằng TRGO/slave; lệch pha tạo bằng `CCR` khác nhau hoặc offset `CNT` ban đầu (ghi `CNT` trước khi cho phép).
- *11.7:* *không có tải công suất*; đo cả hai kênh bù trên oscilloscope hai kênh; đo khoảng giữa cạnh xuống của một kênh và cạnh lên của kênh kia (dead-time). Cho tín hiệu `BKIN` giả bằng nút và đo đáp ứng break.

## 9. Engineering Challenges

1. Cập nhật duty cycle bằng DMA burst mà không dùng ngắt (nối với Module 11A).
2. Đo vận tốc ở tốc độ rất thấp bằng chu kỳ (period measurement) và tốc độ cao bằng đếm xung (frequency measurement); tự chuyển phương pháp theo tốc độ.
3. Thiết kế PWM center-aligned và trigger ADC ở giữa chu kỳ (Module 12).

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích PSC/ARR/CCR, preload, dead-time, break |
| L2 | Tự cấu hình PWM, capture, encoder ở mức register |
| L3 | Tìm nguyên nhân PWM sai tần số/duty, mất xung encoder, shoot-through |
| L4 | Driver timer có API và test, dùng được trong Project 04 |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *TIM3 (16 bit) từ 90 MHz, cần ngắt 1 kHz. Một cặp PSC/ARR hợp lệ?* `PSC = 8999, ARR = 9` (hoặc `PSC = 89, ARR = 999`).
2. *PWM 20 kHz, 90 MHz, ARR = 4499, CCR = 1125: duty và số mức duty?* 25%; 4500 mức.
3. *Vì sao dùng `ARPE`/`OC1PE` khi đổi duty khi đang chạy?* Giá trị mới chỉ có hiệu lực ở UEV, tránh chu kỳ lỗi.
4. *Dead-time 1 µs ở 180 MHz (CKD = 0): chọn nhóm DTG nào?* Cần > 706 ns nên nhóm `10x`: `(64 + DTG[5:0])·2·5.556 ns = 1 µs` → `DTG[5:0] ≈ 26` (→ 1.0 µs, mã `0b10011010 = 154`).
5. *Encoder 1000 xung/vòng ×4, 6000 vòng/phút. Tần số đếm và thời gian tràn 16 bit?* 400 kHz; 0.164 s.
6. *Vì sao `duty = CCR/ARR` là sai?* Phải chia cho `ARR + 1`.

