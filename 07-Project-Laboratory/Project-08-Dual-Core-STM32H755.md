# Project 08 – Dual-core STM32H755 System

> **Mức độ:** Expert · **Giai đoạn:** C · **Track:** Elective
> **Module tiên quyết:** Module 21

## 1. Mục tiêu

Làm chủ kiến trúc đa lõi: M7 xử lý application, M4 xử lý thu nhận/giao tiếp; shared memory, IPC, đồng bộ, cô lập lỗi.

## 2. Phần cứng

NUCLEO-H755ZI-Q.

## 3. Phạm vi

- Hai project CM7/CM4 + Common (header IPC, linker symbol)
- Ring SPSC trong SRAM chia sẻ + HSEM
- Heartbeat chéo và safe state
- Phân chia ngoại vi theo chủ sở hữu

## 4. Kiến trúc gợi ý

- CM4: thu nhận (ADC/IMU) và CAN; CM7: lọc/điều khiển/Ethernet
- Giao diện IPC hẹp, một chiều khi có thể

## 5. Cột mốc

1. M1: hai core chạy độc lập
2. M2: IPC ring + HSEM
3. M3: heartbeat + fault isolation
4. M4: đo latency, test 24 giờ

## 6. Tiêu chí nghiệm thu

- [ ] Truyền ≥ 10⁷ mẫu không mất/trùng
- [ ] Đo latency IPC min/avg/max
- [ ] Treo một core → core kia phát hiện ≤ 100 ms và vào safe state
- [ ] 24 giờ không lỗi

## 7. Rủi ro và lỗi thường gặp

- Cache/barrier, hai core cùng ghi một ngoại vi, boot order, debug hai core

## 8. Sản phẩm bàn giao

- Sơ đồ phân chia tài nguyên
- Báo cáo IPC latency và race test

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
