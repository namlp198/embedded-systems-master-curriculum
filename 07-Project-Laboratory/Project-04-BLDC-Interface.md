# Project 04 – BLDC Motor Control Interface

> **Mức độ:** Intermediate – Advanced · **Giai đoạn:** B · **Track:** Core
> **Module tiên quyết:** Module 11, 12A, 13.E, 14

## 1. Mục tiêu

Phát triển bộ điều khiển giao tiếp và giám sát động cơ: PWM, encoder, đo dòng, đo tốc độ, lệnh CAN, phát hiện lỗi, state machine, E-stop.

## 2. Phần cứng

B-G431B-ESC1 hoặc NUCLEO-G474RE + board công suất phù hợp; động cơ BLDC/DC nhỏ; nguồn có giới hạn dòng; nút E-stop cắt nguồn công suất.

## 3. Phạm vi

- PWM 3 pha (six-step) hoặc cầu H cho DC motor, dead-time đo bằng oscilloscope
- Encoder/Hall đọc vị trí-tốc độ
- Đo dòng (shunt + ADC injected đồng bộ PWM)
- Vòng tốc độ PID (Module 12A); vòng dòng nếu có
- Lệnh CAN (set speed, enable, estop) + trạng thái định kỳ
- State machine: IDLE/READY/RUN/FAULT/ESTOP
- Phát hiện lỗi: quá dòng, mất encoder, kẹt, mất CAN

## 4. Kiến trúc gợi ý

- ISR timer (vòng điều khiển, ưu tiên cao nhất) → state machine → CAN service (ưu tiên thấp)
- Break input timer cắt PWM bằng phần cứng khi quá dòng/E-stop

## 5. Cột mốc

1. M1: PWM + dead-time an toàn không tải
2. M2: encoder + tốc độ
3. M3: PID tốc độ
4. M4: lệnh CAN + trạng thái
5. M5: lỗi/E-stop + kiểm thử

## 6. Tiêu chí nghiệm thu

- [ ] Điều khiển tốc độ qua lệnh CAN; sai số xác lập trong ngưỡng ghi ở requirement
- [ ] Quá dòng → safe state trong thời gian xác định (đo được)
- [ ] E-stop luôn ưu tiên hơn mọi lệnh
- [ ] Không shoot-through (kiểm tra bằng oscilloscope)

## 7. Rủi ro và lỗi thường gặp

- ⚠ An toàn điện/cơ khí: nguồn giới hạn dòng, cố định động cơ, E-stop vật lý. Shoot-through làm cháy MOSFET; encoder nhiễu; windup khi kẹt

## 8. Sản phẩm bàn giao

- Requirement + kiến trúc + FSM (kèm test host)
- Dữ liệu đáp ứng bước và đo safe-state
- Hướng dẫn an toàn thử nghiệm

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
