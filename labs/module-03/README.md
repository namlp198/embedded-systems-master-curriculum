# Labs Module 03 – Digital Electronics

Module này chủ yếu là phần cứng. Bộ lab này cho phần **tính toán, phân tích và phần mềm** chạy được trên PC; phần dựng mạch/đo
trên breadboard vẫn do bạn làm, với bảng việc bên dưới. Test cố định ở `spec/`, lời giải ở `reference/`.

```powershell
$env:M03_TOOLS_DIR = "labs/module-03/reference/tools"     # đổi thành thư mục chứa code của bạn
python labs/module-03/spec/python/test_calc.py -v
python labs/module-03/spec/python/test_logic_decode.py -v
python labs/module-03/spec/python/test_bounce.py -v
cmake -S labs -B build/labs -G Ninja -DCMAKE_C_COMPILER=gcc; cmake --build build/labs; ctest --test-dir build/labs -R m03 --output-on-failure
```
(`-DM03_IMPL_DIR=<thư mục chứa debounce.c của bạn>` để chấm bài C.)

| Lab | Phần chạy trên PC (có test) | Phần cần phần cứng (tự làm, không test tự động) |
|-----|------------------------------|--------------------------------------------------|
| 03.1 Chống dội | `bounce.py` (đo thời gian dội, histogram, RC + Schmitt), `calc.py` (`rc_voltage`, `rc_time_to`), `debounce.c` | Dựng R = 10 kΩ, C = 100 nF; đo bằng oscilloscope trước/sau; điền bảng dội |
| 03.2 LED/transistor | `calc.py`: `led_design`, `base_resistor`, `gate_resistor_min`, `gate_tau` | Dựng mạch, đo dòng LED, so với tính toán (sai số ≤ 10%) |
| 03.3 Cổng logic | — | 74HC00/08: bảng chân lý, đo propagation delay |
| 03.4 UART | `logic_decode.py`: `estimate_baud`, `uart_decode` (kèm cờ lỗi khung) | Bắt tín hiệu thật bằng logic analyzer, dán mẫu vào các hàm trên |
| 03.5 SPI | `logic_decode.py`: `spi_decode`, `spi_detect` (CPOL, CPHA, tần số) | Bắt SPI từ firmware mẫu |

Bộ phát sóng `spec/python/signals.py` thay cho thiết bị khi chưa có (UART, SPI, nút dội, mạch RC); không sửa file này.

**Challenge 1 (đồng bộ 2 FF, MTBF):** `calc.mtbf`, `calc.sync_resolution_time`. **Challenge 2 (5 V → 3.3 V):** `calc.divider_for`, `calc.divider`.
**Challenge 3 (histogram dội):** `bounce.histogram`, `bounce.ascii_histogram` trên số đo thật của 3 loại nút.

## Điều cần nhớ
- **Sửa lỗi trong mục 6 của tài liệu.** Hàm `debounce_update` gốc: (1) khởi tạo bằng 0 khiến nút đang ở mức idle = 1 báo một "cạnh" giả ngay sau khởi động; (2) khi đổi mức nó đặt `count = 0` nên cần `n + 1` mẫu thay vì `n`. Bản mới thêm `debounce_init(d, initial)` và đếm mẫu đầu là 1. Test C bắt cả hai lỗi: chạy test với đúng đoạn mã cũ thì fail.
- **RC 10 kΩ + 100 nF không chắc đủ cho dội 5 ms.** Mô hình (dội ngẫu nhiên với bước 0.2–0.8 ms, ngưỡng 0.3/0.7·VDD) cho đúng 1 cạnh ở mọi lần thử với dội 2 ms, nhưng với dội 5 ms vẫn còn khoảng 1% lần thừa cạnh (2/200 seed); τ = 4.7 ms thì sạch hoàn toàn. Cái giá là trễ: nhả nút thì tụ mất ~1.2·τ để xuống tới VIL. Đo thật trên nút của bạn rồi chọn.
- UART: sai số đồng hồ hai bên cộng lại; test cho thấy ±3% còn giải mã được, 10% thì phải báo lỗi khung hoặc sai byte.
- SPI mode 0 và mode 3 cùng lấy mẫu ở cạnh lên, nên không phân biệt được chỉ từ dữ liệu giải mã; phải nhìn mức idle của SCK (CPOL).

## Đã kiểm chứng gì (máy này)
37 test Python + test C qua (C với `-Werror -Wconversion`, kể cả `-fanalyzer`). Chưa có gì được thử với mạch thật, oscilloscope hay logic analyzer:
số liệu về dội và RC ở trên là từ mô hình, không phải đo thật.
