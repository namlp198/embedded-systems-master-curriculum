# Module 03. Digital Electronics

> **Track:** Core · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 01

## 0. Module Info

**Deliverable:** báo cáo lab gồm tính toán linh kiện, ảnh dạng sóng và thời gian dội nút nhấn đo được trước/sau mạch chống dội.

**Tiêu chí đạt:**
- Tính đúng điện trở hạn dòng LED, điện trở base/gate, điện trở pull-up (sai số ≤ 10% so với đáp án).
- Đọc được schematic của NUCLEO-F446RE: chỉ ra nút B1, LED LD2, MCO, SWD, nguồn 3V3.
- Đo và giải thích dạng sóng UART 8N1 trên logic analyzer.

## 1. Learning Objectives

1. Áp dụng định luật Ohm, Kirchhoff để tính mạch DC đơn giản.
2. Chọn pull-up/pull-down, push-pull/open-drain cho từng tình huống.
3. Hiểu mức logic CMOS/TTL, noise margin, tương thích 3.3 V/5 V.
4. Thiết kế mạch chống dội nút nhấn bằng phần cứng và phần mềm.
5. Hiểu flip-flop, setup/hold, metastability, clock.
6. Dùng logic analyzer và oscilloscope cơ bản.

## 2. Prerequisites

Module 01 (hệ cơ số, bitwise, tần số/chu kỳ).

## 3. Core Theory

### 3.1. Mạch DC

- Ohm: `V = I·R`. Công suất `P = V·I = I²R`.
- Kirchhoff dòng (KCL): tổng dòng vào nút = 0. Kirchhoff áp (KVL): tổng áp quanh vòng = 0.
- Chia áp: `Vout = Vin · R2 / (R1 + R2)`.
- Tụ điện: `I = C·dV/dt`; hằng số thời gian RC: `τ = R·C`; sạc đến 63% sau τ, ~99% sau 5τ.

**Ví dụ có số.** Nút nhấn 10 kΩ kéo lên 3.3 V, khi nhấn nối xuống GND: dòng qua điện trở `I = 3.3 / 10k = 0.33 mA`, công suất `P = I²R ≈ 1.1 mW`; cả hai đều không đáng kể, nhưng với pull-up 1 kΩ dòng thành 3.3 mA và tốn pin vô ích khi giữ nút. *KCL* áp dụng khi chia dòng: LED 5 mA và điện trở bleeder 1 mA từ một nguồn cung tổng 6 mA. *KVL*: `3.3 V = V_R + V_LED` là cơ sở của công thức điện trở LED (Mục 4.1).

**Chia áp bị "tải" kéo xuống.** `R1 = R2 = 10 kΩ` từ 3.3 V cho 1.65 V không tải. Nối thêm tải 10 kΩ song song `R2` thì `R2' = 5 kΩ` và `Vout = 3.3·5/15 = 1.1 V`. Quy tắc: tải (hoặc trở kháng vào của ADC) phải lớn hơn `R2` ít nhất 10 lần nếu muốn sai số < 10%.

**Tụ và hằng số thời gian (RC).** Sạc qua R từ 0 V đến Vin: `v(t) = Vin·(1 − e^(−t/RC))`. Với R = 10 kΩ, C = 100 nF: `τ = 1 ms`. Tại `t = τ` đạt 63% (2.09 V với Vin = 3.3 V), `t = 3τ` đạt 95%, `5τ` đạt 99.3%. Thời gian để đạt ngưỡng VIH = 0.7·3.3 = 2.31 V là `−τ·ln(1 − 0.7) = 1.2 ms`; xả từ 3.3 V xuống VIL = 0.99 V mất `−τ·ln(0.3) = 1.2 ms` (đối xứng với ngưỡng 30%/70%). Tụ "chặn DC, cho AC đi qua" và là kho năng lượng tức thời, nên được dùng để lọc nhiễu (Mục 4.3).

### 3.2. Mức logic

| Họ | VIL max | VIH min | Ghi chú |
|---|---|---|---|
| CMOS 3.3 V (STM32) | ≈ 0.3·VDD ≈ 1.0 V | ≈ 0.7·VDD ≈ 2.3 V | Đọc đúng bảng "I/O static characteristics" trong datasheet |
| TTL 5 V | 0.8 V | 2.0 V | |

Chân "FT" (5 V tolerant) của STM32 chịu được 5 V khi cấu hình input; **không** có nghĩa là xuất ra 5 V.

**Hiểu ngưỡng và lề nhiễu.** Mỗi ngõ ra đảm bảo `VOH` (mức cao tối thiểu) và `VOL` (mức thấp tối đa); mỗi ngõ vào chấp nhận `VIH` (cao tối thiểu) và `VIL` (thấp tối đa). **Lề nhiễu** `NM_H = VOH − VIH`, `NM_L = VIL − VOL` là biên độ nhiễu cộng thêm mà tín hiệu chịu được trước khi bị đọc sai. CMOS có lề rất lớn (VOH gần VDD); TTL lề thấp hơn nên nhạy hơn với nhiễu.

**Ghép nối 3.3 V ↔ 5 V.**

- *5 V ra → chân 3.3 V vào:* nếu chân là FT (5 V tolerant) và ở chế độ input thì nối thẳng được (kiểm tra tên chân trong datasheet có ký hiệu FT); nếu không phải FT thì dùng chia áp (Challenge 2) hoặc bộ chuyển mức. *FT chỉ chịu 5 V khi VDD đang cấp:* khi MCU tắt mà 5 V vẫn vào, dòng chảy qua diode bảo vệ vào nguồn.
- *3.3 V ra → chân 5 V vào:* VOH = 3.3 V vượt `VIH = 2.0 V` của TTL nên được; nhưng với CMOS 5 V có `VIH = 0.7·5 = 3.5 V` thì **không đủ**, cần bộ dịch mức (74LVC/74HCT, hoặc MOSFET BSS138 hai chiều như I2C).
- *Chân 3.3 V không bao giờ xuất ra 5 V,* dù FT.

**Điện áp vào tuyệt đối tối đa.** Ngoài FT còn có `VIN max` (với F4: 5.5 V ở chân FT, VDD + 0.3 V ở chân không FT; đọc bảng Absolute maximum ratings của chip bạn dùng). Vượt quá, diode bảo vệ dẫn và có thể phá chân; dòng kẹp (injection) cũng bị giới hạn (vài mA).

### 3.3. Cấu hình đầu ra

- **Push-pull:** MOSFET trên kéo lên, MOSFET dưới kéo xuống; đẩy dòng cả hai chiều.
- **Open-drain:** chỉ kéo xuống; cần pull-up ngoài; nhiều thiết bị dùng chung một dây được (wired-AND) như I2C.

**Tại sao cần open-drain.** Hai ngõ ra push-pull nối chung dây mà một bên ở mức cao, một bên ở mức thấp tạo ngắn mạch (VDD → GND qua hai MOSFET). Open-drain chỉ kéo xuống, mức cao do điện trở kéo lên; khi mọi thiết bị "thả", dây lên cao, bất kỳ thiết bị nào kéo xuống thì dây xuống thấp (**wired-AND**), nên nhiều thiết bị dùng chung an toàn. Dùng cho I2C, ngắt chung, reset.

**Cái giá: cạnh lên chậm.** Cạnh lên là tụ dây nạp qua điện trở kéo lên, thời gian ~ `0.8473·Rp·Cb` (30% → 70%); cạnh xuống do MOSFET kéo nên nhanh. Rp nhỏ → cạnh nhanh nhưng dòng lớn khi kéo xuống (giới hạn bởi `IOL`); Rp lớn → tiết kiệm nhưng cạnh chậm, có thể vượt thời gian lên cho phép của I2C (1000 ns ở 100 kHz, 300 ns ở 400 kHz). Khoảng hợp lệ được tính trong `labs/module-03` (`pullup_i2c`): với 3.3 V, VOL 0.4 V, IOL 3 mA, Cb = 100 pF, tr = 1 µs thì Rp từ ~970 Ω đến ~11.8 kΩ; 4.7 kΩ và 10 kΩ đều nằm trong, còn bus nặng ở 400 kHz thường không có nghiệm và phải giảm điện dung dây.

**Các chế độ chân STM32.** *Input* (floating/pull-up/pull-down), *Output* (push-pull/open-drain, có tốc độ `OSPEEDR`), *Alternate function* (ngoại vi điều khiển chân), *Analog* (ngắt bộ đệm số, dùng cho ADC và để tiết kiệm điện khi chân không dùng). Tốc độ output (slew rate) càng thấp càng ít nhiễu phát xạ (EMI) và ringing; chỉ tăng khi tần số tín hiệu cần.

### 3.4. Pull-up/pull-down

Input không nối (floating) đọc giá trị ngẫu nhiên. Pull-up 10 kΩ điển hình cho nút nhấn; pull-up nội của STM32 ≈ 30–50 kΩ (tra datasheet).

**Vì sao chân floating nguy hiểm.** Ngõ vào CMOS gồm cặp MOSFET P/N; khi điện áp ở khoảng giữa hai ngưỡng, cả hai cùng dẫn một phần và chảy dòng xuyên từ VDD xuống GND ("shoot-through"). Chân không nối còn bắt nhiễu từ môi trường (sờ tay vào cũng đổi mức), nên chương trình đọc giá trị ngẫu nhiên và tiêu thụ điện cao hơn bình thường. Chân không dùng: đặt `Analog`, hoặc output ở mức cố định, hoặc input có pull.

**Chọn giá trị pull.** Nhỏ hơn thì miễn nhiễu tốt hơn nhưng tốn dòng khi nút nhấn; lớn hơn thì tiết kiệm nhưng nhạy nhiễu và chậm (RC với điện dung chân + dây). Pull-up/pull-down nội của STM32 (~30–50 kΩ) đủ cho nút gần chip; dây dài hoặc môi trường nhiễu dùng pull-up ngoài 4.7–10 kΩ. Nhớ rằng pull-up nội *không đủ mạnh* cho I2C tốc độ cao.

**Pull-up hay pull-down cho nút?** Nút nối xuống GND + pull-up cho "đọc 0 khi nhấn" (active-low): phổ biến vì pull-up nội có sẵn, và điện áp trên nút về GND an toàn hơn. Nút trên NUCLEO (B1/PC13) là kiểu này theo tài liệu board. Phải đặt rõ quy ước trong code (`#define BTN_PRESSED 0`).

### 3.5. Logic tuần tự

- **Latch** nhạy theo mức, **flip-flop** nhạy theo cạnh clock.
- **Setup time** t_su: dữ liệu phải ổn định trước cạnh clock; **hold time** t_h: giữ sau cạnh clock.
- Vi phạm → **metastability**: ngõ ra lơ lửng giữa 0 và 1 một thời gian.
- Đồng bộ tín hiệu bất đồng bộ vào miền clock: hai flip-flop nối tiếp.

**Giản đồ thời gian.** Flip-flop D lấy mẫu `D` tại cạnh lên clock. Trong cửa sổ `[−t_su, +t_h]` quanh cạnh, `D` phải **đứng yên**. Sau cạnh, `Q` ổn định sau `t_cq` (clock-to-output). Một đường tổ hợp giữa hai flip-flop phải thỏa `T_clk ≥ t_cq + t_comb + t_su` (cộng độ lệch clock); đây là giới hạn tần số tối đa của mạch số. *Vi phạm hold* (data đổi quá sớm sau cạnh) không sửa được bằng hạ clock, vì nó độc lập với tần số.

**Metastability trong thực tế.** Tín hiệu bất đồng bộ (nút nhấn, chân từ thiết bị ngoài) có thể đổi ngay trong cửa sổ setup/hold của flip-flop đầu tiên, khiến `Q` nằm lưng chừng một lúc rồi ngẫu nhiên rơi về 0 hoặc 1. Nếu logic sau đọc giá trị lưng chừng này, nhiều flip-flop có thể hiểu khác nhau → hành vi sai khó tái hiện. **Bộ đồng bộ hai flip-flop** cho flip-flop thứ nhất cả một chu kỳ clock để "giải quyết"; xác suất còn lỗi sau thời gian `t_r`: `MTBF = e^(t_r/τ) / (T0·f_clk·f_data)`.

*Ví dụ minh họa (tham số giả định, không phải của chip cụ thể):* `τ = 0.2 ns`, `T0 = 0.1 ns`, `f_clk = 100 MHz`, `f_data = 1 MHz`, `T_clk = 10 ns`, `t_su = 0.5 ns`. Một flip-flop chỉ có `t_r = 2 ns` cho MTBF ≈ **2 giây**; hai flip-flop cho `t_r = 10 − 0.5 = 9.5 ns` → MTBF ≈ 4·10¹⁶ s ≈ **1.4·10⁹ năm**; ba flip-flop gần 10³¹ năm. Nghĩa là thêm một tầng nhân MTBF với `e^(T_clk/τ) = e^50`. Vì mũ, việc tăng `T_clk` hay giảm `f_clk` ảnh hưởng cực lớn. Trong STM32, các ngoại vi nhận tín hiệu ngoài (EXTI, timer input capture, GPIO IDR) đều có bộ đồng bộ phần cứng; tuy nhiên bạn phải tự đồng bộ khi vượt miền clock bằng phần mềm (ví dụ cờ từ ISR sang task).

### 3.6. Dội phím (bounce)

Tiếp điểm cơ khí dội 1–20 ms. Cách xử lý: RC + Schmitt trigger (phần cứng), hoặc lấy mẫu mỗi 1–5 ms và chỉ chấp nhận khi N mẫu liên tiếp giống nhau (phần mềm).

**Hình dạng dội.** Tiếp điểm kim loại bật lên/xuống nhiều lần trước khi tiếp xúc ổn định: một lần nhấn thành chuỗi vài đến vài chục cạnh trong 0.1–20 ms (nút tactile rẻ thường 1–5 ms, công tắc cũ lâu hơn). Nếu nối thẳng vào ngắt cạnh xuống, mỗi lần nhấn gây nhiều ngắt và logic đếm sai. Hai hướng giải quyết:

| | Phần cứng (RC + Schmitt) | Phần mềm (lấy mẫu N lần) |
|---|---|---|
| Linh kiện | R, C, cổng có Schmitt | không |
| Độ trễ | ≈ 1.2·τ cả hai chiều (xem tính ở 3.1) | `N × chu kỳ mẫu` |
| Điểm yếu | τ phải lớn hơn thời gian dội; nhả nút mất cả `1.2τ` | tốn CPU/timer; phụ thuộc chu kỳ gọi |
| Ghi chú | R 10 kΩ + C 100 nF (τ = 1 ms) chưa chắc đủ cho dội 5 ms (xem `labs/module-03`) | chọn `N × T_mẫu` lớn hơn thời gian dội tệ nhất, thường 10–30 ms tổng |

**Cách làm đúng khi dùng ngắt.** Đừng dùng ngắt cạnh của chân nút làm sự kiện cuối. Hoặc (a) dùng ngắt cạnh chỉ để *đánh thức* rồi vô hiệu hóa ngắt đó trong khoảng "chờ ổn định" và đọc lại; hoặc (b) bỏ ngắt, lấy mẫu chân nút từ ngắt timer 1 kHz và chạy bộ lọc `debounce_update`. (b) đơn giản, tất định và chạy được cả test host.

**Sửa lỗi hàm mẫu (mục 6).** Phiên bản đúng khởi tạo `last/stable` bằng mức idle (qua `debounce_init`) để không có cạnh giả sau khởi động, và đếm mẫu đầu tiên của mức mới là 1 để chỉ cần đúng `n` mẫu liên tiếp.

## 4. Deep Dive

### 4.1. Tính LED

LED đỏ ≈ 2.0 V ở 5 mA, nguồn 3.3 V: `R = (3.3 - 2.0) / 5 mA = 260 Ω` → chọn 270 Ω. Kiểm tra dòng tối đa của chân GPIO trong datasheet (thường 8–25 mA, tổng cả port có giới hạn).

**Độ nhạy với Vf.** Điện áp Vf của LED thay đổi theo dòng, nhiệt độ và lô sản xuất. Với LED đỏ Vf ≈ 2.0 V, R = 270 Ω từ 3.3 V cho 4.8 mA; nếu Vf thực tế 1.9–2.1 V thì dòng 4.4–5.2 mA, thay đổi ±8%. Với LED xanh/trắng Vf ≈ 3.0 V ở 5 mA: `R = (3.3 − 3.0)/5 mA = 60 Ω`; nhưng Vf lệch 0.1 V (3.1 V) làm dòng giảm còn 3.3 mA, lệch xuống 2.9 V làm dòng lên 6.7 mA: ±33%. Kết luận: khi `Vcc − Vf` nhỏ, dòng rất nhạy, nên chọn nguồn cao hơn hoặc dùng nguồn dòng.

**Chọn R chuẩn.** Dãy E12 có 12 giá trị mỗi decade (1.0, 1.2, 1.5, 1.8, 2.2, 2.7, 3.3, 3.9, 4.7, 5.6, 6.8, 8.2), E24 có 24. Với LED, làm tròn **lên** để dòng không vượt đích; 260 Ω → 270 Ω cho 4.81 mA, công suất trên R ≈ 6.2 mW (chọn điện trở 1/10 W thoải mái). Độ sáng cảm nhận gần log theo dòng nên giảm dòng từ 5 mA xuống 2 mA vẫn đủ nhìn ở hầu hết LED chỉ thị; tiết kiệm điện đáng kể.

**Giới hạn dòng của chân.** Tra datasheet: dòng tối đa mỗi chân (thường tới 25 mA), nhưng *tổng dòng* qua một nhóm chân và qua VDD/VSS còn bị giới hạn thấp hơn nhiều, và `VOL/VOH` chỉ được đảm bảo ở dòng thấp hơn. Với LED nhiều hơn, dùng transistor (Mục 4.2). Để điều chỉnh độ sáng dùng PWM (Module 11), không giảm áp bằng R lớn.

### 4.2. Điều khiển tải bằng transistor

N-MOSFET low-side (ví dụ tải relay/LED công suất): Gate nối GPIO qua 100–470 Ω, pull-down 100 kΩ giữ Gate ở 0 khi MCU reset, diode flyback song song cuộn relay. Chọn MOSFET có V_GS(th) thấp (logic-level) để đóng hoàn toàn ở 3.3 V.

**BJT (BC547) làm công tắc.** Khi bão hòa, `V_CE(sat) ≈ 0.2 V` và dòng collector do tải quyết định, không phải do β. Phải cấp base dòng dư: `Ib ≥ Ic/β_ép`, với **β_ép ≈ 10** (chứ không phải hFE điển hình 200–400, vì hFE chỉ đúng ở vùng tuyến tính). Ví dụ tải LED 20 mA từ GPIO 3.3 V: `Ib = 20 mA/10 = 2 mA`, `R_b = (3.3 − 0.7)/2 mA = 1.3 kΩ`; chọn E12 làm tròn **xuống** 1.2 kΩ để chắc chắn bão hòa (Ib = 2.17 mA). Thêm điện trở 10–47 kΩ base-emitter để tắt dứt khoát khi GPIO hở. Công suất tỏa trên BJT `≈ V_CE(sat)·Ic = 4 mW`, không đáng kể.

**MOSFET low-side.** Gate điều khiển bằng *điện áp*, gần như không có dòng tĩnh. Phải chọn loại **logic-level**: `V_GS(th)` thấp *và* `R_DS(on)` được cho tại `V_GS = 2.5 V` hoặc `3.3 V`. Một MOSFET có `V_GS(th) = 2 V` nhưng chỉ đảm bảo `R_DS(on)` ở `V_GS = 10 V` sẽ không đóng hết ở 3.3 V và nóng lên. Công suất `P = I²·R_DS(on)`: 2 A qua 50 mΩ = 0.2 W.

**Vì sao gate cần điện trở nối tiếp.** Gate là tụ (`C_iss` vài trăm pF đến nhiều nF); nạp tức thời kéo dòng xung từ chân GPIO: `I ≈ V/R`. `R_g ≥ 3.3 V / 8 mA ≈ 410 Ω` giữ dòng trong giới hạn chân; `τ = R_g·C_iss` (ví dụ 100 Ω × 1 nF = 100 ns) quyết định tốc độ đóng cắt. R_g nhỏ → nhanh nhưng ringing/EMI; lớn → chậm, MOSFET ở vùng tuyến tính lâu hơn và nóng (đặc biệt với PWM tần số cao).

**Pull-down gate.** Sau reset, chân GPIO ở trạng thái floating/analog; không có pull-down 100 kΩ, gate tự trôi và tải có thể bật ngoài ý muốn trong lúc khởi động. Đây là lỗi an toàn thật (mô tơ chạy lúc cấp điện).

**Diode flyback.** Cuộn cảm (relay, motor) giữ dòng khi tắt: `V = L·di/dt`, dòng bị cắt đột ngột sinh xung điện áp hàng chục-trăm V trên MOSFET. Diode ngược chiều song song cuộn dây cho dòng đó chảy vòng và tiêu tán; không có nó, MOSFET/BJT hỏng sau vài lần đóng cắt. Diode phải chịu dòng tải và nhanh (1N4148 cho relay nhỏ, Schottky cho dòng lớn).

**High-side hay low-side?** Low-side (tải nối VCC, công tắc ở phía GND) đơn giản nhất và dùng N-MOSFET. High-side cần P-MOSFET hoặc N-MOSFET với mạch đẩy gate lên cao hơn nguồn, phức tạp hơn; chỉ cần khi tải phải nối GND chung (cảm biến, kết nối ngoài).

### 4.3. Tín hiệu thực tế

- **Signal integrity:** dây dài gây ringing/crosstalk; điện trở nối tiếp 22–47 Ω gần nguồn phát giảm overshoot cho SPI/clock.
- **Decoupling:** tụ 100 nF gần mỗi cặp chân VDD/VSS, thêm tụ 4.7–10 µF cho mỗi rail.
- **Grounding:** mặt phẳng đất liên tục, dòng hồi về ngắn nhất.
- **ESD:** diode TVS ở cổng ra ngoài (USB, CAN, RS-485).

**Decoupling: vì sao 100 nF đặt sát chân.** Khi các cổng đóng cắt, chúng kéo dòng xung vài chục mA trong vài ns. Dây cấp nguồn có điện cảm (~10 nH/cm), nên `V = L·di/dt` làm sụt áp tại chân VDD. Tụ gần chân cung cấp dòng xung cục bộ trước khi nguồn kịp đáp ứng. Đặt tụ càng gần chân (vòng dòng càng nhỏ) càng tốt; 100 nF xử lý nhiễu tần số cao, 4.7–10 µF cho tần số thấp hơn. Điện cảm của chính vias và dây quan trọng không kém giá trị tụ.

**Phản xạ và điện trở nối tiếp.** Đường dây là đường truyền khi chiều dài tín hiệu đáng kể so với thời gian cạnh: quy tắc thô, dây dài hơn `t_r / 6` (khoảng 1 ns ≈ 15 cm trên FR-4 → khoảng 2.5 cm cho cạnh 1 ns) cần xét phản xạ. Điện trở nối tiếp ở nguồn (`R_s + R_out ≈ Z0`, thường 22–47 Ω vì điện trở ra của GPIO đã khoảng 20–30 Ω) hấp thụ sóng phản xạ và giảm overshoot, chậm cạnh một chút.

**Đất và nhiễu.** Dòng luôn đi vòng về nguồn; dòng cạnh nhanh về theo đường có điện cảm thấp nhất, tức ngay dưới đường tín hiệu nếu có mặt phẳng đất liên tục. Cắt mặt phẳng đất bằng khe làm vòng dòng lớn → bức xạ nhiễu và bắt nhiễu. Nhiễu digital ghép vào analog qua đất chung là nguyên nhân phổ biến làm ADC kém (Module 04, 12).

**ESD.** Cổng ra ngoài (USB, CAN, RS-485, nút chạm tay) cần diode TVS hoặc điện trở/clamp; mức thử thường ±8 kV tiếp xúc (IEC 61000-4-2). Chip có diode nội chỉ chịu vài kV (HBM) ở khâu sản xuất, không đủ cho môi trường dùng thực.

### 4.4. Propagation delay và clock

Mỗi cổng có trễ ~ns; đường dẫn tổ hợp dài giới hạn tần số clock tối đa. Clock MCU được tạo từ dao động thạch anh (HSE) hoặc RC nội (HSI, sai số ± vài %).

**Giới hạn tần số clock từ trễ.** Giữa hai flip-flop, `T_clk ≥ t_cq + t_comb + t_su + t_skew`. Ví dụ `t_cq = 1 ns`, `t_su = 0.5 ns`, `t_comb = 5 ns` → `T_clk ≥ 6.5 ns` → `f_max ≈ 150 MHz`. Giảm `t_comb` bằng pipeline (chèn flip-flop giữa chuỗi) tăng f_max nhưng thêm độ trễ vài chu kỳ. MCU đã đóng gói sẵn các giới hạn này thành tần số clock tối đa của bus, flash wait-state (Module 08) và tốc độ ngoại vi.

**Nguồn clock.** *HSE* (thạch anh 4–26 MHz hoặc tín hiệu ngoài): sai số cỡ vài chục ppm, cần cho UART tốc độ cao, USB, CAN. *HSI* (RC nội 16 MHz): sai số ~1% sau hiệu chuẩn nhà máy, thay đổi theo nhiệt độ và điện áp; đủ cho nhiều việc nhưng UART > 115200 baud và USB không ổn định. Sai số 1% hai phía UART cộng thành 2%, còn dưới giới hạn khoảng ±3–4% để đọc đúng bit stop (xem lab 03.4).

## 5. STM32 Implementation

Chưa viết driver. Dùng board để quan sát:
- NUCLEO-F446RE: B1 (PC13) kéo lên 0 khi nhấn, LD2 (PA5), cầu hàn SB cấp MCO cho HSE.
- Đọc schematic (UM1724) và khoanh vùng: nguồn, ST-LINK, MCU, đầu nối Arduino/Morpho.

**Đọc schematic NUCLEO (UM1724).** Làm theo thứ tự: (1) tìm các khối chính (MCU, ST-LINK/V2-1, nguồn LD39050 3V3, đầu nối Arduino/Morpho); (2) lần theo từng tín hiệu bạn sẽ dùng: B1 → PC13, LD2 → PA5, USART2 TX/RX (PA2/PA3) nối sang ST-LINK làm cổng COM ảo, SWDIO/SWCLK (PA13/PA14); (3) với mỗi tín hiệu ghi *có điện trở/tụ/diode ở đó không* (ví dụ B1 có mạch lọc RC hay không, LD2 có điện trở nối tiếp bao nhiêu), vì điều đó quyết định bạn có cần chống dội phần mềm hay không và LED dòng bao nhiêu; (4) đối chiếu cầu hàn (SBxx) ghi trạng thái mặc định. Đừng giả định từ trí nhớ: bản board và phiên bản schematic có thể khác nhau.

## 6. Register-level Implementation

Chống dội bằng phần mềm (chạy được trên host, sẽ dùng ở Module 09):

```c
typedef struct { uint8_t count, stable, last; } debounce_t;

void debounce_init(debounce_t *d, uint8_t initial)   /* initial = mức đọc lúc khởi động (nút nhả: 1 nếu kéo lên) */
{ d->last = d->stable = initial ? 1 : 0; d->count = 0; }

/* Gọi mỗi 1 ms với mức đọc thô; đổi mức sau đúng n mẫu liên tiếp (tính cả mẫu đầu). Trả true khi `stable` vừa đổi. */
bool debounce_update(debounce_t *d, uint8_t raw, uint8_t n)
{
    uint8_t level = raw ? 1 : 0, need = n ? n : 1;
    if (level == d->last) { if (d->count < 255) d->count++; }
    else { d->last = level; d->count = 1; }
    if (d->count >= need && d->stable != level) { d->stable = level; return true; }
    return false;
}
```

> Bản trước của hàm này khởi tạo bằng 0 (cạnh giả khi nút idle ở mức 1) và cần `n + 1` mẫu. Lab: [`labs/module-03`](../labs/module-03/README.md).

## 7. HAL/LL Comparison

Chưa áp dụng. Ghi lại cấu hình HAL cho GPIO input pull-up (`GPIO_PULLUP`) và đối chiếu với thanh ghi PUPDR sẽ học ở Module 09.

`HAL_GPIO_Init` với `Pull = GPIO_PULLUP` chỉ ghi hai bit `01` vào `PUPDR` tại vị trí `pin·2` (và `10` cho pull-down); ghi lại đúng điều này, vì ở Module 09 bạn sẽ tự làm bằng `bits_set_field`.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 03.1 | Nút nhấn + RC chống dội (R = 10 kΩ, C = 100 nF) trên breadboard | Đo cạnh bằng oscilloscope: thời gian dội trước/sau |
| 03.2 | Điều khiển LED bằng transistor (BC547 hoặc MOSFET logic-level) | Bảng tính R_base/R_gate, đo dòng LED |
| 03.3 | Mạch logic cơ bản bằng 74HC00/74HC08 (AND/OR/XOR) | Bảng chân lý khớp, đo propagation delay |
| 03.4 | Logic analyzer đọc UART 8N1 từ USB-UART adapter | Giải mã đúng ký tự, đo baud thực tế |
| 03.5 | Quan sát SPI từ firmware mẫu trên oscilloscope | Chỉ ra CPOL/CPHA và tần số clock |

**Gợi ý thực hiện từng lab** (phần tính toán và phân tích có test trong `labs/module-03`):

- *03.1 Chống dội:* đặt oscilloscope chế độ **Single**, trigger cạnh xuống ở khoảng giữa hai mức, thang thời gian 1 ms/div (có thể 200 µs/div cho chi tiết); nhấn nút khoảng 20 lần và ghi `thời gian từ cạnh đầu đến cạnh cuối`. Bảng nên có: lần, số cạnh, thời gian dội. Lặp lại sau khi thêm RC (R = 10 kΩ, C = 100 nF) hoặc đo trực tiếp ngõ vào chân MCU với Schmitt. Dùng `bounce.py` để lập histogram, và `debounce.c` để xác định `N` với chu kỳ mẫu 1 ms.
- *03.2 LED/transistor:* tính bảng trước (Vf đo thật bằng đồng hồ, R chuẩn, dòng tính được), sau đó đo dòng bằng cách đo điện áp trên R và chia cho R (không cắt dây nối ampe kế nếu dòng nhỏ). Sai số ≤ 10% là bình thường; lệch nhiều hơn thường do Vf khác giả định.
- *03.3 Cổng logic:* 74HC00 dùng trên 3.3 V (không phải loại HCT khi nối với 5 V TTL); nối mọi chân vào không dùng. Đo trễ ở mức 50% của cạnh vào và cạnh ra bằng probe 10×; trễ điển hình cỡ vài đến vài chục ns, nên dùng oscilloscope băng thông đủ lớn.
- *03.4 UART:* ở 9600 baud một bit dài `1/9600 = 104.17 µs`. Ký tự `'A'` = `0x41` = `0100_0001`, truyền LSB trước nên dây có: start 0, `1 0 0 0 0 0 1 0`, stop 1. Dùng đó để kiểm tra trình giải mã trước khi tin vào kết quả. Đo baud thực tế bằng độ rộng xung hẹp nhất (1 bit), hoặc `logic_decode.estimate_baud` trên mẫu thu được; so với danh định để tính sai số %.
- *03.5 SPI:* ghi bảng 4 chế độ: mode 0 (CPOL 0, CPHA 0), mode 1 (0, 1), mode 2 (1, 0), mode 3 (1, 1); CPOL là mức nghỉ của SCK, CPHA = 0 lấy mẫu ở cạnh *đầu* của chu kỳ, CPHA = 1 ở cạnh *sau*. Nhận biết bằng: mức SCK khi CS xuống, và dữ liệu đổi trước cạnh nào.

## 9. Engineering Challenges

1. Thiết kế bộ đồng bộ 2 flip-flop cho tín hiệu từ ngoài; ước lượng MTBF với công thức `MTBF = e^(t_r/τ) / (T0·f_clk·f_data)`.
2. Mạch đọc nút 5 V an toàn vào chân 3.3 V (chia áp hoặc dùng chân FT) và tính dòng rò.
3. So sánh dội phím của 3 loại nút khác nhau, vẽ histogram thời gian dội.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích pull-up, open-drain, setup/hold, metastability |
| L2 | Tính và dựng mạch LED/transistor/chống dội |
| L3 | Dùng logic analyzer/oscilloscope tìm lỗi mạch cho sẵn |
| L4 | Tài liệu mạch (schematic + tính toán + đo) đủ để người khác dựng lại |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *LED xanh Vf = 3.0 V ở 5 mA, nguồn 3.3 V. Dòng sẽ thay đổi bao nhiêu nếu Vf thực là 2.9 V với R = 60 Ω?* `(3.3 − 2.9)/60 = 6.7 mA` (+33%).
2. *Vì sao nhấn nút nối thẳng vào ngắt cạnh xuống thường đếm sai?* Dội tạo nhiều cạnh cho một lần nhấn.
3. *Khác biệt push-pull và open-drain khi hai thiết bị cùng nối một dây?* Push-pull ngắn mạch nếu một bên cao một bên thấp; open-drain chỉ kéo xuống, mức cao nhờ pull-up (wired-AND).
4. *Một tín hiệu bất đồng bộ cần mấy flip-flop đồng bộ tối thiểu, và vì sao?* Hai: tầng đầu có thể metastable, tầng hai lấy mẫu sau đủ thời gian để giải quyết.
5. *Chia áp 5 V → 3.3 V tổng 10 kΩ. R1, R2?* `R2 = 10k·3.3/5 = 6.6 kΩ`, `R1 = 3.4 kΩ`; dòng tĩnh 0.5 mA; chọn E24 3.3 kΩ + 6.8 kΩ cho 3.37 V (kiểm tra chân FT) hoặc 3.3 kΩ + 6.2 kΩ cho 3.26 V.
6. *Một N-MOSFET 2 V `V_GS(th)` điều khiển motor 2 A từ GPIO 3.3 V bị nóng. Nguyên nhân thường gặp?* Không phải loại logic-level: `R_DS(on)` chỉ được đảm bảo ở `V_GS = 10 V`, ở 3.3 V còn cao.

