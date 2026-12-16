# Project 05 – FreeRTOS Industrial Controller

> **Mức độ:** Advanced · **Giai đoạn:** B · **Track:** Core
> **Module tiên quyết:** Module 17

## 1. Mục tiêu

Firmware đa nhiệm có kiến trúc rõ ràng: Sensor, Communication, Control, Monitoring, Logger, Watchdog Supervisor — có phân tích priority, stack, deadline, phục hồi lỗi.

## 2. Phần cứng

NUCLEO-F446RE hoặc H755 (core M7), cảm biến + giao tiếp từ các project trước.

## 3. Phạm vi

- Sensor Task (chu kỳ cố định, DMA)
- Communication Task (UART/CAN, stream buffer/queue)
- Control Task (PID, ưu tiên cao)
- Monitoring Task (kiểm tra giới hạn, CPU load, stack)
- Logger Task (ring buffer, một nơi in)
- Watchdog Supervisor (event group, IWDG)
- Static allocation toàn bộ; tickless idle (tùy chọn)

## 4. Kiến trúc gợi ý

- Giao tiếp giữa task chỉ qua queue/notification/event group; dữ liệu dùng chung có mutex (inheritance)
- Ngắt tối thiểu, đẩy sự kiện cho task

## 5. Cột mốc

1. M1: skeleton task + queue
2. M2: control + sensor đúng chu kỳ
3. M3: communication + logger
4. M4: supervisor + fault injection
5. M5: phân tích lập lịch + chạy 72 giờ

## 6. Tiêu chí nghiệm thu

- [ ] Bảng task: chu kỳ, WCET đo, priority, stack high-water mark, CPU%
- [ ] RTA dự đoán trùng đo thực ± 10%
- [ ] Task treo có chủ đích → reset đúng thời gian
- [ ] 72 giờ không reset ngoài ý muốn; heap không rò

## 7. Rủi ro và lỗi thường gặp

- Priority inversion, stack overflow, ISR gọi API sai priority, logger chặn task điều khiển

## 8. Sản phẩm bàn giao

- Tài liệu phân tích lập lịch (Module 16)
- Log chạy 72 giờ
- Kịch bản fault injection và kết quả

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
