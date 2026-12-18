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

**Chọn LDO hay buck: tính trước nhiệt (số đã tính).** LDO 5 V → 3.3 V ở 200 mA tiêu tán `(5 − 3.3)·0.2 = 0.34 W`; với `θ_JA` giả định 80 °C/W (gói nhỏ, đồng ít) nhiệt tăng `≈ 27 K`, còn với 25 °C/W (đồng rộng) `≈ 9 K`. Nhưng LDO từ **24 V** xuống 3.3 V cùng dòng sẽ tiêu tán `(24 − 3.3)·0.2 = 4.14 W`: nhiệt tăng hàng trăm K, không dùng được. Vì vậy chuỗi 24 V → buck 5 V → LDO 3.3 V: buck gánh sụt áp lớn, LDO chỉ lọc nhiễu và hạ áp nhỏ. Lưu ý `θ_JA` trong datasheet đo ở điều kiện chuẩn (JEDEC); nhiệt thực phụ thuộc diện tích đồng, via nhiệt, luồng khí: dùng như ước lượng, rồi *đo bằng nhiệt kế/camera hồng ngoại* ở Lab 24.5.

**Buck: cuộn cảm và dòng gợn.** `ΔI_L = V_out·(1 − V_out/V_in)/(L·f_sw)`. 24 → 5 V (duty ≈ 0.208), `L = 22 µH`, `f_sw = 500 kHz`: `ΔI_L ≈ 0.36 A`; tải 1 A → dòng đỉnh cuộn cảm `≈ 1.18 A`. Cuộn cảm phải có dòng bão hòa (`I_sat`) lớn hơn dòng đỉnh *kể cả khi quá tải/khởi động*, thường chọn ≥ 1.3–1.5× (derating). Hiệu suất 90% ở 5 V/1 A: công suất vào `5.56 W`, tổn hao `0.56 W` (85% → 0.88 W; 95% → 0.26 W). Tổn hao này là nhiệt trong cuộn cảm/IC cần thoát.

**Mạch vào 24 V cho ADC/GPIO (ví dụ chia áp đã tính).** Chia áp `100 kΩ/15 kΩ`: 24 V → 3.13 V nhưng 30 V (dải trên 24 V công nghiệp) → **3.91 V > 3.3 V**: hỏng ADC. `100 kΩ/12 kΩ`: 24 V → 2.57 V, 30 V → 3.21 V (còn biên rất nhỏ); `100 kΩ/10 kΩ`: 24 V → 2.18 V, 30 V → 2.73 V (biên thoải mái). Phải tính theo *điện áp tối đa* và dung sai điện trở, rồi thêm bảo vệ (điện trở nối tiếp + kẹp diode/TVS) và lọc: RC `1 kΩ/100 nF` có `f_c ≈ 1.6 kHz`. Với ngõ vào số 24 V công nghiệp, dùng opto/Schmitt và lọc nhiễu thay vì chia áp thô.

**Shunt đo dòng (ví dụ).** 10 A qua `10 mΩ`: điện áp `100 mV`, công suất `P = I²R = 1 W`; chọn điện trở công suất ≥ **2 W** (derating 50%), loại 4 chân Kelvin để đo chính xác. `100 mV` quá lớn hay nhỏ cho ADC/op-amp tùy khuếch đại; cân nhắc nhiễu và độ phân giải.

**Thạch anh (theo AN2867).** Tải tụ `C_L` của thạch anh; hai tụ ngoài `C1 = C2 ≈ 2·(C_L − C_stray)`. Ví dụ `C_L = 18 pF`, `C_stray ≈ 5 pF` (ước lượng) → `C1 = C2 ≈ 26 pF` (chọn giá trị chuẩn gần nhất, 27 pF). `C_stray` của bạn khác theo layout; đo tần số bằng MCO/oscilloscope để kiểm chứng (Lab 24.5).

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

**Độ rộng đường mạch cho dòng (ước lượng theo công thức IPC-2221, đồng ngoài 1 oz/ft², tăng nhiệt 10 °C).** 0.5 A ≈ 0.12 mm; 1 A ≈ 0.30 mm; 2 A ≈ 0.78 mm; 5 A ≈ 2.8 mm; lớp trong cần rộng hơn (khoảng 2 mm cho 2 A với cùng điều kiện). Đây là *ước lượng*: công thức xuất phát từ dữ liệu cũ và bỏ qua nhiều yếu tố (độ dày đồng thực, đường ngắn tản nhiệt tốt, nhiệt độ môi trường); dùng như điểm khởi đầu, thêm biên và kiểm tra nhiệt ở bring-up. Dòng lớn nên đi bằng mặt phẳng đồng hoặc đồng rộng, nhiều via song song (mỗi via chịu dòng hạn chế).

**Trở kháng cặp vi sai.** CAN (≈ 120 Ω), USB (90 Ω), Ethernet (100 Ω): độ rộng và khoảng cách phụ thuộc *stack-up thực* (độ dày dielectric, hằng số điện môi, độ dày đồng); không có con số chung. Yêu cầu nhà sản xuất PCB bản stack-up chuẩn của họ hoặc dùng công cụ tính trở kháng; ghi lại trong tài liệu và chỉ định *controlled impedance* khi đặt mạch.

**Vòng dòng của buck.** Vòng gồm tụ vào – switch – diode (hoặc switch đồng bộ) – tụ vào chuyển mạch với `di/dt` rất lớn, phát nhiễu mạnh nhất; giữ vòng này *nhỏ nhất có thể* (tụ vào sát chân IC, đất nối ngắn), đặt xa ADC/nguồn tham chiếu và không chạy tín hiệu nhạy qua dưới nó. Lỗi hay gặp "nhiễu từ buck vào ADC" (Mục 4.2) thường do thiếu nguyên tắc này, không phải do firmware.

### C. Sản xuất

- **BOM:** mã nhà sản xuất, nguồn cung ≥ 2 nhà (second source), vòng đời, **derating** (điện áp tụ ≤ 50–70% định mức, công suất điện trở ≤ 50%, nhiệt độ).
- **DFM:** quy tắc nhà máy (độ rộng/khe, via, màn solder, panel), mã hóa phân cực, dấu fiducial.
- **DFT:** điểm test (test point), pogo-pin fixture, cổng nạp, cầu nối đo.
- **Nạp firmware:** SWD qua fixture (STM32CubeProgrammer CLI), hoặc bootloader qua UART/CAN; khóa RDP/option bytes ở bước cuối; ghi **serial number** (từ UID hoặc nhà máy cấp), **version**, dữ liệu **hiệu chuẩn** vào vùng cấu hình (Module 13B.C).
- **Production test:** firmware test riêng (self-test các peripheral), kiểm tra nguồn, giao tiếp, ADC bằng nguồn chuẩn, relay, E-stop; xuất **báo cáo test** theo serial (CSV/DB).
- **Truy xuất:** serial ↔ version firmware ↔ lô linh kiện ↔ kết quả test; **field diagnostics** (log fault, nguyên nhân reset); **OTA** nếu có (Module 19, 23).

**Derating: ví dụ BOM.** Tụ 35 V trên ray 24 V dùng 69% định mức (quá cao nếu có xung); tụ 50 V dùng 48% (đạt mục tiêu ≤ 50%). Nhớ rằng tụ gốm lớp 2 (X5R/X7R) mất dung lượng khi có điện áp DC (một tụ 10 µF có thể còn một phần nhỏ ở điện áp cao): đọc đường cong DC-bias của nhà sản xuất. Điện trở: công suất ≤ 50% định mức; TVS: chọn điện áp làm việc (`V_RWM`) lớn hơn điện áp vận hành tối đa và điện áp kẹp (`V_C`) nhỏ hơn mức chịu đựng của mạch phía sau *ở dòng xung của tiêu chuẩn*; kiểm tra trong datasheet.

**Chi phí và thời gian sản xuất (ví dụ cho một fixture).** Giả sử nạp 10 s + test chức năng 15 s + hiệu chuẩn 5 s + thao tác (đặt/gỡ board) 10 s = 40 s/board → khoảng **90 board/giờ** nếu chạy tuần tự một vị trí (số giả định, cần đo thật). Mục tiêu của fixture: *lặp lại được* (cùng kết quả mọi lần), nên dùng pogo-pin với điểm test được thiết kế sẵn (DFT), không gắn dây tay.

**Thứ tự bước sản xuất và vì sao.** (1) Nạp firmware test/BSP; (2) chạy test chức năng; (3) hiệu chuẩn; (4) nạp firmware sản phẩm và ghi serial/version; (5) **khóa RDP/option bytes cuối cùng**: sau khi khóa, nạp lại/đọc lại bị chặn (RDP Level 1 chỉ gỡ được bằng xóa toàn bộ Flash, mất cả dữ liệu hiệu chuẩn nếu chúng nằm trong Flash). Vì thế dữ liệu hiệu chuẩn nên được *sao lưu vào cơ sở dữ liệu* theo serial trước khi khóa; ghi cùng kết quả test để truy xuất.

## 4. Deep Dive

### 4.1. Bring-up board mới

1. **Kiểm tra trực quan/thông mạch:** ngắn mạch giữa rail nguồn và GND (đo điện trở), chiều linh kiện, cầu hàn.
2. **Cấp nguồn có giới hạn dòng** (bench supply, giới hạn thấp, tăng áp dần), theo dõi dòng; nóng bất thường → ngắt ngay.
3. **Đo từng rail:** điện áp, ripple (oscilloscope, băng thông giới hạn 20 MHz, đầu dò nối đất lò xo).
4. **Reset/Clock/SWD:** thấy MCU qua SWD (`monitor targets`), đo HSE, MCO.
5. **Firmware bring-up:** từng peripheral một bằng firmware test nhỏ: GPIO/LED → UART → ADC → CAN → RS-485 → relay.
6. **Ghi log:** sai lệch so với schematic, rework (cắt trace, dây nối), errata → cải tiến rev B.

**Giá trị kỳ vọng ở mỗi bước bring-up (ví dụ).**

| Bước | Phép đo | Giá trị mong đợi | Nếu sai |
|---|---|---|---|
| 1 | Điện trở rail ↔ GND (nguồn tắt) | Không phải ngắn mạch (vài chục Ω tới kΩ tùy tụ/tải) | Tìm cầu hàn, tụ ngắn, linh kiện ngược |
| 2 | Dòng không tải khi tăng áp | Vài chục mA, tăng mượt | Ngắt, tìm điểm nóng (camera hồng ngoại/ngón tay) |
| 3 | Rail 5 V, 3.3 V | Trong ±5% (theo thiết kế), ripple nhỏ (đo 20 MHz BW) | Kiểm feedback buck, bố trí đất, tụ |
| 4 | SWD, `HSE` | Thấy MCU; HSE đúng tần số (xuất MCO) | Kiểm NRST, BOOT0, thạch anh/tụ |
| 5 | CAN: điện trở giữa CANH–CANL (nguồn tắt) | **≈ 60 Ω** nếu có đủ hai đầu 120 Ω | 120 Ω → thiếu một đầu; 40 Ω → thừa đầu cuối; ∞ → hở |

**Nguyên tắc:** thay đổi *một* thứ mỗi lần và ghi lại; khi có bất thường, dừng và chẩn đoán trước khi cấp nguồn lại. Với board có nguồn 24 V, dùng nguồn bench giới hạn dòng và cầu chì, đeo kính, và không chạm khi có điện áp nguy hiểm.

### 4.2. Ví dụ lỗi hay gặp ở rev A

- Nhầm footprint, chân đảo, thiếu pull-up/pull-down, quên cấp VDDA/VREF+, tụ thạch anh sai, BOOT0 thả nổi, SWD không có reset, diode flyback ngược, nhiễu từ buck vào ADC.
→ Nên **review schematic bằng checklist**, mô phỏng nguồn/lọc, và đặt **test point + jumper + 0 Ω** để sửa được.

### 4.3. Công cụ

KiCad (miễn phí, đủ cho dự án này), Altium/EasyEDA; mô phỏng LTspice; thư viện 3D; Gerber/ODB++; BOM/CPL cho SMT; quản lý bằng Git (KiCad file dạng văn bản).

### 4.4. Hồ sơ xuất xưởng (manufacturing package)

Gói gửi nhà máy phải đủ để họ làm mà không cần hỏi lại, và gắn với một revision duy nhất (tag Git trùng chữ in trên board):

- [ ] Gerber X2 hoặc ODB++; file khoan (NC Drill); bản vẽ stack-up, độ dày, lớp đồng, yêu cầu trở kháng.
- [ ] CPL / Pick-and-Place (tọa độ, góc xoay, mặt); bản vẽ lắp ráp có đánh dấu chân 1 và cực tính.
- [ ] BOM có **MPN** (mã nhà sản xuất), giá trị, footprint, linh kiện thay thế đã duyệt, linh kiện không lắp (DNP).
- [ ] iBOM (BOM tương tác dạng HTML, ví dụ plugin InteractiveHtmlBom cho KiCad) để lắp và kiểm mẫu thử.
- [ ] Đặc tả test sản xuất, firmware và phiên bản, quy trình nạp/serial.
- [ ] Đã chạy ERC/DRC sạch, và **mở lại Gerber bằng trình xem độc lập** trước khi đặt.

Dùng bản ổn định hiện hành của công cụ EDA và ghi phiên bản đã dùng vào hồ sơ.

## 5. STM32 Implementation

Cấu hình board mục tiêu: **STM32G474** (FDCAN, ADC mạnh, giá tốt) hoặc **STM32F446** nếu muốn tái dùng firmware; ghi quyết định vào ADR. Ethernet chỉ khi chọn MCU hỗ trợ (H7/F4x7).

BSP cho board mới (danh sách việc đầy đủ ở Module 14, Mục 3.6): pin map, clock (HSE theo thạch anh trên board), khởi tạo safe state sớm (GPIO ngõ ra về mặc định **trước** mọi thứ khác), cờ lỗi phần cứng.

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

**Lưu ý khi dùng mã ở trên.** (1) `board_safe_init` dùng tên thanh ghi STM32F4 (`RCC->AHB1ENR`, `GPIOx->BSRR`). Nếu chọn **STM32G474** thì thanh ghi cấp clock GPIO khác (`RCC->AHB2ENR`): đổi theo header thiết bị. (2) `RELAY1_PIN + 16` ghi vào nửa *reset* của BSRR (kéo ngõ ra về 0): chỉ đúng nếu relay **bật khi mức cao**; nếu mạch driver đảo, đổi theo schematic. (3) Khi reset, chân GPIO ở trạng thái đầu vào hở: phải có pull-down ngoài để tải tắt trong khoảng thời gian trước khi `board_safe_init` chạy (hàng chục µs đến ms); phần mềm *không thể* bảo đảm khoảng này. (4) Trong script sản xuất, `RDP=0xBB` đặt RDP Level 1 (bất kỳ giá trị khác 0xAA và 0xCC); *không bao giờ* dùng `0xCC` (Level 2, không đảo ngược) cho đến khi quy trình đã được kiểm chứng đầy đủ. (5) Script chưa chạy với board thật: kiểm tra từng lệnh `STM32_Programmer_CLI` trên board mẫu.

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

**Gợi ý thực hiện từng lab:**

- *24.1:* bảng ngân sách công suất: từng rail, dòng tối đa của mỗi tải, hiệu suất, nhiệt; kiểm tra ≥ 30% dự phòng ở công suất tối đa.
- *24.2:* checklist review gồm: mọi chân nguồn MCU có tụ, `VDDA/VREF+`, BOOT0, NRST, SWD, thạch anh, TVS ở cổng, hướng diode/MOSFET, mức logic giữa các thiết bị; để người khác review.
- *24.3:* in layout và kiểm vòng dòng buck, đường đất dưới tín hiệu nhanh, vị trí tụ decoupling; chạy DRC với quy tắc của nhà sản xuất đã chọn.
- *24.4:* BOM: mỗi dòng có mã nhà sản xuất, nguồn thứ hai, vòng đời; cột "derating" ghi điện áp/công suất vận hành so với định mức.
- *24.5:* điền bảng bring-up (Mục 4.1) cho *từng board* và ghi sai lệch so với schematic; mọi rework (cắt trace, dây nối) phải được ghi lại để sửa ở rev B.
- *24.7:* đo bằng oscilloscope hai kênh: E-stop → đầu ra tải; báo cáo min/avg/max trên ≥ 20 lần.
- *24.8:* chạy 10 board; ghi cả tỷ lệ pass/fail và thời gian từng bước; các board fail phải có nguyên nhân gốc.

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

### Câu hỏi tự kiểm tra

1. *LDO 24 V → 3.3 V ở 200 mA tiêu tán bao nhiêu?* `(24 − 3.3)·0.2 = 4.14 W`: quá lớn; dùng buck trước.
2. *Chia áp `100k/15k` có an toàn cho ADC 3.3 V khi nguồn 24 V có thể lên 30 V không?* Không: 30 V → 3.91 V.
3. *Đo giữa CANH và CANL (nguồn tắt) được 120 Ω. Nghĩa là gì?* Chỉ có một điện trở đầu cuối (thiếu đầu kia, hoặc đo trên node chưa nối bus đủ); bus đầy đủ ≈ 60 Ω.
4. *Vì sao ghi RDP Level 1 ở bước cuối của sản xuất?* Sau khi khóa không còn đọc/nạp lại bằng debug; cần mọi test/hiệu chuẩn xong và dữ liệu đã sao lưu.
5. *Vì sao `board_safe_init` không đủ để đảm bảo tải tắt khi reset?* Trước khi chạy, chân là đầu vào hở: cần pull-down ngoài.
6. *Tụ 50 V trên ray 24 V dùng bao nhiêu % định mức?* 48%.

