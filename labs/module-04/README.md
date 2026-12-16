# Labs Module 04 – Analog Electronics & Sensors

Phần cứng (mạch, đo) vẫn do bạn dựng; bộ lab này cho **tính toán, phân tích dữ liệu và một bộ giải mã encoder** chạy trên PC.
Test cố định ở `spec/`, lời giải ở `reference/`. `spec/python/analog_signals.py` sinh dữ liệu giả thay cho phép đo thật (không sửa).

```powershell
$env:M04_TOOLS_DIR = "labs/module-04/reference/tools"     # đổi thành thư mục chứa code của bạn
python labs/module-04/spec/python/test_sensors.py -v
python labs/module-04/spec/python/test_adc_analysis.py -v
cmake -S labs -B build/labs -G Ninja -DCMAKE_C_COMPILER=gcc; cmake --build build/labs; ctest --test-dir build/labs -R m04 --output-on-failure
```
(`-DM04_IMPL_DIR=<thư mục chứa quad.c của bạn>` để chấm bài C.)

| Lab | Phần chạy trên PC (có test) | Phần cần phần cứng (tự làm) |
|-----|------------------------------|------------------------------|
| 04.1 NTC | `sensors.py`: mô hình β, Steinhart–Hart (fit 3 điểm), chia áp, mã ADC | Đo bảng điện áp theo nhiệt độ |
| 04.2 Lọc RC | `rc_cutoff`, `lowpass_gain_db`, `antialias_fc_max`, `adc_analysis.bode_fc` (tìm f_c từ số đo, sai số ≤ 15%) | Đo biên độ theo tần số, vẽ Bode |
| 04.3 Shunt | `shunt_design`, `shunt_current_lsb`, `shunt_current` | Đo 0–1 A, so với ampe kế (≤ 5%) |
| 04.4 Dải 0–3.3 V | `linear_map`, `opamp_*_gain`, `fits_adc` | Dựng mạch, kiểm 3 điểm |
| 04.5 Nhiễu ADC | `adc_analysis.py`: `stats`, `enob`, `histogram_codes`, `block_average`, bộ lọc số `iir_*` | Thu dữ liệu thật (sau Module 12) |

**Challenge 1:** `sallen_key_unity_butterworth`, `sallen_key_fc_q`. **Challenge 2:** `error_budget` (RSS và worst-case, chỉ ra nguồn lớn nhất), `thermal_noise_v`.
**Challenge 3 / mục 4.4:** `quad.c`, bộ giải mã encoder ×4 (bảng chuyển trạng thái, đếm lỗi nhảy đôi, tốc độ vòng/s). Nút open-collector 5 V → 3.3 V dùng lại `labs/module-03` (`pullup_i2c`, `divider_for`).

## Điều cần nhớ
- Thời gian lấy mẫu trong công thức R_AIN của datasheet là **số chu kỳ ADC**, không phải giây. Điền C_ADC và R_ADC từ datasheet F446 của bạn; số trong test chỉ là ví dụ.
- Bộ lọc RC bậc 1 chống alias kém: để suy hao 40 dB tại f_s/2 thì f_c chỉ được bằng ~1% của f_s/2 (test `test_antialias`). Bậc 2 cho f_c cao hơn hơn 10 lần. Đó là lý do tài liệu nhắc "thực tế thấp hơn nhiều".
- Mô hình β chính là Steinhart–Hart với C = 0 (test xác nhận: fit từ dữ liệu β cho C ≈ 0 và B = 1/β).
- `enob` không bao giờ vượt số bit danh định; trung bình 16 mẫu của nhiễu trắng giảm σ 4 lần (thêm 2 bit), nhưng chỉ khi nhiễu thật sự độc lập và đủ lớn so với 1 LSB. Nhiễu hum 50 Hz hay trôi thì trung bình không giúp.
- Bộ lọc số `y += α(x - y)` với α = 1 − exp(−2π·f_c/f_s) có đáp ứng bước 63% sau τ mẫu, đúng như RC tương tự.
- Mã hóa encoder: nhảy đôi (cả A và B cùng đổi giữa hai lần lấy mẫu) được coi là lỗi, không đoán chiều; tăng tần số lấy mẫu hoặc dùng ngắt/timer encoder (Module 11).

## Đã kiểm chứng gì (máy này)
37 test Python và test C qua (`-Werror -Wconversion`, kể cả `-fanalyzer`). Thử đột biến: bỏ đếm lỗi hoặc đổi dấu một ô bảng của `quad.c` làm test fail; bỏ √12 trong `enob` làm test fail.
Chưa đo gì với mạch, cảm biến hay ADC thật; dữ liệu nhiễu và Bode đều là mô phỏng.
