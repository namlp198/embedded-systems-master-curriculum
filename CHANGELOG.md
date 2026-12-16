# Nhật ký thay đổi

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
