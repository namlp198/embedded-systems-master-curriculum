# Project 10 – Complete Embedded Product

> **Mức độ:** Capstone · **Giai đoạn:** C · **Track:** Advanced
> **Module tiên quyết:** Module 24 và toàn bộ các module trước

## 1. Mục tiêu

Thiết kế một sản phẩm từ đầu đến cuối: kiến trúc phần cứng, schematic, PCB, BSP, driver, middleware, application, RTOS, bootloader, protocol, test, chuẩn bị EMC, nạp sản xuất, tài liệu kỹ thuật.

## 2. Phần cứng

Board tự thiết kế (Module 24), bench, fixture nạp/test.

## 3. Phạm vi

- Phần cứng: requirement → schematic → PCB → bring-up
- Firmware: BSP/driver/middleware/app + RTOS + bootloader (A/B, ký số)
- Protocol riêng + công cụ PC
- Test: unit, HIL, 72 giờ, fault injection
- EMC pre-compliance; FMEA; hồ sơ an toàn
- Production: nạp, test, serial, RDP; tài liệu

## 4. Kiến trúc gợi ý

- Đầy đủ các tầng của Module 14; hồ sơ truy vết requirement → thiết kế → test

## 5. Cột mốc

1. M1: requirement + kiến trúc
2. M2: board rev A + bring-up
3. M3: firmware tích hợp + bootloader
4. M4: test + EMC + rev B
5. M5: sản xuất thử + bàn giao

## 6. Tiêu chí nghiệm thu

- [ ] **Một kỹ sư chưa tham gia dự án clone repo, build sạch qua CI, nạp board, chạy test và tự thêm một tính năng nhỏ chỉ dựa vào tài liệu, trong thời gian giới hạn (ví dụ 2 ngày làm việc)**
- [ ] Bộ tài liệu: requirement, architecture, ICD, test report, bring-up log, production test procedure
- [ ] 10 board qua production test tự động
- [ ] FMEA và fault injection đạt yêu cầu

## 7. Rủi ro và lỗi thường gặp

- Quản lý phạm vi, thời gian đặt mạch/rework, tài liệu bị bỏ qua

## 8. Sản phẩm bàn giao

- Repo hoàn chỉnh (hardware + firmware + tools + docs)
- Video/ảnh minh chứng, báo cáo cuối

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
