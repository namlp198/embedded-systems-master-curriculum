# Labs

| Module | Trạng thái |
|---|---|
| [00 – Toolchain, Debug, Test & Workflow](module-00/README.md) | Có hướng dẫn, mã nền, lời giải; phần nạp/GDB chưa thử trên board |
| [01 – Số học, biểu diễn dữ liệu, thời gian](module-01/README.md) | Spec + test host + lời giải; không cần board |
| [02 – C cho nhúng](module-02/README.md) | Spec + test host (có luồng thật) + lời giải + 10 ví dụ UB; không cần board |
| [03 – Digital Electronics](module-03/README.md) | Tính toán, bộ giải mã UART/SPI, chống dội (PC); phần breadboard/oscilloscope tự làm, chưa kiểm chứng |
| [04 – Analog Electronics & Sensors](module-04/README.md) | Tính toán, phân tích nhiễu ADC, bộ giải mã encoder (PC); mạch/đo thật tự làm, chưa kiểm chứng |
| 05–24 | Chưa có; xem bảng lab ở mục 8 của từng module |

## Quy ước cho mỗi `module-XX/`

- `README.md`: các bước, câu hỏi và tiêu chí đạt của từng lab.
- Mã nền và test đặc tả để người học bắt đầu; không chứa đáp án.
- `reference/`: lời giải và số đo thật, ghi rõ phiên bản công cụ và phần nào chưa kiểm chứng trên phần cứng.
- Test host dùng chung `labs/CMakeLists.txt` (`cmake -S labs ...`); `-DLABS_STRICT=ON` bật `-fanalyzer`.
- Mọi code phải được thêm vào `tools/check_labs.py`.
