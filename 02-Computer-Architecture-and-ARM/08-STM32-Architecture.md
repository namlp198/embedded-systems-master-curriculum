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

### 3.4. GPIO và Alternate Function

Mỗi chân có MODER (input/output/AF/analog), OTYPER, OSPEEDR, PUPDR, AFR chọn AF0–AF15. Bảng AF nằm trong datasheet; ví dụ PA2 = USART2_TX (AF7), PA3 = USART2_RX (AF7).

### 3.5. Power, reset, boot

- Reset: POR/PDR (nguồn), BOR, NRST, IWDG/WWDG, software reset. Cờ trong `RCC->CSR`.
- Power modes: Run, Sleep, Stop, Standby.
- Boot: chân BOOT0 (+ option bytes) chọn Flash, System memory, SRAM.

### 3.6. System peripherals

RTC + backup domain, CRC unit (CRC-32 Ethernet), RNG (có trên F4 một số dòng), unique device ID tại 0x1FFF7A10, option bytes (RDP, BOR level, WRP), IWDG/WWDG.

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

### 4.2. Khác biệt IP ngoại vi giữa các dòng

- GPIO của F1 (CRL/CRH) khác các dòng sau.
- I2C F1/F4 (IP cũ) khác I2C F0/G4/H7 (TIMINGR).
- DMA F4: stream/channel cố định; G4/H7: DMAMUX.
- CAN F4: bxCAN (không CAN FD); G4/H7: FDCAN.
- ADC: nhiều thế hệ, tên thanh ghi khác nhau.

Luôn đối chiếu RM của đúng dòng chip.

### 4.3. Đo clock bằng MCO

MCO1 (PA8) xuất HSI/LSE/HSE/PLL chia 1–5; MCO2 (PC9) xuất SYSCLK/PLLI2S/HSE/PLL. Đo bằng oscilloscope/logic analyzer để kiểm chứng cấu hình PLL.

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
