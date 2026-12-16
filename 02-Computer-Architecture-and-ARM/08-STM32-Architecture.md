# Module 08. STM32 Architecture & Hardware Fundamentals

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** Module 07

## 0. Module Info

**Deliverable:** sơ đồ clock tree F446; bảng peripheral – bus – địa chỉ base – bit clock enable; tần số đo trên chân MCO khớp tính toán.

**Tiêu chí đạt:**
- Tìm trong Reference Manual (RM0390) địa chỉ base và bit enable của GPIOA, USART2, TIM2, ADC1, DMA1 trong ≤ 10 phút mỗi peripheral.
- Tính đúng SYSCLK, HCLK, PCLK1, PCLK2 và clock timer cho một cấu hình PLL cho trước.
- Đọc errata (ES0432) và nêu ≥ 3 lỗi liên quan tới peripheral sẽ dùng.

## 1. Learning Objectives

1. Phân biệt các dòng STM32 và chọn chip theo yêu cầu.
2. Mô tả system architecture: lõi, bus matrix, AHB/APB, DMA, bộ nhớ.
3. Đọc datasheet, reference manual, programming manual, errata.
4. Vẽ clock tree và tính tần số các nhánh.
5. Hiểu power domains, reset, boot configuration, system peripherals.

## 2. Prerequisites

Module 07 (memory map, boot).

## 3. Core Theory

### 3.1. Họ STM32

- Mainstream: C0, F0, F1, F3, G0, G4.
- High-performance: F2, F4, F7, H5, H7.
- Ultra-low-power: L0, L1, L4, L5, U5.
- Wireless: WB, WBA, WL. AI/vision: N6 (Cortex-M55, NPU).
- Tiêu chí chọn: hiệu năng, flash/RAM, ngoại vi cần (FDCAN, Ethernet, USB HS), công suất, giá, vòng đời (ST longevity commitment), hệ sinh thái.

**Đọc tên chip.** `STM32F446RET6`: `F4` dòng hiệu năng cao, `46` họ con (F446), `R` = 64 chân, `E` = 512 KiB flash (`C` 256 K, `E` 512 K, `G` 1 MB), `T` = LQFP, `6` = dải nhiệt −40…85 °C. Cùng một "dòng" có thể khác IP ngoại vi nên *luôn* tra reference manual của đúng họ chip. Cách chọn có phương pháp: (1) liệt kê ngoại vi bắt buộc (số UART, CAN FD, Ethernet, USB HS, ADC bao nhiêu bit); (2) tính nhu cầu flash/RAM kèm biên 30–50% (bootloader, OTA cần *gấp đôi* flash); (3) công suất/pin; (4) chân và gói; (5) chuỗi cung ứng, giá, vòng đời. NUCLEO-F446RE là điểm xuất phát tốt để học vì Cortex-M4F 180 MHz đủ nhanh và có ST-LINK gắn sẵn.

### 3.2. Kiến trúc hệ thống F446

```
  Cortex-M4F ─ I-Code ─► Flash (ART accelerator)
      │        D-Code ─►
      └ System bus ─► Bus matrix ──► AHB1 (GPIO, DMA1/2, RCC, CRC)
                          │      ──► AHB2 (USB OTG FS, DCMI)
  DMA1/DMA2 ──────────────┘      ──► AHB3 (FMC, QSPI)
                                 ──► APB1 (≤45 MHz): TIM2–7,12–14, USART2/3, UART4/5, SPI2/3, I2C1–3, CAN1/2, DAC
                                 ──► APB2 (≤90 MHz): TIM1/8–11, USART1/6, SPI1/4, ADC1–3, SDIO
```

**Đọc sơ đồ.** Hai bus ngoại vi APB nằm sau cầu nối từ AHB, nên một lần ghi thanh ghi TIM2 (APB1) chậm hơn ghi GPIO (AHB1) vì phải qua cầu và xung chậm hơn. DMA là master thứ hai trên matrix (Module 05, Mục 4.2), nhưng *không phải ngoại vi nào cũng nối được với mọi luồng DMA*: trên F4 mỗi stream/channel gắn với tập ngoại vi cố định (bảng "DMA request mapping" trong RM0390). Đây là ràng buộc lập kế hoạch ngay từ đầu: hai ngoại vi cần cùng một stream thì không dùng đồng thời được.

**Ba miền bộ nhớ truy cập khác nhau.** Flash qua I-Code/D-Code + ART; SRAM1/SRAM2 qua System bus; ngoại vi qua AHB/APB. Cũng vì thế đặt DMA buffer ở SRAM nào, và nhiều master dùng cùng SRAM sẽ tranh chấp.

### 3.3. Clock tree F446 (tối đa 180 MHz)

```
HSI 16 MHz ─┐
            ├─► PLLSRC ─► /M ─► VCO (×N) ─► /P ─► SYSCLK ─► AHB prescaler ─► HCLK (≤180)
HSE 4–26 MHz┘                                                  ├─► APB1 prescaler ─► PCLK1 (≤45)
                                                               └─► APB2 prescaler ─► PCLK2 (≤90)
```

Ví dụ NUCLEO-F446RE: HSE = 8 MHz (từ ST-LINK, bypass) → M=4 → 2 MHz vào VCO (nên trong 1–2 MHz) → N=180 → VCO 360 MHz → P=2 → 180 MHz.

| Nhánh | Chia | Tần số |
|---|---|---|
| SYSCLK/HCLK | AHB /1 | 180 MHz |
| PCLK1 | APB1 /4 | 45 MHz |
| PCLK2 | APB2 /2 | 90 MHz |
| Timer trên APB1/APB2 | ×2 nếu prescaler APB ≠ 1 | 90 / 180 MHz |

Quy tắc: nếu prescaler APB khác 1, clock của timer = 2 × PCLK.

Cần 180 MHz → bật **Over-drive** (PWR) và Flash latency 5 WS ở 2.7–3.6 V.

**Trình tự đúng để lên 180 MHz** (tránh treo hoặc lỗi lệnh): (1) bật clock PWR (`RCC->APB1ENR`), đặt `VOS` ở Scale 1; (2) bật HSE, đợi `HSERDY`; (3) cấu hình `PLLCFGR` (M, N, P, Q, nguồn); (4) bật PLL, đợi `PLLRDY`; (5) bật *Over-drive* (`PWR->CR.ODEN`, đợi `ODRDY`, rồi `ODSWEN`, đợi `ODSWRDY`); (6) đặt *Flash latency* 5 WS (`FLASH->ACR.LATENCY`) và bật prefetch/ICEN/DCEN, **trước** khi tăng tốc; (7) đặt prescaler AHB/APB; (8) chọn PLL làm SYSCLK (`RCC->CFGR.SW`) và đợi `SWS` xác nhận. Đặt sai thứ tự (ví dụ chuyển SYSCLK trước khi tăng wait state) khiến CPU lấy lệnh từ flash quá nhanh và chạy sai hoặc HardFault; `SystemClock_Config()` do CubeMX sinh ra đúng thứ tự này. Công thức wait state: Module 05, Mục 3.3.

**Cách tính clock tree, từng bước.** Bài toán: HSE = 8 MHz (từ ST-LINK trên NUCLEO, chế độ bypass), muốn `SYSCLK = 180 MHz`.

1. *Vào VCO:* `f_in = HSE / M` phải trong 1–2 MHz (nên 2 MHz để jitter thấp). Với `M = 4` → 2 MHz.
2. *VCO:* `f_VCO = f_in · N` phải trong 100–432 MHz. `N = 180` → 360 MHz.
3. *Ra hệ thống:* `SYSCLK = f_VCO / P`, `P ∈ {2, 4, 6, 8}`. `P = 2` → 180 MHz.
4. *Chia xuống bus:* `HCLK = SYSCLK / AHB_prescaler`; `PCLK1 = HCLK / APB1_prescaler ≤ 45 MHz` → `/4`; `PCLK2 ≤ 90 MHz` → `/2`.
5. *Timer:* nếu prescaler APB ≠ 1 thì clock timer = `2 · PCLK`: TIM2–7, 12–14 (APB1) chạy 90 MHz; TIM1, 8–11 (APB2) chạy 180 MHz.

Đã kiểm chứng bằng tính toán: với HSE 8 MHz và ràng buộc trên, các bộ `(M, N, P)` cho đúng 180 MHz là `(4,180,2)`, `(5,225,2)`, `(6,270,2)`, `(7,315,2)`, `(8,360,2)`. Chọn `M = 4` vì f_in = 2 MHz là giá trị khuyến nghị và N nhỏ nhất. Dùng HSI 16 MHz (không cần thạch anh) với `M = 8`, `N = 180`, `P = 2` cũng ra 180 MHz nhưng HSI sai số vài % nên không dùng khi cần UART/USB chính xác.

**Cạm bẫy khi cần 48 MHz cho USB.** USB cần chính xác 48 MHz = `f_VCO / Q`. Với VCO 360 MHz, `Q` phải là 7.5 (không hợp lệ vì Q nguyên 2–15). Với VCO 336 MHz thì `Q = 7` cho đúng 48 MHz nhưng `SYSCLK` thành 168 MHz (cấu hình quen thuộc của F407). Trên F446 giải quyết bằng *PLLSAI* tạo 48 MHz riêng. Bài học: cần USB phải tính clock *đồng thời* cho hai ràng buộc; kiểm bảng trong RM0390.

**Ba nguồn clock và hệ quả.** `HSI` 16 MHz: nội bộ, tốn không gì, sai số cỡ ±1% ở 25 °C và trôi theo nhiệt; `HSE`: thạch anh/clock ngoài, sai số hàng chục ppm; `LSE` 32.768 kHz: cho RTC (cần thạch anh đồng hồ). Sau reset, chip chạy bằng HSI 16 MHz. Khi cấu hình PLL phải chờ `HSERDY`/`PLLRDY`, rồi mới chọn làm SYSCLK; chuyển sang nguồn chưa sẵn sàng sẽ treo (nên có timeout, Module 09). **CSS** (Clock Security System) phát hiện HSE hỏng và chuyển về HSI, kèm NMI.

### 3.4. GPIO và Alternate Function

Mỗi chân có MODER (input/output/AF/analog), OTYPER, OSPEEDR, PUPDR, AFR chọn AF0–AF15. Bảng AF nằm trong datasheet; ví dụ PA2 = USART2_TX (AF7), PA3 = USART2_RX (AF7).

**Đọc bảng AF.** Datasheet có một bảng lớn "Alternate function mapping": hàng là chân, cột là AF0–AF15. Muốn dùng USART2_TX ở PA2, tìm hàng PA2, thấy `AF7 = USART2_TX`; ghi `GPIOA->AFR[0]` bits `[11:8] = 7` (PA2 nằm ở AFRL vì pin 0–7; PA10 thì ở AFRH), `MODER` bits `[5:4] = 0b10` (AF mode). Một chân chỉ có *một* AF tại một thời điểm; một chức năng ngoại vi thường có vài chân thay thế (ví dụ USART1_TX ở PA9 hoặc PB6): chọn theo layout PCB.

**Cạm bẫy phổ biến khi ngoại vi "không chạy":** (1) quên bật clock ngoại vi (`RCC->xxxENR`): ghi thanh ghi không báo lỗi nhưng không có tác dụng và đọc lại luôn 0; (2) quên bật clock GPIO hoặc đặt sai AF; (3) chân bị ngoại vi khác dùng chung (nối với ST-LINK VCP trên NUCLEO: PA2/PA3 là USART2); (4) thiếu pull-up cho I2C; (5) bị `RCC` reset ngầm. Quy trình gỡ lỗi: kiểm clock bật → chân/AF → cấu hình ngoại vi → cờ trạng thái; mỗi bước xem trực tiếp trong GDB hoặc debugger SFR view (đã gặp ở Module 05).

### 3.5. Power, reset, boot

- Reset: POR/PDR (nguồn), BOR, NRST, IWDG/WWDG, software reset. Cờ trong `RCC->CSR`.
- Power modes: Run, Sleep, Stop, Standby.
- Boot: chân BOOT0 (+ option bytes) chọn Flash, System memory, SRAM.

**Nguồn và reset.** *POR/PDR* giữ chip trong reset cho đến khi VDD vượt ngưỡng; *BOR* (tùy chọn qua option bytes, 3 mức) reset khi VDD tụt, ngăn chạy với điện áp quá thấp (flash ghi hỏng giữa chừng). *IWDG* (clock riêng LSI ≈ 32 kHz danh định, dung sai rất rộng nên timeout thật lệch nhiều: xem Module 23; độc lập clock chính) reset nếu firmware không "vuốt" định kỳ; *WWDG* chỉ chấp nhận vuốt trong cửa sổ thời gian. Nguyên nhân reset đọc từ `RCC->CSR` (`PORRSTF`, `PINRSTF`, `SFTRSTF`, `IWDGRSTF`, `WWDGRSTF`, `BORRSTF`, `LPWRRSTF`) và xóa bằng `RMVF`; nên log nguyên nhân reset lúc khởi động (kết hợp `.noinit`, Module 07).

**Chế độ công suất (khái niệm; số đo xem datasheet).** *Run*: mọi thứ chạy. *Sleep* (`WFI`/`WFE`): chỉ dừng CPU, ngoại vi chạy tiếp, thức dậy rất nhanh. *Stop*: dừng gần hết clock miền 1.2 V, giữ nội dung RAM và thanh ghi; thức dậy bằng EXTI/RTC; mất thêm thời gian khởi động lại clock (phải cấu hình lại PLL). *Standby*: tắt miền 1.2 V gần như hoàn toàn, mất RAM (trừ backup SRAM), thức dậy như reset. Dòng tiêu thụ giảm theo thứ tự đó (mức µA cho Stop/Standby so với chục mA khi Run ở 180 MHz); chi tiết và đo thực tế ở Module 18.

### 3.6. System peripherals

RTC + backup domain, CRC unit (CRC-32 Ethernet), RNG (có trên F4 một số dòng), unique device ID tại 0x1FFF7A10, option bytes (RDP, BOR level, WRP), IWDG/WWDG.

**Một vài chi tiết.** `Unique ID` 96 bit ở `0x1FFF_7A10` (ba từ 32 bit) là duy nhất mỗi chip: dùng làm serial hoặc khóa dẫn xuất (không phải bí mật). *Option bytes* (đọc: RM0390 mục Flash) gồm `RDP` (Read protection: Level 0 mở, Level 1 chặn đọc flash qua debug, **Level 2 không thể quay lại**: *đừng đặt khi chưa chắc chắn*), mức `BOR`, `WRP` (chống ghi sector), và cấu hình watchdog phần cứng. Đổi `RDP` từ Level 1 về 0 sẽ *xóa toàn bộ flash*. `RTC` và `backup domain` (4 KiB SRAM sao lưu, thanh ghi backup) sống nhờ chân VBAT khi mất nguồn chính nếu có pin.

## 4. Deep Dive

### 4.1. Cách đọc tài liệu ST

| Tài liệu | Dùng để |
|---|---|
| Datasheet (DS10693 cho F446) | Đặc tính điện, pinout, bảng AF, giới hạn tần số, sơ đồ khối |
| Reference Manual (RM0390) | Mô tả chi tiết thanh ghi và hoạt động của mọi peripheral |
| Programming Manual (PM0214) | Lệnh và register lõi Cortex-M4 |
| Errata (ES0432) | Lỗi silicon và workaround |
| UM1724 | Schematic và hướng dẫn board NUCLEO-64 |
| ARM Cortex-M4 TRM, Generic User Guide | Chi tiết lõi |

Quy trình tìm thanh ghi: bảng memory map ở RM → địa chỉ base peripheral → chương peripheral → mục "register map" → offset từng thanh ghi → mô tả từng bit (reset value, access).

**Cách đọc nhanh một datasheet.** Đi theo thứ tự: (1) *Description/Features*: tần số, flash, RAM, ngoại vi; (2) *Pinouts and pin description*: chân nào nối gì, chịu 5 V (FT) hay không; (3) *Electrical characteristics*: điện áp, dòng tối đa, thời gian wait state flash, đặc tính ADC (bảng `R_AIN` ở Module 04), tiêu thụ; (4) *Absolute maximum ratings*: vượt là hỏng chip, khác với điều kiện hoạt động khuyến nghị. Trong reference manual, thanh ghi nào cũng có: tên, offset, giá trị reset, và mỗi bit có kiểu truy cập (`rw`, `r`, `w`, `rc_w1` (đọc xóa/ghi 1 xóa), `rs`...). Đọc kiểu truy cập trước khi viết code.

**Errata** (ES0432 cho dòng F446) liệt kê lỗi silicon kèm *workaround*; mỗi project nên đọc một lần và ghi lại các mục liên quan ngoại vi đang dùng (ví dụ I2C, ADC, DMA, USART hay gặp). Khi hành vi lạ không giải thích được bằng RM, errata là chỗ cần xem trước khi nghi ngờ code.

### 4.2. Khác biệt IP ngoại vi giữa các dòng

- GPIO của F1 (CRL/CRH) khác các dòng sau.
- I2C F1/F4 (IP cũ) khác I2C F0/G4/H7 (TIMINGR).
- DMA F4: stream/channel cố định; G4/H7: DMAMUX.
- CAN F4: bxCAN (không CAN FD); G4/H7: FDCAN.
- ADC: nhiều thế hệ, tên thanh ghi khác nhau.

Luôn đối chiếu RM của đúng dòng chip.

### 4.3. Đo clock bằng MCO

MCO1 (PA8) xuất HSI/LSE/HSE/PLL chia 1–5; MCO2 (PC9) xuất SYSCLK/PLLI2S/HSE/PLL. Đo bằng oscilloscope/logic analyzer để kiểm chứng cấu hình PLL.

**Cách tra thanh ghi, ví dụ cụ thể.** Muốn tìm địa chỉ `GPIOA->BSRR`: RM0390 → bảng memory map → GPIOA ở `0x4002_0000` → mục "GPIO register map" → BSRR offset `0x18` → `0x4002_0018` (khớp Module 05). Lặp lại cho `MODER` (0x00), `OTYPER` (0x04), `OSPEEDR` (0x08), `PUPDR` (0x0C), `IDR` (0x10), `ODR` (0x14), `BSRR` (0x18), `LCKR` (0x1C), `AFRL` (0x20), `AFRH` (0x24). Đối chiếu với `stm32f446xx.h` (struct `GPIO_TypeDef`): thứ tự thành viên phải trùng offset, một cách kiểm chứng offset tự động: `_Static_assert(offsetof(GPIO_TypeDef, BSRR) == 0x18, "")`.

## 5. STM32 Implementation

- Xác định mọi peripheral cần dùng: bus, bit clock enable, chân và AF.
- Dựng bảng:

| Peripheral | Bus | Base | Enable bit | Chân (AF) |
|---|---|---|---|---|
| GPIOA | AHB1 | 0x4002_0000 | RCC_AHB1ENR[0] | — |
| USART2 | APB1 | 0x4000_4400 | RCC_APB1ENR[17] | PA2/PA3 (AF7) |
| TIM2 | APB1 | 0x4000_0000 | RCC_APB1ENR[0] | PA0… (AF1) |
| ADC1 | APB2 | 0x4001_2000 | RCC_APB2ENR[8] | PA0… (analog) |
| DMA1 | AHB1 | 0x4002_6000 | RCC_AHB1ENR[21] | — |

## 6. Register-level Implementation

Cấu hình MCO1 xuất HSE/… (xem ví dụ đầy đủ ở Module 09). Tính clock bằng hàm:

```c
uint32_t pllclk(uint32_t hse, uint32_t m, uint32_t n, uint32_t p)
{ return (hse / m) * n / p; }       // (8M/4)*180/2 = 180 MHz
```

Kiểm tra ràng buộc: `1 MHz ≤ hse/m ≤ 2 MHz` (khuyến nghị 2 MHz), `100 ≤ VCO ≤ 432 MHz`, `SYSCLK ≤ 180 MHz`. Viết `assert` host cho các ràng buộc này.

**Kiểm tra bằng host (đề xuất cho hàm ở trên).** Test cần bao quát ít nhất: `(8M,4,180,2) → 180 MHz`; ngưỡng biên (`hse/m = 1 MHz` và `2 MHz` hợp lệ; `2.5 MHz` không); `VCO = 432 MHz` hợp lệ, `433 MHz` không; `P ∈ {2,4,6,8}` còn `P = 3` không hợp lệ; trường hợp chia nguyên (M không chia hết HSE). Hàm trả về `bool` kèm kết quả qua con trỏ sẽ dễ test hơn là trả thẳng tần số, và cho phép từ chối cấu hình sai thay vì cấu hình sai chip.

## 7. HAL/LL Comparison

Mở CubeMX, cấu hình clock 180 MHz cho F446, sinh code và so sánh `SystemClock_Config()` với bảng cấu hình tự tính (M, N, P, prescaler, flash latency, Over-drive).

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 08.1 | Đọc datasheet/RM: điền bảng peripheral – bus – base – enable bit | Đúng cho ≥ 10 peripheral |
| 08.2 | Vẽ clock tree cho cấu hình 180 MHz | Có đủ SYSCLK, HCLK, PCLK1/2, timer clock |
| 08.3 | Phân tích memory map (xem lại Module 05) | Có địa chỉ DMA, GPIO, NVIC, SCB |
| 08.4 | Tìm GPIO register (MODER, ODR, BSRR, AFR) trong RM | Ghi địa chỉ tuyệt đối từng thanh ghi của GPIOA |
| 08.5 | Đo clock thực tế bằng MCO | Sai lệch ≤ 1% so với tính toán |
| 08.6 | Đọc errata ES0432 | Liệt kê ≥ 3 lỗi và workaround liên quan |

**Gợi ý thực hiện từng lab:**

- *08.1:* với mỗi peripheral lấy ba thông tin từ ba nơi: *base* từ bảng memory map RM0390, *bus* cũng từ đó, *enable bit* từ mô tả `RCC_AHB1ENR/APB1ENR/APB2ENR`; kiểm chéo bằng `stm32f446xx.h` (`USART2_BASE`, `RCC_APB1ENR_USART2EN_Pos`).
- *08.2:* vẽ đúng tỉ lệ các hộp M, N, P, AHB, APB1, APB2, nhân đôi timer; ghi giá trị cho cả hai cấu hình (HSE 8 MHz và HSI 16 MHz).
- *08.3:* hoàn thiện bảng trong Mục 3.4 của Module 05 và thêm DMA1 `0x4002_6000`, DMA2 `0x4002_6400`, RCC `0x4002_3800`, SysTick `0xE000_E010`, NVIC `0xE000_E100`, SCB `0xE000_ED00`.
- *08.4:* đọc thử bằng GDB `x/10wx 0x40020000` sau khi bật clock và đặt `MODER` PA5 = output.
- *08.5:* cấu hình MCO1 (PA8) xuất HSE, SYSCLK/chia; đo bằng logic analyzer hoặc oscilloscope; chia 4 cho SYSCLK 180 MHz thành 45 MHz thường quá nhanh cho probe/dây dài: chia 5 hoặc xuất HSE chia 1 (8 MHz) trước. Sai số kỳ vọng ≤ 1% so với tính toán khi dùng HSE; HSI có thể lệch hơn.
- *08.6:* tải ES0432, đọc mục các ngoại vi đã dùng, ghi bảng: mã lỗi, ngoại vi, điều kiện kích hoạt, workaround, và quyết định của bạn (có ảnh hưởng không).

## 9. Engineering Challenges

1. So sánh F446 với G474 và H743: lập bảng khác biệt về Flash/RAM, DMA, CAN, ADC, clock tối đa.
2. Đo nhiễu của HSI so với HSE bằng cách đếm chu kỳ so với tham chiếu.
3. Dùng unique device ID tạo serial number cho thiết bị.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích bus, clock tree, boot, reset |
| L2 | Tự đọc tài liệu và tìm đúng thanh ghi |
| L3 | Tìm nguyên nhân peripheral "không chạy" do thiếu clock/AF |
| L4 | Bộ tài liệu tra cứu cho chip dùng trong project |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *HSE = 8 MHz, M = 8, N = 336, P = 2. SYSCLK?* `8/8 = 1 MHz`; VCO = 336 MHz; SYSCLK = 168 MHz.
2. *Cấu hình trên có hợp lệ về mặt giới hạn không?* Có: f_in = 1 MHz (trong 1–2), VCO 336 ∈ [100, 432], SYSCLK 168 ≤ 180.
3. *APB1 prescaler = 4 với HCLK = 180 MHz: PCLK1 và clock TIM2?* PCLK1 = 45 MHz; vì prescaler ≠ 1 nên TIM2 = 90 MHz.
4. *Ghi `USART2->CR1` không có tác dụng và đọc về 0. Nghi ngờ gì?* Chưa bật `RCC_APB1ENR` bit 17.
5. *Đặt RDP Level 2 có hậu quả gì?* Không thể gỡ, mất khả năng debug và nạp lại; đừng đặt khi chưa chắc.
6. *Vì sao đặt flash latency trước khi tăng SYSCLK?* Nếu không flash không kịp trả lệnh, CPU thực thi sai.

