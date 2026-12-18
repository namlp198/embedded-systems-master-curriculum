# Embedded Systems Master Curriculum – STM32

Chương trình đào tạo Embedded Systems chuyên sâu theo hướng **Understand the Fundamentals → Build from Scratch → Understand the Hardware → Engineer Real Systems**, dùng STM32 (NUCLEO-F446RE, NUCLEO-H755ZI-Q, tùy chọn NUCLEO-G474RE) làm phương tiện. Trọng tâm: điều khiển công nghiệp, truyền động/robotics và hệ thống nhúng cần độ tin cậy cao.

Phiên bản **1.10** ([nhật ký thay đổi](CHANGELOG.md)). Tổng quan và triết lý: [00-Curriculum-Overview.md](00-Curriculum-Overview.md). Thứ tự học: [00-Dependency-Map.md](00-Dependency-Map.md).

## Cách dùng repo

1. Đọc [00-Curriculum-Overview.md](00-Curriculum-Overview.md) (triết lý, 6 bước học, đánh giá L1–L4, lộ trình).
2. Học theo thứ tự của [sơ đồ phụ thuộc](00-Dependency-Map.md); Module 15 học song song 13–14.
3. Mỗi module có cùng cấu trúc: **0 Module Info · 1 Objectives · 2 Prerequisites · 3 Core Theory · 4 Deep Dive · 5 STM32 Implementation · 6 Register-level · 7 HAL/LL Comparison · 8 Labs · 9 Engineering Challenges · 10 Assessment**.
4. Làm lab trong **một repo Git riêng của bạn** (portfolio), mỗi lab một thư mục có README, kết quả đo, ảnh dạng sóng. Dùng [templates/LAB-REPORT-TEMPLATE.md](templates/LAB-REPORT-TEMPLATE.md).
5. Không qua module khi chưa đạt mức yêu cầu (L3 cho nền tảng, L4 cho module trọng tâm: 02, 07, 10, 11A, 13, 14, 17, 19).
6. Làm project xen kẽ với lý thuyết; mỗi project ghi module tiên quyết.

Thư mục [`labs/`](labs/README.md) có hướng dẫn lab, mã nền và lời giải tham khảo (hiện có Module 00–04). [`starter/`](starter/README.md) có toolchain file CMake cho F446 và project mẫu unit test host (Unity). [`templates/`](templates/) có mẫu module và báo cáo lab. [`08-Reference-Library/`](08-Reference-Library/) có sách, tài liệu ST/ARM, tiêu chuẩn, công cụ, an toàn phòng lab.

## Mục lục

### Phần I – Engineering Fundamentals

| Module | Track | Thời lượng | Tiên quyết |
|---|---|---|---|
| [Module 00. Toolchain, Debug, Test & Workflow](01-Engineering-Fundamentals/00-Toolchain-Debug-Test-Workflow.md) | Core | ~25 giờ | biết lập trình cơ bản bằng một ngôn ngữ bất kỳ |
| [Module 01. Mathematics for Embedded Systems](01-Engineering-Fundamentals/01-Mathematics-for-Embedded.md) | Core | ~20 giờ | — |
| [Module 02. C Programming for Embedded Systems](01-Engineering-Fundamentals/02-C-Programming-for-Embedded.md) | Core | ~70 giờ | Module 00, 01 |
| [Module 03. Digital Electronics](01-Engineering-Fundamentals/03-Digital-Electronics.md) | Core | ~30 giờ | Module 01 |
| [Module 04. Analog Electronics & Sensors](01-Engineering-Fundamentals/04-Analog-Electronics-and-Sensors.md) | Core | ~30 giờ | Module 03 |

### Phần II – Computer Architecture & ARM Cortex-M

| Module | Track | Thời lượng | Tiên quyết |
|---|---|---|---|
| [Module 05. Computer Architecture](02-Computer-Architecture-and-ARM/05-Computer-Architecture.md) | Core | ~25 giờ | Module 00, 02 |
| [Module 06. ARM Architecture – Cortex-M](02-Computer-Architecture-and-ARM/06-ARM-Cortex-M.md) | Core | ~35 giờ | Module 05 |
| [Module 07. Memory Architecture & Linker](02-Computer-Architecture-and-ARM/07-Memory-and-Linker.md) | Core | ~35 giờ | Module 00, 06 |
| [Module 08. STM32 Architecture & Hardware Fundamentals](02-Computer-Architecture-and-ARM/08-STM32-Architecture.md) | Core | ~25 giờ | Module 07 |

### Phần III – STM32 Low-level & Peripheral

| Module | Track | Thời lượng | Tiên quyết |
|---|---|---|---|
| [Module 09. GPIO & Clock Configuration](03-STM32-Low-Level/09-GPIO-and-Clock.md) | Core | ~25 giờ | Module 03, 08 |
| [Module 10. Interrupt & Exception Handling](03-STM32-Low-Level/10-Interrupt-and-Exception.md) | Core | ~35 giờ | Module 09 |
| [Module 11. Timer, PWM & Input Capture](03-STM32-Low-Level/11-Timer-PWM-and-Encoder.md) | Core | ~40 giờ | Module 10 |
| [Module 11A. DMA Fundamentals](03-STM32-Low-Level/11A-DMA-Fundamentals.md) | Core | ~25 giờ | Module 10, 11 |
| [Module 12. ADC, DAC & Analog Peripherals](03-STM32-Low-Level/12-ADC-DAC-and-Analog.md) | Core | ~30 giờ | Module 04, 11, 11A |
| [Module 12A. Digital Signal Processing & Control for Embedded](03-STM32-Low-Level/12A-DSP-and-Control.md) | Core | ~40 giờ | Module 01, 11, 12 |
| [Module 13. Serial & Industrial Fieldbus](03-STM32-Low-Level/13-Serial-and-Fieldbus.md) | Core | ~80 giờ | Module 09, 10, 11A; học song song Module 15 |
| [Module 13B. High-Speed Connectivity & Non-Volatile Storage](03-STM32-Low-Level/13B-Connectivity-and-Storage.md) | Core | ~60 giờ | Module 13, 14; học song song Module 15–16 |

### Phần IV – Firmware Engineering

| Module | Track | Thời lượng | Tiên quyết |
|---|---|---|---|
| [Module 14. Firmware Architecture](04-Firmware-Engineering/14-Firmware-Architecture.md) | Core | ~43 giờ | Module 13 |
| [Module 15. Data Structures & Algorithms for Embedded](04-Firmware-Engineering/15-Data-Structures-and-Algorithms.md) | Core | ~30 giờ | Module 02; học song song Module 13–14 |
| [Module 16. Real-Time Systems Fundamentals](04-Firmware-Engineering/16-Real-Time-Systems.md) | Core | ~35 giờ | Module 10, 14 |
| [Module 17. FreeRTOS & RTOS Engineering](04-Firmware-Engineering/17-FreeRTOS.md) | Core | ~60 giờ | Module 16 |

### Phần V – Advanced Embedded

| Module | Track | Thời lượng | Tiên quyết |
|---|---|---|---|
| [Module 18. High-Performance & Low-Power Embedded Systems](05-Advanced-Embedded/18-High-Performance-and-Low-Power.md) | Advanced | ~40 giờ | Module 07, 11A, 17 |
| [Module 18A. CANopen cho hệ thống nhúng](05-Advanced-Embedded/18A-CANopen-for-Embedded.md) | Advanced | ~40 giờ | Module 13, 14, 15; học trước nhánh CANopen của Module 19 |
| [Module 19. Bootloader & Firmware Update](05-Advanced-Embedded/19-Bootloader-and-Firmware-Update.md) (UART và CANopen) | Core | ~55 giờ | Module 07, 13, 15; nhánh CANopen cần Module 18A |
| [Module 20. Embedded Communication Protocol Design](05-Advanced-Embedded/20-Communication-Protocol-Design.md) | Advanced | ~30 giờ | Module 13, 15 |
| [Module 20A. Connected Embedded & IIoT](05-Advanced-Embedded/20A-Connected-Embedded-and-IIoT.md) | Elective | ~35 giờ | Module 13B, 17, 20 |
| [Module 21. Multi-core & Advanced MCU Architecture](05-Advanced-Embedded/21-Multi-Core-STM32.md) | Elective | ~40 giờ | Module 17, 18 |

### Phần VI – Industrial Product Engineering

| Module | Track | Thời lượng | Tiên quyết |
|---|---|---|---|
| [Module 22. Embedded Debugging & Testing](06-Industrial-Product-Engineering/22-Debugging-and-Testing.md) | Core | ~40 giờ | Module 00, 10, 17 |
| [Module 23. Reliability, Safety & Security](06-Industrial-Product-Engineering/23-Reliability-Safety-and-Security.md) | Advanced | ~40 giờ | Module 19, 22 |
| [Module 24. PCB, Hardware Design & Production](06-Industrial-Product-Engineering/24-PCB-and-Production.md) | Advanced | ~80 giờ | Module 03, 04, 23 |

### Phần VII – Project Laboratory

| Project | Giai đoạn | Track |
|---|---|---|
| [Project 01 – Bare-metal STM32 Foundation](07-Project-Laboratory/Project-01-Bare-Metal-Foundation.md) | A | Core |
| [Project 02 – Embedded Sensor Acquisition](07-Project-Laboratory/Project-02-Sensor-Acquisition.md) | A | Core |
| [Project 03 – Embedded Communication Gateway](07-Project-Laboratory/Project-03-Communication-Gateway.md) | B | Core |
| [Project 04 – BLDC Motor Control Interface](07-Project-Laboratory/Project-04-BLDC-Interface.md) | B | Core |
| [Project 05 – FreeRTOS Industrial Controller](07-Project-Laboratory/Project-05-FreeRTOS-Controller.md) | B | Core |
| [Project 06 – Custom Bootloader](07-Project-Laboratory/Project-06-Bootloader.md) | B | Core |
| [Project 07 – STM32H7 High-performance Data Acquisition](07-Project-Laboratory/Project-07-STM32H7-Data-Acquisition.md) | C | Elective |
| [Project 08 – Dual-core STM32H755 System](07-Project-Laboratory/Project-08-Dual-Core-STM32H755.md) | C | Elective |
| [Project 09 – Industrial Robot DCU](07-Project-Laboratory/Project-09-Robot-DCU.md) | C | Advanced |
| [Project 10 – Complete Embedded Product](07-Project-Laboratory/Project-10-Complete-Embedded-Product.md) | C | Advanced |

### Phần VIII – Reference Library

- [Books](08-Reference-Library/Books.md) · [ST Documentation](08-Reference-Library/ST-Documentation.md) · [ARM Documentation](08-Reference-Library/ARM-Documentation.md) · [Standards](08-Reference-Library/Standards.md) · [Tools](08-Reference-Library/Tools.md) · [Lab Safety](08-Reference-Library/Lab-Safety.md)

## Lộ trình (tham khảo)

| Giai đoạn | Module | Project | Khối lượng |
|---|---|---|---|
| A – Foundation & Peripheral | 00–13 (gồm 11A, 12A) | P01, P02 | ~640 giờ |
| B – Firmware Engineering | 13B, 14, 15, 16, 17, 18A, 19, 22 | P03–P06 | ~580 giờ |
| C – Advanced & Product | 18, 20, 23, 24; Elective: 20A, 21 | P09, P10; Elective: P07, P08 | ~560 giờ |

Khoảng 28 tháng ở 15 giờ/tuần. Số giờ là ước tính; tiến độ do tiêu chí đạt quyết định.

## Ghi chú

- Mã ví dụ nhắm tới STM32F446 (CMSIS device header để có định nghĩa thanh ghi, không dùng HAL ở mức register). Trước khi dùng cho chip/lô khác, luôn đối chiếu Reference Manual và errata đúng dòng chip.
- Số hiệu tài liệu ST, tên thanh ghi và giá trị trong ví dụ cần được kiểm tra lại với tài liệu ST bản mới nhất; chúng được viết để hướng dẫn học tập, chưa được chạy kiểm thử trên phần cứng trong repo này.
- Code trong `labs/` và `starter/` được build và test trên PC bằng `python tools/check_labs.py` (Windows: chạy `. .\tools\env.ps1` trước để nạp toolchain vào PATH).
