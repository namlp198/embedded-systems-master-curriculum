# Project 01 – Bare-metal STM32 Foundation

> **Mức độ:** Beginner · **Giai đoạn:** A · **Track:** Core
> **Module tiên quyết:** Module 00, 07, 09, 10, 11, 13.A

## 1. Mục tiêu

Hiểu MCU từ bên trong: dựng firmware từ con số 0 (startup, linker, clock, GPIO, ngắt, timer, PWM, UART) mà **không dùng HAL hoặc CubeMX để cấu hình peripheral**.

## 2. Phần cứng

NUCLEO-F446RE, LED ngoài + điện trở, nút nhấn, logic analyzer.

## 3. Phạm vi

- Startup code + linker script tự viết
- Clock 180 MHz (HSE→PLL), kiểm tra bằng MCO
- GPIO driver (LED, nút, EXTI) có chống dội
- Timer tick 1 kHz (SysTick/TIM6) và PWM 20 kHz điều chỉnh duty
- UART polling rồi UART ngắt + ring buffer, giao diện lệnh văn bản (`led on`, `pwm 25`, `status`)

## 4. Kiến trúc gợi ý

- Core/ (startup, ngắt) → BSP/ (clock, GPIO) → Drivers/ (uart, timer) → Application/ (CLI)
- Giao diện driver độc lập chip, có unit test host cho ring buffer và parser lệnh

## 5. Cột mốc

1. M1: LED nháy bằng startup/linker tự viết
2. M2: clock 180 MHz đo đúng
3. M3: nút + EXTI + chống dội
4. M4: PWM đổi duty bằng lệnh UART
5. M5: tài liệu + test + báo cáo

## 6. Tiêu chí nghiệm thu

- [ ] Build bằng CMake, không dùng HAL/CubeMX cho cấu hình peripheral
- [ ] Tần số MCO sai lệch ≤ 0.5%; PWM 20 kHz sai lệch ≤ 0.1%
- [ ] CLI nhận 10⁴ lệnh liên tục không mất ký tự ở 115200 baud
- [ ] `.data`/`.bss` đúng; không cảnh báo `-Wall -Wextra -Werror`

## 7. Rủi ro và lỗi thường gặp

- Quên bật clock ngoại vi, sai AF, quên xóa cờ ngắt, đọc-sửa-ghi ODR không atomic

## 8. Sản phẩm bàn giao

- Repo + README + sơ đồ kiến trúc
- Báo cáo đo (ảnh logic analyzer: MCO, PWM, UART)
- Bảng so sánh kích thước với bản HAL

## 9. Quy trình thực hiện (áp dụng cho mọi project)

1. Viết **requirement đo được** (mỗi yêu cầu có ID và cách kiểm chứng).
2. Vẽ kiến trúc và chốt interface trước khi viết code (Module 14).
3. Làm theo cột mốc; mỗi cột mốc kết thúc bằng một lần chạy test và một commit/tag.
4. Đo, không đoán: ghi số liệu vào `results/` (ảnh logic analyzer, bảng, log).
5. Viết README: cách build, nạp, chạy test, giới hạn đã biết.
6. Tự review bằng checklist (UB, ISR, tràn, stack, timeout, lỗi phần cứng).

## 10. Đánh giá

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích thiết kế và lý do chọn |
| L2 | Hệ thống chạy đúng chức năng |
| L3 | Có đo đạc, fault injection và phân tích nguyên nhân khi lỗi |
| L4 | Người khác build, test và mở rộng được chỉ từ tài liệu |

Yêu cầu qua project: L3 (L4 cho Project 10).
