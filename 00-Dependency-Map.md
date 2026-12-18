# Sơ đồ phụ thuộc giữa các module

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

**Đường găng (critical path):** 00 → 02 → 05 → 06 → 07 → 08 → 09 → 10 → 11 → 11A → 13 → 14 → 16 → 17 → 22 → 23 → 24. Chậm ở bất kỳ module nào trên đường này sẽ làm chậm toàn bộ chương trình. Module 15 nên học song song với Module 13–14. Module 18A (CANopen) nằm ở thư mục Advanced nhưng học ở giai đoạn B, sau 14 và trước nhánh CANopen của Module 19; mũi tên nét đứt 18A → 19 nghĩa là phần UART của 19 học được không cần 18A.

**Ánh xạ project – module tiên quyết:**

| Project | Module tiên quyết | Giai đoạn | Track |
|---|---|---|---|
| P01 – Bare-metal Foundation | 00, 07, 09, 10, 11, 13.A | A | Core |
| P02 – Sensor Acquisition | 11A, 12, 12A, 13.C, 13.D | A | Core |
| P03 – Communication Gateway | 13 (A, B, E), 13B.B, 14, 15 | B | Core |
| P04 – BLDC Motor Control Interface | 11, 12A, 13.E, 14 | B | Core |
| P05 – FreeRTOS Industrial Controller | 17 | B | Core |
| P06 – Custom Bootloader | 19 (nhánh CANopen: thêm 18A) | B | Core |
| P07 – STM32H7 Data Acquisition | 18 | C | Elective |
| P08 – Dual-core STM32H755 | 21 | C | Elective |
| P09 – Industrial Robot DCU | 17, 20, 23 | C | Advanced |
| P10 – Complete Embedded Product | 24 và toàn bộ các module trước | C | Advanced |

Giai đoạn A, B, C được mô tả ở Phần X.
