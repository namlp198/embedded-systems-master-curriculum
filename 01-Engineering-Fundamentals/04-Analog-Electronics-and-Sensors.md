# Module 04. Analog Electronics & Sensors

> **Track:** Core · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 03

## 0. Module Info

**Deliverable:** mạch signal conditioning cho một cảm biến, có tính toán, mô phỏng (LTspice/ngspice, tùy chọn) và số đo nhiễu trước/sau lọc.

**Tiêu chí đạt:**
- Tính được tần số cắt RC và kiểm chứng bằng đo (sai số ≤ 15%).
- Mạch chia áp/khuếch đại đưa tín hiệu cảm biến vào đúng dải 0–3.3 V của ADC.
- Báo cáo nhiễu: σ (LSB) trước và sau lọc, trên ≥ 1000 mẫu.

## 1. Learning Objectives

1. Thiết kế chia áp, bộ lọc RC bậc 1 và bộ khuếch đại op-amp cơ bản.
2. Hiểu comparator, voltage reference.
3. Đọc datasheet cảm biến: độ chính xác, offset, độ nhạy, nhiễu, băng thông.
4. Chọn cách giao tiếp (analog, I2C, SPI) cho từng loại cảm biến.
5. Đo dòng bằng điện trở shunt.
6. Phân tích nhiễu và độ phân giải hiệu dụng.

## 2. Prerequisites

Module 03 (Ohm, RC, logic), Module 01 (thống kê cơ bản, lượng tử hóa).

## 3. Core Theory

### 3.1. Chia áp và trở kháng

Chia áp `Vout = Vin·R2/(R1+R2)` chỉ đúng khi tải có trở kháng ≫ R2. ADC của STM32 cần nguồn tín hiệu có trở kháng thấp (datasheet: R_AIN tối đa theo thời gian lấy mẫu); nếu cao phải tăng sampling time hoặc thêm buffer op-amp.

### 3.2. Bộ lọc RC

- Thông thấp: `f_c = 1 / (2π·R·C)`; suy hao −20 dB/decade.
- Thông cao: cùng công thức, hoán đổi R và C.
- Anti-aliasing: lọc trước ADC với `f_c ≤ f_s / 2` (thực tế thấp hơn nhiều vì bộ lọc bậc 1 dốc chậm).
- Bộ lọc **chủ động** (op-amp, Sallen-Key) dốc hơn (−40 dB/decade bậc 2), có khuếch đại; bộ lọc **thụ động** đơn giản, không khuếch đại.

### 3.3. Op-amp

Với phản hồi âm và op-amp lý tưởng, hai đầu vào cùng điện thế:
- Buffer (follower): gain = 1, trở kháng vào cao, ra thấp.
- Không đảo: `G = 1 + Rf/Rg`.
- Đảo: `G = -Rf/Rin`.
- Cộng/trừ, bộ chuyển dòng-áp.

Thực tế: nguồn đơn 3.3 V cần op-amp rail-to-rail; có offset, GBW (độ lợi–băng thông) giới hạn, ngõ ra không chạm sát rail.

### 3.4. Comparator và voltage reference

- Comparator so sánh hai áp, ra mức logic; thêm hysteresis (Schmitt) chống rung.
- ADC đo **tỉ lệ** với Vref: nhiễu và sai số Vref đi thẳng vào kết quả. Dùng `VREFINT` hoặc reference ngoài (LM4040, REF3025) khi cần độ chính xác tuyệt đối.

### 3.5. Đặc tính cảm biến

| Thuộc tính | Ý nghĩa |
|---|---|
| Độ nhạy (sensitivity) | Thay đổi ngõ ra / thay đổi đại lượng đo (mV/°C, mV/g) |
| Offset | Ngõ ra khi đại lượng đo = 0 |
| Độ phi tuyến | Lệch so với đường thẳng lý tưởng |
| Độ phân giải, độ chính xác | Khác nhau: phân giải là bước nhỏ nhất, chính xác là sai lệch so với giá trị thật |
| Băng thông, thời gian đáp ứng | Quyết định tần số lấy mẫu cần thiết |
| Trôi (drift) | Thay đổi theo nhiệt độ và thời gian |

### 3.6. Nhiễu

- Nhiễu nhiệt `v_n = sqrt(4·k·T·R·Δf)`.
- Nhiễu từ nguồn, ghép từ digital qua mass dùng chung, nhiễu 50/60 Hz.
- Giảm nhiễu: lọc, trung bình, layout (mass analog tách, đường tín hiệu ngắn), vi sai.

## 4. Deep Dive

### 4.1. Các loại cảm biến

| Loại | Ví dụ | Giao tiếp phổ biến |
|---|---|---|
| Nhiệt độ | NTC (chia áp), PT100 (cầu/ADC chuyên dụng), thermocouple (MAX31855), LM35 | Analog, SPI, I2C |
| Áp suất | Cầu Wheatstone + khuếch đại, BMP280 | Analog, I2C/SPI |
| Dòng | Shunt + khuếch đại, ACS712 (Hall) | Analog |
| Điện áp | Chia áp, INA219 | I2C |
| Vị trí / Encoder | Quadrature, AS5600 (từ) | Pulse, I2C |
| IMU | MPU-6050/6500, ICM-42688, BMI270 | I2C/SPI |
| Từ trường | Hall, magnetometer (QMC5883, LIS3MDL) | Analog, I2C |

### 4.2. Đo dòng bằng shunt

`V_shunt = I·R_shunt`. Chọn R sao cho V_shunt ở dòng tối đa ≈ vài chục mV (low-side, rồi khuếch đại) hoặc dùng current-sense amplifier (INA180/INA240) cho high-side. Công suất tỏa `P = I²R` phải thấp hơn định mức, kèm tính dải đo và độ phân giải: `I_LSB = LSB_ADC / (G·R_shunt)`.

### 4.3. IMU

Gia tốc kế đo gia tốc + trọng lực; con quay đo vận tốc góc, tích phân sinh trôi góc (drift); từ kế sửa góc yaw. Cần calibration offset, scale, hiệu chỉnh nhiệt, và hợp nhất (complementary/Madgwick/Kalman, Module 12A).

### 4.4. Encoder

Quadrature A/B cho hướng và số xung; độ phân giải ×4 khi đếm cả hai kênh, cả hai cạnh. Index (Z) để tham chiếu.

## 5. STM32 Implementation

Module này chủ yếu phần điện tử. Chuẩn bị cho Module 12:
- Chọn chân ADC (ví dụ PA0 = ADC1_IN0 trên F446), Vref+ = 3.3 V (VDDA).
- Ước tính tần số lấy mẫu `f_s ≥ 2·f_max` và R_AIN cho sampling time.

## 6. Register-level Implementation

Chưa viết driver ADC. Viết script Python phân tích dữ liệu ADC thu bằng UART/CSV:

> Đoạn dưới cần `numpy` (chưa chắc có sẵn); bản chỉ dùng thư viện chuẩn, có test, là `labs/module-04/reference/tools/adc_analysis.py`.

```python
import numpy as np
x = np.loadtxt("adc_raw.csv")              # mã ADC 12 bit
mu, sigma = x.mean(), x.std(ddof=1)
print(f"mean={mu:.2f} LSB  sigma={sigma:.2f} LSB  pk-pk={np.ptp(x)}")
print("ENOB ≈", 12 - np.log2(sigma * np.sqrt(12)))   # xấp xỉ khi nhiễu là Gauss
```

## 7. HAL/LL Comparison

Chưa áp dụng. Chuẩn bị: đọc phần "ADC characteristics" trong datasheet F446 và ghi lại R_AIN, C_ADC, thời gian lấy mẫu tối thiểu theo R nguồn.

## 8. Laboratory Exercises

> Bộ lab chạy được trên PC (tính toán, phân tích nhiễu, giải mã encoder, có test): [`labs/module-04`](../labs/module-04/README.md).

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 04.1 | Đọc cảm biến analog (NTC + chia áp) bằng đồng hồ vạn năng và oscilloscope | Bảng điện áp theo nhiệt độ; công thức tính nhiệt (Steinhart–Hart hoặc β) |
| 04.2 | Bộ lọc RC thông thấp, đo biên độ theo tần số | Đồ thị bode đo, f_c đo vs tính |
| 04.3 | Đo dòng bằng shunt 0.1 Ω + op-amp khuếch đại | Đo dòng 0–1 A, sai số ≤ 5% so với ampe kế |
| 04.4 | Mạch chuyển đổi tín hiệu cảm biến vào dải 0–3.3 V | Tính offset/gain, kiểm tra tại 3 điểm |
| 04.5 | Thu thập dữ liệu ADC (sau này bằng Module 12) và phân tích nhiễu | Báo cáo σ, histogram, ENOB |

Lab 04.5 chuyển sang bản có firmware sau Module 12.

## 9. Engineering Challenges

1. Thiết kế bộ lọc Sallen-Key bậc 2 f_c = 1 kHz, mô phỏng và đo.
2. Tính ngân sách sai số cho phép đo nhiệt độ (sai số cảm biến + Vref + ADC + điện trở).
3. Thiết kế mạch đọc encoder từ cảm biến 5 V open-collector vào STM32 3.3 V.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích chia áp, RC, op-amp, ngân sách nhiễu |
| L2 | Tự thiết kế mạch conditioning cho một cảm biến |
| L3 | Tìm nguyên nhân sai số/nhiễu trong mạch cho sẵn bằng đo đạc |
| L4 | Tài liệu mạch đủ để sản xuất lại, kèm ngân sách sai số |

Yêu cầu qua module: L3.
