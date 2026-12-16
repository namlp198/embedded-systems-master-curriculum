# Module 12. ADC, DAC & Analog Peripherals

> **Track:** Core · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 04, 11, 11A

## 0. Module Info

**Deliverable:** ADC driver lấy mẫu 3 kênh ở 10 kHz bằng timer trigger + DMA, không mất mẫu trong 10 phút; báo cáo nhiễu (độ lệch chuẩn, histogram).

**Tiêu chí đạt:**
- Chu kỳ lấy mẫu đều: jitter ≤ 1 µs (đo bằng GPIO toggle ở ISR half/full).
- Điện áp tính ra khớp đồng hồ vạn năng ≤ 1% ở 5 điểm sau hiệu chỉnh offset/gain.
- Phân tích nhiễu: σ (LSB) và ENOB trước/sau trung bình hoặc oversampling.

## 1. Learning Objectives

1. Hiểu kiến trúc SAR ADC, độ phân giải, sampling time, thời gian chuyển đổi.
2. Chọn sampling time theo trở kháng nguồn; tính tần số lấy mẫu.
3. Cấu hình scan mode, continuous mode, trigger bằng timer, DMA.
4. Hiệu chỉnh offset/gain; dùng VREFINT, cảm biến nhiệt nội.
5. Đọc DAC; hiểu analog watchdog, comparator, op-amp (tùy dòng).

## 2. Prerequisites

Module 04 (chia áp, RC, nhiễu), Module 11 (timer TRGO), Module 11A (DMA circular).

## 3. Core Theory

### 3.1. SAR ADC

Tụ lấy mẫu `C_S` nạp qua trở kháng nguồn + trở kháng switch trong thời gian *sampling*; sau đó bộ xấp xỉ liên tiếp (successive approximation) so sánh từng bit (12 chu kỳ clock ADC cho 12 bit). Mã ra: `code = round(Vin / Vref · (2^N − 1))`.

Thời gian chuyển đổi tổng = `t_sample + t_convert` (F446: 12-bit = 12 chu kỳ). Sampling time chọn trong {3, 15, 28, 56, 84, 112, 144, 480} chu kỳ (SMPx). Tần số clock ADC tối đa ≈ 36 MHz (kiểm tra datasheet); từ PCLK2 qua `ADCPRE` (/2,/4,/6,/8).

### 3.2. Sai số

| Loại | Ý nghĩa |
|---|---|
| Offset | Lệch khi Vin = 0 |
| Gain | Sai độ dốc |
| INL/DNL | Phi tuyến tích phân/vi phân |
| Nhiễu | Nhiễu nhiệt, nguồn, ghép từ digital |
| Lượng tử | ±½ LSB |

Trở kháng nguồn cao + sampling time ngắn → `C_S` chưa nạp đầy → kết quả thấp, phụ thuộc kênh trước (crosstalk giữa các kênh scan).

### 3.3. Trigger và chế độ

- **Single / Continuous:** một lần / liên tục.
- **Scan:** chuyển đổi tuần tự nhiều kênh theo sequence (`SQRx`, `L`).
- **Trigger ngoài:** timer TRGO/CC, EXTI → lấy mẫu **đều theo thời gian** (không phụ thuộc phần mềm).
- **Injected:** nhóm kênh ưu tiên cao, chèn vào giữa regular (dùng đo dòng đồng bộ PWM).
- **Analog watchdog:** ngắt khi giá trị ra ngoài ngưỡng.
- **Oversampling** (phần cứng ở G4/H7; F4 làm bằng phần mềm): cộng N mẫu → tăng thêm `½·log2(N)` bit nếu nhiễu ≥ ½ LSB và không tương quan.

### 3.4. Vref và hiệu chuẩn

ADC đo **tỷ lệ** với VDDA. `VREFINT` (≈ 1.21 V, giá trị hiệu chuẩn lúc sản xuất nằm trong vùng system memory, tra RM/datasheet) đo được để suy ra VDDA thực: `VDDA = 3.3 V · VREFINT_CAL / ADC(VREFINT)`. Cảm biến nhiệt nội có độ chính xác thấp (±1.5 °C đến ±5 °C); dùng cho giám sát, không đo chính xác.

## 4. Deep Dive

### 4.1. Chọn sampling time

Cần `t_s ≥ (R_AIN + R_ADC) · C_ADC · ln(2^(N+2))` (công thức trong RM). Ví dụ 12-bit: `ln(2^14) ≈ 9.7`. Với R_nguồn 10 kΩ và C_ADC 4 pF, R_ADC 6 kΩ → `t_s ≈ 16 kΩ·4 pF·9.7 ≈ 0.62 µs`. Với ADC clock 22.5 MHz (44 ns/chu kỳ) chọn ≥ 15 chu kỳ; có margin chọn 56. Thêm tụ 100 nF ở ngõ vào ADC khi nguồn trở kháng cao.

### 4.2. Lấy mẫu đều

Timer TRGO (update) kích ADC → thời điểm lấy mẫu do phần cứng quyết định. Với scan N kênh: chu kỳ timer phải lớn hơn `N · (t_s + t_c)`. DMA ghi vào mảng; ngắt half/full để xử lý (Module 11A).

### 4.3. Căn hàng dữ liệu

`CR2.ALIGN` = 0: căn phải (12 bit thấp), 1: căn trái. Dùng căn phải với DMA 16 bit; `DDS` (DMA disable selection) = 1 để DMA tiếp tục sau mỗi chuyển đổi ở chế độ scan liên tục.

### 4.4. Hiệu chỉnh

Đo 2–3 điểm chuẩn (0 V, ~½ Vref, ~Vref bằng nguồn/vạn năng chính xác) → hồi quy tuyến tính `V = a·code + b`; lưu `a, b` vào vùng calibration (Module 13.H).

### 4.5. DAC

DAC 12-bit (F446: 2 kênh, PA4/PA5) có trigger bằng timer và DMA → phát waveform (sin, tam giác); bật buffer ngõ ra để cấp tải nhỏ. PA5 trùng LD2.

## 5. STM32 Implementation

Cấu hình đề xuất:
- ADC1, kênh IN0 (PA0), IN1 (PA1), IN4 (PA4); sequence 3 kênh.
- Trigger: TIM2 TRGO (update) ở 10 kHz.
- DMA2 Stream0 Channel0, circular, halfword, buffer `uint16_t buf[2][3*K]`.
- ADCPRE = /4 (PCLK2 90 MHz → 22.5 MHz).

## 6. Register-level Implementation

```c
RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
ADC->CCR = (1u << ADC_CCR_ADCPRE_Pos);            // /4

ADC1->SMPR2 = (4u<<0)|(4u<<3)|(4u<<12);           // IN0, IN1, IN4: 84 chu kỳ
ADC1->SQR1  = (2u << ADC_SQR1_L_Pos);             // 3 chuyển đổi
ADC1->SQR3  = (0u<<0)|(1u<<5)|(4u<<10);
ADC1->CR1   = ADC_CR1_SCAN;
ADC1->CR2   = ADC_CR2_DMA | ADC_CR2_DDS
            | (1u << ADC_CR2_EXTEN_Pos)           // cạnh lên
            | (6u << ADC_CR2_EXTSEL_Pos);         // TIM2_TRGO (kiểm tra RM0390, mục EXTSEL)
ADC1->CR2  |= ADC_CR2_ADON;

TIM2->PSC = 0; TIM2->ARR = 8999;                  // 90 MHz / 9000 = 10 kHz
TIM2->CR2 = (2u << TIM_CR2_MMS_Pos);              // TRGO = update
TIM2->CR1 |= TIM_CR1_CEN;
```

Chuyển mã sang điện áp: `V = code · VDDA / 4095`. Với VREFINT:

```c
float vdda = 3.3f * (float)(*VREFINT_CAL_ADDR) / (float)adc_vrefint;
```

(giá trị `VREFINT_CAL` tại địa chỉ ghi trong datasheet; chỉ có trên một số dòng, tra đúng dòng chip).

## 7. HAL/LL Comparison

HAL: `HAL_ADC_Start_DMA`, `HAL_ADC_ConvHalfCpltCallback`; LL: `LL_ADC_*`. So sánh: jitter lấy mẫu của ADC dùng HAL chạy liên tục (không trigger timer) và bản trigger timer; ghi σ và jitter đo được.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 12.1 | Đọc ADC một kênh (polling) | Hiển thị mã và điện áp, so với vạn năng |
| 12.2 | ADC nhiều kênh (scan) | Không crosstalk > 1 LSB khi một kênh đổi 0→3.3 V |
| 12.3 | ADC + timer trigger | Jitter lấy mẫu ≤ 1 µs |
| 12.4 | ADC + DMA circular + half/full | Không mất mẫu 10 phút |
| 12.5 | Đo điện áp và dòng (shunt, Module 04) | Sai số ≤ 2% sau hiệu chỉnh |
| 12.6 | Moving average / oversampling 16× | σ giảm ≈ 4×; ENOB tăng ≈ 2 bit (đo thực) |
| 12.7 | Đọc cảm biến, xử lý noise, ghi thành CSV qua UART | Biểu đồ trước/sau lọc |
| 12.8 | DAC phát sin 1 kHz bằng timer + DMA | Đo bằng oscilloscope, méo hài chấp nhận được |

## 9. Engineering Challenges

1. Tối ưu sampling time cho từng kênh (nguồn trở kháng khác nhau) và chứng minh bằng đo.
2. Xây hệ thống đo nhiệt độ chính xác ±0.5 °C với NTC: tính ngân sách sai số, hiệu chỉnh 2 điểm, kiểm chứng.
3. Dùng injected channel đo dòng pha đồng bộ giữa chu kỳ PWM center-aligned (nối Module 11 và Project 04).

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích sampling time, quantization, offset/gain, VREFINT |
| L2 | Tự cấu hình ADC + timer + DMA ở mức register |
| L3 | Tìm nguyên nhân kết quả sai/nhiễu/crosstalk bằng đo |
| L4 | Driver ADC có API, hiệu chuẩn, test, tài liệu |

Yêu cầu qua module: L3.
