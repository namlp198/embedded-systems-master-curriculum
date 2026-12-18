# Project 06 – Custom Bootloader

> **Mức độ:** Advanced · **Giai đoạn:** B · **Track:** Core
> **Module tiên quyết:** Module 19 (nhánh CANopen: thêm Module 18A)

## 1. Mục tiêu

Tự phát triển hệ thống nạp firmware: bootloader, phân vùng, metadata, truyền UART và CANopen, CRC, version, rollback, recovery.

## 2. Phần cứng

NUCLEO-F446RE, USB-UART; relay/công tắc hẹn giờ để cắt nguồn tự động (power-fail test); nhánh CANopen: transceiver CAN (SN65HVD230 hoặc TJA1051T/3) và USB–CAN hoặc board thứ hai.

## 3. Phạm vi

- Flash layout + linker cho bootloader và app
- Header + CRC32 + version; script `fwtool.py` đóng gói/gửi
- Giao thức update UART (START/DATA/END, ACK/NAK, retry)
- A/B + cờ NEW/TESTING/CONFIRMED + rollback
- Recovery mode khi không có image hợp lệ
- Update qua CANopen: SDO server + block download, `0x1F50`/`0x1F51`, vào bootloader từ app (Module 19, Mục 3.7)
- (Tùy chọn) chữ ký ECDSA (Module 23), update nhiều node

## 4. Kiến trúc gợi ý

- Bootloader nhỏ, ít phụ thuộc, bật watchdog; app xác nhận boot OK
- Metadata ghi kiểu chỉ-xóa-bit để chịu mất nguồn

## 5. Cột mốc

1. M1: nhảy sang app đúng cách
2. M2: update UART
3. M3: xác thực + từ chối ảnh xấu
4. M4: A/B + rollback
5. M5: power-fail test tự động
6. M6: update qua CANopen (host sim trước, rồi phần cứng) và power-fail test lại trên kênh này

## 6. Tiêu chí nghiệm thu

- [ ] 50/50 lần rút nguồn ngẫu nhiên khi update đều boot được vào image hợp lệ
- [ ] Image sai CRC/version thấp bị từ chối
- [ ] App lỗi khởi động → quay về bản cũ
- [ ] Chèn lỗi bit khi truyền vẫn update thành công nhờ retry
- [ ] Qua CANopen: 64 KiB đúng CRC32 khi mất 5% đoạn; ảnh sai CRC-16/CRC32/product code bị từ chối bằng mã abort đúng; 50/50 power-fail

## 7. Rủi ro và lỗi thường gặp

- Brick do xóa nhầm bootloader, VTOR sai, ngắt còn bật khi nhảy, thời gian xóa sector làm watchdog reset
- Slot A/B trên F446 không bằng nhau (192 KB và 256 KB; xem Module 19, Mục 3.2): giới hạn kích thước ảnh theo slot nhỏ hơn
- Cập nhật đè lên slot đang chạy brick ở hầu hết điểm mất điện: chạy `python tools/ab_update_sim.py` (A/B) và `--inplace` để so sánh trước khi làm test mất nguồn thật

## 8. Sản phẩm bàn giao

- Bootloader + app mẫu + `fwtool.py` (lệnh UART và CANopen)
- Tài liệu flash layout và giao thức
- Báo cáo power-fail test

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
