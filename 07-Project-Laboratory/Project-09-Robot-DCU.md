# Project 09 – Industrial Robot DCU

> **Mức độ:** Expert · **Giai đoạn:** C · **Track:** Advanced
> **Module tiên quyết:** Module 17, 20, 23

## 1. Mục tiêu

Phát triển Distributed Control Unit: quản lý 16 joint interface qua CAN-FD, GPIO/relay, điều khiển đèn, thu cảm biến, watchdog, E-stop, giám sát lỗi, firmware update.

## 2. Phần cứng

NUCLEO-H755ZI-Q hoặc G474 (FDCAN); giả lập 16 joint bằng 1–2 board chạy nhiều node ảo hoặc node thật; relay, đèn, nút E-stop theo IEC 60204-1.

## 3. Phạm vi

- Giao thức DCU ↔ joint trên CAN-FD (Module 20): lệnh, trạng thái, heartbeat, chu kỳ cố định (ví dụ 1 ms, ghi trong requirement)
- Bảng 16 joint: trạng thái, lỗi, timeout, đếm thông điệp
- GPIO/relay/đèn qua service layer an toàn
- Sensor acquisition và tổng hợp trạng thái
- Watchdog supervisor, safe state, E-stop độc lập firmware
- Firmware update qua CAN (Module 19: CANopen SDO block, hoặc giao thức riêng của Module 20). Nếu chọn CANopen cho DCU ↔ joint (CiA 402), đọc Module 18A: ví dụ 8 trục ở 1 kHz với PDO 8 byte không vừa 1 Mbit/s (tải 182%), phải tính bus load trước

## 4. Kiến trúc gợi ý

- Tầng: FDCAN driver → protocol/ISO-TP → joint manager → state machine hệ thống → safety supervisor
- Bus load tính toán được và có dư ≥ 30%

## 5. Cột mốc

1. M1: spec protocol + ICD
2. M2: 1 joint thật/giả chạy
3. M3: 16 joint, đo bus load
4. M4: fault: mất joint, bus-off, quá tải
5. M5: E-stop + safe state + update CAN

## 6. Tiêu chí nghiệm thu

- [ ] Tính toán bus load CAN-FD và đo thực, còn dư ≥ 30%
- [ ] Mất kết nối một joint được phát hiện trong thời gian xác định
- [ ] E-stop cắt năng lượng ngay cả khi MCU treo (kiểm chứng bằng phần cứng)
- [ ] Firmware update một/nhiều node qua CAN thành công

## 7. Rủi ro và lỗi thường gặp

- Bus-off dây chuyền, flood, joint treo giữ bus, E-stop chỉ bằng firmware (không chấp nhận)

## 8. Sản phẩm bàn giao

- Requirement + ICD + FMEA
- Báo cáo bus load, fault injection
- Hướng dẫn tích hợp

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
