# Embedded Systems Master Curriculum
## Chương trình đào tạo Embedded Systems chuyên sâu – STM32

**Phiên bản:** 1.2 (12/2026)  
**Định hướng:** Nền tảng cốt lõi → triển khai từ đầu → làm chủ phần cứng → kỹ thuật firmware → sản phẩm công nghiệp.  
**Phạm vi trọng tâm:** điều khiển công nghiệp, truyền động và robotics, hệ thống nhúng cần độ tin cậy cao. Thiết bị kết nối/IIoT là phần tự chọn (Module 20A).

### Thay đổi so với v1.0

- **Module mới:** Module 00 (Toolchain, Debug, Test & Workflow), Module 11A (DMA Fundamentals), Module 12A (DSP & Control).
- **Thứ tự học:** công cụ build, debug, unit test và Git được học từ đầu; DMA cơ bản được học trước ADC và giao tiếp.
- **Module 13:** thêm RS-485 & Modbus RTU, External Memory & Storage; ghi chú khác biệt IP giữa các dòng STM32; lab có tiêu chí đạt đo được.
- **Module 18:** đổi trọng tâm thành High-Performance & Low-Power.
- **Module 02:** thêm Coding Standards & Static Analysis; bỏ các mục trùng lặp.
- **Module 06, 08:** sửa bảng Cortex-M, thêm M23/M85 và ánh xạ sang dòng STM32; cập nhật danh sách dòng STM32 và system peripherals.
- **Mỗi module** có khối thông tin: track, thời lượng, tiên quyết, mục tiêu, deliverable và tiêu chí đạt.
- **Sơ đồ phụ thuộc** giữa các module và bảng ánh xạ project (mục 1.4).
- **Lộ trình:** chia ba giai đoạn, ước tính theo giờ học (khoảng 28 tháng ở 15 giờ/tuần) thay cho kế hoạch 12 tháng.
- **Phần VIII:** sửa thông tin board, thêm NUCLEO-G474RE và B-G431B-ESC1, bảng thiết bị đo và mục an toàn phòng lab.
- **Project:** gắn module tiên quyết và tiêu chí nghiệm thu; làm rõ spec Project 09.
- **Module 22, 23:** Module 22 tập trung debug/test nâng cao và CI/CD; security được gộp về Module 23; thêm IEC 60204-1, ISO 10218, IEC 60730.
- **Đánh giá:** mẫu tiêu chí đạt của lab, placement test, portfolio; bổ sung sách và application note.
- Số module của v1.0 được giữ nguyên để tương thích; module chèn thêm dùng số 00, 11A, 12A.

---

## 1. Triết lý đào tạo

> **Understand the Fundamentals → Build from Scratch → Understand the Hardware → Engineer Real Systems.**

Mục tiêu không chỉ là sử dụng STM32CubeMX, HAL hay FreeRTOS để làm cho thiết bị chạy được. Người học cần hiểu bản chất của hệ thống nhúng: điện tử, kiến trúc vi điều khiển, bộ nhớ, CPU, ngắt, thời gian thực, giao tiếp phần cứng, kiến trúc firmware và kỹ thuật sản phẩm.

Sau chương trình, người học có thể:

- Đọc datasheet, reference manual và schematic để tự triển khai chức năng phần cứng.
- Viết firmware từ mức thanh ghi (Register Level), không phụ thuộc hoàn toàn vào HAL.
- Hiểu CPU, memory, interrupt, DMA và peripheral hoạt động như thế nào.
- Thiết kế firmware có kiến trúc tốt, có khả năng mở rộng và bảo trì.
- Phát triển hệ thống Bare-metal và RTOS.
- Debug race condition, stack overflow, memory corruption, timing violation và deadlock.
- Thiết kế driver, communication protocol, bootloader và firmware update.
- Đưa thiết kế từ development board thành sản phẩm Embedded công nghiệp.

### 1.1. Sáu tầng kiến thức

| Tầng | Nội dung | Module |
|---|---|---|
| Level 1 – Engineering Fundamentals | Toolchain & workflow, C, điện tử số, điện tử tương tự, toán học, biểu diễn dữ liệu | 00–04 |
| Level 2 – Computer & MCU Architecture | CPU, Memory, Bus, ARM Cortex-M, Registers, Linker, Startup | 05–08 |
| Level 3 – MCU & Peripheral Engineering | GPIO, Clock, Interrupt, DMA cơ bản, Timer, ADC, DSP & Control, UART, RS-485, SPI, I2C, CAN, USB, Ethernet, Storage | 09–13B (gồm 11A, 12A) |
| Level 4 – Firmware Architecture | Drivers, Middleware, State Machine, Software Architecture, Real-time Systems, FreeRTOS | 14–17 |
| Level 5 – Advanced Embedded Systems | DMA hiệu năng cao & cache, Low-power, CANopen, Bootloader (UART, CANopen), Protocol Design, Connected/IIoT, Multi-core | 18–21 (gồm 18A, 20A) |
| Level 6 – Embedded Product Engineering | Debugging & Testing nâng cao, CI/CD, Reliability, Safety, Security, PCB, Production | 22–24 |

Đây là thứ tự phụ thuộc kiến thức, không phải sáu khóa học tách biệt.

### 1.2. Phương pháp giảng dạy

Mỗi module có năm thành phần bắt buộc:

1. **Theory:** Nguyên lý và bản chất.
2. **Mathematics:** Toán học, công thức và mô hình liên quan.
3. **Hardware:** Quan sát và thao tác phần cứng thực tế.
4. **Source Code:** Tự triển khai bằng C trên STM32.
5. **Engineering Lab:** Bài thực hành có tiêu chí đánh giá.

Mỗi chủ đề quan trọng cần đi qua sáu bước:

1. Understand – Hiểu nguyên lý, chưa bắt đầu bằng code.
2. Read the Datasheet – Đọc datasheet, reference manual và tài liệu kỹ thuật.
3. Build from Scratch – Tự triển khai bằng C và Register Level.
4. Debug & Observe – Dùng debugger, logic analyzer và oscilloscope để xác minh.
5. Compare – So sánh implementation tự viết với HAL/LL.
6. Engineer – Xây dựng driver có API, test, error handling và documentation.

**Nguyên tắc:** Không học STM32 theo kiểu chỉ gọi API HAL. HAL/LL là công cụ cần biết, nhưng phải hiểu lớp phần cứng bên dưới.

### 1.3. Cách đọc tài liệu

Mỗi module bắt đầu bằng một khối thông tin gồm: **Track**, **Thời lượng** ước tính, **Tiên quyết**, **Mục tiêu** (năng lực đo được sau module) và **Deliverable & tiêu chí đạt** (sản phẩm phải nộp và điều kiện để qua module).

**Track:**

| Track | Ý nghĩa |
|---|---|
| Core | Bắt buộc cho mọi người học |
| Advanced | Bắt buộc với định hướng sản phẩm công nghiệp, học sau Core |
| Elective | Tùy chọn theo định hướng, ví dụ multi-core chỉ cần khi làm với STM32H7 dual-core |

**Ký hiệu mức độ trong danh sách kiến thức:**

| Ký hiệu | Ý nghĩa |
|---|---|
| (không gắn nhãn) | Core – bắt buộc nắm vững |
| [Deep] | Học sâu khi đã vững phần Core, hoặc khi project cần |
| [Awareness] | Biết khái niệm, biết khi nào cần tra cứu |

Thời lượng là ước tính cho người đã biết lập trình cơ bản. Tiến độ thực tế do tiêu chí đạt quyết định, không do lịch (xem Phần IX).

### 1.4. Sơ đồ phụ thuộc giữa các module

Mũi tên `A → B` nghĩa là cần học A trước B. Sơ đồ viết bằng Mermaid, hiển thị được trên GitHub, GitLab, Obsidian và VS Code (extension Markdown Preview Mermaid Support).

```mermaid
flowchart TD
    subgraph P1["Phần I – Engineering Fundamentals"]
        M00["00 Toolchain, Debug, Test"]
        M01["01 Mathematics"]
        M02["02 C for Embedded"]
        M03["03 Digital Electronics"]
        M04["04 Analog và Sensors"]
    end
    subgraph P2["Phần II – Architecture"]
        M05["05 Computer Architecture"]
        M06["06 ARM Cortex-M"]
        M07["07 Memory và Linker"]
        M08["08 STM32 Architecture"]
    end
    subgraph P3["Phần III – Low-level và Peripheral"]
        M09["09 GPIO và Clock"]
        M10["10 Interrupt và Exception"]
        M11["11 Timer, PWM, Capture"]
        M11A["11A DMA Fundamentals"]
        M12["12 ADC, DAC, Analog"]
        M12A["12A DSP và Control"]
        M13["13 Serial và Fieldbus"]
        M13B["13B USB, Ethernet, Storage"]
    end
    subgraph P4["Phần IV – Firmware Engineering"]
        M14["14 Firmware Architecture"]
        M15["15 Data Structures"]
        M16["16 Real-Time Systems"]
        M17["17 FreeRTOS"]
    end
    subgraph P5["Phần V – Advanced"]
        M18["18 High-Performance và Low-Power"]
        M18A["18A CANopen"]
        M19["19 Bootloader và Update"]
        M20["20 Protocol Design"]
        M20A["20A Connected và IIoT (Elective)"]
        M21["21 Multi-core"]
    end
    subgraph P6["Phần VI – Product Engineering"]
        M22["22 Debugging và Testing nâng cao"]
        M23["23 Reliability, Safety, Security"]
        M24["24 PCB và Production"]
    end

    M00 --> M02
    M00 --> M05
    M00 --> M07
    M01 --> M02
    M01 --> M03
    M02 --> M05
    M02 --> M15
    M03 --> M04
    M03 --> M09
    M05 --> M06 --> M07 --> M08
    M08 --> M09 --> M10
    M10 --> M11 --> M11A
    M04 --> M12
    M11 --> M12
    M11A --> M12
    M12 --> M12A
    M11 --> M12A
    M09 --> M13
    M11A --> M13
    M13 --> M14
    M14 --> M13B
    M14 --> M16
    M10 --> M16
    M16 --> M17
    M11A --> M18
    M17 --> M18
    M13 --> M18A
    M14 --> M18A
    M15 --> M18A
    M07 --> M19
    M18A -.->|nhánh CANopen| M19
    M13B --> M19
    M15 --> M19
    M13 --> M20
    M15 --> M20
    M13B --> M20A
    M17 --> M20A
    M20 --> M20A
    M17 --> M21
    M18 --> M21
    M17 --> M22
    M19 --> M23
    M22 --> M23
    M04 --> M24
    M23 --> M24
```

**Đường găng (critical path):** 00 → 02 → 05 → 06 → 07 → 08 → 09 → 10 → 11 → 11A → 13 → 14 → 16 → 17 → 22 → 23 → 24. Chậm ở bất kỳ module nào trên đường này sẽ làm chậm toàn bộ chương trình. Module 15 nên học song song với Module 13–14.

**Ánh xạ project – module tiên quyết:**

| Project | Module tiên quyết | Giai đoạn | Track |
|---|---|---|---|
| P01 – Bare-metal Foundation | 00, 07, 09, 10, 11, 13.A | A | Core |
| P02 – Sensor Acquisition | 11A, 12, 12A, 13.C, 13.D | A | Core |
| P03 – Communication Gateway | 13 (A, B, E), 13B.B, 14, 15 | B | Core |
| P04 – BLDC Motor Control Interface | 11, 12A, 13.E, 14 | B | Core |
| P05 – FreeRTOS Industrial Controller | 17 | B | Core |
| P06 – Custom Bootloader | 19 | B | Core |
| P07 – STM32H7 Data Acquisition | 18 | C | Elective |
| P08 – Dual-core STM32H755 | 21 | C | Elective |
| P09 – Industrial Robot DCU | 17, 20, 23 | C | Advanced |
| P10 – Complete Embedded Product | 24 và toàn bộ các module trước | C | Advanced |

Giai đoạn A, B, C được mô tả ở Phần X.

---

# PHẦN I – ENGINEERING FUNDAMENTALS

**Module 00–04 | Nền tảng bắt buộc**

Mục tiêu: Xây dựng nền tảng điện tử, lập trình C và tư duy máy tính. Không vội học STM32 trước khi nắm các kiến thức này.

## Module 00. Toolchain, Debug, Test & Workflow

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** biết lập trình cơ bản bằng một ngôn ngữ bất kỳ
>
> **Mục tiêu:**
> - Giải thích các bước preprocess → compile → assemble → link và vai trò của từng file trung gian.
> - Tự build một project C bằng command line (CMake + GCC ARM), nạp firmware và debug bằng GDB qua SWD.
> - Viết và chạy unit test trên host bằng Unity; quản lý mã nguồn bằng Git.
>
> **Deliverable & tiêu chí đạt:** repo có `CMakeLists.txt`, build sạch bằng một lệnh từ một bản clone mới; unit test trên host chạy bằng một lệnh; README hướng dẫn nạp và debug.

Module này đưa các công cụ lên đầu chương trình vì Module 02, 05 và 07 đều cần chúng. Phần nâng cao (trace, HIL, coverage, CI/CD) được học ở Module 22.

### A. Build Toolchain

- Preprocessor, compiler, assembler, linker.
- Object file, static library, ELF, HEX, BIN.
- `arm-none-eabi-gcc`, `objdump`, `nm`, `size`, `readelf`.
- Compiler flags: `-O0`, `-Og`, `-O2`, `-Os`, `-g`, `-Wall -Wextra -Werror`, `-mcpu`, `-mthumb`, `-mfloat-abi`.
- Makefile cơ bản, CMake + Ninja, toolchain file.

### B. Flash & Debug cơ bản

- SWD và ST-LINK onboard của board Nucleo.
- OpenOCD, STM32CubeProgrammer CLI.
- GDB: breakpoint, step, `info registers`, xem bộ nhớ bằng `x`, backtrace.
- Debug trong VS Code (Cortex-Debug) hoặc STM32CubeIDE.

### C. Unit Testing cơ bản

- Unit test trên host bằng Unity.
- Cấu trúc test: arrange – act – assert.
- Tách logic khỏi code phụ thuộc phần cứng để test được trên PC.

### D. Version Control

- Git: commit, branch, merge, `.gitignore` cho project embedded.
- Quy ước commit message, tag version.

### Lab

1. Build chương trình C cho PC bằng GCC, xem từng file trung gian.
2. Build firmware blink từ một project mẫu bằng CMake, nạp bằng OpenOCD. Startup code và linker script sẽ được tự viết ở Module 07.
3. Dùng GDB dừng chương trình, xem register và biến.
4. Viết 5 unit test cho một hàm C thuần, chạy bằng một lệnh.
5. Tạo một repo Git duy nhất cho toàn bộ chương trình học (portfolio, xem Phần IX).

## Module 01. Mathematics for Embedded Systems

> **Track:** Core · **Thời lượng:** ~20 giờ · **Tiên quyết:** —
>
> **Mục tiêu:**
> - Chuyển đổi giữa các hệ cơ số, biểu diễn số có dấu và fixed-point mà không cần công cụ.
> - Tính đúng prescaler, auto-reload và duty cycle cho một tần số clock cho trước.
> - Giải thích sampling và quantization để chuẩn bị cho ADC (Module 12) và DSP (Module 12A).
>
> **Deliverable & tiêu chí đạt:** thư viện bit manipulation và fixed-point (Q15, Q16.16) có unit test trên host; bảng tính timer cho ba tần số clock khác nhau, kiểm tra chéo bằng script Python.

### Kiến thức cốt lõi

- Number systems: Binary, Decimal, Hexadecimal.
- Signed / Unsigned representation.
- Two's Complement.
- Fixed-point và Floating-point.
- Boolean Algebra.
- Bitwise Operations.
- Boolean expressions và logic simplification.
- Basic Discrete Mathematics.
- Basic Signal Processing Mathematics (ứng dụng ở Module 12A).
- Sampling và Quantization.
- Timing calculations.
- Frequency, Period, Duty Cycle.

### Toán học cần nắm

- Đại số cơ bản.
- Hàm số và đồ thị.
- Lượng giác cơ bản.
- Đạo hàm, tích phân ở mức ứng dụng.
- Số phức và biểu diễn tín hiệu cơ bản.
- Xác suất và thống kê cơ bản cho xử lý dữ liệu cảm biến.

### Thực hành

- Xây dựng thư viện bit manipulation bằng C.
- Viết chương trình chuyển đổi Binary / Decimal / Hexadecimal.
- Xây dựng fixed-point arithmetic.
- Tính toán timer frequency và PWM duty cycle.

## Module 02. C Programming for Embedded Systems

> **Track:** Core · **Thời lượng:** ~70 giờ · **Tiên quyết:** Module 00, 01
>
> **Mục tiêu:**
> - Giải thích được mỗi biến trong chương trình nằm ở vùng nhớ nào, sống bao lâu và ai sở hữu nó.
> - Nhận ra và tránh các undefined behavior phổ biến: tràn số có dấu, strict aliasing, truy cập ngoài mảng.
> - Viết thư viện C độc lập, có unit test, qua được compiler warnings nghiêm ngặt và static analysis.
>
> **Deliverable & tiêu chí đạt:** xem mục Yêu cầu đầu ra ở cuối module.

Không học C theo kiểu lập trình ứng dụng thông thường. Phải học C dưới góc nhìn firmware và phần cứng.

### A. C Language Fundamentals

- Data Types.
- Variables và Constants.
- Operators.
- Control Flow.
- Functions.
- Arrays.
- Pointers.
- Structures.
- Unions.
- Enumerations.
- Strings.
- Function Pointers.

### B. Memory & Data Representation

- Stack và Heap.
- Static và Global Variables.
- Memory Layout.
- Pointer Arithmetic.
- Alignment và Padding.
- Endianness.
- Memory Allocation.
- Lifetime và Scope.
- Memory Ownership.

### C. Advanced C

- `const`, `volatile`, `static`, `extern`, `restrict`.
- Preprocessor và Macros.
- Header Guards.
- Bit-fields và giới hạn của chúng.
- Callback Mechanism (dựa trên function pointer ở phần A).
- Linkage và Translation Units.
- Undefined Behavior.
- Strict Aliasing.
- Integer Overflow.
- Compiler Optimization.
- C Standard: C99, C11, C17.

### D. Embedded C

- Memory-mapped I/O.
- Register manipulation.
- Bit masking.
- Atomicity [khái niệm].
- ISR-safe programming [khái niệm].
- Giới hạn của `volatile`: không đảm bảo atomicity và không đảm bảo thứ tự truy cập giữa các biến.
- Critical Sections [khái niệm].
- Shared Data Between ISR and Main Loop [khái niệm].

> Các mục [khái niệm] ở đây chỉ học ở mức hiểu vấn đề, trên mô hình giả lập. Phần triển khai trên phần cứng nằm ở Module 10.

### E. Coding Standards & Static Analysis

- MISRA C:2012/2023: mục đích, các nhóm rule chính, cách ghi deviation.
- SEI CERT C: các rule về integer, memory, string.
- Compiler warnings: `-Wall -Wextra -Wconversion -Wshadow -Werror`.
- Static analysis: cppcheck, clang-tidy; GCC `-fanalyzer` [Deep].
- Coding style và formatter (clang-format).
- Mocking/faking phần cứng (test seam; fake viết tay, FFF hoặc CMock).
- CI cơ bản: build host, unit test, static analysis, kiểm định dạng trên mỗi lần push.

### Bài thực hành

| Lab | Nội dung |
|---|---|
| 01 | Bit manipulation library |
| 02 | Ring buffer bằng C |
| 03 | Generic driver sử dụng function pointer |
| 04 | Memory pool allocator |
| 05 | Register simulation |
| 06 | UART packet parser |
| 07 | Circular DMA buffer processing simulation |
| 08 | Chạy cppcheck và clang-tidy trên Lab 01–07, xử lý toàn bộ cảnh báo |

Lab 02, 04, 06, 07 là **Iteration 1** (chạy trên host). Các module sau tích hợp chúng lên MCU (Iteration 2 ở Module 13 và 15) và tối ưu (Iteration 3 ở Module 18).

**Yêu cầu đầu ra:** Viết được một thư viện C độc lập, không phụ thuộc Arduino hoặc STM32 HAL, có unit test chạy trên host cho mọi hàm public và build không cảnh báo với `-Wall -Wextra -Werror`.

## Module 03. Digital Electronics

> **Track:** Core · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 01
>
> **Mục tiêu:**
> - Tính đúng điện trở pull-up, điện trở hạn dòng LED và điện trở base/gate cho transistor.
> - Đọc được schematic của board Nucleo.
> - Đo và giải thích dạng sóng số bằng logic analyzer và oscilloscope.
>
> **Deliverable & tiêu chí đạt:** báo cáo lab có tính toán linh kiện, ảnh chụp dạng sóng và thời gian dội của nút nhấn đo được trước và sau mạch chống dội.

### Kiến thức cốt lõi

- Voltage và Current.
- Resistance, Capacitance, Inductance.
- Ohm's Law.
- Kirchhoff's Laws.
- Pull-up và Pull-down.
- Open-drain và Push-pull.
- Logic Level.
- TTL và CMOS.
- Logic Gates.
- Flip-flops.
- Latches.
- Counters.
- Shift Registers.
- Multiplexers.
- Debouncing.
- Clock Signals.
- Propagation Delay.

### Kiến thức nâng cao

- Setup Time và Hold Time.
- Metastability.
- Clock Domain Crossing (CDC) [Awareness – chủ yếu gặp ở FPGA/ASIC; với MCU chỉ cần hiểu vì sao tín hiệu bất đồng bộ cần được đồng bộ].
- Synchronous và Asynchronous Logic.
- Signal Integrity.
- Grounding.
- Decoupling Capacitors.
- ESD Protection.

### Lab

- Thiết kế mạch nút nhấn chống dội.
- Điều khiển LED bằng transistor.
- Thiết kế mạch logic cơ bản.
- Đọc tín hiệu bằng Logic Analyzer.
- Quan sát tín hiệu UART/SPI trên Oscilloscope, dùng USB-UART adapter hoặc firmware mẫu làm nguồn tín hiệu (chưa cần tự viết driver).

## Module 04. Analog Electronics & Sensors

> **Track:** Core · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 03
>
> **Mục tiêu:**
> - Thiết kế voltage divider và bộ lọc RC phù hợp với trở kháng vào của ADC.
> - Đọc datasheet cảm biến: độ chính xác, offset, độ phi tuyến, nhiễu.
> - Đánh giá nhiễu tín hiệu bằng thống kê: trung bình, độ lệch chuẩn, histogram.
>
> **Deliverable & tiêu chí đạt:** mạch signal conditioning cho một cảm biến, có tính toán, mô phỏng (LTspice hoặc ngspice, tùy chọn) và số đo nhiễu trước/sau lọc.

### Kiến thức cốt lõi

- Analog Signal.
- Voltage Divider.
- RC Circuits.
- Op-Amp.
- Comparator.
- Voltage Reference.
- Low-pass và High-pass Filter.
- Active và Passive Filter.
- ADC Fundamentals.
- DAC Fundamentals.
- Sensor Characteristics.
- Noise và Interference.
- Signal Conditioning.

### Cảm biến

- Temperature.
- Pressure.
- Current.
- Voltage.
- Position.
- Encoder.
- IMU.
- Accelerometer.
- Gyroscope.
- Magnetic Sensor.

### Lab

- Đọc cảm biến analog.
- Thiết kế mạch lọc nhiễu.
- Đo dòng điện bằng shunt resistor.
- Thiết kế bộ chuyển đổi tín hiệu cảm biến.
- Thu thập và phân tích dữ liệu ADC.

**Kết quả giai đoạn 1:** Hiểu C, logic số, điện tử cơ bản và cách tín hiệu vật lý được đưa vào một hệ thống máy tính.

---

# PHẦN II – COMPUTER ARCHITECTURE & ARM CORTEX-M

**Module 05–08 | Nền tảng kiến trúc máy tính**

Đây là phần cực kỳ quan trọng. Nếu bỏ qua, người học thường chỉ biết sử dụng MCU mà không hiểu MCU thực sự hoạt động như thế nào.

## Module 05. Computer Architecture

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** Module 00, 02
>
> **Mục tiêu:**
> - Giải thích chu trình fetch – decode – execute và cơ chế memory-mapped I/O.
> - Đọc assembly do compiler sinh ra cho các cấu trúc C cơ bản (if, loop, function call).
> - Dùng GDB xem register và bộ nhớ (công cụ đã học ở Module 00).
>
> **Deliverable & tiêu chí đạt:** báo cáo phân tích assembly của 5 hàm C ở `-O0` và `-O2`, giải thích khác biệt.

### Kiến thức cốt lõi

- Von Neumann Architecture.
- Harvard Architecture.
- CPU Architecture.
- ALU.
- Control Unit.
- Registers.
- Instruction Cycle.
- Fetch – Decode – Execute.
- Memory Hierarchy.
- RAM, ROM, Flash.
- Cache.
- Memory Bus.
- Address Bus.
- Data Bus.
- Control Bus.
- Memory-mapped I/O.
- Interrupt-driven I/O.
- Polling I/O.

### Kiến thức nâng cao

- CPU Pipeline.
- Branch Prediction ở mức khái niệm.
- Cache Coherency [Awareness – học sâu ở Module 18].
- Memory Access Latency.
- Bus Arbitration.
- Memory Protection.

### Lab

- Viết chương trình C và phân tích assembly tương ứng.
- Sử dụng debugger để xem CPU registers.
- Phân tích memory map.
- Thực hành đọc/ghi một vùng nhớ giả lập thanh ghi.

## Module 06. ARM Architecture

> **Track:** Core · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 05
>
> **Mục tiêu:**
> - Giải thích vai trò từng register và nội dung stack frame khi vào và ra exception.
> - Đọc được assembly Thumb-2, viết hàm assembly đơn giản gọi được từ C.
> - Chọn được dòng Cortex-M phù hợp với một yêu cầu cho trước.
>
> **Deliverable & tiêu chí đạt:** sơ đồ stack frame khi xảy ra exception, xác minh bằng GDB; 3 hàm assembly có unit test gọi từ C.

**Trọng tâm: ARM Cortex-M**

### Kiến thức

- ARM Architecture Overview.
- RISC Architecture.
- ARM vs x86.
- ARM Instruction Set.
- Thumb / Thumb-2.
- General-purpose Registers.
- Special-purpose Registers.
- Program Counter (PC).
- Link Register (LR).
- Stack Pointer (SP).
- xPSR.
- MSP và PSP.
- Exception Model.
- Exception Entry và Return.
- Privileged và Unprivileged Modes.
- Memory Protection Unit (MPU).

### Các dòng Cortex-M cần nghiên cứu

| Core | Kiến trúc | Đặc điểm chính | Dòng STM32 tiêu biểu |
|---|---|---|---|
| Cortex-M0/M0+ | ARMv6-M | Tập lệnh tối giản, chi phí và công suất thấp, không có lệnh chia phần cứng | C0, F0, G0, L0 |
| Cortex-M3 | ARMv7-M | Thumb-2 đầy đủ, lệnh chia phần cứng, bit-banding | F1, F2, L1 |
| Cortex-M4 | ARMv7E-M | Lệnh DSP/SIMD, FPU single-precision tùy chọn (M4F) | F3, F4, G4, L4, WB |
| Cortex-M7 | ARMv7E-M | Pipeline 6 tầng superscalar, I/D-cache, TCM, FPU single/double tùy chọn | F7, H7 |
| Cortex-M23 | ARMv8-M Baseline | Kế thừa M0+, thêm TrustZone tùy chọn | Ít dùng trong STM32 |
| Cortex-M33 | ARMv8-M Mainline | DSP, FPU, TrustZone tùy chọn | L5, U5, H5, WBA |
| Cortex-M55 | ARMv8.1-M | Helium (MVE) cho DSP và ML | N6 |
| Cortex-M85 | ARMv8.1-M | Hiệu năng cao nhất dòng M, Helium, PACBTI | Tham khảo |

ST tiếp tục ra dòng chip mới; khi chọn chip cần tra lại trên st.com.

### Lab

- Đọc ARM assembly.
- Phân tích stack frame.
- Viết một số hàm assembly đơn giản.
- Phân tích exception entry/return.
- Thực hành debugger với Cortex-M.

## Module 07. Memory Architecture & Linker

> **Track:** Core · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 00, 06
>
> **Mục tiêu:**
> - Viết linker script và startup code tối thiểu để chip boot được mà không dùng file của ST.
> - Giải thích Reset_Handler: copy `.data`, xóa `.bss`, gọi `main`.
> - Đọc map file để biết từng hàm và biến nằm ở đâu, chiếm bao nhiêu bộ nhớ.
>
> **Deliverable & tiêu chí đạt:** firmware blink chạy bằng linker script và startup code tự viết; báo cáo map file chỉ ra 5 symbol lớn nhất và vị trí stack/heap.

Đây là module nhiều người học Embedded thường bỏ qua.

### Kiến thức cốt lõi

- Flash Memory.
- SRAM.
- CCM RAM.
- TCM.
- Memory Map.
- Vector Table.
- Stack.
- Heap.
- `.text`
- `.data`
- `.bss`
- `.rodata`
- Linker Script.
- Startup Code.
- Reset Handler.
- C Runtime Initialization.
- Section Placement.
- Memory Alignment.

### Kiến thức nâng cao

- Linker Symbols.
- Weak Symbols.
- Relocation.
- Scatter Loading.
- Boot Memory.
- Memory Protection.
- Flash Erase/Program.
- Flash Endurance.
- Dual-bank Flash.
- External Memory Interface.

### Lab

1. Viết linker script đơn giản.
2. Tự xây dựng startup code tối thiểu.
3. Quan sát vector table.
4. Thay đổi vị trí section trong Flash/SRAM.
5. Phân tích map file.
6. Kiểm tra stack và heap trên MCU.

## Module 08. STM32 Architecture & Hardware Fundamentals

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** Module 07
>
> **Mục tiêu:**
> - Vẽ được clock tree và memory map của STM32F446 từ Reference Manual.
> - Xác định bus, bit clock enable và địa chỉ base của mọi peripheral sẽ dùng.
> - Tìm và hiểu các errata liên quan đến các peripheral đó.
>
> **Deliverable & tiêu chí đạt:** sơ đồ clock tree; bảng peripheral – bus – địa chỉ base; tần số đo trên chân MCO khớp với tính toán.

Bắt đầu làm quen với STM32 ở mức kiến trúc.

### Kiến thức

- STM32 Product Families: mainstream (C0, F0, F1, F3, G0, G4), high-performance (F4, F7, H5, H7), ultra-low-power (L0, L4, U5), wireless (WB, WBA, WL) và các dòng mới như N6 (Cortex-M55, có NPU).
- Tiêu chí chọn chip: hiệu năng, ngoại vi, bộ nhớ, công suất, giá, vòng đời sản phẩm (ST longevity commitment).
- ARM Cortex-M integration.
- STM32 System Architecture.
- AHB / APB Bus.
- Clock Tree.
- Reset and Clock Control (RCC).
- Peripheral Clock.
- GPIO Architecture.
- Alternate Function.
- Interrupt Controller.
- NVIC.
- SysTick.
- DMA Controller.
- Memory Domains.
- Power Management (tổng quan; triển khai ở Module 18).
- Boot Configuration.
- System peripherals: RTC và backup domain, CRC unit, RNG, unique device ID (UID), option bytes, Readout Protection (RDP).

> **Lưu ý về IP ngoại vi:** các dòng STM32 dùng những phiên bản IP ngoại vi khác nhau. GPIO của F1 (CRL/CRH) khác các dòng sau. I2C của F1/F4 là IP thế hệ cũ, khác I2C của F0/G4/H7 (dùng thanh ghi TIMINGR). DMA của F4 dùng stream/channel cố định, còn G4/H7 dùng DMAMUX. Luôn đối chiếu Reference Manual của đúng dòng chip.

### Tài liệu bắt buộc

- STM32 Datasheet.
- STM32 Reference Manual.
- STM32 Programming Manual.
- ARM Cortex-M Technical Reference Manual.
- STM32 Errata Sheet.

### Lab

- Đọc và phân tích datasheet.
- Vẽ clock tree.
- Phân tích memory map.
- Xác định peripheral bus.
- Tìm GPIO register trong Reference Manual.
- Kiểm tra clock thực tế bằng MCO pin.

**Kết quả giai đoạn 2:** Có thể đọc hiểu cấu trúc một MCU ARM Cortex-M và giải thích được quá trình khởi động, tổ chức bộ nhớ, thực thi chương trình và giao tiếp với peripheral.

---

# PHẦN III – STM32 LOW-LEVEL & PERIPHERAL ENGINEERING

**Module 09–13B, gồm 11A và 12A | Giai đoạn thực hành phần cứng trọng tâm**

Đây là phần học STM32 chuyên sâu nhất ở mức phần cứng.

Các peripheral cốt lõi (GPIO, RCC, EXTI, Timer, DMA, ADC, UART, SPI, I2C, CAN) phải được triển khai theo ba cấp độ:

1. **Register Level:** Tự thao tác thanh ghi.
2. **LL/HAL:** Sử dụng thư viện ST.
3. **Driver Architecture:** Tự xây dựng driver có API độc lập.

Với các stack phức tạp (USB, Ethernet + LwIP, SDMMC + file system, QSPI memory-mapped) không yêu cầu tự viết từ thanh ghi: cần hiểu phần cứng bên dưới, tích hợp đúng thư viện/middleware và bọc sau interface sạch.

## Module 09. GPIO & Clock Configuration

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** Module 03, 08
>
> **Mục tiêu:**
> - Cấu hình PLL từ HSE lên tần số tối đa với flash wait state đúng.
> - Viết GPIO driver register-level có API độc lập với chip.
>
> **Deliverable & tiêu chí đạt:** GPIO và RCC driver register-level; tần số trên MCO khớp tính toán; unit test cho logic của driver bằng register giả lập.

- GPIO Input/Output.
- Push-pull.
- Open-drain.
- Pull-up / Pull-down.
- Alternate Function.
- GPIO Speed.
- GPIO Registers.
- RCC Configuration.
- Clock Source.
- HSE / HSI.
- PLL.
- System Clock.
- AHB / APB Prescalers.
- Clock Gating.
- Clock Security System.
- Flash wait states (latency) và voltage scaling khi tăng tần số.
- MCO để quan sát clock.

### Lab

- Blink LED bằng Register Level.
- Đọc nút nhấn bằng polling.
- So sánh ghi chân bằng `BSRR` và đọc-sửa-ghi `ODR` (ngắt GPIO làm ở Module 10).
- Điều khiển relay.
- Đo tần số clock thực tế.
- Tạo GPIO driver dùng chung cho nhiều project.

## Module 10. Interrupt & Exception Handling

> **Track:** Core · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 09
>
> **Mục tiêu:**
> - Cấu hình priority grouping và dự đoán đúng thứ tự xử lý khi nhiều ngắt xảy ra cùng lúc.
> - Bảo vệ dữ liệu dùng chung giữa ISR và main loop đúng cách.
> - Đọc CFSR, HFSR, MMFAR, BFAR và stacked PC để tìm nguyên nhân HardFault.
>
> **Deliverable & tiêu chí đạt:** module event flag ISR → main có test race condition; HardFault handler lưu stacked PC/LR và các fault status register vào RAM, đọc lại bằng GDB và chỉ ra đúng dòng code gây lỗi.

### Kiến thức cốt lõi

- Interrupt vs Polling.
- Hardware Interrupt.
- Software Interrupt.
- Exception.
- NVIC.
- Interrupt Priority.
- Preemption Priority.
- Subpriority.
- Priority Grouping.
- ISR.
- Interrupt Latency.
- Nested Interrupt.
- Critical Section.
- Shared Data.
- Race Condition.
- Reentrancy.
- Atomic Operations.

### Kiến thức nâng cao

- Tail Chaining.
- Late Arrival.
- PendSV.
- SVC.
- Fault Exceptions.
- HardFault.
- MemManage Fault.
- BusFault.
- UsageFault.
- Fault Diagnosis.

### Lab

- External interrupt.
- Timer interrupt.
- Nested interrupts.
- Tạo cơ chế event flag.
- Debug HardFault.
- Xây dựng ISR-to-main event communication.

## Module 11. Timer, PWM & Input Capture

> **Track:** Core · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 10
>
> **Mục tiêu:**
> - Tính và cấu hình PSC/ARR/CCR để đạt tần số và độ phân giải PWM yêu cầu.
> - Đo tần số và duty cycle bằng input capture, biết sai số của phép đo.
> - Tạo complementary PWM có dead-time đúng yêu cầu của gate driver.
>
> **Deliverable & tiêu chí đạt:** Timer/PWM driver register-level; bảng so sánh giá trị đo với giá trị tính; ảnh chụp dead-time trên oscilloscope.

- Basic Timer.
- General-purpose Timer.
- Advanced-control Timer.
- Prescaler.
- Auto-reload Register.
- Counter Mode.
- Input Capture.
- Output Compare.
- PWM Generation.
- One-pulse Mode.
- Encoder Mode.
- Dead-time Generation.
- Complementary PWM.
- Timer Synchronization.
- Trigger Controller.
- DMA with Timer (chi tiết DMA ở Module 11A).

### Lab

- Tạo PWM điều khiển động cơ.
- Đo tần số và duty cycle.
- Đọc encoder quadrature.
- Đo khoảng thời gian bằng Input Capture.
- Điều khiển servo.
- Tạo PWM đồng bộ nhiều kênh.
- Điều khiển motor bằng PWM và dead-time.

Đây là module đặc biệt quan trọng đối với hệ thống điều khiển động cơ BLDC, DC motor và robot.

## Module 11A. DMA Fundamentals

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** Module 10, 11
>
> **Mục tiêu:**
> - Giải thích DMA giải phóng CPU như thế nào và khi nào DMA không mang lại lợi ích.
> - Cấu hình DMA ở mức register cho các chiều memory-to-memory và peripheral/timer-triggered.
> - Xử lý đúng half-transfer và transfer-complete interrupt với circular buffer.
>
> **Deliverable & tiêu chí đạt:** DMA driver register-level có API start/stop/callback; báo cáo đo throughput DMA so với `memcpy`; circular buffer không mất dữ liệu.

Module này đặt DMA trước ADC và giao tiếp vì Module 12 và 13 đều cần DMA. Phần hiệu năng cao, cache và các domain của STM32H7 nằm ở Module 18.

### Kiến thức

- Vai trò của DMA, bus master, bus matrix.
- DMA trên F4: stream, channel, request mapping cố định.
- DMAMUX trên G4/H7 [so sánh].
- Chiều truyền: peripheral-to-memory, memory-to-peripheral, memory-to-memory. Trên F4 chỉ DMA2 hỗ trợ memory-to-memory.
- Data width, increment mode.
- FIFO, burst [Deep].
- Normal mode và Circular mode.
- Half-transfer, Transfer-complete, Transfer-error interrupt.
- Priority giữa các stream.
- Quyền sở hữu buffer giữa CPU và DMA.
- Vùng nhớ DMA truy cập được, ví dụ CCM RAM trên các chip F3/F4 có CCM không truy cập được bằng DMA.

### Lab

1. Copy memory-to-memory bằng DMA, so sánh thời gian với `memcpy` bằng DWT cycle counter.
2. Timer trigger DMA ghi bảng giá trị ra GPIO BSRR để tạo waveform, đo bằng logic analyzer.
3. Circular buffer với half/full-transfer interrupt, chứng minh không mất dữ liệu bằng pattern đếm tăng.
4. Gây lỗi transfer có chủ đích (địa chỉ không hợp lệ) và xử lý transfer error.

## Module 12. ADC, DAC & Analog Peripherals

> **Track:** Core · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 04, 11, 11A
>
> **Mục tiêu:**
> - Chọn sampling time phù hợp với trở kháng nguồn tín hiệu.
> - Lấy mẫu đều bằng ADC + timer trigger + DMA.
> - Đo nhiễu và đánh giá độ phân giải hiệu dụng của hệ thống.
>
> **Deliverable & tiêu chí đạt:** ADC driver lấy mẫu 3 kênh ở 10 kHz bằng timer trigger và DMA, không mất mẫu trong 10 phút; báo cáo nhiễu (độ lệch chuẩn, histogram).

- ADC Architecture.
- Resolution.
- Sampling Time.
- Conversion Time.
- Quantization Error.
- ADC Calibration.
- ADC Trigger.
- Scan Mode.
- Continuous Mode.
- Injected Conversion.
- Oversampling.
- DMA Acquisition.
- DAC.
- Analog Watchdog.
- Internal Temperature Sensor.
- VREFINT.
- Comparator.
- Operational Amplifier (tùy dòng MCU).

### Lab

- Đọc ADC một kênh.
- ADC nhiều kênh.
- ADC + Timer Trigger.
- ADC + DMA.
- Đo điện áp và dòng điện.
- Moving average đơn giản (bộ lọc số đầy đủ ở Module 12A).
- Đọc tín hiệu cảm biến và xử lý noise.

## Module 12A. Digital Signal Processing & Control for Embedded

> **Track:** Core · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 01, 11, 12
>
> **Mục tiêu:**
> - Thiết kế và triển khai bộ lọc FIR/IIR bằng fixed-point và floating-point, kiểm chứng đáp ứng tần số.
> - Triển khai PID rời rạc có anti-windup, chạy đúng chu kỳ cố định.
> - Hiểu nguyên lý điều khiển động cơ và FOC ở mức đủ để làm Project 04.
>
> **Deliverable & tiêu chí đạt:** thư viện filter và PID có unit test trên host, so với dữ liệu tham chiếu sinh bằng Python; đồ thị đáp ứng bước của vòng điều khiển tốc độ.

Module này cung cấp nền tảng cho lab lọc nhiễu (Module 12), điều khiển động cơ (Module 17, Project 04) và Robot DCU (Project 09).

### A. Digital Signal Processing

- Tín hiệu rời rạc, định lý lấy mẫu Nyquist, aliasing.
- Moving average, exponential moving average (EMA).
- Bộ lọc FIR và IIR, cấu trúc biquad.
- Đáp ứng biên độ, pha, group delay.
- Thiết kế bộ lọc bằng Python (SciPy) rồi chuyển hệ số sang C.
- Fixed-point Q15/Q31, saturation, scaling.
- CMSIS-DSP.
- Median filter, loại bỏ outlier cho dữ liệu cảm biến.
- FFT cơ bản [Deep].

### B. Control Fundamentals

- Hệ vòng hở và vòng kín.
- PID liên tục và rời rạc.
- Anti-windup, lọc thành phần D, bumpless transfer.
- Chọn tần số vòng điều khiển, ảnh hưởng của jitter.
- Cascade control: dòng → tốc độ → vị trí.
- Tuning thực nghiệm.
- Feedforward [Deep].

### C. Motor Control Concepts [Awareness, học sâu ở Project 04]

- Mô hình DC motor.
- BLDC: six-step commutation, Hall sensor.
- Clarke/Park transform, khái niệm FOC.
- Đo dòng pha đồng bộ với PWM.

### Lab

1. Thiết kế FIR/IIR bằng Python, triển khai fixed-point trên STM32, so sánh kết quả với Python trên cùng một bộ dữ liệu.
2. Đo thời gian thực thi bộ lọc: C thuần so với CMSIS-DSP.
3. PID điều khiển tốc độ DC motor với encoder (Module 11).
4. Quan sát ảnh hưởng của jitter chu kỳ điều khiển lên đáp ứng.

## Module 13. Serial & Industrial Fieldbus

> **Track:** Core · **Thời lượng:** ~80 giờ · **Tiên quyết:** Module 09, 10, 11A; học song song Module 15
>
> **Mục tiêu:**
> - Tự viết driver UART, SPI, I2C và CAN ở mức register, có timeout và xử lý lỗi.
> - Giải thích được mọi dạng sóng giao tiếp bắt bằng logic analyzer.
>
> **Deliverable & tiêu chí đạt:** xem bảng lab ở cuối module; mỗi lab có tiêu chí đạt riêng.

Học theo thứ tự A → E. USB, Ethernet và lưu trữ nằm ở Module 13B.

### A. UART / USART

- Asynchronous Serial.
- Baud Rate Generation.
- Frame Format.
- Parity.
- Oversampling.
- Interrupt Mode.
- DMA Mode.
- Idle Line Detection.
- Receiver Timeout.
- Error Handling.
- Circular Buffer.
- Packet Framing.

### B. RS-485 & Modbus RTU

- Lớp vật lý RS-485: tín hiệu vi sai, half-duplex.
- Transceiver, điều khiển DE/RE bằng GPIO hoặc bằng hardware DE của USART (có trên F0/G4/H7, không có trên F4).
- Termination, biasing (fail-safe), topology bus.
- Cách ly (isolation) [Deep].
- Modbus RTU: frame, địa chỉ, function code 03, 06, 16, CRC-16.
- Timing t3.5 và t1.5 ký tự.
- Master/slave, timeout, exception response.

### C. SPI

- SPI Master/Slave.
- CPOL / CPHA.
- Clock Phase.
- Clock Polarity.
- Full Duplex.
- Half Duplex.
- Chip Select.
- Multi-slave.
- DMA.
- SPI Timing.
- Error Handling.

### D. I2C

> Trên F446, I2C là IP thế hệ cũ: triển khai register-level khá phức tạp vì chuỗi xử lý cờ SB/ADDR/BTF và các errata liên quan. Nên đọc kỹ errata, sau đó làm lại trên G4 hoặc H7 (IP mới, cấu hình bằng TIMINGR) để so sánh.

- START / STOP.
- ACK / NACK.
- Addressing.
- Clock Stretching.
- Arbitration.
- Bus Recovery.
- Timing Configuration.
- I2C Interrupt.
- I2C DMA.
- Multi-master Concepts.

### E. CAN / FDCAN

- CAN Fundamentals.
- So sánh bxCAN (F4, chỉ CAN 2.0) và FDCAN (G4/H7, hỗ trợ CAN FD).
- CAN Frame.
- Arbitration.
- Bit Timing.
- Bit Stuffing.
- Acceptance Filter.
- Error Detection.
- Error Passive.
- Bus-off.
- CAN 2.0A/B.
- CAN FD.
- FDCAN Message RAM.
- FIFO và TX Queue.

### Bài thực hành xuyên suốt

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 01 | UART register-level driver | Chạy ở 115200–921600 baud; framing/overrun/noise error được phát hiện và đếm |
| 02 | UART DMA circular buffer + idle line detection | Nhận liên tục ở 921600 baud trong 1 giờ, không mất byte (kiểm tra bằng script Python) |
| 03 | RS-485 Modbus RTU slave | Đáp ứng đúng FC 03/06/16 với Modbus master trên PC; xử lý exception và timeout |
| 04 | SPI giao tiếp NOR Flash | Đọc JEDEC ID; erase/program/verify toàn chip; đo throughput |
| 05 | I2C giao tiếp IMU + bus recovery | Đọc IMU ở tần số cố định; tự phục hồi khi SDA bị kẹt giữa chừng |
| 06 | CAN node-to-node (bxCAN trên F446) | Hai node trao đổi dữ liệu, filter đúng ID, tự phục hồi sau bus-off |
| 07 | CAN FD (FDCAN trên H755 hoặc G474) | Data phase chạy bit rate cao hơn arbitration phase, xác minh bằng logic analyzer |

## Module 13B. High-Speed Connectivity & Non-Volatile Storage

> **Track:** Core · **Thời lượng:** ~60 giờ · **Tiên quyết:** Module 13, 14; học song song Module 15–16
>
> **Mục tiêu:**
> - Tích hợp middleware (USB device stack, LwIP, file system) và hiểu luồng dữ liệu bên dưới.
> - Lưu cấu hình chịu mất điện.

Đặt cạnh Module 13 vì cùng chủ đề, nhưng học ở đầu giai đoạn B, sau Module 14.

### A. USB

- USB Architecture.
- Host / Device.
- Endpoint.
- Control Transfer.
- Bulk Transfer.
- Interrupt Transfer.
- CDC.
- HID.
- MSC.
- USB PHY.
- Descriptor.

### B. Ethernet

- Ethernet MAC.
- PHY.
- RMII / MII.
- MDIO.
- DMA Descriptor.
- MAC Address.
- ARP.
- IPv4.
- UDP / TCP.
- LwIP.
- DHCP.
- Static IP.
- TCP Server / Client.

### C. External Memory & Non-volatile Storage

- Dùng Flash nội làm storage: sector/page, kích thước erase.
- EEPROM emulation, wear leveling.
- Lưu cấu hình và calibration an toàn khi mất điện: hai bản sao, version, CRC.
- SPI NOR Flash, I2C EEPROM.
- QSPI/OCTOSPI, memory-mapped mode [Deep].
- SD card qua SPI hoặc SDIO/SDMMC.
- File system: FatFS, LittleFS; khả năng chịu mất điện.

### Bài thực hành Module 13B

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 01 | USB CDC virtual COM | Enumerate trên Windows và Linux; truyền liên tục không lỗi |
| 02 | Ethernet TCP server (LwIP trên H755) | Phục vụ 10 client kết nối tuần tự, heap ổn định (không rò bộ nhớ) |
| 03 | Lưu cấu hình power-fail safe (Flash nội hoặc LittleFS) | Rút nguồn ngẫu nhiên 100 lần trong lúc ghi, cấu hình không bao giờ hỏng |
| 04 | Multi-protocol sensor gateway | Tích hợp ít nhất 3 giao thức, có log lỗi và counter |

**Kết quả giai đoạn 3:** Có thể tự triển khai driver cho các peripheral phổ biến, hiểu rõ đường đi của dữ liệu từ phần cứng đến firmware.

---

# PHẦN IV – FIRMWARE ENGINEERING & SOFTWARE ARCHITECTURE

**Module 14–17 | Từ lập trình MCU sang thiết kế firmware**

## Module 14. Firmware Architecture

> **Track:** Core · **Thời lượng:** ~43 giờ · **Tiên quyết:** Module 13
>
> **Mục tiêu:**
> - Thiết kế layered architecture có dependency một chiều: Application không phụ thuộc trực tiếp vào HAL hay register.
> - Port cùng một ứng dụng giữa hai dòng MCU khác nhau.
> - Viết BSP (Board Support Package) cho một board mới: bảng chân, clock, trạng thái an toàn lúc reset, test host.
> - Viết requirement và architecture document đủ để người khác hiểu hệ thống.
>
> **Deliverable & tiêu chí đạt:** cùng một application chạy trên NUCLEO-F446RE và NUCLEO-H755ZI-Q, chỉ khác BSP và driver; script kiểm tra tầng Application không include header HAL/CMSIS; architecture document.

### Kiến trúc phần mềm

- Super Loop Architecture.
- Event-driven Architecture.
- Interrupt-driven Architecture.
- Layered Architecture.
- HAL.
- BSP (Board Support Package).
- Device Drivers.
- Middleware.
- Application Layer.
- Hardware Abstraction.
- Dependency Inversion.
- Modular Programming.

### Design Patterns

- State Machine.
- Finite State Machine (FSM).
- Hierarchical State Machine.
- Observer Pattern.
- Command Pattern.
- Strategy Pattern.
- Producer-Consumer.
- Ring Buffer.
- Message Queue.
- Event Dispatcher.

### Lab

Xây dựng một firmware có cấu trúc:

```text
Firmware/
├── Core/
│   ├── Startup/
│   ├── System/
│   └── Interrupts/
│
├── BSP/
│   ├── GPIO/
│   ├── Clock/
│   └── Board/
│
├── Drivers/
│   ├── UART/
│   ├── SPI/
│   ├── I2C/
│   ├── CAN/
│   └── ADC/
│
├── Middleware/
│   ├── Protocol/
│   ├── RingBuffer/
│   └── Logger/
│
├── Application/
│   ├── StateMachine/
│   ├── Control/
│   └── Services/
│
└── Tests/
```

Mục tiêu là tạo kiến trúc có thể tái sử dụng trên STM32F4 và STM32H7. Application và Middleware không thay đổi; BSP thay đổi theo board; Driver phải viết lại một phần vì IP ngoại vi khác nhau (xem lưu ý ở Module 08). Đây là bài học về portability: interface của driver giữ nguyên, implementation thay đổi.

### Requirements, Documentation & Code Review

- Viết requirement đo được: functional, non-functional, timing, memory.
- Architecture document: block diagram, các tầng, interface, quyền sở hữu tài nguyên.
- Interface Control Document (ICD) cho giao tiếp với hệ thống khác.
- Doxygen cho API.
- Code review: checklist, pull request, review chéo với đồng nghiệp.
- Semantic versioning cho firmware.

## Module 15. Data Structures & Algorithms for Embedded

> **Track:** Core · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 02; học song song Module 13–14
>
> **Mục tiêu:**
> - Chọn cấu trúc dữ liệu theo worst-case time và bộ nhớ, không theo trường hợp trung bình.
> - Triển khai CRC đúng chuẩn, kiểm tra bằng test vector.
> - Đo WCET của code bằng DWT cycle counter.
>
> **Deliverable & tiêu chí đạt:** thư viện CRC-16/CRC-32 khớp test vector chuẩn; event queue zero-copy; bảng WCET đo được cho parser và dispatcher.

> Các lab trùng tên với Module 02 (packet parser, memory pool) là **Iteration 2**: chuyển từ bản chạy trên host sang tích hợp với ISR/DMA trên MCU, đo WCET và mức dùng bộ nhớ.

- Arrays.
- Linked Lists.
- Circular Buffers.
- Queues.
- Stacks.
- Hash Tables.
- Binary Trees.
- Priority Queues.
- Sorting.
- Searching.
- Finite State Machines.
- Parsing.
- CRC.
- Checksum.
- Data Serialization.
- Efficient Memory Usage.

### Kiến thức đặc thù

- Static Allocation.
- Dynamic Allocation.
- Memory Pool.
- Object Pool.
- Zero-copy.
- Lock-free Data Structures (nâng cao).
- Computational Complexity.
- Worst-case Execution Time (WCET).

### Lab

- UART packet parser.
- CAN message dispatcher.
- Memory pool.
- Event queue.
- Command parser.
- Binary protocol.

## Module 16. Real-Time Systems Fundamentals

> **Track:** Core · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 10, 14
>
> **Mục tiêu:**
> - Phân tích khả năng lập lịch (utilization bound, response-time analysis) cho một tập task.
> - Tự viết cooperative scheduler và fixed-priority scheduler đơn giản.
> - Đo latency và jitter thực tế, so sánh với phân tích.
>
> **Deliverable & tiêu chí đạt:** scheduler tự viết; báo cáo jitter đo bằng oscilloscope, so sánh với kết quả phân tích.

Phải hiểu Real-Time Systems trước khi học FreeRTOS.

### Kiến thức

- Real-Time Computing.
- Hard Real-Time.
- Soft Real-Time.
- Firm Real-Time.
- Determinism.
- Deadline.
- Latency.
- Jitter.
- Response Time.
- Worst-case Execution Time.
- Periodic Task.
- Aperiodic Task.
- Sporadic Task.
- Scheduling.
- Priority Inversion.
- Priority Inheritance.
- Resource Sharing.
- Deadlock.
- Livelock.
- Race Condition.

### Các thuật toán scheduling

- Round Robin.
- Fixed Priority Scheduling.
- Rate Monotonic Scheduling (RMS).
- Earliest Deadline First (EDF).
- Cooperative Scheduling.
- Preemptive Scheduling.

### Lab

- Xây dựng cooperative scheduler.
- Xây dựng fixed-priority scheduler đơn giản.
- Đo execution time.
- Đo interrupt latency.
- Phân tích deadline miss.
- Xây dựng ứng dụng periodic task.

## Module 17. FreeRTOS & RTOS Engineering

> **Track:** Core · **Thời lượng:** ~60 giờ · **Tiên quyết:** Module 16
>
> **Mục tiêu:**
> - Thiết kế task, priority và stack size có lý do.
> - Chọn đúng cơ chế giao tiếp giữa các task: notification, queue, semaphore, mutex, event group, stream buffer.
> - Phát hiện và xử lý priority inversion, stack overflow, deadlock.
>
> **Deliverable & tiêu chí đạt:** ứng dụng Super Loop được chuyển sang FreeRTOS, có bảng task (priority, chu kỳ, stack high-water mark đo được), chạy 24 giờ không lỗi.

### RTOS Fundamentals

- Kernel.
- Task.
- Thread.
- Context Switching.
- Scheduler.
- Task States.
- Task Priority.
- Stack Management.
- Tick Interrupt.
- Idle Task.

### FreeRTOS Core

- Task Creation.
- Task Notification.
- Queue.
- Semaphore.
- Mutex.
- Event Groups.
- Software Timer.
- Stream Buffer.
- Message Buffer.
- Static Allocation.
- Dynamic Allocation.
- Heap Management.
- Stack Overflow Detection.
- Tickless Idle.

### Advanced RTOS

- ISR-safe APIs.
- Critical Sections.
- Priority Inversion.
- Priority Inheritance.
- Task Watchdog.
- SMP Concepts.
- Memory Protection.
- Real-time Performance Analysis.

### Lab

1. Chuyển ứng dụng Super Loop sang FreeRTOS.
2. Thiết kế task cho nhiều cảm biến.
3. Giao tiếp giữa các task bằng Queue.
4. Xây dựng UART communication task.
5. CAN communication task.
6. Watchdog supervisor.
7. Phân tích stack usage.
8. Kiểm tra race condition.
9. Xây dựng ứng dụng điều khiển động cơ đa nhiệm (dùng PID từ Module 12A).

**Kết quả giai đoạn 4:** Có thể thiết kế firmware nhiều module, nhiều task, quản lý thời gian thực và tài nguyên có kiểm soát.

---

# PHẦN V – ADVANCED EMBEDDED SYSTEMS

**Module 18–21, gồm 18A và 20A | Kỹ thuật nâng cao**

## Module 18. High-Performance & Low-Power Embedded Systems

> **Track:** Advanced · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 07, 11A, 17
>
> **Mục tiêu:**
> - Thiết kế pipeline dữ liệu tốc độ cao không lỗi cache trên STM32H7.
> - Đặt buffer đúng vùng nhớ theo khả năng truy cập của từng DMA.
> - Thiết kế firmware low-power và đo được dòng tiêu thụ thực tế.
>
> **Deliverable & tiêu chí đạt:** pipeline thu dữ liệu trên H7 không lỗi cache (kiểm chứng bằng pattern test); báo cáo dòng tiêu thụ ở từng power mode, so với datasheet.

### A. High-Performance DMA

> DMA cơ bản đã học ở Module 11A. Phần này tập trung vào hiệu năng và hệ thống có cache.

- Double Buffering.
- Linked-list DMA (trên MCU hỗ trợ).
- Interrupt-driven DMA.
- Cache Coherency.
- Cache Invalidation.
- Cache Clean.
- MPU.
- Memory Alignment.
- Zero-copy Data Transfer.
- Bandwidth Analysis.

### B. Đặc biệt với STM32H7

- D1 / D2 / D3 Domains.
- AXI Bus.
- AHB Bus.
- DTCM.
- ITCM.
- SRAM.
- DMA1 / DMA2.
- BDMA.
- MDMA.
- Cache.
- Peripheral-to-memory accessibility.

### C. Low-Power Design

- Công suất tiêu thụ của MCU: dynamic power và static power.
- Power modes: Sleep, Stop (các mức), Standby, Shutdown (tùy dòng).
- Nguồn wakeup: EXTI, RTC, LPTIM, LPUART.
- Clock scaling, voltage scaling.
- Tắt clock peripheral không dùng; đưa GPIO không dùng về analog mode.
- Backup domain, RTC, backup SRAM.
- FreeRTOS tickless idle.
- Đo dòng tiêu thụ: ampe kế, shunt + oscilloscope, công cụ chuyên dụng như STM32CubeMonitor-Power hoặc Nordic PPK2.
- Ước lượng tuổi thọ pin.

> F446 đủ để học khái niệm low-power. Nếu sản phẩm thật sự chạy pin, nên làm thêm trên dòng U5 hoặc L4.

### Lab

- Double-buffered acquisition, đo CPU load.
- So sánh throughput SPI DMA ở các cấu hình burst/FIFO.
- Cache coherency debugging trên STM32H7.
- High-speed sensor acquisition.
- Đo dòng của board Nucleo ở Run, Sleep, Stop, Standby (dùng jumper đo IDD trên board).
- Thiết bị đọc cảm biến mỗi 10 giây, ngủ ở Stop mode giữa hai lần đọc; tính tuổi thọ pin.
- FreeRTOS tickless idle, so sánh dòng trung bình trước và sau.

## Module 18A. CANopen cho hệ thống nhúng

> **Track:** Advanced · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 13 (mục E), 14, 15
>
> **Mục tiêu:**
> - Hiểu CANopen (CiA 301) so với CAN thô, J1939, ISO-TP; biết khi nào nên dùng.
> - Đọc/viết object dictionary và EDS; mã hóa tay NMT, heartbeat, SDO, PDO, SYNC, EMCY.
> - Thiết kế PDO, tính tải bus, tích hợp stack vào firmware STM32, xử lý lỗi mạng.
>
> **Deliverable & tiêu chí đạt:** một node CANopen (OD + EDS khớp nhau, heartbeat, SDO, PDO, EMCY) điều khiển được từ master Python; tải bus tính và đo khớp ±10%; mất master đưa đầu ra về trạng thái an toàn.

Học ở giai đoạn B, **trước** nhánh CANopen của Module 19 (đặt cạnh Module 18 chỉ vì cùng thư mục Advanced).

- CANopen so với CAN thô, J1939, ISO-TP.
- Object dictionary, EDS/DCF, dải index.
- COB-ID định sẵn, NMT, heartbeat, boot-up.
- SDO: expedited, segmented, block; mã abort.
- PDO: mapping, transmission type, inhibit time, event timer; SYNC.
- EMCY, error register, bus-off.
- LSS (nhận biết), device profile CiA 401/402, CANopen FD [Awareness].
- Tích hợp stack (CANopenNode), tick, khóa OD, RTOS.

### Lab

- Giải mã tay log `candump`; OD + EDS; node có heartbeat và SDO.
- 2 TPDO + 2 RPDO, tính và đo tải bus.
- Heartbeat consumer + trạng thái an toàn; EMCY và phục hồi bus-off; lưu tham số chịu mất nguồn.

## Module 19. Bootloader & Firmware Update

> **Track:** Core · **Thời lượng:** ~55 giờ (UART ~45 + nhánh CANopen ~10) · **Tiên quyết:** Module 07, 13, 15; nhánh CANopen cần Module 18A
>
> **Mục tiêu:**
> - Thiết kế flash layout và firmware header.
> - Nhảy từ bootloader sang application đúng cách: VTOR, MSP, tắt ngắt và peripheral.
> - Thiết kế quy trình update fail-safe có rollback.
>
> **Deliverable & tiêu chí đạt:** bootloader update qua UART và qua CANopen (SDO block, `0x1F50`/`0x1F51`); rút nguồn ngẫu nhiên 50 lần trong lúc update, thiết bị luôn boot được vào một image hợp lệ; tải 64 KiB qua SDO block vẫn đúng khi mất 5% đoạn.

- MCU Boot Process.
- Boot ROM và ST system bootloader (AN2606).
- User Flash.
- Boot Configuration.
- Application Vector Table.
- Jump to Application.
- Stack Pointer Initialization.
- Firmware Image.
- Firmware Header.
- CRC.
- Image Validation.
- Flash Erase/Write.
- Firmware Versioning.
- A/B Firmware Slots.
- Recovery Mode.
- Fail-safe Update.
- Rollback.
- Secure Boot Concepts.

### Communication Bootloader

- UART Bootloader.
- CANopen Bootloader: SDO block download, đối tượng chương trình CiA 302-3 (`0x1F50`–`0x1F57`), vào bootloader từ app.
- USB Bootloader.
- Ethernet Bootloader.

### Advanced

> Phần security (authentication, digital signature, encryption, anti-rollback, root of trust) được dạy tập trung ở Module 23. Ở module này chỉ cần thiết kế bootloader **có sẵn chỗ** cho các bước đó: header có trường signature, version tăng đơn điệu, hàm verify có thể thay thế.

- Tham khảo: MCUboot, X-CUBE-SBSFU [Awareness].

### Lab

Xây dựng bootloader riêng cho STM32:

```text
STM32 Flash
│
├── Bootloader
│
├── Application A
│
├── Application B
│
├── Firmware Metadata
│
└── Configuration / Calibration
```

Có thể update firmware qua UART và CANopen, xác thực image, kiểm tra CRC và phục hồi khi update thất bại.

## Module 20. Embedded Communication Protocol Design

> **Track:** Advanced · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 13, 15
>
> **Mục tiêu:**
> - Viết protocol spec có framing, versioning và xử lý lỗi rõ ràng.
> - Viết parser chịu được dữ liệu rác và dữ liệu bị cắt.
> - Chạy cùng một protocol trên nhiều transport.
>
> **Deliverable & tiêu chí đạt:** protocol spec dạng tài liệu; implementation có fuzz test trên host; test chéo giữa UART và CAN.

Không chỉ sử dụng UART, CAN hay Ethernet, phải biết tự thiết kế protocol ở tầng ứng dụng.

### Kiến thức

- Layered Communication.
- Framing.
- Addressing.
- Message ID.
- Sequence Number.
- Acknowledgement.
- Timeout.
- Retransmission.
- Flow Control.
- Error Detection.
- CRC-16 / CRC-32.
- Endianness.
- Serialization.
- Protocol Versioning.
- Backward Compatibility.
- Fault Recovery.

### Lab

Thiết kế một giao thức truyền thông riêng:

```text
+--------+--------+--------+--------+---------+-------+
| SOF    | ID     | LEN    | SEQ    | PAYLOAD | CRC   |
+--------+--------+--------+--------+---------+-------+
```

Triển khai trên UART, CAN và Ethernet. Trên CAN, frame chỉ có 8 byte (64 byte với CAN FD) nên cần thêm tầng segmentation; tham khảo ISO-TP (ISO 15765-2).

## Module 20A. Connected Embedded & IIoT Communication

> **Track:** Elective · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 13B, 17, 20
>
> **Mục tiêu:**
> - Tách miền điều khiển thời gian thực khỏi miền mạng.
> - Kết nối MQTT trên TLS, chịu được mất mạng.

- Kiến trúc: MCU chạy stack, network co-processor, SoC không dây.
- MQTT: topic, QoS, retain, Last Will, keep-alive.
- TLS/mTLS: chứng chỉ, entropy, thời gian, RAM.
- BLE GATT [Awareness].
- Backoff có jitter, store-and-forward, OTA qua mạng.

## Module 21. Multi-core & Advanced MCU Architecture

> **Track:** Elective · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 17, 18
>
> **Mục tiêu:**
> - Phân chia công việc giữa M7 và M4 có lý do.
> - Truyền dữ liệu giữa hai core an toàn với cache, memory barrier và HSEM.
> - Debug đồng thời hai core.
>
> **Deliverable & tiêu chí đạt:** IPC có đo latency; test race condition giữa hai core chạy 24 giờ không lỗi.

Đây là phần dành cho dòng STM32H7 dual-core.

- Single-core vs Multi-core.
- Heterogeneous Processing.
- Cortex-M7 và Cortex-M4.
- Core Synchronization.
- Shared Memory.
- Inter-processor Communication (IPC).
- Hardware Semaphore (HSEM).
- Mailbox.
- Shared Data.
- Cache Coherency.
- Memory Barriers.
- Atomic Operations.
- Core Boot Sequence.
- Core Ownership.
- Interrupt Routing.
- Dual-core Debugging.

### Lab

- Chạy M7 và M4 trên STM32H755.
- M7 xử lý application/control.
- M4 xử lý acquisition/communication.
- Truyền dữ liệu qua shared memory.
- Đồng bộ bằng HSEM.
- Đánh giá độ trễ IPC.
- Phân tích race condition giữa hai core.

**Kết quả giai đoạn 5:** Có khả năng xây dựng hệ thống Embedded hiệu năng cao, firmware update an toàn, communication protocol riêng và xử lý đa lõi.

---

# PHẦN VI – INDUSTRIAL EMBEDDED PRODUCT ENGINEERING

**Module 22–24 | Định hướng sản phẩm thực tế**

Đây là giai đoạn chuyển từ kỹ năng phát triển firmware sang kỹ năng thiết kế một sản phẩm thương mại.

## Module 22. Embedded Debugging & Testing

> **Track:** Core · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 00, 10, 17
>
> **Mục tiêu:**
> - Tìm nguyên nhân HardFault, stack overflow, memory corruption từ dữ liệu fault và trace.
> - Dựng test tự động trên target (HIL) và chạy long-duration test.
> - Dựng CI pipeline chặn merge khi build, test hoặc static analysis lỗi.
>
> **Deliverable & tiêu chí đạt:** CI pipeline cho repo chương trình học; báo cáo phân tích 3 lỗi có chủ đích (HardFault, stack overflow, memory corruption).

> Debug cơ bản (GDB, breakpoint, nạp firmware) và unit test trên host đã học ở Module 00. Module này tập trung vào debug nâng cao, test trên target và tự động hóa.

### Debugging

- JTAG.
- SWD.
- ST-Link.
- GDB.
- OpenOCD.
- Breakpoints.
- Watchpoints.
- Memory Inspection.
- Register Inspection.
- Fault Analysis.
- HardFault Debugging.
- Trace.
- SWO.
- ITM.
- ETM (nếu phần cứng hỗ trợ).

### Testing

- Unit Testing.
- Integration Testing.
- Hardware-in-the-Loop (HIL).
- Software-in-the-Loop (SIL).
- Regression Testing.
- Boundary Testing.
- Stress Testing.
- Fault Injection.
- Long-duration Testing.
- Coverage Analysis.

### CI/CD

- Pipeline build firmware trên GitHub Actions hoặc GitLab CI, dùng Docker image chứa toolchain.
- Chạy unit test, static analysis (cppcheck, clang-tidy), kiểm tra kích thước binary trong CI.
- Tạo artifact có version và changelog.
- HIL trong CI bằng self-hosted runner nối với board thật [Deep].
- Post-mortem: lưu crash dump qua reset và giải mã bằng đúng file `.elf`.

### Tools

- STM32CubeIDE.
- STM32CubeProgrammer.
- VS Code.
- GCC ARM Embedded.
- CMake.
- Ninja.
- GDB.
- OpenOCD.
- Ceedling / Unity.
- GoogleTest (cho phần host-side).
- cppcheck, clang-tidy, clang-format.
- gcov/lcov.
- Docker.
- GitHub Actions / GitLab CI.
- Logic Analyzer.
- Oscilloscope.

### Lab

- Debug một lỗi HardFault có chủ đích.
- Phát hiện stack overflow.
- Phát hiện memory corruption.
- Viết unit test cho driver.
- Tạo test tự động qua UART.
- Kiểm thử firmware chạy liên tục 24–72 giờ.
- Dựng pipeline CI: build, unit test, static analysis, báo cáo kích thước binary.

## Module 23. Reliability, Safety & Security

> **Track:** Advanced · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 19, 22
>
> **Mục tiêu:**
> - Thiết kế safe state và chiến lược watchdog có lý do.
> - Thực hiện FMEA cho một board.
> - Ký và xác thực firmware image.
>
> **Deliverable & tiêu chí đạt:** FMEA cho board ở Module 24; bootloader của Project 06 có kiểm tra chữ ký số (ví dụ ECDSA P-256 bằng thư viện có sẵn như mbedTLS).

### Reliability Engineering

- Watchdog.
- Independent Watchdog (IWDG).
- Window Watchdog (WWDG).
- Brown-out Reset.
- Power-on Reset.
- Fault Detection.
- Fault Recovery.
- Redundancy.
- Error Handling.
- Safe State.
- Graceful Degradation.
- Fail-safe Design.
- Failure Mode and Effects Analysis (FMEA).

### EMC/EMI

- Conducted Emissions.
- Radiated Emissions.
- ESD.
- EFT/Burst.
- Surge.
- Grounding.
- Shielding.
- PCB Layout.
- Signal Integrity.
- Power Integrity.
- EMC Debugging.

### Security

- Secure Boot.
- Firmware Authentication.
- Cryptography Fundamentals.
- AES.
- SHA-256.
- HMAC.
- Digital Signature.
- Key Management.
- Debug Port Protection.
- Readout Protection (RDP) và option bytes của STM32.
- Secure Firmware Update.
- Anti-rollback.
- Root of Trust.
- Mã hóa firmware image.
- TrustZone trên Cortex-M33 (STM32L5/U5/H5) [Deep].
- Tham khảo: MCUboot, X-CUBE-SBSFU, TF-M [Awareness].

### Standards nên tìm hiểu

- IEC 61508 – Functional Safety.
- ISO 13849 – Safety of Machinery.
- IEC 62443 – Industrial Cybersecurity.
- ISO 26262 – Automotive Functional Safety.
- IEC 61000 – EMC.
- IEC 60204-1 – Electrical equipment of machines: stop category 0/1/2, emergency stop.
- ISO 10218 – Safety of industrial robots.
- IEC 60730 – Automatic electrical controls: yêu cầu software Class B cho thiết bị gia dụng. ST có thư viện self-test X-CUBE-CLASSB và X-CUBE-STL [Awareness].

Không cần học thuộc các tiêu chuẩn. Phải hiểu chúng giải quyết vấn đề gì, phạm vi áp dụng và cách chuyển yêu cầu thành thiết kế kỹ thuật.

## Module 24. PCB, Hardware Design & Production

> **Track:** Advanced · **Thời lượng:** ~80 giờ · **Tiên quyết:** Module 03, 04, 23
>
> **Mục tiêu:**
> - Thiết kế schematic và PCB cho một controller board.
> - Bring-up board theo quy trình có kiểm soát.
> - Xây dựng quy trình nạp firmware và test sản xuất.
>
> **Deliverable & tiêu chí đạt:** board rev A hoạt động; bring-up log; script production test; BOM có ghi chú derating.

> Nên bắt đầu schematic từ cuối Giai đoạn B, song song với Module 18–23: mỗi vòng đặt mạch, lắp ráp và sửa lỗi thường mất vài tuần.

### Hardware Design

- Schematic Design.
- Power Supply Design.
- DC-DC Converter.
- LDO.
- Protection Circuit.
- MOSFET Driver.
- Relay Driver.
- Motor Driver.
- Sensor Interface.
- Communication Interface.
- PCB Layout.
- Ground Plane.
- Power Plane.
- High-speed Signal Routing.
- Thermal Design.

### Hardware Bring-up

- Kiểm tra trước khi cấp nguồn: ngắn mạch giữa các rail nguồn và GND, chiều linh kiện.
- Cấp nguồn bằng bench supply có giới hạn dòng, tăng điện áp dần.
- Đo từng rail nguồn, ripple và dòng tĩnh.
- Kiểm tra clock (HSE, MCO), reset và kết nối SWD.
- Firmware bring-up: test từng peripheral bằng firmware test riêng.
- Ghi bring-up log và errata của board (rework, lỗi thiết kế).

### Production Engineering

- BOM Management.
- Component Selection.
- Derating.
- DFM.
- DFT.
- Programming Fixture.
- Production Test.
- Calibration.
- Serial Number.
- Firmware Version Tracking.
- Manufacturing Test Report.
- Field Diagnostics.
- Firmware OTA.

### Lab

Thiết kế một STM32-based controller board có:

- Nguồn đầu vào 24 V.
- Nguồn logic 5 V / 3.3 V.
- MCU STM32.
- CAN.
- RS485.
- UART.
- Ethernet (nếu MCU và thiết kế hỗ trợ).
- GPIO.
- ADC.
- Relay outputs.
- Watchdog.
- Debug interface.

Từ schematic, PCB, firmware, kiểm thử cho đến quy trình nạp firmware và kiểm tra sản phẩm.

---

# PHẦN VII – PROJECT-BASED LEARNING

Học Embedded mà không tự xây dựng sản phẩm thực tế thì rất dễ rơi vào tình trạng biết nhiều thuật ngữ nhưng không có năng lực triển khai.

Đề xuất 10 dự án theo độ khó tăng dần. Mỗi dự án phải sử dụng kiến thức của các module đã học. Bảng ánh xạ project – module tiên quyết nằm ở mục 1.4.

## Project 01 – Bare-metal STM32 Foundation

**Mục tiêu:** Hiểu MCU từ bên trong.  
**Mức độ:** Beginner.

- GPIO.
- RCC.
- Register.
- Interrupt.
- Timer.
- PWM.
- UART polling.
- UART interrupt.

**Điều kiện hoàn thành:** Không sử dụng HAL hoặc CubeMX để cấu hình peripheral.

**Tiên quyết:** Module 00, 07, 09, 10, 11, 13.A · **Giai đoạn:** A · **Track:** Core

**Tiêu chí nghiệm thu:**

- Build bằng CMake với startup code và linker script tự viết.
- Điều khiển LED và PWM bằng lệnh qua UART.
- Có README và unit test cho phần logic.

## Project 02 – Embedded Sensor Acquisition

**Mục tiêu:** Xây dựng hệ thống thu thập dữ liệu cảm biến.  
**Mức độ:** Beginner – Intermediate.

- Đọc ADC nhiều kênh.
- Đọc IMU qua I2C/SPI.
- DMA acquisition.
- Circular buffer.
- Digital filtering.
- Sensor calibration.
- UART telemetry.

**Tiên quyết:** Module 11A, 12, 12A, 13.C, 13.D · **Giai đoạn:** A · **Track:** Core

**Tiêu chí nghiệm thu:**

- Lấy mẫu ADC 3 kênh và IMU ở tần số cố định, không mất mẫu trong 1 giờ.
- Telemetry qua UART có CRC.
- Đồ thị dữ liệu trước và sau lọc, kèm số liệu nhiễu.

## Project 03 – Embedded Communication Gateway

**Mục tiêu:** Xây dựng gateway giao tiếp công nghiệp.  
**Mức độ:** Intermediate.

- CAN communication.
- RS485 Modbus RTU.
- UART command interface.
- Ethernet TCP server.
- Packet parser.
- CRC.
- Communication watchdog.
- Error recovery.

**Tiên quyết:** Module 13 (A, B, E), 13B.B, 14, 15 · **Giai đoạn:** B · **Track:** Core

**Tiêu chí nghiệm thu:**

- Chuyển tiếp dữ liệu giữa CAN, Modbus RTU và TCP.
- Ngắt rồi nối lại từng đường truyền, gateway tự phục hồi không cần reset.
- Có log lỗi và counter cho từng giao thức.

## Project 04 – BLDC Motor Control Interface

**Mục tiêu:** Phát triển bộ điều khiển giao tiếp và giám sát động cơ.  
**Mức độ:** Intermediate – Advanced.

- PWM generation.
- Encoder feedback.
- Current sensing.
- Speed measurement.
- CAN motor commands.
- Fault detection.
- Motor state machine.
- Emergency stop interface.

Giai đoạn này tập trung vào firmware và giao tiếp điều khiển, không bắt buộc tự triển khai thuật toán FOC ngay lập tức.

**Phần cứng gợi ý:** B-G431B-ESC1, hoặc NUCLEO-G474RE kèm board công suất phù hợp.

> ⚠ Làm việc với tầng công suất: dùng nguồn có giới hạn dòng, có nút dừng khẩn vật lý cắt nguồn công suất, cố định động cơ chắc chắn (xem mục An toàn phòng lab ở Phần VIII).

**Tiên quyết:** Module 11, 12A, 13.E, 14 · **Giai đoạn:** B · **Track:** Core

**Tiêu chí nghiệm thu:**

- Điều khiển tốc độ qua lệnh CAN; sai số xác lập nằm trong ngưỡng ghi ở requirement.
- Phát hiện quá dòng và chuyển về safe state trong thời gian xác định, có số đo.
- Emergency stop luôn được ưu tiên hơn mọi lệnh khác.

## Project 05 – FreeRTOS Industrial Controller

**Mục tiêu:** Firmware đa nhiệm có kiến trúc rõ ràng.  
**Mức độ:** Advanced.

Thiết kế các task:

- Sensor Task.
- Communication Task.
- Control Task.
- Monitoring Task.
- Logger Task.
- Watchdog Supervisor.

Phải có phân tích task priority, stack, deadline và khả năng phục hồi lỗi.

**Tiên quyết:** Module 17 · **Giai đoạn:** B · **Track:** Core

**Tiêu chí nghiệm thu:**

- Bảng phân tích task: chu kỳ, WCET đo được, priority, stack high-water mark.
- Chạy 72 giờ không reset ngoài ý muốn.
- Watchdog supervisor phát hiện task bị treo, kiểm chứng bằng fault injection.

## Project 06 – Custom Bootloader

**Mục tiêu:** Tự phát triển hệ thống nạp firmware.  
**Mức độ:** Advanced.

- Bootloader.
- Application partition.
- Firmware metadata.
- UART/CANopen firmware transfer.
- CRC verification.
- Version management.
- Rollback.
- Recovery mode.

**Tiên quyết:** Module 19 (nhánh CANopen cần thêm Module 18A) · **Giai đoạn:** B · **Track:** Core

**Tiêu chí nghiệm thu:**

- Update firmware qua UART và qua CANopen (SDO block).
- Rút nguồn ngẫu nhiên 50 lần trong lúc update, thiết bị luôn boot được vào một image hợp lệ.
- Image sai CRC hoặc có version cũ hơn bị từ chối.

## Project 07 – STM32H7 High-performance Data Acquisition

**Mục tiêu:** Làm chủ DMA, cache và memory architecture.  
**Mức độ:** Advanced.

- High-speed ADC acquisition.
- DMA circular/double buffering.
- Cache coherency.
- Memory placement.
- MPU configuration.
- Performance profiling.
- Zero-copy data pipeline.

**Tiên quyết:** Module 18 · **Giai đoạn:** C · **Track:** Elective

**Tiêu chí nghiệm thu:**

- Throughput đạt mục tiêu ghi ở requirement (ví dụ ADC ≥ 1 Msps liên tục).
- Không lỗi dữ liệu do cache, kiểm chứng bằng pattern test.
- Báo cáo CPU load và vị trí đặt từng buffer trong bộ nhớ.

## Project 08 – Dual-core STM32H755 System

**Mục tiêu:** Làm chủ kiến trúc đa lõi.  
**Mức độ:** Expert.

- M7 xử lý application.
- M4 xử lý acquisition.
- Shared memory.
- Inter-core communication.
- Synchronization.
- Fault isolation.

**Tiên quyết:** Module 21 · **Giai đoạn:** C · **Track:** Elective

**Tiêu chí nghiệm thu:**

- Đo được latency IPC giữa hai core.
- Một core gặp lỗi không làm core còn lại treo, kiểm chứng bằng fault injection.

## Project 09 – Industrial Robot DCU

**Mục tiêu:** Phát triển Distributed Control Unit.  
**Mức độ:** Expert.

- Quản lý 16 joint interfaces.
- CAN-FD communication.
- GPIO và relay.
- Lighting control.
- Sensor acquisition.
- Watchdog.
- Emergency stop interface.
- Fault monitoring.
- Firmware update.

**Spec gợi ý:** mỗi joint là một node CAN-FD (driver động cơ). DCU gửi lệnh và nhận trạng thái theo chu kỳ cố định, ví dụ 1 ms, ghi trong requirement. Có thể giả lập 16 joint bằng 1–2 board chạy nhiều node ảo. Emergency stop phần cứng theo IEC 60204-1 (stop category 0 hoặc 1), hoạt động độc lập với firmware.

**Tiên quyết:** Module 17, 20, 23 · **Giai đoạn:** C · **Track:** Advanced

**Tiêu chí nghiệm thu:**

- Có tính toán bus load CAN-FD và số đo thực tế, còn dư tối thiểu 30%.
- Mất kết nối với một joint được phát hiện trong thời gian xác định.
- Emergency stop cắt năng lượng ngay cả khi MCU bị treo.
- Firmware update qua CAN cho DCU (CANopen SDO block như Module 19, hoặc giao thức riêng của Module 20).

## Project 10 – Complete Embedded Product

**Mục tiêu:** Thiết kế một sản phẩm từ đầu đến cuối.

Yêu cầu:

- Hardware architecture.
- Schematic.
- PCB.
- BSP.
- Drivers.
- Middleware.
- Application.
- RTOS.
- Bootloader.
- Communication protocol.
- Testing.
- EMC preparation.
- Production programming.
- Technical documentation.

**Graduation Project:** Sản phẩm cuối cùng phải có thể bàn giao cho một đội kỹ thuật khác tiếp tục phát triển, không phụ thuộc vào người viết firmware ban đầu.

**Tiên quyết:** Module 24 và toàn bộ các module trước · **Giai đoạn:** C · **Track:** Advanced

**Tiêu chí nghiệm thu:**

- Một kỹ sư chưa tham gia dự án clone repo, build sạch qua CI, nạp board, chạy test và tự thêm một tính năng nhỏ chỉ dựa vào tài liệu, trong thời gian giới hạn (ví dụ 2 ngày làm việc).
- Bộ tài liệu gồm: requirement, architecture document, ICD, test report, bring-up log, production test procedure.

---

# PHẦN VIII – STM32 HARDWARE & SOFTWARE ECOSYSTEM

## 1. Phần cứng thực hành

Không cần mua quá nhiều board. Một hệ sinh thái nhỏ nhưng đủ khả năng đi hết chương trình sẽ hiệu quả hơn.

### STM32 NUCLEO-F446RE – Main Learning Board

- Cortex-M4.
- GPIO, Timer, ADC.
- UART, SPI, I2C.
- 2 × bxCAN (CAN 2.0, không hỗ trợ CAN FD), cần CAN transceiver ngoài.
- USB OTG FS, QSPI, SDIO.
- Có ST-LINK/V2-1 onboard, không cần debugger rời.
- Thích hợp học Register Level, HAL và FreeRTOS.

### STM32 NUCLEO-H755ZI-Q – Advanced Learning Board

- Dual-core Cortex-M7/M4.
- FDCAN.
- Ethernet MAC, có sẵn PHY và cổng RJ45 trên board.
- DMA và cache.
- Có ST-LINK/V3 onboard.
- Phân tích memory architecture.
- Multi-core IPC.

### STM32 NUCLEO-G474RE – Motor Control & FDCAN Board (khuyến nghị thêm)

- Cortex-M4 170 MHz, FPU.
- 3 × FDCAN (CAN FD).
- HRTIM, advanced timer cho motor control.
- 5 ADC, OPAMP và comparator tích hợp.
- Giá thấp; phù hợp Module 11, 12A và Project 04. Dùng để so sánh IP ngoại vi thế hệ mới (I2C, DMAMUX) với F446.

### B-G431B-ESC1 – BLDC ESC Board (tùy chọn cho Project 04)

- STM32G431 kèm tầng công suất 3 pha.
- Phù hợp để thử six-step và FOC mà chưa cần tự thiết kế board công suất.

### ST-LINK V3 (debugger rời)

- Các board Nucleo đã có ST-LINK onboard; debugger rời chỉ cần cho board tự thiết kế ở Module 24.

- Debug và programming.
- SWD/JTAG.
- Debug firmware.
- Kết hợp GDB/OpenOCD.

### Thiết bị đo

| Thiết bị | Thông số tối thiểu gợi ý | Dùng cho |
|---|---|---|
| Đồng hồ vạn năng | True RMS, đo được dòng mA | Mọi module |
| Bench power supply | 0–30 V, ≥ 3 A, giới hạn dòng được | Module 03–04, 11, 18, 24, Project 04 |
| Logic analyzer | ≥ 8 kênh, ≥ 24 MHz (tốt hơn ≥ 100 MHz) | UART, SPI, I2C, CAN, đo timing |
| Oscilloscope | ≥ 2 kênh, ≥ 50–100 MHz | Tín hiệu analog, PWM, dead-time, ripple |
| Dụng cụ hàn, kính lúp | — | Module 24 |

Ứng dụng:

- Quan sát UART/SPI/I2C/CAN.
- Đo PWM.
- Đo timing.
- Debug tín hiệu vật lý.

### Thiết bị ngoại vi nên có

- IMU.
- Encoder.
- ADC sensor.
- SPI Flash.
- I2C EEPROM.
- CAN Transceiver.
- RS485 Transceiver.
- Ethernet: dùng PHY có sẵn trên NUCLEO-H755ZI-Q.
- USB-UART adapter 3.3 V.
- USB-CAN adapter cho PC.
- USB-RS485 adapter.
- Module microSD.
- Relay và MOSFET driver.
- DC motor và BLDC test setup.

### An toàn phòng lab

- Luôn cấp nguồn thử nghiệm bằng bench supply có giới hạn dòng; tăng điện áp dần khi bring-up.
- Động cơ và tầng công suất: có nút dừng khẩn vật lý cắt nguồn công suất, cố định động cơ chắc chắn, không chạm vào trục đang quay.
- Oscilloscope: ground của probe thường nối với đất của lưới điện qua dây PE. Không kẹp ground probe vào điểm không cùng điện thế đất (high-side, mạch không cách ly); dùng differential probe hoặc nguồn cách ly.
- Nguồn 24 V và pin LiPo: có cầu chì, tránh ngắn mạch, sạc pin bằng bộ sạc chuyên dụng.
- Không làm việc với điện lưới 230 V AC trong chương trình này nếu không có người hướng dẫn và thiết bị cách ly.

## 2. Software Development Stack

| Công cụ | Vai trò |
|---|---|
| STM32CubeIDE | IDE, debug, build |
| STM32CubeMX | Clock và peripheral configuration |
| STM32 HAL/LL | Hardware abstraction |
| GCC ARM Embedded | Compiler |
| GDB | Debugger |
| OpenOCD | Debug server |
| CMake | Build system |
| Ninja | Build execution |
| VS Code | Code editor |
| Git | Version control |
| Unity/Ceedling | Unit testing |
| Doxygen | Documentation |
| Python | Automation và testing |
| cppcheck / clang-tidy | Static analysis |
| clang-format | Coding style |
| Docker | Môi trường build tái lập được |
| GitHub Actions / GitLab CI | CI/CD |

**Nguyên tắc:** Không nên phụ thuộc hoàn toàn vào STM32CubeIDE. Phải có khả năng build firmware bằng command line và CI/CD.

---

# PHẦN IX – PHƯƠNG PHÁP HỌC VÀ ĐÁNH GIÁ

## 1. Quy trình học một kiến thức

Áp dụng quy trình 6 bước ở mục 1.2 (Understand → Read the Datasheet → Build from Scratch → Debug & Observe → Compare → Engineer) cho mọi chủ đề quan trọng.

## 2. Tiêu chuẩn đánh giá

| Cấp độ | Năng lực |
|---|---|
| L1 – Understand | Giải thích được nguyên lý |
| L2 – Implement | Tự viết được code |
| L3 – Debug | Tìm và xử lý được lỗi |
| L4 – Engineer | Thiết kế thành phần có thể tái sử dụng và triển khai thực tế |

Không chuyển sang module tiếp theo chỉ vì đã hoàn thành bài học. Phải đạt tối thiểu L3 ở các module nền tảng và L4 ở các module trọng tâm.

Các module trọng tâm (yêu cầu L4): 02, 07, 10, 11A, 13, 14, 17, 19.

### Tiêu chí đạt của một lab

Mỗi lab phải có tiêu chí **đo được**; "chạy được" không phải là tiêu chí. Mẫu cho UART DMA driver:

| Thành phần | Ví dụ |
|---|---|
| Chức năng | Gửi và nhận frame có độ dài thay đổi |
| Hiệu năng | 921600 baud liên tục trong 1 giờ, không mất byte |
| Đo đạc | CPU load đo bằng GPIO toggle hoặc DWT cycle counter |
| Xử lý lỗi | Phát hiện framing/overrun/noise error, có counter |
| Test | Unit test cho ring buffer trên host; script Python test trên target |
| Tài liệu | README mô tả API, giới hạn và cách test |

### Placement test

Người đã có kinh nghiệm có thể bỏ qua Module 01–04 nếu đạt bài kiểm tra đầu vào:

- Viết ring buffer có unit test trong 2 giờ.
- Giải thích kết quả của một đoạn code có `volatile`, integer promotion và pointer arithmetic.
- Tính điện trở cho LED và transistor; đọc schematic của một board Nucleo.
- Đo và giải thích dạng sóng UART trên logic analyzer.

### Portfolio

Mỗi người học duy trì một repo Git duy nhất cho toàn chương trình. Mỗi lab là một thư mục có README, kết quả đo và ảnh chụp dạng sóng. Khi kết thúc, repo này là bằng chứng năng lực, có giá trị hơn chứng chỉ.

## 3. Tài liệu và nguồn học chính thống

### Sách tham khảo

1. **The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors** – Joseph Yiu.  
   Kiến trúc ARM Cortex-M, exception, interrupt, memory.

2. **Making Embedded Systems** – Elecia White.  
   Tư duy thiết kế hệ thống nhúng và engineering practice.

3. **Embedded Systems: Introduction to ARM Cortex-M Microcontrollers** – Jonathan W. Valvano.  
   Kiến thức MCU, ARM và thực hành.

4. **Mastering the FreeRTOS Real Time Kernel** – Richard Barry.  
   RTOS, scheduling, synchronization và task management.

5. **Test-Driven Development for Embedded C** – James W. Grenning.
   TDD, unit test và tách phụ thuộc phần cứng (Module 00, 02, 22).

6. **Mastering STM32** – Carmine Noviello.
   STM32 với CubeMX/HAL, dùng cho bước Compare.

7. **Better Embedded System Software** – Philip Koopman.
   Reliability, real-time, watchdog, code review.

8. **Embedded Software Design** – Jacob Beningo.
   Kiến trúc firmware hiện đại, CI/CD và DevOps cho embedded.

9. **The Definitive Guide to ARM Cortex-M23 and Cortex-M33 Processors** – Joseph Yiu.
   ARMv8-M và TrustZone.

10. **The Art of Electronics** – Paul Horowitz, Winfield Hill.
    Điện tử cho Module 03, 04, 24.

### Tài liệu kỹ thuật

- STMicroelectronics: https://www.st.com/
- STM32CubeIDE: https://www.st.com/en/development-tools/stm32cubeide.html
- STM32CubeMX: https://www.st.com/en/development-tools/stm32cubemx.html
- ARM Developer Documentation: https://developer.arm.com/documentation/
- FreeRTOS Documentation: https://www.freertos.org/Documentation/RTOS_book.html
- GCC Documentation: https://gcc.gnu.org/onlinedocs/
- Memfault Interrupt Blog: https://interrupt.memfault.com/
- MISRA: https://misra.org.uk/

### Application note của ST nên đọc

- AN2606 – STM32 microcontroller system memory boot mode.
- AN2867 – Oscillator design guide (HSE).
- AN4013 – STM32 cross-series timer overview.
- AN4031 – DMA controller trên STM32F2/F4/F7.
- AN4838 – Memory Protection Unit trên STM32.
- AN4839 – Level 1 cache trên STM32F7/H7.

Tên tài liệu có thể thay đổi giữa các phiên bản; tra theo mã AN trên st.com.

---

# PHẦN X – LỘ TRÌNH TRIỂN KHAI

## 1. Khối lượng

Tổng khối lượng ước tính: khoảng **1.200 giờ cho module và 600 giờ cho project, tổng cộng khoảng 1.800 giờ**. Ước tính dành cho người đã biết lập trình cơ bản; người chưa có nền điện tử nên cộng thêm 20–30% cho Phần I.

| Nhịp học | Thời gian ước tính |
|---|---|
| 15 giờ/tuần | ~28 tháng |
| 20 giờ/tuần | ~20 tháng |
| Toàn thời gian (40 giờ/tuần) | ~10 tháng |

Bỏ phần Elective (Module 20A, 21, Project 07, 08) giúp rút ngắn khoảng 2–3 tháng ở nhịp 15 giờ/tuần.

## 2. Ba giai đoạn

| Giai đoạn | Module | Project | Khối lượng |
|---|---|---|---|
| A – Foundation & Peripheral | 00–13 (gồm 11A, 12A) | P01, P02 | ~640 giờ |
| B – Firmware Engineering | 13B, 14, 15, 16, 17, 18A, 19, 22 | P03, P04, P05, P06 | ~580 giờ |
| C – Advanced & Product | 18, 20, 23, 24; Elective: 20A, 21 | P09, P10; Elective: P07, P08 | ~560 giờ |

## 3. Lịch tham khảo (15 giờ/tuần)

| Tháng | Module | Project | Kết quả |
|---|---|---|---|
| 1 | 00, 01 | — | Toolchain, Git, unit test, toán |
| 2–4 | 02, 03, 04 | — | C cho embedded, điện tử |
| 5–6 | 05, 06, 07, 08 | — | Kiến trúc máy tính, ARM, linker, STM32 |
| 7–8 | 09, 10, 11, 11A | Bắt đầu P01 | GPIO, clock, ngắt, timer, DMA |
| 9–11 | 12, 12A, 13 (15 song song) | P01, P02 | ADC, DSP & control, giao tiếp |
| 12–14 | 14, 13B, 15, 16 | P03 | Kiến trúc firmware, real-time |
| 15–17 | 17, 22 | P04, P05 | FreeRTOS, debug/test nâng cao, CI |
| 18–19 | 18A, 19 | P06; bắt đầu schematic Module 24 | CANopen, bootloader (UART và CANopen) |
| 20–22 | 18, 20, 23 (Elective: 20A, 21) | Elective: P07, P08 | Hiệu năng, low-power, protocol, safety, security |
| 23–28 | 24 | P09, P10 | Board, sản xuất, graduation |

Lịch chỉ là ước lượng. Tiến độ thực tế do tiêu chí đạt L3/L4 quyết định (Phần IX). Các project được thực hiện xen kẽ, không chờ học xong toàn bộ lý thuyết mới bắt đầu thực hành.

---

# PHẦN XI – TIÊU CHUẨN ĐẦU RA

Sau khi hoàn thành chương trình, người học cần đạt được những năng lực sau.

## A. Core Engineering

- [ ] Thành thạo Embedded C và quản lý bộ nhớ.
- [ ] Hiểu CPU, ARM Cortex-M và memory architecture.
- [ ] Đọc và phân tích datasheet/reference manual.
- [ ] Hiểu điện tử số, analog và sensor interface.
- [ ] Build, debug và test firmware bằng command line; áp dụng coding standard và static analysis.

## B. MCU & Firmware

- [ ] Viết firmware Register Level.
- [ ] Xây dựng driver GPIO, Timer, ADC, UART, SPI, I2C, CAN.
- [ ] Làm chủ DMA và interrupt.
- [ ] Thiết kế firmware architecture và state machine.
- [ ] Triển khai RS-485/Modbus RTU và lưu trữ dữ liệu an toàn khi mất điện.
- [ ] Triển khai bộ lọc số và vòng điều khiển PID trên MCU.

## C. Advanced Systems

- [ ] Xây dựng hệ thống FreeRTOS.
- [ ] Phân tích timing và real-time constraints.
- [ ] Thiết kế bootloader và firmware update.
- [ ] Làm chủ cache, MPU và multi-core STM32H7.
- [ ] Thiết kế firmware low-power và đo được dòng tiêu thụ.

## D. Product Engineering

- [ ] Debug HardFault và memory corruption.
- [ ] Viết unit/integration tests.
- [ ] Thiết kế giao tiếp và fault recovery.
- [ ] Thiết kế PCB, bring-up, kiểm thử và đưa sản phẩm vào sản xuất.
- [ ] Dựng CI/CD cho firmware.

---

# PHẦN XII – NGUYÊN TẮC PHÁT TRIỂN CURRICULUM

Không biến chương trình này thành một khóa học STM32 HAL. STM32 chỉ là phương tiện để nghiên cứu những nguyên lý Embedded Systems có tính phổ quát.

## 1. Nguyên tắc cốt lõi

### 1.1. Hardware-first

Mọi vấn đề đều phải truy về phần cứng.

Ví dụ: Nếu UART mất dữ liệu, không chỉ sửa code mà phải kiểm tra:

- Baud rate.
- Clock.
- Interrupt latency.
- DMA.
- Buffer.
- Tín hiệu điện.

### 1.2. Build-from-scratch

Mỗi thành phần quan trọng phải có ít nhất một lần tự triển khai:

- GPIO.
- Timer.
- UART.
- Ring Buffer.
- Scheduler.
- Bootloader.
- Protocol Parser.

### 1.3. Production-oriented

Không dừng lại ở việc chạy được. Phải quan tâm đến:

- Khả năng bảo trì.
- Kiểm thử.
- Phục hồi lỗi.
- EMC.
- An toàn.
- Sản xuất.

## 2. Cấu trúc bộ tài liệu giảng dạy

Đề xuất tổ chức curriculum thành các tài liệu:

```text
Embedded-Systems-Master-Curriculum/
│
├── 00-Curriculum-Overview.md
├── 00-Dependency-Map.md
│
├── 01-Engineering-Fundamentals/
│   ├── 00-Toolchain-Debug-Test-Workflow.md
│   ├── 01-Mathematics-for-Embedded.md
│   ├── 02-C-Programming-for-Embedded.md
│   ├── 03-Digital-Electronics.md
│   └── 04-Analog-Electronics-and-Sensors.md
│
├── 02-Computer-Architecture-and-ARM/
│   ├── 05-Computer-Architecture.md
│   ├── 06-ARM-Cortex-M.md
│   ├── 07-Memory-and-Linker.md
│   └── 08-STM32-Architecture.md
│
├── 03-STM32-Low-Level/
│   ├── 09-GPIO-and-Clock.md
│   ├── 10-Interrupt-and-Exception.md
│   ├── 11-Timer-PWM-and-Encoder.md
│   ├── 11A-DMA-Fundamentals.md
│   ├── 12-ADC-DAC-and-Analog.md
│   ├── 12A-DSP-and-Control.md
│   ├── 13-Serial-and-Fieldbus.md
│   └── 13B-Connectivity-and-Storage.md
│
├── 04-Firmware-Engineering/
│   ├── 14-Firmware-Architecture.md
│   ├── 15-Data-Structures-and-Algorithms.md
│   ├── 16-Real-Time-Systems.md
│   └── 17-FreeRTOS.md
│
├── 05-Advanced-Embedded/
│   ├── 18-High-Performance-and-Low-Power.md
│   ├── 18A-CANopen-for-Embedded.md
│   ├── 19-Bootloader-and-Firmware-Update.md
│   ├── 20-Communication-Protocol-Design.md
│   ├── 20A-Connected-Embedded-and-IIoT.md
│   └── 21-Multi-Core-STM32.md
│
├── 06-Industrial-Product-Engineering/
│   ├── 22-Debugging-and-Testing.md
│   ├── 23-Reliability-Safety-and-Security.md
│   └── 24-PCB-and-Production.md
│
├── 07-Project-Laboratory/
│   ├── Project-01-Bare-Metal-Foundation.md
│   ├── Project-02-Sensor-Acquisition.md
│   ├── Project-03-Communication-Gateway.md
│   ├── Project-04-BLDC-Interface.md
│   ├── Project-05-FreeRTOS-Controller.md
│   ├── Project-06-Bootloader.md
│   ├── Project-07-STM32H7-Data-Acquisition.md
│   ├── Project-08-Dual-Core-STM32H755.md
│   ├── Project-09-Robot-DCU.md
│   └── Project-10-Complete-Embedded-Product.md
│
├── 08-Reference-Library/
│   ├── Books.md
│   ├── ST-Documentation.md
│   ├── ARM-Documentation.md
│   ├── Standards.md
│   ├── Tools.md
│   └── Lab-Safety.md
│
├── labs/          # hướng dẫn lab, mã nền, lời giải (module-XX/)
├── starter/       # toolchain file, project unit test mẫu
├── templates/     # mẫu module và báo cáo lab
└── tools/         # env.ps1, check_labs.py, size_check.py (CI), ab_update_sim.py, canopen_sdo_sim.py (Module 19)
```

## 3. Template chuẩn cho mỗi module

Mỗi module khi phát triển thành giáo trình chi tiết cần có:

0. Module Info – Track, thời lượng, tiên quyết, deliverable (như khối thông tin ở đầu mỗi module trong tài liệu này).
1. Learning Objectives – Mục tiêu học tập.
2. Prerequisites – Kiến thức cần có trước.
3. Core Theory – Lý thuyết nền tảng.
4. Deep Dive – Phân tích chuyên sâu.
5. STM32 Implementation – Code thực hành.
6. Register-level Implementation – Source code tự viết.
7. HAL/LL Comparison – So sánh với thư viện ST.
8. Laboratory Exercises – Bài tập thực hành.
9. Engineering Challenges – Bài toán khó.
10. Assessment – Tiêu chí đạt đo được (xem mẫu ở Phần IX).

---

## Kết luận

Nên ưu tiên xây dựng thật sâu Module 00–13 (gồm 11A và 12A) trước. Đây là nền móng quyết định năng lực của một Embedded Engineer.

Khi đã hiểu chắc C, kiến trúc ARM, memory, interrupt, timer, DMA và peripheral, việc học FreeRTOS, bootloader, multi-core hay thiết kế DCU sẽ trở nên dễ dàng và có chiều sâu hơn rất nhiều.

**Triết lý cuối cùng:**

> You don't truly understand an embedded system until you can explain its hardware, implement its firmware, debug its failures, and engineer it into a reliable product.
