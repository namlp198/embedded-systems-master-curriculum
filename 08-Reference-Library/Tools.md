# Công cụ

| Công cụ | Vai trò | Module |
|---|---|---|
| arm-none-eabi-gcc | Compiler | 00 |
| CMake + Ninja | Build | 00 |
| Git | Quản lý mã nguồn | 00 |
| OpenOCD, STM32CubeProgrammer | Nạp, debug server | 00, 22 |
| GDB (`arm-none-eabi-gdb`/`gdb-multiarch`) | Debug | 00, 22 |
| VS Code (+ Cortex-Debug), STM32CubeIDE | Soạn, debug | mọi module |
| STM32CubeMX | Tham khảo pin/clock; không phụ thuộc | 08, 24 |
| Unity / Ceedling | Unit test host | 00, 22 |
| GoogleTest | Test C++ host | 22 |
| cppcheck, clang-tidy, clang-format | Static analysis, style | 02, 22 |
| gcov/lcov | Coverage | 22 |
| Python (pyserial, pytest, numpy, scipy) | Tự động hóa, DSP, test | mọi module |
| Doxygen | Tài liệu API | 14 |
| Docker | Môi trường build tái lập | 22 |
| GitHub Actions / GitLab CI | CI/CD | 22 |
| KiCad, LTspice | Schematic/PCB, mô phỏng | 24, 04 |
| Renode, QEMU | Mô phỏng (SIL) | 22 |
| SEGGER SystemView, Tracealyzer | Trace RTOS | 17, 22 |
| CANopenNode, CANopenEditor, `python-canopen`, `python-can` (bus `virtual`), SocketCAN `candump`/`cansend`, USB–CAN (PCAN, CANable) | Stack, OD/EDS, master PC, bắt khung | 18A, 19 |
| Logic analyzer (Saleae/clone ≥ 24 MHz), oscilloscope ≥ 50–100 MHz | Đo | 03 trở đi |
| Bench power supply có giới hạn dòng, vạn năng | Đo/ cấp nguồn | 03, 04, 24 |
