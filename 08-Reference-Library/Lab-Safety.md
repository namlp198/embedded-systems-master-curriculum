# An toàn phòng lab

Áp dụng cho mọi lab, đặc biệt Module 11 (tầng công suất), Project 04/09 và Module 24.

## Nguyên tắc chung

- Luôn cấp nguồn thử nghiệm bằng **bench supply có giới hạn dòng**; tăng điện áp dần khi bring-up.
- Kiểm tra ngắn mạch giữa rail nguồn và GND **trước khi** cấp nguồn.
- Không làm việc một mình với nguồn ≥ 24 V hoặc động cơ công suất.
- Giữ bàn gọn; cách điện đầu nối; không để dây hở gần mạch có điện.

## Động cơ và tầng công suất

- Có **nút dừng khẩn vật lý** cắt nguồn công suất, trong tầm tay.
- Cố định chắc động cơ; không chạm trục/ bánh đà đang quay; kẹp tóc, tay áo.
- Thử PWM/dead-time **không tải** bằng oscilloscope trước khi nối MOSFET công suất.
- Dùng cầu chì/ giới hạn dòng phù hợp. MOSFET, diode, điện trở shunt có thể rất nóng.

## Đo bằng oscilloscope

- Ground của probe thường nối với đất lưới điện qua dây PE. **Không** kẹp ground vào điểm không cùng điện thế đất (high-side, mạch không cách ly); dùng differential probe hoặc nguồn cách ly.
- Dùng đầu dò lò xo (ground spring) khi đo ripple/nhiễu.

## Pin và nguồn

- Pin LiPo: có cầu chì/ bảo vệ, sạc bằng bộ sạc chuyên dụng, không đoản mạch, không sạc không giám sát.
- Không làm việc với điện lưới 230 V AC trong chương trình này nếu không có người hướng dẫn và thiết bị cách ly.

## ESD

- Dùng vòng tay/ thảm chống tĩnh điện khi lắp board; cầm board ở mép.
