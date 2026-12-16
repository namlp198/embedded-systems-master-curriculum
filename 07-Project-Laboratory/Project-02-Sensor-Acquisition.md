# Project 02 – Embedded Sensor Acquisition

> **Mức độ:** Beginner – Intermediate · **Giai đoạn:** A · **Track:** Core
> **Module tiên quyết:** Module 11A, 12, 12A, 13.C, 13.D

## 1. Mục tiêu

Xây hệ thống thu thập dữ liệu cảm biến: ADC nhiều kênh + IMU, DMA, lọc số, hiệu chuẩn, telemetry qua UART.

## 2. Phần cứng

NUCLEO-F446RE, IMU (MPU-6500/ICM-42688/BMI270) qua I2C hoặc SPI, cảm biến analog (NTC/biến trở/shunt), nguồn chuẩn để hiệu chuẩn.

## 3. Phạm vi

- ADC 3 kênh trigger timer 1–10 kHz + DMA circular
- IMU đọc ở 1 kHz (FIFO hoặc ngắt data-ready) qua I2C/SPI
- Lọc: median + EMA/biquad; hiệu chuẩn offset/gain, lưu vào flash
- Gói telemetry (SOF, LEN, SEQ, CRC) qua UART + script Python vẽ dữ liệu
- Ghi dữ liệu thô để phân tích offline

## 4. Kiến trúc gợi ý

- Acquisition (ISR/DMA) → ring buffer → Processing (filter, calibration) → Telemetry (framing)
- Tách thư viện filter/calibration chạy test host với dữ liệu ghi thật

## 5. Cột mốc

1. M1: ADC + DMA lấy mẫu đều
2. M2: IMU đọc ổn định
3. M3: lọc + hiệu chuẩn, so với Python
4. M4: telemetry + công cụ PC
5. M5: báo cáo nhiễu/độ chính xác

## 6. Tiêu chí nghiệm thu

- [ ] Không mất mẫu trong 1 giờ (đếm tăng kiểm tra)
- [ ] Jitter lấy mẫu ≤ 1 µs (đo GPIO)
- [ ] σ nhiễu giảm ≥ 4× sau lọc, độ trễ lọc ghi rõ
- [ ] Hiệu chuẩn: sai số ≤ 1% trên 5 điểm; kết quả lưu bền qua mất nguồn

## 7. Rủi ro và lỗi thường gặp

- Crosstalk giữa kênh ADC (sampling time ngắn), I2C treo, mất mẫu khi UART chậm hơn tốc độ sinh dữ liệu

## 8. Sản phẩm bàn giao

- Firmware + thư viện filter/test host
- Báo cáo nhiễu: σ, histogram, ENOB trước/sau
- Công cụ Python thu và hiển thị dữ liệu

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
