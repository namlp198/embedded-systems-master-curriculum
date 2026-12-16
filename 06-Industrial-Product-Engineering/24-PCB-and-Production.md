# Module 24. PCB, Hardware Design & Production

> **Track:** Advanced · **Thời lượng:** ~80 giờ · **Tiên quyết:** Module 03, 04, 23

> Nên bắt đầu schematic từ cuối Giai đoạn B (song song Module 18–23): mỗi vòng đặt mạch, lắp ráp và sửa lỗi thường mất vài tuần.

## 0. Module Info

**Deliverable:** board controller rev A hoạt động (nguồn 24 V, STM32, CAN, RS-485, UART, GPIO, ADC, relay, watchdog, debug); bring-up log; script production test; BOM có ghi chú derating.

**Tiêu chí đạt:**
- Schematic qua review (checklist), ERC/DRC sạch, ngưỡng nhiệt và dòng được tính.
- Bring-up theo quy trình: đo từng rail, clock, SWD, từng peripheral; ghi log và errata của board.
- Production test tự động: nạp firmware + chạy bộ kiểm tra chức năng + ghi số serial/version; báo cáo pass/fail.

## 1. Learning Objectives

1. Thiết kế schematic: nguồn, bảo vệ, MCU, giao tiếp, tải công suất.
2. Layout PCB: stack-up, mặt phẳng nguồn/đất, định tuyến tín hiệu nhanh, nhiệt.
3. Chọn linh kiện, derating, BOM, DFM/DFT.
4. Bring-up board mới theo quy trình kiểm soát.
5. Xây quy trình sản xuất: nạp, test, hiệu chuẩn, truy xuất.

## 2. Prerequisites

Module 03–04 (điện tử), Module 23 (EMC, safety), Module 19 (nạp/ update), Module 13 (giao tiếp).

## 3. Core Theory

### A. Thiết kế phần cứng

**Nguồn:**
- **DC-DC buck** (24 V → 5 V): hiệu suất cao (85–95%), cần cuộn cảm, tụ, layout vòng dòng nhỏ; ripple/EMI cao hơn LDO.
- **LDO** (5 V → 3.3 V): đơn giản, sạch; tản nhiệt `P = (Vin − Vout)·I`.
- **Bảo vệ đầu vào:** diode/ MOSFET chống ngược cực, cầu chì tự phục hồi, TVS (24 V công nghiệp cần chịu xung surge), bộ lọc LC/ferrite, soft-start.
- Sequencing/power-good, supervisor reset (MCU reset, BOR).

**MCU:** decoupling 100 nF mỗi VDD + 4.7 µF; VDDA lọc riêng (ferrite + tụ); thạch anh theo hướng dẫn AN2867 (tải tụ, trace ngắn, vòng đất bảo vệ); BOOT0 pull-down, nút/jumper vào bootloader; NRST với tụ 100 nF; SWD header (tag-connect hoặc 10-pin 1.27 mm) kèm nguồn tham chiếu.

**Giao tiếp:** CAN (transceiver cách ly tùy chọn, 120 Ω termination chọn bằng jumper, TVS, common-mode choke), RS-485 (transceiver, termination, bias, TVS, cách ly), UART (RS-232 qua MAX3232 nếu cần), USB (ESD, shield), Ethernet (PHY, magnetics, layout cặp vi sai 100 Ω).

**Tải:** MOSFET driver cho relay/động cơ (N-MOSFET low-side + diode flyback), relay driver, opto-isolator cho I/O công nghiệp, sensor interface (shunt, chia áp, lọc anti-alias), đầu vào số 24 V (chia áp + opto/ Schmitt + lọc).

**Safety hardware:** E-stop mạch rơ-le an toàn hai kênh độc lập MCU; mặc định ngõ ra an toàn (pull-down tải); watchdog ngoài (TPS3823…) tùy yêu cầu.

### B. PCB layout

| Chủ đề | Quy tắc |
|---|---|
| Stack-up | 4 lớp phổ biến: Top (tín hiệu) / GND / PWR / Bottom |
| Mặt phẳng đất | Liên tục dưới tín hiệu nhanh; không cắt; via nối đất gần via tín hiệu khi đổi lớp |
| Decoupling | Tụ sát chân VDD, via ngắn tới mặt phẳng |
| Buck | Vòng dòng (đầu vào–switch–diode/cuộn) nhỏ nhất; cuộn cảm gần IC; cánh đất rộng |
| Cặp vi sai (CAN, USB, ETH) | Đi song song, cùng chiều dài, trở kháng đặc tính |
| Clock | Ngắn, tránh cắt, xa cạnh board |
| Khoảng cách/Creepage | Điện áp cao: tuân thủ khoảng cách cách ly |
| Nhiệt | Đồng rộng, via nhiệt dưới IC công suất; tính `T_j = T_a + P·θ_JA` |
| Cổng ra ngoài | TVS/lọc **sát đầu nối**, trước mạch bên trong |

### C. Sản xuất

- **BOM:** mã nhà sản xuất, nguồn cung ≥ 2 nhà (second source), vòng đời, **derating** (điện áp tụ ≤ 50–70% định mức, công suất điện trở ≤ 50%, nhiệt độ).
- **DFM:** quy tắc nhà máy (độ rộng/khe, via, màn solder, panel), mã hóa phân cực, dấu fiducial.
- **DFT:** điểm test (test point), pogo-pin fixture, cổng nạp, cầu nối đo.
- **Nạp firmware:** SWD qua fixture (STM32CubeProgrammer CLI), hoặc bootloader qua UART/CAN; khóa RDP/option bytes ở bước cuối; ghi **serial number** (từ UID hoặc nhà máy cấp), **version**, dữ liệu **hiệu chuẩn** vào vùng cấu hình (Module 13.H).
- **Production test:** firmware test riêng (self-test các peripheral), kiểm tra nguồn, giao tiếp, ADC bằng nguồn chuẩn, relay, E-stop; xuất **báo cáo test** theo serial (CSV/DB).
- **Truy xuất:** serial ↔ version firmware ↔ lô linh kiện ↔ kết quả test; **field diagnostics** (log fault, nguyên nhân reset); **OTA** nếu có (Module 19, 23).

## 4. Deep Dive

### 4.1. Bring-up board mới

1. **Kiểm tra trực quan/thông mạch:** ngắn mạch giữa rail nguồn và GND (đo điện trở), chiều linh kiện, cầu hàn.
2. **Cấp nguồn có giới hạn dòng** (bench supply, giới hạn thấp, tăng áp dần), theo dõi dòng; nóng bất thường → ngắt ngay.
3. **Đo từng rail:** điện áp, ripple (oscilloscope, băng thông giới hạn 20 MHz, đầu dò nối đất lò xo).
4. **Reset/Clock/SWD:** thấy MCU qua SWD (`monitor targets`), đo HSE, MCO.
5. **Firmware bring-up:** từng peripheral một bằng firmware test nhỏ: GPIO/LED → UART → ADC → CAN → RS-485 → relay.
6. **Ghi log:** sai lệch so với schematic, rework (cắt trace, dây nối), errata → cải tiến rev B.

### 4.2. Ví dụ lỗi hay gặp ở rev A

- Nhầm footprint, chân đảo, thiếu pull-up/pull-down, quên cấp VDDA/VREF+, tụ thạch anh sai, BOOT0 thả nổi, SWD không có reset, diode flyback ngược, nhiễu từ buck vào ADC.
→ Nên **review schematic bằng checklist**, mô phỏng nguồn/lọc, và đặt **test point + jumper + 0 Ω** để sửa được.

### 4.3. Công cụ

KiCad (miễn phí, đủ cho dự án này), Altium/EasyEDA; mô phỏng LTspice; thư viện 3D; Gerber/ODB++; BOM/CPL cho SMT; quản lý bằng Git (KiCad file dạng văn bản).

## 5. STM32 Implementation

Cấu hình board mục tiêu: **STM32G474** (FDCAN, ADC mạnh, giá tốt) hoặc **STM32F446** nếu muốn tái dùng firmware; ghi quyết định vào ADR. Ethernet chỉ khi chọn MCU hỗ trợ (H7/F4x7).

BSP cho board mới: pin map, clock (HSE theo thạch anh trên board), khởi tạo safe state sớm (GPIO ngõ ra về mặc định **trước** mọi thứ khác), cờ lỗi phần cứng.

## 6. Register-level Implementation

Khởi tạo safe state sớm trong `Reset_Handler`/đầu `main`:

```c
void board_safe_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN;
    GPIOB->BSRR = (1u << (RELAY1_PIN + 16u));                  // relay OFF trước khi cấu hình ngõ ra
    gpio_init_pin(GPIOB, RELAY1_PIN, GPIO_OUT, GPIO_PUSH_PULL, GPIO_PULL_NONE, GPIO_SPEED_LOW, 0);
    /* tải phải có pull-down ngoài để đảm bảo OFF khi MCU reset/ chưa cấu hình */
}
```

Script production (Python, ý tưởng):

```python
def produce(serial):
    run(["STM32_Programmer_CLI","-c","port=SWD","-w","fw.hex","-v","-rst"])
    dev = open_serial()
    assert dev.cmd("TEST ALL") == "PASS"          # firmware test mode
    dev.cmd(f"SET SERIAL {serial}")
    dev.cmd("CAL ADC 0 3300")                      # hiệu chuẩn với nguồn chuẩn
    run(["STM32_Programmer_CLI","-c","port=SWD","-ob","RDP=0xBB"])   # Level 1
    log_result(serial, fw_version, test_data)
```

## 7. HAL/LL Comparison

Dùng CubeMX để kiểm tra nhanh pin map/clock/AF của board mới (kiểm chứng sơ đồ chân), nhưng firmware sản phẩm dùng driver/BSP của bạn. So sánh thời gian bring-up với CubeMX sinh sẵn và với driver tự viết.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 24.1 | Yêu cầu & kiến trúc phần cứng (block diagram, ngân sách công suất) | Review được bởi người khác |
| 24.2 | Schematic (nguồn 24 V → 5 V → 3.3 V, MCU, CAN, RS-485, UART, GPIO, ADC, relay, debug) | ERC sạch; checklist review ≥ 40 mục |
| 24.3 | Layout 4 lớp | DRC sạch; kiểm tra vòng dòng buck; nhiệt tính toán |
| 24.4 | BOM + DFM + đặt mạch + lắp ráp | BOM có second source, derating |
| 24.5 | Bring-up theo quy trình 4.1 | Log đầy đủ; mọi rail/clock/SWD đo được |
| 24.6 | Firmware test từng peripheral | Mỗi peripheral có test pass và dữ liệu đo |
| 24.7 | Safe state phần cứng + E-stop | Đo thời gian ngắt khi E-stop; mặc định OFF khi reset |
| 24.8 | Production fixture + script nạp/test/serial/RDP | 10 board chạy tự động, báo cáo pass/fail |
| 24.9 | EMC sơ bộ (pre-compliance) | Danh sách điểm yếu, rev B |

## 9. Engineering Challenges

1. Thiết kế nguồn chịu xung surge/đảo cực theo IEC 61000-4-5 mức cho trước và chứng minh bằng tính toán/thử.
2. Thêm cách ly galvanic cho CAN/RS-485 và đo ảnh hưởng đến tốc độ tối đa.
3. Tự động hóa kiểm tra BOM (vòng đời, tồn kho) và sinh tài liệu từ schematic.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích nguồn, layout nguyên tắc, DFM/DFT, derating |
| L2 | Tự thiết kế schematic và PCB cho board giản đơn |
| L3 | Bring-up và tìm lỗi board bằng đo đạc |
| L4 | Gói sản xuất hoàn chỉnh (schematic, layout, BOM, fixture, test, tài liệu) |

Yêu cầu qua module: L3 (L4 nếu theo hướng sản phẩm).
