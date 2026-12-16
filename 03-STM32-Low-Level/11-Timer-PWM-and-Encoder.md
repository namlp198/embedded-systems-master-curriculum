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

### 3.2. Time base

```
CK_PSC ──► PSC (prescaler) ──► CNT (đếm) ──so sánh── ARR → Update Event (UEV)
f_update = f_timer / ((PSC+1)·(ARR+1))
```

Thanh ghi preload (`ARPE`, `OCxPE`) giúp thay đổi ARR/CCR an toàn: giá trị mới chỉ có hiệu lực ở update event kế tiếp, tránh PWM bị lỗi giữa chu kỳ.

### 3.3. PWM

- **PWM mode 1** (edge-aligned, đếm lên): ngõ ra = 1 khi `CNT < CCR`. `duty = CCR/(ARR+1)`.
- **Center-aligned:** đếm lên rồi xuống; tần số = f_timer/(2·(PSC+1)·ARR); xung đối xứng quanh tâm, giảm nhiễu hài và cho phép lấy mẫu dòng ở giữa chu kỳ (điều khiển động cơ).
- Độ phân giải (bit) ≈ log2(ARR+1). 20 kHz ở 90 MHz: ARR = 4499, ~12.1 bit.

### 3.4. Input capture

Khi có cạnh ở chân, `CNT` được chốt vào `CCRx`. Đo chu kỳ = hiệu hai lần capture liên tiếp (mod 2^N); đo duty bằng hai kênh (PWM input mode: một kênh bắt cạnh lên, kênh kia cạnh xuống, reset bằng slave mode). Sai số lượng tử ±1 tick; ở tần số cao đo chu kỳ kém chính xác, ở tần số thấp tràn bộ đếm → dùng timer 32 bit hoặc đếm overflow.

### 3.5. Encoder mode

Quadrature A/B → `SMCR.SMS = 011` đếm cả hai cạnh của cả hai kênh (×4). `CNT` tăng/giảm theo hướng. Tốc độ = Δ`CNT` theo chu kỳ lấy mẫu cố định; vị trí = `CNT` mở rộng bằng cách bắt overflow/underflow.

### 3.6. Dead-time và break

Hai MOSFET cầu H/nửa cầu không được dẫn cùng lúc (shoot-through). Timer advanced chèn dead-time giữa cạnh tắt của ngõ ra này và cạnh bật của ngõ bổ sung. `BDTR.DTG[7:0]` mã hóa dead-time theo `t_DTS`:

| DTG[7:5] | Dead-time |
|---|---|
| 0xx | DTG[7:0] × t_DTS |
| 10x | (64 + DTG[5:0]) × 2 × t_DTS |
| 110 | (32 + DTG[4:0]) × 8 × t_DTS |
| 111 | (32 + DTG[4:0]) × 16 × t_DTS |

**Break input** (`BKIN`, hoặc CSS) đưa ngõ ra về trạng thái an toàn ngay bằng phần cứng — dùng cho quá dòng/E-stop; `MOE` (Main Output Enable) phải bật mới có ngõ ra.

## 4. Deep Dive

### 4.1. Chọn PSC/ARR

Ưu tiên ARR lớn (độ phân giải cao) với tần số cần: PSC nhỏ nhất thỏa ARR ≤ 65535 (timer 16 bit). Dùng script Module 01.4.

### 4.2. Trigger và đồng bộ nhiều timer

TRGO (master): UEV, enable, compare... → TRGI (slave) của timer khác: reset, gated, trigger, external clock. Dùng để khởi động nhiều timer đồng thời, hoặc timer chính trigger ADC (Module 12).

### 4.3. Jitter và độ chính xác

Tần số PWM chính xác bằng clock; nếu dùng HSI sai số ± vài %. PWM cho servo (50 Hz, xung 1–2 ms): ARR đủ lớn để độ phân giải ≤ 1 µs.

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
