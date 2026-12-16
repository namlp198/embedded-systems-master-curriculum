# Đáp án Challenge 1 – 10 ví dụ UB

Kết quả đo thật bằng `gcc -O1 -fsanitize=address,undefined` trên WSL Ubuntu (xem `tools/sanitize.sh`).

| # | Lỗi | Sanitizer báo | Cách sửa |
|---|-----|---------------|----------|
| 01 | Tràn số có dấu | `signed integer overflow: 1 + 2147483647` | Dùng `unsigned`, hoặc kiểm tra `x > INT_MAX - n` trước khi cộng |
| 02 | Dịch ≥ độ rộng kiểu | `shift exponent 32 is too large` | Mặt nạ `n & 31`, xem `bits_rotl` |
| 03 | Truy cập ngoài mảng | `index 4 out of bounds for type 'int [4]'` | Kiểm tra chỉ số trước khi dùng |
| 04 | Dereference NULL | `load of null pointer` | Kiểm tra NULL; ở MCU địa chỉ 0 là vector table, nên KHÔNG có fault, lỗi âm thầm hơn |
| 05 | Trả địa chỉ biến cục bộ | GCC cảnh báo lúc biên dịch (`-Wreturn-local-addr`); ở `-O1` nó biến thành NULL | Truyền buffer từ ngoài vào, hoặc dùng `static`/pool |
| 06 | Vi phạm strict aliasing | **Không báo** (UBSan không bắt) | `memcpy` hoặc `union`; dò bằng `-Wstrict-aliasing` + `-O2` |
| 07 | Đọc biến chưa khởi tạo | **Không báo** (cần MSan/clang, hoặc `-fanalyzer`/`-Wmaybe-uninitialized`) | Khởi tạo khi khai báo |
| 08 | Chia cho 0 | `division by zero` | Kiểm tra mẫu số |
| 09 | Truy cập lệch căn hàng | `load of misaligned address ... requires 4 byte alignment` | `memcpy` vào biến cục bộ; trên Cortex-M0 là HardFault, trên M4 chạy được nhưng chậm |
| 10 | `uint16_t * uint16_t` | `signed integer overflow: 65535 * 65535` | Ép sang `uint32_t` trước khi nhân |

Bài học: sanitizer chỉ thấy lỗi **đã xảy ra khi chạy**; 06 và 07 là ví dụ nó im lặng. Cần kết hợp cảnh báo của trình biên dịch,
phân tích tĩnh và code review.
