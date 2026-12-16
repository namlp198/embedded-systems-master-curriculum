# Project 07 – STM32H7 High-performance Data Acquisition

> **Mức độ:** Advanced · **Giai đoạn:** C · **Track:** Elective
> **Module tiên quyết:** Module 18

## 1. Mục tiêu

Làm chủ DMA, cache, kiến trúc bộ nhớ H7: thu dữ liệu tốc độ cao, double buffering, MPU, zero-copy, profiling.

## 2. Phần cứng

NUCLEO-H755ZI-Q (hoặc H743), nguồn tín hiệu (máy phát hàm/DAC), logic analyzer/oscilloscope.

## 3. Phạm vi

- ADC tốc độ cao (≥ 1 Msps) + DMA circular/double buffer
- Đặt buffer đúng vùng (SRAM1/2), căn 32 byte, MPU non-cacheable hoặc clean/invalidate
- Pipeline zero-copy: ADC → FIR → UART/Ethernet
- Profiling: CPU load, băng thông, thời gian ISR

## 4. Kiến trúc gợi ý

- Domain-aware: buffer DMA ở D2, xử lý ở M7, kết quả ra qua ETH/UART
- Mỗi bước pipeline có sở hữu buffer rõ ràng

## 5. Cột mốc

1. M1: ADC + DMA chạy ổn
2. M2: cache/MPU đúng, pattern test
3. M3: pipeline zero-copy
4. M4: profiling + tối ưu
5. M5: báo cáo

## 6. Tiêu chí nghiệm thu

- [ ] Throughput đạt mục tiêu trong requirement (ví dụ ADC ≥ 1 Msps liên tục)
- [ ] Không lỗi dữ liệu do cache (pattern test 10 phút)
- [ ] Báo cáo CPU load và vị trí đặt từng buffer

## 7. Rủi ro và lỗi thường gặp

- Quên invalidate/clean, buffer không căn 32 byte, DMA không truy cập vùng đã chọn, nghẽn bus matrix

## 8. Sản phẩm bàn giao

- Báo cáo hiệu năng và sơ đồ bộ nhớ
- Mã nguồn pipeline + test pattern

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
