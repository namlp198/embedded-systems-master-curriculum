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

**SAR từng bước.** Bộ xấp xỉ liên tiếp chơi trò "đoán số" nhị phân: đặt bit cao nhất = 1, so sánh điện áp DAC nội với `Vin`; nếu `DAC ≤ Vin` giữ bit 1, ngược lại xóa; tiếp tục với bit kế tiếp. 12 bit → 12 chu kỳ clock ADC. Hệ quả: *tín hiệu phải đứng yên trong lúc chuyển đổi* (tụ lấy mẫu giữ giá trị), nên `sampling time` quyết định chất lượng và `12 chu kỳ` quyết định tốc độ.

**Thời gian chuyển đổi và tốc độ tối đa** (ADC clock 22.5 MHz, 12 bit; tính từ `(t_s + 12)/f_ADC`):

| Sampling (chu kỳ) | Thời gian/chuyển đổi | Tốc độ một kênh |
|---|---|---|
| 3 | 0.67 µs | 1.5 MSPS |
| 15 | 1.20 µs | 833 kSPS |
| 56 | 3.02 µs | 331 kSPS |
| 84 | 4.27 µs | 234 kSPS |
| 144 | 6.93 µs | 144 kSPS |
| 480 | 21.9 µs | 45.7 kSPS |

Quét `n` kênh chia tốc độ đó cho `n`. Quan hệ ngược: *tốc độ cao ⇒ sampling time ngắn ⇒ nguồn tín hiệu phải trở kháng thấp* (bảng R_AIN ở Module 04). Mã ra: `code = round(Vin/Vref · (2^N − 1))`, tối đa 4095 ứng với `Vref`; LSB = `3.3/4096 = 0.806 mV`.

### 3.2. Sai số

| Loại | Ý nghĩa |
|---|---|
| Offset | Lệch khi Vin = 0 |
| Gain | Sai độ dốc |
| INL/DNL | Phi tuyến tích phân/vi phân |
| Nhiễu | Nhiễu nhiệt, nguồn, ghép từ digital |
| Lượng tử | ±½ LSB |

Trở kháng nguồn cao + sampling time ngắn → `C_S` chưa nạp đầy → kết quả thấp, phụ thuộc kênh trước (crosstalk giữa các kênh scan).

**Đọc các loại sai số từ đồ thị truyền đạt.** Vẽ mã ra theo `Vin`: đường lý tưởng là bậc thang đều. *Offset*: toàn bộ dịch lên/xuống; *gain error*: độ dốc sai (chỉ rõ ở đầu thang đo cao); *DNL*: độ rộng bậc lệch khỏi 1 LSB (DNL < −1 là *mất mã*); *INL*: độ cong tích lũy so với đường thẳng. Datasheet F446 cho các giá trị cỡ ± vài LSB cho offset/gain/INL ở điều kiện chuẩn (kiểm bảng ADC characteristics); thực tế *độ chính xác tuyệt đối* của phép đo 12 bit trên MCU thường chỉ đạt 8–10 bit hiệu dụng khi tính cả nhiễu và sai số tham chiếu, nên đừng mong tuyệt đối chính xác từ 4096 mức.

**Crosstalk trong scan.** Khi chuyển kênh, tụ `C_S` còn điện tích của kênh trước; nếu nguồn kênh sau có trở kháng cao và sampling ngắn, giá trị mới bị "kéo" về kênh cũ. Cách kiểm: nối một kênh vào 0 V, kênh kế vào 3.3 V, đo kênh 0 V (phải ≈ 0, nếu thấy vài chục LSB là crosstalk) (lab 12.2). Cách giảm: tăng sampling time, đặt tụ 10–100 nF/op-amp đệm, hoặc xen kẽ một kênh "đệm" nối đất giữa hai kênh.

### 3.3. Trigger và chế độ

- **Single / Continuous:** một lần / liên tục.
- **Scan:** chuyển đổi tuần tự nhiều kênh theo sequence (`SQRx`, `L`).
- **Trigger ngoài:** timer TRGO/CC, EXTI → lấy mẫu **đều theo thời gian** (không phụ thuộc phần mềm).
- **Injected:** nhóm kênh ưu tiên cao, chèn vào giữa regular (dùng đo dòng đồng bộ PWM).
- **Analog watchdog:** ngắt khi giá trị ra ngoài ngưỡng.
- **Oversampling** (phần cứng ở G4/H7; F4 làm bằng phần mềm): cộng N mẫu → tăng thêm `½·log2(N)` bit nếu nhiễu ≥ ½ LSB và không tương quan.

**Chọn chế độ theo ứng dụng.**

| Ứng dụng | Chế độ | Lý do |
|---|---|---|
| Đọc một giá trị thỉnh thoảng (pin, nhiệt độ) | Single + polling | Đơn giản |
| Lấy mẫu liên tục, không cần đều | Continuous + DMA | Ít CPU, nhưng chu kỳ phụ thuộc cấu hình (không chính xác theo thời gian) |
| Lấy mẫu *đều* cho lọc/FFT/điều khiển | Trigger bằng timer + DMA | Jitter bằng phần cứng, tần số chính xác |
| Đo dòng đồng bộ với PWM | Injected + trigger timer | Lấy mẫu đúng thời điểm trong chu kỳ chuyển mạch |
| Cảnh báo vượt ngưỡng | Analog watchdog + ngắt | Không cần xử lý từng mẫu |

**Vì sao "đều" quan trọng.** Bộ lọc số, FFT và điều khiển PID giả định chu kỳ lấy mẫu không đổi; jitter làm tăng nhiễu hiệu dụng: với tín hiệu `A·sin(2πft)`, jitter `Δt` gây sai số khoảng `2π f A Δt`. Ví dụ tín hiệu 1 kHz, biên độ nửa thang đo (≈ 2048 LSB) và jitter 1 µs: sai số cỡ `2π·1000·2048·1e-6 ≈ 12.9 LSB`: vượt quá nhiễu ADC. Vì vậy dùng trigger phần cứng.

**Oversampling phần mềm với F4.** Cộng 16 mẫu 12 bit (tổng tối đa 65 520, vừa 16 bit) rồi dịch phải 2 → 14 bit hiệu dụng *nếu* nhiễu trắng ≳ 1 LSB và độc lập (đã kiểm số học: `16·4095 = 65520`, `>>2 = 16380`). Đổi lại: tốc độ ra giảm 16 lần và độ trễ tăng. Nếu nhiễu thấp hơn 1 LSB, thêm dither (nhiễu có chủ đích) hoặc không có lợi (Module 04, Mục 3.6).

### 3.4. Vref và hiệu chuẩn

ADC đo **tỷ lệ** với VDDA. `VREFINT` (≈ 1.21 V, giá trị hiệu chuẩn lúc sản xuất nằm trong vùng system memory, tra RM/datasheet) đo được để suy ra VDDA thực: `VDDA = 3.3 V · VREFINT_CAL / ADC(VREFINT)`. Cảm biến nhiệt nội có độ chính xác thấp (±1.5 °C đến ±5 °C); dùng cho giám sát, không đo chính xác.

**Đo VDDA qua VREFINT: ví dụ.** Giả sử hiệu chuẩn nhà máy ở 3.3 V cho `VREFINT_CAL ≈ 1502` (= 1.21 V/3.3 V · 4095; chỉ là *số minh họa*, đọc giá trị thật của chip). Khi VDDA thực = 3.0 V, ADC đo VREFINT được `≈ 1652`; tính `VDDA = 3.3 · 1502/1652 = 3.0 V` ✓. Từ đó chuyển mọi kênh sang điện áp tuyệt đối: `V = code/4095 · VDDA`. Địa chỉ `VREFINT_CAL` trên F4 nằm trong vùng system memory (thường `0x1FFF7A2A`); xác minh trong datasheet DS10693 hoặc RM0390 trước khi dùng; cần chọn sampling time đủ dài cho kênh VREFINT (datasheet nêu tối thiểu, thường vài µs).

**Cảm biến nhiệt nội:** `T = (V_sense − V25)/Avg_Slope + 25`, với `V25 ≈ 0.76 V`, `Avg_Slope ≈ 2.5 mV/°C` (xem datasheet cho giá trị chính xác của họ chip). Ví dụ `V_sense = 0.85 V` → 61 °C. 1 LSB (0.806 mV) ≈ 0.32 °C, nhưng sai số *tuyệt đối* ±1.5…±5 °C do chênh lệch giữa các chip, nên chỉ dùng để giám sát (quá nhiệt, trôi), và đo *nhiệt độ chip*, không phải môi trường. Kênh nhiệt độ và VBAT dùng chung đầu vào ADC1 (kiểm RM0390) nên không đọc cùng lúc nếu không đổi bit `TSVREFE`/`VBATE`.

## 4. Deep Dive

### 4.1. Chọn sampling time

Cần `t_s ≥ (R_AIN + R_ADC) · C_ADC · ln(2^(N+2))` (công thức trong RM). Ví dụ 12-bit: `ln(2^14) ≈ 9.7`. Với R_nguồn 10 kΩ và C_ADC 4 pF, R_ADC 6 kΩ → `t_s ≈ 16 kΩ·4 pF·9.7 ≈ 0.62 µs`. Với ADC clock 22.5 MHz (44 ns/chu kỳ) chọn ≥ 15 chu kỳ; có margin chọn 56. Thêm tụ 100 nF ở ngõ vào ADC khi nguồn trở kháng cao.

### 4.2. Lấy mẫu đều

Timer TRGO (update) kích ADC → thời điểm lấy mẫu do phần cứng quyết định. Với scan N kênh: chu kỳ timer phải lớn hơn `N · (t_s + t_c)`. DMA ghi vào mảng; ngắt half/full để xử lý (Module 11A).

### 4.3. Căn hàng dữ liệu

`CR2.ALIGN` = 0: căn phải (12 bit thấp), 1: căn trái. Dùng căn phải với DMA 16 bit; `DDS` (DMA disable selection) = 1 để DMA tiếp tục sau mỗi chuyển đổi ở chế độ scan liên tục.

### 4.4. Hiệu chỉnh

Đo 2–3 điểm chuẩn (0 V, ~½ Vref, ~Vref bằng nguồn/vạn năng chính xác) → hồi quy tuyến tính `V = a·code + b`; lưu `a, b` vào vùng calibration (Module 13B.C).

### 4.5. DAC

DAC 12-bit (F446: 2 kênh, PA4/PA5) có trigger bằng timer và DMA → phát waveform (sin, tam giác); bật buffer ngõ ra để cấp tải nhỏ. PA5 trùng LD2.

**DAC: nguyên tắc và ví dụ.** DAC 12 bit: `Vout = code/4096 · Vref` (LSB = 0.806 mV ở 3.3 V). Bật *output buffer* nếu tải nhỏ hơn vài chục kΩ (bộ đệm cũng làm ngõ ra không đạt sát 0 V/Vref: tra datasheet). Phát sin 1 kHz bằng timer + DMA: chọn 32 mẫu/chu kỳ → tần số cập nhật 32 kHz → timer TRGO ở 32 kHz (90 MHz/32 kHz = 2812.5: không chia hết! chọn chu kỳ 2813 tick (`ARR = 2812`) → 31.99 kHz, sai số 0.02%, tần số sin 999.8 Hz; hoặc chọn 30 mẫu hay 36 mẫu và PSC/ARR phù hợp). Đây là bài học: luôn kiểm tra tần số timer có chia hết không. Bảng sin: `code[i] = round(2047.5 + 2047.5·sin(2π·i/N))` (tránh tràn ngoài 0–4095). Để mượt hơn thêm bộ lọc RC sau DAC (Module 04) có `f_c` ≈ 3–5 lần tần số sin nhưng thấp hơn một nửa tần số cập nhật.

## 5. STM32 Implementation

Cấu hình đề xuất:
- ADC1, kênh IN0 (PA0), IN1 (PA1), IN4 (PA4); sequence 3 kênh.
- Trigger: TIM2 TRGO (update) ở 10 kHz.
- DMA2 Stream0 Channel0, circular, halfword, buffer `uint16_t buf[2][3*K]`.
- ADCPRE = /4 (PCLK2 90 MHz → 22.5 MHz).

**Giải bài toán lấy mẫu ba kênh ở 10 kHz (Mục 5).** Mỗi kênh `84 + 12 = 96` chu kỳ ADC = 4.27 µs; ba kênh = 12.8 µs; chu kỳ trigger 100 µs → tải 12.8%, dư nhiều. Buffer circular `buf[2][3*K]`: ví dụ `K = 64` → mỗi nửa chứa 64 vòng quét (192 mẫu); HT xảy ra mỗi `64 × 100 µs = 6.4 ms`. Thứ tự mẫu trong buffer: `ch0, ch1, ch4, ch0, ch1, ch4, ...` (interleaved); tách bằng `buf[i*3 + k]`. *DDS = 1* đảm bảo DMA tiếp tục yêu cầu sau mỗi chuyển đổi (không dừng sau chuyển đổi cuối của chuỗi).

**Lưu ý chân và xung đột.** PA4 là `ADC1_IN4` *và* `DAC1_OUT`: không dùng đồng thời (và nếu dùng PA4 làm analog thì đừng đặt chức năng khác). PA5 vừa là DAC2 vừa là LED LD2 trên Nucleo: LED sẽ tải đầu ra DAC. Mọi chân ADC phải ở chế độ *analog* (`MODER = 11`): đoạn mã Mục 6 chưa đặt, nhớ thêm (cho PA0/PA1/PA4) và bật clock GPIOA.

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

**Giải thích đoạn code ADC.** `ADC->CCR` (chung cho ADC1–3) đặt tiền chia clock `ADCPRE` (/4 → 22.5 MHz, thấp hơn giới hạn 36 MHz nên đủ chính xác); `SMPR2` chứa 3 bit sampling cho mỗi kênh 0–9 (`SMPR1` cho 10–18); `SQR1.L = 2` nghĩa là 3 chuyển đổi (giá trị `L + 1`); `SQR3` chứa thứ tự `SQ1…SQ6` (mỗi trường 5 bit); `CR1.SCAN` bật quét; `EXTEN = 01` (cạnh lên) và `EXTSEL = 6` chọn nguồn trigger ngoài là TIM2_TRGO (xác minh trong RM0390 vì giá trị khác nhau theo ADC/timer); `CR2.DMA` bật yêu cầu DMA, `DDS` cho DMA liên tục; cuối cùng `ADON`. Timer: `TIM2->CR2.MMS = 010` đặt TRGO = update (UEV), nên ADC được kích mỗi khi `CNT` tràn. Thứ tự khuyến nghị: cấu hình DMA → ADC → cuối cùng bật timer. Một cạm bẫy: nếu `ADC1->SR.OVR` (overrun) xảy ra, DMA có thể dừng; xóa cờ và khởi động lại.

**Chuyển đổi mã → đơn vị.** Luôn dùng số nguyên ở đường nóng (ISR/DMA callback) và chuyển sang đơn vị vật lý khi cần: ví dụ `mV = code·3300/4095` (nhớ dùng `uint32_t` để không tràn: `4095·3300 = 13 513 500`, vượt 16 bit nhưng vừa 32 bit). Dùng `float` chỉ ngoài vòng nóng (Module 06 về lazy stacking).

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

**Gợi ý thực hiện từng lab:**

- *12.1:* dùng nguồn biến trở (tối thiểu 3 điểm) và vạn năng; ghi bảng `code, V_tính, V_đo`; tính sai số tuyệt đối theo LSB.
- *12.2:* mô hình kiểm: kênh A nối 3.3 V, kênh B nối GND; đo σ và trung bình của B ở sampling 3 và 84; ghi chênh lệch.
- *12.3:* đo jitter bằng cách đảo chân GPIO tại EOC/DMA callback và đo bằng logic analyzer so với tín hiệu timer (hoặc dùng tín hiệu sin biên độ lớn và đo sai số).
- *12.4:* sinh tín hiệu thử là đếm từ DAC/PWM hoặc dùng cảm biến; kiểm tra số mẫu mỗi giây = tần số trigger × số kênh; dùng biến đếm `pending` (Module 11A).
- *12.5:* dùng hiệu chỉnh hai điểm (Module 04, Lab 04.3) và đối chiếu bằng ampe kế chuẩn.
- *12.6:* đo σ trước và sau oversampling 16×; kỳ vọng giảm khoảng 4 lần nếu nhiễu độc lập; nếu không giảm, nhiễu tương quan hoặc quá nhỏ (không đủ dither).
- *12.7:* in CSV `t, raw, filtered` qua UART (tốc độ baud đủ cho tần số mẫu); vẽ bằng Python.
- *12.8:* đo tần số và méo bằng oscilloscope FFT; kiểm tra lớp bảng sin `N` mẫu/chu kỳ và bộ lọc RC.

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

### Câu hỏi tự kiểm tra

1. *ADC clock 22.5 MHz, sampling 56 chu kỳ, 12 bit. Thời gian một chuyển đổi?* `(56 + 12)/22.5 MHz = 3.02 µs`.
2. *Quét 4 kênh, mỗi kênh 84 chu kỳ: tần số lấy mẫu tối đa mỗi kênh?* `1/(4·4.27 µs) ≈ 58.6 kHz`.
3. *Mã ADC = 2048 khi VDDA = 3.3 V; điện áp?* `2048/4095·3.3 ≈ 1.650 V`.
4. *Nguồn trở kháng cao đọc thấp hơn giá trị thật và phụ thuộc kênh trước: nguyên nhân?* Sampling quá ngắn: `C_S` chưa nạp đầy.
5. *Vì sao dùng trigger timer thay vì `continuous` cho lọc số?* Chu kỳ lấy mẫu chính xác, jitter nhỏ.
6. *VDDA thực = 3.0 V mà bạn tính điện áp bằng 3.3: sai bao nhiêu %?* Đọc cao hơn 10%.

