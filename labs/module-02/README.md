# Labs Module 02 – C cho nhúng

Cách chạy giống Module 01 (`-DM02_IMPL_DIR=...` để chấm bài của bạn). Test dùng Unity, một số dùng pthread.

| Lab | Bạn viết | Test | Điểm kiểm tra chính |
|-----|----------|------|---------------------|
| 02.1 Bit | `bits_ext.c` | `m02_bits` | Xoay với n = 0 và n ≥ 32 không được gây UB |
| 02.2 Ring buffer | `rb.c` | `m02_rb` | Đầy/rỗng/quay vòng; 10^7 byte giữa 2 luồng thật |
| 02.3 Driver + mock | `line_sender.c` | `m02_driver` | Ghi dở (short write), lỗi giữa chừng, không lặp vô hạn |
| 02.4 Pool | `pool.c` | `m02_pool` | O(1), phát hiện double-free, con trỏ ngoài/lệch khối |
| 02.5 GPIO | `gpio_drv.c` | `m02_gpio` | Chỉ sửa bit của chân đó, set/clear qua BSRR, từ chối tham số sai mà không ghi gì |
| 02.6 Parser gói | `pkt_parser.c` | `m02_parser` | Đồng bộ lại sau rác, CRC lỗi, gói bị cắt; luồng ngẫu nhiên 200 gói |
| 02.7 DMA | `consumer.c` | `m02_dma` | Không mất mẫu **âm thầm**: hoặc đủ, hoặc có `overruns` |
| 02.8 mini printf + header | `mini_printf.c`, `pkt_hdr.c` | `m02_printf`, `m02_hdr` | So khớp `snprintf`; packed header 6 byte, little-endian |

**Challenge 1 (UB):** 10 ví dụ ở `spec/ub`. Chạy `sh tools/sanitize.sh` trong WSL/Linux, giải thích từng lỗi rồi đối chiếu `reference/ub/ANSWERS.md`.
Hai ví dụ (strict aliasing, biến chưa khởi tạo) sanitizer **không** bắt được; đó là điểm cần rút ra.

## Điều cần nhớ
- Ring buffer trong tài liệu dùng `volatile`; theo C11 đó là data race giữa hai luồng. Bản reference dùng `_Atomic` với acquire/release.
  Trên MCU một lõi, `volatile` + thứ tự đúng thường đủ, nhưng test host thì không chứng minh được điều đó.
- Lab 02.8 gốc nhắc cppcheck/clang-tidy: **chưa cài trên máy kiểm chứng**. Thay bằng `-DLABS_STRICT=ON` (`-fanalyzer`) và sanitizer.

## Đã kiểm chứng gì
13/13 test host qua (strict + analyzer). Đột biến thử: bỏ `drop_first` trong parser làm `m02_parser` fail.
**Giới hạn thật:** đổi `memory_order_release` thành `relaxed` trong `rb.c` vẫn qua test trên x86 (bộ nhớ mạnh), nên test này
không phát hiện sai thứ tự bộ nhớ; cần ARM hoặc ThreadSanitizer để thấy. Sanitizer chỉ chạy qua WSL. Không có phần nào thử trên board.
