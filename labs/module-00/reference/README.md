# Lời giải tham khảo – Module 00

Chỉ đọc sau khi đã tự làm. Số đo dưới đây lấy từ GCC ARM 13.3.1 (STM32CubeIDE 1.19) và GCC 15.1 (MSYS2); phiên bản khác sẽ cho số khác. Phần cần board (nạp, GDB) **chưa được kiểm chứng trên phần cứng**.

## Lab 00.1

| | `sum.c` | `sum.i` |
|---|---|---|
| Số dòng | 20 | 1538 (nội dung `stdio.h` được chèn vào) |
| `SQUARE(i)`, `N` | macro | `((i) * (i))`, `10` |
| Chú thích | có | bị xóa |

- `nm sum.o`: `U printf` = chưa xác định, linker sẽ tìm trong thư viện C. `t sum_squares` chữ thường = symbol cục bộ vì khai báo `static`; `T main` = symbol toàn cục.
- Với `-O2`, compiler thường inline `sum_squares`, thậm chí tính sẵn kết quả 385.

## Lab 00.2

```
8000000: 00000220 91020008   →  0x20020000, 0x08000291
```

- Từ 0 = `_estack` = 0x20020000 (đỉnh 128 KB SRAM).
- Từ 1 = `Reset_Handler` (0x08000290) với bit 0 = 1, tức **bit Thumb**: Cortex-M chỉ chạy Thumb, bit này bằng 0 sẽ gây fault.
- `text=812 data=8 bss=8` → Flash = 812 + 8 = 820 byte; RAM tĩnh = 8 + 8 = 16 byte. Riêng vector table chiếm 452 byte (16 + 97 mục × 4).

## Lab 00.3

- Sau khi ghi `BS5`, bit 5 của ODR (0x20) bằng 1.
- Watchpoint dừng tại `g_blink_count++` trong `main`, mỗi chu kỳ nháy một lần.
- Đổi `g_half_period_ms` làm LED nháy nhanh gấp 5 vì biến là `volatile`, được đọc lại mỗi vòng.
- `lr` trỏ vào `Reset_Handler`, nơi gọi `main`.

## Lab 00.4

Xem [`lab-00-4/test_bits.c`](lab-00-4/test_bits.c) (7 test). Bỏ `& m` bị bắt bởi `test_set_field_masks_oversized_value`. Để chạy với `bits.c` của bạn, thêm `-DBITS_DIR=<thư mục>`.

## Challenge 1

`main`: 136 byte ở `-Og`, 160 byte ở `-O2`. `-O2` ưu tiên tốc độ nên có thể **lớn hơn**, ở đây do `delay_ms` được inline. Muốn nhỏ dùng `-Os`.

## Challenge 2

[`tools/size_report.py`](tools/size_report.py). Chạy đặc tả với bản này: đặt `SIZE_REPORT_DIR=../reference/tools`.

## Challenge 4

Assembly `-O2` khi thiếu `volatile`:

```asm
8000226:  ldr   r3, [r0, #0]      ; đọc g_half_period_ms
8000228:  cbz   r3, 800022c       ; bằng 0 thì bỏ qua
800022a:  b.n   800022a           ; nhảy tại chỗ mãi mãi
```

`g_ms` không còn được đọc. Trong `main` không có gì thay đổi `g_ms`, nên compiler được phép coi `g_ms - start` luôn bằng 0. Nó không biết `SysTick_Handler` sửa biến này; `volatile` chính là cách báo điều đó. Đây là lỗi của code, không phải của compiler.
