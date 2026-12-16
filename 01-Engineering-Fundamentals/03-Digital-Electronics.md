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

### 3.2. Mức logic

| Họ | VIL max | VIH min | Ghi chú |
|---|---|---|---|
| CMOS 3.3 V (STM32) | ≈ 0.3·VDD ≈ 1.0 V | ≈ 0.7·VDD ≈ 2.3 V | Đọc đúng bảng "I/O static characteristics" trong datasheet |
| TTL 5 V | 0.8 V | 2.0 V | |

Chân "FT" (5 V tolerant) của STM32 chịu được 5 V khi cấu hình input; **không** có nghĩa là xuất ra 5 V.

### 3.3. Cấu hình đầu ra

- **Push-pull:** MOSFET trên kéo lên, MOSFET dưới kéo xuống; đẩy dòng cả hai chiều.
- **Open-drain:** chỉ kéo xuống; cần pull-up ngoài; nhiều thiết bị dùng chung một dây được (wired-AND) như I2C.

### 3.4. Pull-up/pull-down

Input không nối (floating) đọc giá trị ngẫu nhiên. Pull-up 10 kΩ điển hình cho nút nhấn; pull-up nội của STM32 ≈ 30–50 kΩ (tra datasheet).

### 3.5. Logic tuần tự

- **Latch** nhạy theo mức, **flip-flop** nhạy theo cạnh clock.
- **Setup time** t_su: dữ liệu phải ổn định trước cạnh clock; **hold time** t_h: giữ sau cạnh clock.
- Vi phạm → **metastability**: ngõ ra lơ lửng giữa 0 và 1 một thời gian.
- Đồng bộ tín hiệu bất đồng bộ vào miền clock: hai flip-flop nối tiếp.

### 3.6. Dội phím (bounce)

Tiếp điểm cơ khí dội 1–20 ms. Cách xử lý: RC + Schmitt trigger (phần cứng), hoặc lấy mẫu mỗi 1–5 ms và chỉ chấp nhận khi N mẫu liên tiếp giống nhau (phần mềm).

## 4. Deep Dive

### 4.1. Tính LED

LED đỏ ≈ 2.0 V ở 5 mA, nguồn 3.3 V: `R = (3.3 - 2.0) / 5 mA = 260 Ω` → chọn 270 Ω. Kiểm tra dòng tối đa của chân GPIO trong datasheet (thường 8–25 mA, tổng cả port có giới hạn).

### 4.2. Điều khiển tải bằng transistor

N-MOSFET low-side (ví dụ tải relay/LED công suất): Gate nối GPIO qua 100–470 Ω, pull-down 100 kΩ giữ Gate ở 0 khi MCU reset, diode flyback song song cuộn relay. Chọn MOSFET có V_GS(th) thấp (logic-level) để đóng hoàn toàn ở 3.3 V.

### 4.3. Tín hiệu thực tế

- **Signal integrity:** dây dài gây ringing/crosstalk; điện trở nối tiếp 22–47 Ω gần nguồn phát giảm overshoot cho SPI/clock.
- **Decoupling:** tụ 100 nF gần mỗi cặp chân VDD/VSS, thêm tụ 4.7–10 µF cho mỗi rail.
- **Grounding:** mặt phẳng đất liên tục, dòng hồi về ngắn nhất.
- **ESD:** diode TVS ở cổng ra ngoài (USB, CAN, RS-485).

### 4.4. Propagation delay và clock

Mỗi cổng có trễ ~ns; đường dẫn tổ hợp dài giới hạn tần số clock tối đa. Clock MCU được tạo từ dao động thạch anh (HSE) hoặc RC nội (HSI, sai số ± vài %).

## 5. STM32 Implementation

Chưa viết driver. Dùng board để quan sát:
- NUCLEO-F446RE: B1 (PC13) kéo lên 0 khi nhấn, LD2 (PA5), cầu hàn SB cấp MCO cho HSE.
- Đọc schematic (UM1724) và khoanh vùng: nguồn, ST-LINK, MCU, đầu nối Arduino/Morpho.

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

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 03.1 | Nút nhấn + RC chống dội (R = 10 kΩ, C = 100 nF) trên breadboard | Đo cạnh bằng oscilloscope: thời gian dội trước/sau |
| 03.2 | Điều khiển LED bằng transistor (BC547 hoặc MOSFET logic-level) | Bảng tính R_base/R_gate, đo dòng LED |
| 03.3 | Mạch logic cơ bản bằng 74HC00/74HC08 (AND/OR/XOR) | Bảng chân lý khớp, đo propagation delay |
| 03.4 | Logic analyzer đọc UART 8N1 từ USB-UART adapter | Giải mã đúng ký tự, đo baud thực tế |
| 03.5 | Quan sát SPI từ firmware mẫu trên oscilloscope | Chỉ ra CPOL/CPHA và tần số clock |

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
