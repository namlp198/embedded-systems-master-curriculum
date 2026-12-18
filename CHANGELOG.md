# Nhật ký thay đổi

## 1.10 — 2026-12-18
- Module 14 (~40 → ~43 giờ): thêm Mục 3.6 *Board Support Package*: BSP gồm gì và không gồm gì, giao diện `board.h`, bảng chân `const`, thứ tự `board_init()` và trạng thái an toàn, test host cho bảng chân (đã biên dịch và chạy), danh sách việc đưa board mới lên, so sánh BSP của STM32Cube, Zephyr và Linux nhúng. Lab 14.7, thử thách 4, câu hỏi tự kiểm 7–9.
- Module 09 và 24, Overview, README: liên kết và cập nhật theo.
- Lưu ý: chưa chạy `board_init()` thật trên board; ví dụ chỉ kiểm trên host.

## 1.9 — 2026-12-18
- Thêm Module 18A *CANopen cho hệ thống nhúng* (Advanced, ~40 giờ): OD/EDS, NMT, heartbeat, SDO (expedited/segmented/block), PDO và tải bus, SYNC/EMCY, LSS, tích hợp stack (CANopenNode), xử lý lỗi mạng; 8 lab. Đoạn SDO server C đã biên dịch `-Werror` và chạy `assert` trên PC; chưa chạy trên board.
- Module 19 (~45 → ~55 giờ): thêm nhánh bootloader qua CANopen (Mục 3.7: CiA 302-3 `0x1F50`–`0x1F57`, trình tự update, khung thực tế, thời gian, RAM, `blksize` so với mất đoạn, update nhiều node, bảo mật); lab 19.8 đổi thành SDO server host, thêm 19.9 và 19.10; tiêu chí đạt cho nhánh CANopen. Phần UART giữ nguyên.
- Thêm `tools/canopen_sdo_sim.py` (SDO expedited/segmented/block, CRC-16, mất đoạn; test và bảng thời gian): 64 KiB ở 500 kbit/s mất 4.16 s (segmented) và 2.10 s (block); block 127 đoạn mất 14.0 s ở 5% rơi đoạn, còn 3.3 s với `blksize` 16. Thêm vào `check_labs.py`.
- Project 06 và 09, Overview, Dependency Map, README, Standards, Tools: cập nhật theo.
- Lưu ý: các đối tượng `0x1F50`–`0x1F57` kiểm theo cài đặt tham khảo (Zephyr) và tài liệu hãng, chưa đối chiếu với văn bản CiA 302-3; cần kiểm lại giá trị bit của `0x1F57` khi có tài liệu.

## 1.8 — 2026-12-16
- Tách Module 13 (~140 giờ) thành Module 13 *Serial & Industrial Fieldbus* (~80 giờ, giai đoạn A) và Module 13B *Connectivity & Storage* (~60 giờ, đầu giai đoạn B). Lab 13.8–13.11 đổi thành 13B.1–13B.4; file Module 13 đổi tên.
- Thêm Module 20A *Connected Embedded & IIoT* (Elective, ~35 giờ): MQTT, TLS, BLE, store-and-forward; code ví dụ test trên PC, phần mạng chưa chạy trên board.

## 1.7 — 2026-12-16
Chọn lọc từ một bản đề cương v1.2 bên ngoài (viết từ v1.1; số phiên bản đó không liên quan mục 1.2 bên dưới).
- Module 02: mocking/faking và CI cơ bản (mục 4.7, lab 09).
- Module 22: crash dump post-mortem (mục 4.7, lab 22.9); code đã biên dịch cho Cortex-M4, chưa chạy trên board.
- Module 14, 17: khối Awareness về DeviceTree/Kconfig, C++ nhúng, hệ sinh thái RTOS. Module 24: checklist hồ sơ xuất xưởng.
- Lab 09.3 đổi thành `ODR` so với `BSRR` (EXTI chỉ còn ở lab 10.1); lab 04.5 có cách lấy dữ liệu sớm.
- Overview/README: phạm vi trọng tâm; giới hạn yêu cầu viết từ thanh ghi cho các stack phức tạp.
- Thêm `.github/workflows/ci.yml` và tùy chọn `check_labs.py --no-skip`.
- Sửa lỗi lộ ra khi chạy trên Linux: thiếu `#include <stddef.h>` (`numconv.c`, `rb.c`), test cần `libm`.
- Sửa `labs/module-02/CMakeLists.txt`: test `m02_hdr` trỏ sai tên file nên trước đó bị bỏ qua âm thầm.

## 1.6 — 2026-12-16
- Mở rộng phần giải thích cho 25 tài liệu module 00–24 (thư mục 01–06): ví dụ có số liệu, bảng so sánh, gợi ý từng lab, câu hỏi tự kiểm tra có đáp án. Số liệu được tính bằng Python hoặc kiểm bằng biên dịch; phần chưa chạy trên chip được ghi rõ trong tài liệu.
- Sửa lỗi kỹ thuật tìm thấy khi mở rộng: Module 13 (BRR USART sai 16 lần), 14 (FSM bị `-Wmisleading-indentation`), 16 (PendSV làm mất EXC_RETURN), 12A (biquad Q15 sai số lớn, Q29 tràn int64), 22 (4/5 hàm gây lỗi cố ý không tạo lỗi: `1/z` thành phép so sánh, đệ quy đuôi, buffer bị loại bỏ, `uint64_t` không căn hàng tùy mức tối ưu), 23 (thứ tự cờ `RCC->CSR`; dung sai LSI của IWDG).
- Module 19: sửa chú thích magic `"FMWW"`; thêm `tools/ab_update_sim.py` (mô phỏng mất điện tại mọi thao tác flash: A/B 41/41 điểm cắt còn ảnh hợp lệ; ghi đè slot đang chạy 38/40 điểm bị brick).
- Module 20: parser có quét lại (resync) nhận 1000/1000 khung thay vì 996/1000, và 500/500 thay vì 9/500 khi khung bị cắt.
- Thêm `tools/size_check.py` (được CI ở Module 22 tham chiếu).
- Module 21 cần board NUCLEO-H755ZI-Q và chưa được kiểm chứng trên chip.

## 1.5 — 2026-12-16
- Thêm `labs/module-04`: NTC/Steinhart–Hart, ADC, op-amp, shunt, bộ lọc RC và Sallen-Key, phân tích nhiễu và ENOB, ngân sách sai số, bộ giải mã encoder `quad.c`.
- Module 04: ghi chú đoạn mã mục 6 cần numpy; trỏ tới bản chỉ dùng thư viện chuẩn có test.

## 1.4 — 2026-12-16
- Thêm `labs/module-03`: công thức thiết kế (LED, transistor, pull-up I2C, RC, chia áp, MTBF), giải mã UART/SPI từ mẫu logic analyzer, phân tích dội phím, `debounce.c` có test.
- Module 03 mục 6: sửa `debounce_update` (cạnh giả lúc khởi động, cần n+1 mẫu thay vì n); thêm `debounce_init`.
- Ghi nhận: RC 10 kΩ + 100 nF không đủ chắc chắn với dội 5 ms trong mô hình (xem README module 03).

## 1.3 — 2026-12-16
- Thêm `labs/module-01` (số học, Q15/Q16, tick tràn, CRC-8, timer PSC/ARR, aliasing/ENOB) và `labs/module-02` (bit, ring buffer C11 atomic, driver + mock, pool, GPIO, parser gói, DMA mô phỏng, mini printf, 10 ví dụ UB).
- `labs/CMakeLists.txt` chung: Unity, `-Werror` đầy đủ, tùy chọn `LABS_STRICT` (`-fanalyzer`); `tools/check_labs.py` chạy thêm các bước này.
- Ghi chú: test không bắt được sai thứ tự bộ nhớ của ring buffer trên x86; cppcheck/clang-tidy chưa chạy được trên máy kiểm chứng.

## 1.2 — 2026-12-16
- Thêm `labs/module-00`: hướng dẫn 5 lab, project blink F446, test đặc tả và lời giải tham khảo.
- Thêm `tools/env.ps1` (nạp toolchain vào PATH) và `tools/check_labs.py` (build và test toàn bộ code trên PC).
- Module 19: đệm header firmware lên 512 byte để vector table căn đúng 0x200; `boot_jump()` bật lại ngắt và đổi MSP + nhảy trong một khối asm.
- Module 10 (lab 10.5), Module 22: sửa cách gây fault (địa chỉ chẵn mất bit Thumb, địa chỉ không ánh xạ thay cho NULL).
- Project 01: thống nhất tiên quyết gồm Module 00 và 07 ở mọi tài liệu.

## 1.1
- Bản đầu tiên trong repo này; thay đổi so với v1.0 xem [00-Curriculum-Overview.md](00-Curriculum-Overview.md).
