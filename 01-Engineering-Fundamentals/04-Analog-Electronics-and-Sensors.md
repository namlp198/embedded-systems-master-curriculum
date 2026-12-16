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

**Tại sao ADC cần nguồn trở kháng thấp.** Khi lấy mẫu, ADC nối tụ lấy mẫu `C_ADC` (khoảng 4 pF trên F4) với chân vào qua một điện trở nội `R_ADC` (vài kΩ) trong *thời gian lấy mẫu* `T_s`. Tụ phải nạp gần đủ (sai số < ½ LSB) trước khi bị ngắt ra. Nguồn có điện trở `R_AIN` làm quá trình chậm hơn: `R_AIN + R_ADC ≤ T_s / (f_ADC · C_ADC · ln 2^(N+2))`. Với ADC 12 bit, `f_ADC = 22.5 MHz`, `C_ADC = 4 pF`, `R_ADC = 6 kΩ` (số ví dụ; đối chiếu datasheet F446 của bạn) và `T_s` tính theo số chu kỳ ADC:

| Sampling time (chu kỳ) | R nguồn tối đa |
|---|---|
| 3 | không đạt (âm; ngay cả nguồn lý tưởng cũng không nạp kịp) |
| 15 | ≈ 11 kΩ |
| 56 | ≈ 58 kΩ |
| 144 | ≈ 159 kΩ |
| 480 | ≈ 544 kΩ |

Bài học: chia áp 10 kΩ + 10 kΩ (nguồn tương đương 5 kΩ) cần ≥ 15 chu kỳ; nguồn cao trở như NTC 100 kΩ cần ≥ 144 chu kỳ hoặc một op-amp đệm. Kết quả sai không báo lỗi: mã ADC chỉ bị kéo về mẫu trước (nhiễu chéo kênh khi quét nhiều kênh).

**Mẹo đã dùng rộng rãi:** thêm tụ 10–100 nF từ chân ADC xuống GND (kết hợp điện trở nguồn tạo bộ lọc RC). Tụ lớn hơn `C_ADC` hàng nghìn lần nên đóng vai "bể điện tích": mỗi lần lấy mẫu chỉ lấy đi một phần rất nhỏ (`4 pF/10 nF = 0.04%`) và điện áp tụ hầu như không đổi.

**Tải của chia áp.** Chia áp `R1 = R2 = 10 kΩ` có nguồn tương đương 5 kΩ và dòng tĩnh 0.17 mA; muốn tiết kiệm pin phải tăng điện trở, nhưng điều đó lại làm nguồn cao trở. Đánh đổi này luôn xuất hiện: giải bằng đệm op-amp.

### 3.2. Bộ lọc RC

- Thông thấp: `f_c = 1 / (2π·R·C)`; suy hao −20 dB/decade.
- Thông cao: cùng công thức, hoán đổi R và C.
- Anti-aliasing: lọc trước ADC với `f_c ≤ f_s / 2` (thực tế thấp hơn nhiều vì bộ lọc bậc 1 dốc chậm).
- Bộ lọc **chủ động** (op-amp, Sallen-Key) dốc hơn (−40 dB/decade bậc 2), có khuếch đại; bộ lọc **thụ động** đơn giản, không khuếch đại.

**Từ mạch đến công thức.** Bộ lọc RC thông thấp là chia áp giữa `R` và trở kháng tụ `1/(jωC)`: `H(jω) = 1/(1 + jωRC)`. Biên độ `|H| = 1/√(1 + (f/f_c)²)`, pha `−arctan(f/f_c)`. Tại `f = f_c`: `|H| = 0.707` (−3 dB), pha −45°; tại `10·f_c`: −20 dB; tại `100·f_c`: −40 dB (suy hao 20 dB mỗi decade). Ví dụ `R = 10 kΩ, C = 100 nF`: `f_c = 159 Hz`. Trong miền thời gian đó là đáp ứng bước theo hằng số `τ = RC = 1 ms` (`f_c = 1/(2πτ)`).

**Lọc chống alias: con số thực tế.** Với `f_s = 10 kHz` và yêu cầu suy hao 40 dB ở `f_s/2 = 5 kHz` (để nhiễu ngoài băng bị nén xuống 1%), RC bậc 1 buộc `f_c ≈ 50 Hz`, tức chỉ giữ tín hiệu tới vài chục Hz. Nếu cần băng thông rộng hơn thì (1) lấy mẫu nhanh hơn rồi lọc/decimate bằng số, hoặc (2) dùng bộ lọc bậc cao hơn. Hai RC bậc 1 *đệm* nối tiếp cho suy hao gấp đôi theo dB; bậc 2 như vậy cho phép `f_c` lớn hơn hơn 10 lần ở cùng yêu cầu. RC thụ động nối tiếp không đệm sẽ "tải" lẫn nhau, hệ số không chính xác bằng tính tay.

**Lọc chủ động (Sallen-Key).** Một op-amp + 2R + 2C cho bộ lọc bậc 2 (−40 dB/decade) với độ lợi 1; chọn tỉ số tụ để có đáp ứng mong muốn. Butterworth (phẳng nhất trong băng thông): `Q = 1/√2`, thỏa `R1 = R2 = R`, `C1 = 2·C2` với `C1` là tụ hồi tiếp và `f_c = 1/(2πR√(C1C2))`. Với `f_c = 1 kHz` và `R = 10 kΩ`: `C2 ≈ 11.25 nF`, `C1 ≈ 22.5 nF`. Dùng giá trị chuẩn gần nhất (C1 = 22 nF, C2 = 10 nF → `f_c ≈ 1.07 kHz, Q ≈ 0.74`); dung sai tụ ±5–10% làm dịch f_c và Q, nên dùng C0G/NP0 hoặc X7R 5% cho lọc chính xác. `Q` quá cao gây quá xung (peaking) gần f_c.

**Lọc số tương đương.** Phép lọc `y[n] = y[n−1] + α(x[n] − y[n−1])` với `α = 1 − e^(−2π·f_c/f_s)` có đáp ứng bước 63% sau `τ` mẫu, giống hệt RC (xem `labs/module-04`). Dùng khi muốn lọc thêm sau ADC mà không thêm linh kiện.

### 3.3. Op-amp

Với phản hồi âm và op-amp lý tưởng, hai đầu vào cùng điện thế:
- Buffer (follower): gain = 1, trở kháng vào cao, ra thấp.
- Không đảo: `G = 1 + Rf/Rg`.
- Đảo: `G = -Rf/Rin`.
- Cộng/trừ, bộ chuyển dòng-áp.

Thực tế: nguồn đơn 3.3 V cần op-amp rail-to-rail; có offset, GBW (độ lợi–băng thông) giới hạn, ngõ ra không chạm sát rail.

**Suy ra độ lợi từ "hai đầu vào cùng điện thế".** Phản hồi âm làm op-amp tự điều chỉnh ngõ ra sao cho `V+ = V−` (ngắn mạch ảo); dòng vào op-amp lý tưởng bằng 0. *Không đảo:* `V− = Vout·Rg/(Rf + Rg) = Vin` → `G = 1 + Rf/Rg`. *Đảo:* dòng qua `Rin` bằng dòng qua `Rf` (vì nút `V− = 0`), nên `Vout = −Vin·Rf/Rin`.

**Ví dụ thiết kế:** cảm biến 0–100 mV cần ra 0–3 V. `G ≈ 30`: `Rf/Rg = 29`. Chọn E24 `Rg = 1 kΩ`, `Rf = 27 kΩ` → `G = 28` → đỉnh 2.8 V (có biên an toàn, không chạm rail 3.3 V). Điện trở 1% làm sai số độ lợi cỡ ±1%; muốn tốt hơn dùng 0.1% hoặc hiệu chuẩn bằng phần mềm (Lab 04.4, hai điểm).

**Giới hạn thật của op-amp:**

- **GBW** (tích độ lợi–băng thông): băng thông mạch ≈ `GBW / G`. Op-amp 1 MHz với `G = 28` chỉ còn 36 kHz. Chọn GBW ≥ 10×(G·f_signal).
- **Offset `V_os`** cũng bị khuếch đại: 1 mV × 28 = 28 mV ≈ 35 LSB của ADC 12 bit. Cảm biến tín hiệu nhỏ cần op-amp zero-drift hoặc hiệu chuẩn offset.
- **Rail-to-rail:** nguồn đơn 3.3 V nên chọn loại RRIO (cả vào và ra); ngõ ra "không chạm sát rail" nghĩa là chỉ tới ~20–50 mV từ rail; thiết kế để tín hiệu nằm trong 0.1–3.2 V.
- **Tải điện dung:** tải là dây dài/tụ lớn có thể làm op-amp dao động; thêm điện trở nối tiếp 20–100 Ω ở ngõ ra.
- **Dòng bias và trở kháng vào:** op-amp CMOS có dòng vào pA, phù hợp cảm biến cao trở; op-amp BJT có dòng bias lớn hơn.

**Nguồn đơn và mức offset.** Với tín hiệu hai cực (±) trên nguồn 3.3 V, đặt mức tham chiếu giữa dải bằng chia áp đệm (1.65 V) và cộng tín hiệu lên đó: `Vout = G·Vin + 1.65 V`. Đây là bài toán `linear_map` trong lab: tìm gain và offset để ánh xạ dải cảm biến vào 0.1–3.2 V.

### 3.4. Comparator và voltage reference

- Comparator so sánh hai áp, ra mức logic; thêm hysteresis (Schmitt) chống rung.
- ADC đo **tỉ lệ** với Vref: nhiễu và sai số Vref đi thẳng vào kết quả. Dùng `VREFINT` hoặc reference ngoài (LM4040, REF3025) khi cần độ chính xác tuyệt đối.

**Comparator và hysteresis.** Comparator so `V+` với `V−`, ngõ ra gần rail. Không có hysteresis, tín hiệu chậm có nhiễu quanh ngưỡng làm ngõ ra rung. Phản hồi dương qua `Rf` tạo hai ngưỡng. Với dạng không đảo (tham chiếu `Vr` ở ngõ vào đảo, tín hiệu qua `R1` vào chân +, `Rf` từ ngõ ra về chân +): `V_H = Vr·(R1 + Rf)/Rf − Vol·R1/Rf` và `V_L = Vr·(R1 + Rf)/Rf − Voh·R1/Rf`. Ví dụ `Vr = 1.65 V`, `R1 = 10 kΩ`, `Rf = 100 kΩ`, `Voh = 3.3 V`, `Vol = 0`: `V_H = 1.815 V`, `V_L = 1.485 V`, hysteresis 0.33 V. Ngõ vào Schmitt trên chân GPIO STM32 (có hysteresis nội) cũng vận hành tương tự nhưng cố định và nhỏ.

**ADC đo tỉ lệ.** Mã ADC `= Vin/Vref · 2^N`. Nếu `Vref = VDDA` (nguồn 3.3 V) dao động 1% thì mọi giá trị đo trôi 1% nếu cảm biến cấp nguồn từ nguồn khác; nhưng nếu cảm biến cấp từ *cùng nguồn* với Vref (mạch ratiometric như cầu điện trở, biến trở, ACS712 cấp từ nguồn chung) thì sai số triệt tiêu. Khi cần tuyệt đối: dùng tham chiếu ngoài (LM4040, REF3025), hoặc đo `VREFINT` (tham chiếu bandgap nội ~1.2 V, có giá trị hiệu chuẩn nhà máy trong vùng bộ nhớ hệ thống) để suy ra VDDA thực: `VDDA = 3.3 V · VREFINT_CAL / VREFINT_DATA` (xem RM0390 để biết địa chỉ chính xác). Tham chiếu ngoài chất lượng cao chủ yếu có giá trị khi ADC ≥ 12 bit và nhiễu nguồn lớn hơn vài LSB.

### 3.5. Đặc tính cảm biến

| Thuộc tính | Ý nghĩa |
|---|---|
| Độ nhạy (sensitivity) | Thay đổi ngõ ra / thay đổi đại lượng đo (mV/°C, mV/g) |
| Offset | Ngõ ra khi đại lượng đo = 0 |
| Độ phi tuyến | Lệch so với đường thẳng lý tưởng |
| Độ phân giải, độ chính xác | Khác nhau: phân giải là bước nhỏ nhất, chính xác là sai lệch so với giá trị thật |
| Băng thông, thời gian đáp ứng | Quyết định tần số lấy mẫu cần thiết |
| Trôi (drift) | Thay đổi theo nhiệt độ và thời gian |

**Phân biệt bốn thuật ngữ hay bị lẫn.**

- *Độ phân giải*: bước nhỏ nhất ADC hoặc cảm biến phân biệt được. *Độ chính xác*: sai lệch so với giá trị thật. Có thể có độ phân giải cao nhưng kém chính xác. Ví dụ LM35 (10 mV/°C) với ADC 12 bit/3.3 V: LSB = 0.806 mV = 0.08 °C, nhưng LM35 chỉ chính xác ±0.5 °C. Hiển thị "25.37 °C" là vô nghĩa nếu sai số ±0.5.
- *Độ lặp lại* (nhiễu ngắn hạn) khác *độ chính xác* (sai số hệ thống). Trung bình khắc phục độ lặp lại nhưng không sửa sai lệch cố định.
- *Offset và gain error* là hai tham số của đường thẳng `y = G·x + b`; sửa bằng hiệu chuẩn hai điểm: đo tại hai giá trị chuẩn rồi giải G và b. Kiểm tra bằng điểm thứ ba để thấy phi tuyến.
- *Drift:* thay đổi theo nhiệt độ và tuổi thọ; quyết định chu kỳ hiệu chuẩn lại.

**Ví dụ NTC 10 kΩ β = 3950 trong chia áp 10 kΩ + NTC (NTC nối GND), 3.3 V:** ở 25 °C `Vout = 1.65 V`; 0 °C ≈ 2.54 V (R = 33.6 kΩ); 100 °C ≈ 0.22 V (R = 698 Ω). Độ nhạy ở 25 °C ≈ −36.7 mV/°C, tức 1 LSB ≈ 0.022 °C; nhưng độ nhạy giảm mạnh ở hai đầu (đường cong phi tuyến), nên cần công thức β hoặc Steinhart–Hart (`labs/module-04`) thay vì nội suy tuyến tính. Chọn điện trở cố định bằng R của NTC ở giữa dải cần đo để độ nhạy tối đa.

### 3.6. Nhiễu

- Nhiễu nhiệt `v_n = sqrt(4·k·T·R·Δf)`.
- Nhiễu từ nguồn, ghép từ digital qua mass dùng chung, nhiễu 50/60 Hz.
- Giảm nhiễu: lọc, trung bình, layout (mass analog tách, đường tín hiệu ngắn), vi sai.

**Các nguồn nhiễu và độ lớn so sánh.**

| Nguồn | Đặc điểm | Biện pháp |
|---|---|---|
| Nhiệt (Johnson) | `√(4kTRΔf)`, phổ phẳng; 10 kΩ, 10 kHz, 300 K → 1.29 µV | giảm R, giảm băng thông |
| Lượng tử | ±½ LSB, ≈ 0.29 LSB rms | tăng số bit, oversample |
| Nguồn cấp / tham chiếu | gợn từ DC-DC, ADC đo tỉ lệ nên Vref nhiễu đi thẳng vào kết quả | LDO, lọc LC cho VDDA, tham chiếu riêng |
| Ghép từ mạch số | xung dòng cạnh nhanh qua đất chung | tách đất analog, layout, giảm tốc cạnh |
| 50/60 Hz | điện lưới ghép điện dung/cảm ứng | lọc, lấy mẫu đồng bộ 50 Hz, che chắn, vi sai |

Nhiễu nhiệt 1.29 µV so với LSB 806 µV là nhỏ hơn ba bậc; nên với mạch vài chục kΩ ở băng thông kHz, nhiễu nhiệt của điện trở **không** là vấn đề. Nhiễu thực của ADC sau lắp mạch thường vài LSB, đến từ nguồn và layout. Vì vậy: *đo trước khi tối ưu*.

**Nhiễu và ENOB.** Nhiễu lượng tử lý tưởng có `σ = 1/√12 ≈ 0.29 LSB`. Nếu đo được `σ` (LSB) tổng, `ENOB = N − log2(σ·√12)`: `σ = 1 LSB` ở ADC 12 bit → ENOB 10.2 bit; `σ = 4 LSB` → 8.2 bit. Trung bình `M` mẫu nhiễu trắng độc lập giảm `σ` đi `√M` lần, thêm `½·log2(M)` bit: 16 mẫu → +2 bit. Giới hạn: cần nhiễu ≳ 1 LSB để làm "dither" (nếu nhiễu nhỏ hơn thì mọi mẫu giống nhau, trung bình vô ích), và nhiễu phải độc lập; hum 50 Hz và trôi nhiệt thì không.

**Phép đo "nhiễu trước và sau lọc" đúng cách.** Thu ≥ 1000 mẫu đầu vào cố định (nối chân vào nguồn ổn định, không tín hiệu), tính `σ`, `pk-pk`, histogram, rồi lặp lại sau khi thêm lọc RC hoặc lọc số. Báo cáo cùng *điều kiện* (tốc độ lấy mẫu, sampling time, nguồn). `σ` giảm đúng bằng tỉ lệ băng thông nhiễu giảm; nếu không giảm thì nhiễu nằm trong băng thông của bộ lọc (hum, trôi).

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

**Đặc điểm từng loại và cách đọc.**

- **NTC:** rẻ, nhạy, phi tuyến mạnh, đọc bằng chia áp + ADC (Mục 3.5). Tự nóng nếu dòng lớn (giữ dòng < 100 µA).
- **LM35 / sensor analog tuyến tính:** 10 mV/°C, nối thẳng ADC (đệm nếu cần); cấp nguồn ≥ 4 V cho dải đầy đủ, nên kiểm tra khi dùng 3.3 V.
- **PT100/PT1000:** điện trở bạch kim, 100 Ω ở 0 °C, ≈ 0.385 Ω/°C; rất chính xác và ổn định nhưng tín hiệu nhỏ (ví dụ 1 mA chỉ cho 0.385 mV/°C) nên dùng nguồn dòng + khuếch đại hoặc IC chuyên dụng (MAX31865), đo 3–4 dây để loại điện trở dây.
- **Thermocouple:** tạo ~40 µV/°C (loại K), đo *chênh lệch* giữa đầu nóng và đầu lạnh nên cần bù nhiệt độ mối lạnh; dùng IC (MAX31855) đã tích hợp.
- **Cầu Wheatstone (áp suất, load cell):** ngõ ra vi sai cỡ mV/V; cần khuếch đại vi sai/instrumentation amp hoặc ADC 24 bit (HX711).
- **Hall (ACS712):** ngõ ra ratiometric quanh Vcc/2 (ở 5 V: 2.5 V ± độ nhạy × dòng); nếu cấp 5 V thì ngõ ra tới 5 V, phải chia áp trước chân 3.3 V (và độ nhạy giảm theo tỉ lệ chia).
- **Digital (I2C/SPI):** BMP280, IMU, INA219 đã chứa ADC và hiệu chuẩn; vấn đề chuyển sang giao thức và thời gian (Module 13).

**Chọn analog hay digital?** Analog: tức thời, đơn giản, nhưng nhạy nhiễu, tốn chân ADC, cần tự hiệu chuẩn. Digital: chống nhiễu tốt hơn, hiệu chuẩn sẵn, nhiều cảm biến cùng bus; đổi lại tốc độ lấy mẫu giới hạn bởi bus và cần driver.

### 4.2. Đo dòng bằng shunt

`V_shunt = I·R_shunt`. Chọn R sao cho V_shunt ở dòng tối đa ≈ vài chục mV (low-side, rồi khuếch đại) hoặc dùng current-sense amplifier (INA180/INA240) cho high-side. Công suất tỏa `P = I²R` phải thấp hơn định mức, kèm tính dải đo và độ phân giải: `I_LSB = LSB_ADC / (G·R_shunt)`.

**Ví dụ thiết kế đo 0–1 A.** Muốn `V_shunt ≈ 100 mV` ở 1 A → `R = 0.1 Ω`, công suất `P = I²R = 0.1 W` (chọn điện trở 0.25–0.5 W, dung sai 1%, hệ số nhiệt thấp, chân Kelvin nếu có). Khuếch đại `G = 20` đưa 100 mV thành 2 V trong dải ADC. Phân giải dòng `I_LSB = 0.806 mV/(20·0.1 Ω) = 0.4 mA`. Nhưng sai số offset op-amp `V_os = 1 mV` tương ứng `1 mV/0.1 Ω = 10 mA` sai số dòng đầu vào, chiếm 1% toàn thang; nên với dòng nhỏ cần shunt lớn hơn hoặc op-amp zero-drift/IC chuyên dụng (INA180/INA240). Đánh đổi chính: shunt lớn → tín hiệu lớn, ít nhiễu tương đối, nhưng sụt áp (tải mất điện áp) và nóng nhiều hơn.

**Low-side hay high-side.** *Low-side:* shunt giữa tải và GND, ngõ ra đo so với GND; đơn giản, nhưng đẩy mức GND của tải lên `I·R` (có thể phá tín hiệu chung với phần còn lại) và không phát hiện ngắn mạch tới GND. *High-side:* shunt giữa nguồn và tải, đo vi sai ở điện áp cao; cần current-sense amplifier chịu điện áp chung (common-mode) cao; không làm lệch GND tải.

**Hiệu chuẩn.** Đo hai dòng chuẩn bằng ampe kế (ví dụ 0.1 A và 1 A), tính gain và offset thực tế; sai số ≤ 5% so với ampe kế (tiêu chí Lab 04.3) đạt được chủ yếu nhờ hiệu chuẩn, vì điện trở shunt, độ lợi và offset đều sai lệch.

### 4.3. IMU

Gia tốc kế đo gia tốc + trọng lực; con quay đo vận tốc góc, tích phân sinh trôi góc (drift); từ kế sửa góc yaw. Cần calibration offset, scale, hiệu chỉnh nhiệt, và hợp nhất (complementary/Madgwick/Kalman, Module 12A).

**Ví dụ sai số của con quay.** Gyro có *bias* (offset khi đứng yên) 0.5 °/s (điển hình cho MEMS giá rẻ chưa hiệu chuẩn). Tích phân vận tốc góc thành góc: sau 60 s sai số 30°, và tiếp tục tăng tuyến tính (drift); hiệu chuẩn bias lúc khởi động (trung bình vài trăm mẫu khi đứng yên) giảm được nhưng không triệt tiêu vì bias đổi theo nhiệt độ.

**Gia tốc kế ngược lại:** góc nghiêng `roll = atan2(ay, az)` không trôi, nhưng chứa nhiễu và bị ảnh hưởng gia tốc chuyển động (rung, tăng tốc), nên chỉ đáng tin khi vật gần đứng yên. Vì thế **hợp nhất cảm biến**: lọc bù (complementary) `θ = α·(θ + ω·dt) + (1 − α)·θ_acc` với `α ≈ 0.98` dùng gyro cho động học nhanh và gia tốc kế cho giá trị trung bình dài hạn (Module 12A). Từ kế sửa yaw nhưng nhạy với sắt từ và dòng điện gần đó.

**Hiệu chuẩn tối thiểu:** offset gia tốc kế bằng sáu tư thế (mỗi trục hướng lên và xuống: đọc ≈ ±1 g, nửa hiệu là offset, nửa tổng là độ nhạy); bias gyro khi đứng yên. Chọn tốc độ dữ liệu (ODR), dải đo (±2/4/8 g, ±250–2000 °/s) và bộ lọc số trong IC theo băng thông cần; dải rộng hơn thì độ phân giải LSB lớn hơn.

### 4.4. Encoder

Quadrature A/B cho hướng và số xung; độ phân giải ×4 khi đếm cả hai kênh, cả hai cạnh. Index (Z) để tham chiếu.

**Tính độ phân giải và tốc độ tối đa.** Encoder 600 xung/vòng/kênh (PPR); đếm ×4 → 2400 đếm/vòng → 0.15°/đếm. Một động cơ 3000 vòng/phút = 50 vòng/s → 120 000 đếm/s, tức tần số đếm 120 kHz. Chế độ timer encoder của STM32 (Module 11) xử lý tới hàng MHz bằng phần cứng; đọc bằng ngắt GPIO từng cạnh thì CPU sẽ quá tải ở tốc độ này.

**Giải mã.** Hai kênh A, B lệch pha 90°. Chuỗi trạng thái `(A,B)` thuận: 00 → 10 → 11 → 01 → 00; ngược: 00 → 01 → 11 → 10. Bảng chuyển trạng thái cho +1, −1, 0 hoặc lỗi (cả hai bit đổi cùng lúc, tức bỏ mất một bước vì lấy mẫu chậm). `labs/module-04/reference/src/quad.c` thực hiện đúng bảng này (và đã có test cho cả 16 chuyển trạng thái, rung quanh một cạnh, và tràn số 32 bit).

**Giao tiếp với STM32.** Encoder có ngõ ra open-collector thường kéo lên 5 V qua điện trở. Chân STM32 3.3 V: kéo lên 3.3 V (không phải 5 V) cho cảm biến open-collector là đủ, vì nó chỉ kéo xuống; nếu push-pull 5 V thì chia áp hoặc dùng chân FT. Dây dài: thêm lọc RC nhỏ + Schmitt (hoặc bộ lọc số trong timer `ICxF`), và dùng ngõ ra vi sai (RS-422) khi cáp dài; xung chỉ mục Z để tham chiếu vị trí tuyệt đối mỗi vòng.

## 5. STM32 Implementation

Module này chủ yếu phần điện tử. Chuẩn bị cho Module 12:
- Chọn chân ADC (ví dụ PA0 = ADC1_IN0 trên F446), Vref+ = 3.3 V (VDDA).
- Ước tính tần số lấy mẫu `f_s ≥ 2·f_max` và R_AIN cho sampling time.

**Chọn tần số lấy mẫu và sampling time.** `f_s ≥ 2·f_max` là giới hạn lý thuyết; thực tế dùng 5–10 lần `f_max` để lọc anti-alias đơn giản đủ dùng. Ngoài ra thời gian một lần chuyển đổi = `(sampling cycles + 12 cycles) / f_ADC` (với 12 bit); `T_s` chọn theo bảng R nguồn ở 3.1. Ví dụ `f_ADC = 22.5 MHz`, 144 chu kỳ lấy mẫu: `(144 + 12)/22.5 MHz = 6.9 µs`, tối đa ~144 ksps, dư cho tín hiệu vài kHz. Nối VDDA qua lọc LC hoặc ferrite + tụ 1 µF/100 nF để cách ly nhiễu số.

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

Phiên bản dùng numpy trên chỉ chạy nếu cài numpy; bản chỉ cần thư viện chuẩn (`statistics`, `math`), có test, nằm ở `labs/module-04/reference/tools/adc_analysis.py` với `stats`, `enob`, `histogram_codes`, `block_average`, bộ lọc số.

Vài lưu ý khi đọc kết quả: dùng `ddof=1` (độ lệch chuẩn mẫu); `ENOB` tính từ σ chỉ đúng khi nhiễu gần Gauss và trung bình đúng; histogram nhiều đỉnh hoặc lệch cho thấy nhiễu có hài tuần hoàn (ví dụ 50 Hz) hay mã bị mất (DNL).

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

Lab 04.5 bản đầy đủ (driver ADC tự viết) làm sau Module 12. Muốn làm sớm, có hai cách lấy dữ liệu:

- Firmware ADC + UART sinh bằng CubeMX (chỉ để thu mẫu, chưa cần hiểu driver) in CSV ra cổng COM ảo: phân tích được ADC thật của MCU.
- Xuất CSV từ oscilloscope: dùng để tập phân tích nhiễu của tín hiệu analog. Oscilloscope thường chỉ 8–12 bit và có nhiễu riêng nên kết quả **không** phải ENOB của ADC MCU.

**Gợi ý thực hiện từng lab** (phần tính toán và phân tích có test trong `labs/module-04`):

- *04.1 NTC:* đo `R_NTC` bằng đồng hồ ở 3–5 nhiệt độ (nước đá ≈ 0 °C, phòng, nước ấm) cùng nhiệt kế chuẩn; ghi bảng `T`, `R`, `Vout`; dùng `ntc_temperature` (β) và `steinhart_hart_fit` (3 điểm) rồi so sai số giữa hai công thức.
- *04.2 Lọc RC:* tạo sóng sin biên độ không đổi, quét 10 Hz–100 kHz (≥ 8 điểm/decade), đo biên độ ra bằng oscilloscope; `bode_fc` cho `f_c` từ số đo, sai số so với `1/(2πRC)` thường ≤ 15% nếu dùng linh kiện 5%; chú ý trở kháng của probe/nguồn sóng làm sai lệch.
- *04.3 Shunt:* đo `V_shunt` bằng đồng hồ trước khi khuếch đại; tải 10 Ω hoặc dòng đặt sẵn, ampe kế nối tiếp; vẽ dòng đo vs dòng chuẩn tại ≥ 5 điểm và tính sai số lớn nhất.
- *04.4 Dải 0–3.3 V:* dùng `linear_map` để tính G và offset, chọn R chuẩn, rồi đo ở 3 điểm (min, giữa, max) bằng đồng hồ; đảm bảo ngõ ra không chạm rail op-amp.
- *04.5 Nhiễu:* thu ≥ 1000 mẫu từ ADC với đầu vào cố định; tính `σ`, `pk-pk`, `ENOB`; lặp lại sau khi thêm RC hoặc trung bình 16 mẫu và so (σ giảm xấp xỉ 4 lần với nhiễu độc lập).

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

### Câu hỏi tự kiểm tra

1. *RC 10 kΩ và 100 nF có `f_c` bao nhiêu và suy hao bao nhiêu dB ở 1.59 kHz?* `f_c = 159 Hz`; 1.59 kHz = 10·f_c → −20 dB.
2. *Cảm biến 0–50 mV cần ra 0–3 V. Độ lợi?* 60; `Rf = 59·Rg` (ví dụ `Rg = 1 kΩ`, `Rf = 59 kΩ` ≈ 56 kΩ + 3 kΩ), cẩn thận offset 1 mV thành 60 mV.
3. *Vì sao ADC đo giá trị sai khi nguồn là NTC 100 kΩ mà sampling time ngắn?* Tụ lấy mẫu không nạp đủ qua `R_AIN`; tăng sampling time hoặc thêm đệm/tụ.
4. *Shunt 50 mΩ, dòng tối đa 4 A. Công suất và V_shunt?* `V = 0.2 V`, `P = 16·0.05 = 0.8 W`.
5. *Gyro bias 0.2 °/s. Sai số góc sau 5 phút?* `0.2 · 300 = 60°`.
6. *Encoder 1000 PPR, đếm ×4, quay 600 vòng/phút. Tần số đếm?* `10 vòng/s · 4000 = 40 kHz`.
7. *Vì sao trung bình 16 mẫu không giảm được nhiễu hum 50 Hz khi lấy mẫu 1 kHz trong 16 ms?* Hum là tương quan và chu kỳ 20 ms; 16 mẫu chỉ phủ phần của chu kỳ nên trung bình không về 0; cần cửa sổ gồm nguyên số chu kỳ hum.

