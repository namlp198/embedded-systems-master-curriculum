# Labs Module 01 – Số học, biểu diễn dữ liệu, thời gian

Học viên viết phần triển khai; **spec** (header + test) là cố định, **reference** là lời giải tham khảo đã kiểm chứng.

```powershell
cmake -S labs -B build/labs -G Ninja -DCMAKE_C_COMPILER=gcc
cmake --build build/labs
ctest --test-dir build/labs --output-on-failure
```
Mặc định test chạy với `reference/src`. Để chấm bài của bạn: `-DM01_IMPL_DIR=<thư-mục-chứa-.c-của-bạn>` (test nào thiếu file sẽ bị bỏ qua).

| Lab | Nội dung | Bạn viết | Test |
|-----|----------|----------|------|
| 01.1 | Chuyển đổi số | `numconv.c` (`nc_parse`, `nc_format`; 42 vector, kể cả biên và lỗi cú pháp) và CLI `numconv_main.c` | `m01_numconv`, `m01_numconv_cli` |
| 01.2 | Số cố định Q15/Q16 | `fixed.c` (cộng/trừ/nhân/chia bão hòa, làm tròn) | `m01_fixed` |
| 01.3 | Cấu hình timer | `timer_cfg.py` (PSC/ARR chính xác cho 3 tần số × 3 chu kỳ) | `spec/python/test_timer_cfg.py` |
| 01.4 | Aliasing và ENOB | `alias_demo.py`, `enob_demo.py` | `spec/python/test_alias_enob.py` |
| 01.5 | Đếm tick tràn | `ticks.c` (`tick_elapsed`, `tick_reached` an toàn khi tràn 2^32) | `m01_ticks` |

Challenge 3: CRC-8 (poly 0x07): bản bit-wise và bản bảng 256 phần tử, test `m01_crc8` (check value `0xF4` cho `"123456789"`).

Python spec cần `M01_TOOLS_DIR` trỏ tới thư mục chứa code của bạn (`python labs/module-01/spec/python/test_timer_cfg.py`).

## Điều cần nhớ
- `f_timer` là **xung nhịp kernel của timer**, không phải SYSCLK: với SYSCLK 180 MHz, timer APB1 chạy 90 MHz và APB2 chạy 180 MHz.
- `q15_from_double` trong tài liệu cắt bớt; bản reference làm tròn về giá trị gần nhất (sai số ≤ 0.5 LSB).
- Lab 01.1 dùng lại thư viện bit của `starter` và lab 00.4.

## Đã kiểm chứng gì (máy này)
Toàn bộ test host qua với `-Wall -Wextra -Wconversion -Wshadow -Wpedantic -Werror`, kể cả `-fanalyzer`. ENOB: lấy trung bình 4 mẫu
tăng 2.03 bit (9.19 → 11.22), khớp lý thuyết 1 bit mỗi 4× oversampling. Không có phần nào cần board.
