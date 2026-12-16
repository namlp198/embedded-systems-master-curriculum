# Project 03 – Embedded Communication Gateway

> **Mức độ:** Intermediate · **Giai đoạn:** B · **Track:** Core
> **Module tiên quyết:** Module 13 (A, B, E), 13B.B, 14, 15

## 1. Mục tiêu

Xây gateway công nghiệp: CAN ↔ RS-485 Modbus RTU ↔ UART lệnh ↔ Ethernet TCP, tự phục hồi lỗi.

## 2. Phần cứng

NUCLEO-H755ZI-Q (Ethernet, FDCAN) hoặc F446 + module; CAN transceiver, RS-485 transceiver, USB-CAN/USB-RS485 trên PC.

## 3. Phạm vi

- CAN node nhận/gửi theo bảng ID (ICD)
- Modbus RTU slave trên RS-485 (FC 03/06/16) ánh xạ vào bảng dữ liệu
- UART command interface (cấu hình, chẩn đoán)
- TCP server (LwIP) cho phép đọc/ghi bảng dữ liệu
- Packet parser, CRC, thống kê lỗi từng cổng
- Communication watchdog + phục hồi (bus-off, mất link, timeout)

## 4. Kiến trúc gợi ý

- Mỗi cổng = transport (driver) → parser → bảng dữ liệu dùng chung (có khóa) → các cổng khác
- Bảng dữ liệu là điểm giao duy nhất; không cổng nào gọi trực tiếp cổng khác

## 5. Cột mốc

1. M1: từng cổng chạy độc lập
2. M2: bảng dữ liệu chung + ánh xạ
3. M3: watchdog và phục hồi lỗi
4. M4: kiểm thử tải và lỗi
5. M5: tài liệu ICD + hướng dẫn

## 6. Tiêu chí nghiệm thu

- [ ] Chuyển tiếp CAN→Modbus→TCP không mất dữ liệu ở tải thiết kế
- [ ] Ngắt/nối lại từng đường truyền, gateway tự phục hồi không reset
- [ ] Có log lỗi và counter mỗi giao thức
- [ ] Heap/ stack ổn định sau 24 giờ

## 7. Rủi ro và lỗi thường gặp

- Race trên bảng dữ liệu, DE/RE RS-485 bật/tắt sai, bus-off CAN, rò bộ nhớ LwIP

## 8. Sản phẩm bàn giao

- ICD (bảng ID, thanh ghi Modbus, lệnh)
- Bộ test tải/lỗi tự động
- Sơ đồ kiến trúc và báo cáo phục hồi lỗi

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
