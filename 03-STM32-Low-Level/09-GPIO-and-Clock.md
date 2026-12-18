# Module 09. GPIO & Clock Configuration

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** Module 03, 08

## 0. Module Info

**Deliverable:** GPIO và RCC driver register-level, API độc lập chip; unit test host cho logic; tần số trên MCO khớp tính toán.

**Tiêu chí đạt:**
- SYSCLK = 180 MHz (đo bằng MCO + logic analyzer, sai lệch ≤ 0.5%).
- Blink LD2 bằng BSRR (ghi atomic), đọc B1 bằng polling có chống dội.
- Driver có API `gpio_init/write/read/toggle`, không include header HAL.

## 1. Learning Objectives

1. Cấu hình GPIO ở mức register (mode, type, speed, pull, AF).
2. Dùng BSRR để set/clear atomic thay vì đọc-sửa-ghi ODR.
3. Cấu hình HSE, PLL, prescaler, flash latency, over-drive để đạt 180 MHz.
4. Dùng Clock Security System (CSS) và MCO.
5. Thiết kế GPIO driver dùng chung nhiều project.

## 2. Prerequisites

Module 03 (pull-up, push-pull, mức logic), Module 08 (clock tree, bảng peripheral).

## 3. Core Theory

### 3.1. Kiến trúc chân GPIO

```
        ┌────── Input data register (IDR) ◄── Schmitt trigger ◄──┐
 Chân ──┤                                                        │
        └── Output driver (push-pull / open-drain) ◄── ODR / AF ─┘
              pull-up / pull-down (PUPDR)
```

Thanh ghi mỗi port (GPIOx): `MODER` (2 bit/chân: 00 in, 01 out, 10 AF, 11 analog), `OTYPER` (0 PP, 1 OD), `OSPEEDR` (2 bit), `PUPDR` (00 none, 01 up, 10 down), `IDR`, `ODR`, `BSRR` (bit 0–15 set, 16–31 reset), `LCKR`, `AFRL/AFRH` (4 bit/chân).

**Từng thanh ghi làm gì, ví dụ PA5.** Muốn PA5 là đầu ra push-pull: `MODER[11:10] = 01` (mỗi chân 2 bit, chân n ở bit `2n+1:2n`). Giá trị reset của `GPIOA->MODER` trên F4 là `0xA800_0000` (PA13/14/15 mặc định ở chế độ AF cho SWD/JTAG, còn lại input), nên đặt PA5 output cho `0xA800_0400`; đã kiểm bằng tính toán. Quan trọng: *đừng ghi đè cả `MODER`* (mất cấu hình SWD ở PA13/PA14 khiến debugger mất kết nối); luôn đọc-sửa-ghi chỉ trường cần đổi (như `gpio_init_pin` ở Mục 6).

- **MODER:** `00` input (mặc định), `01` output, `10` AF, `11` analog (ngắt Schmitt trigger, dùng cho ADC/DAC và để giảm tiêu thụ chân không dùng).
- **OTYPER:** push-pull kéo cả lên lẫn xuống; open-drain chỉ kéo xuống, mức cao nhờ điện trở kéo lên bên ngoài hoặc `PUPDR` (cho I2C, bus chia sẻ, dịch mức; xem Module 03).
- **OSPEEDR:** tốc độ *slew* của cạnh, không phải tần số tối đa lập trình được. Cạnh nhanh hơn → nhiễu EMI và overshoot nhiều hơn; chọn chậm nhất mà vẫn đạt tần số tín hiệu (LED/nút: Low; SPI vài MHz: Medium/Fast; SDIO/QSPI: High). Giá trị tần số tương ứng của mỗi mức (khoảng 2/25/50/100 MHz) phụ thuộc VDD và tải; tra bảng "I/O AC characteristics" trong datasheet.
- **PUPDR:** điện trở kéo nội (khoảng 40 kΩ, phụ thuộc chip); hiệu lực với cả chế độ input lẫn AF/output open-drain.
- **IDR/ODR:** IDR phản ánh mức thật tại chân (kể cả khi chân đang là output, hữu ích để đọc lại); `ODR` là chốt đầu ra.
- **LCKR:** khóa cấu hình chân đến khi reset (chống đổi nhầm); ít dùng nhưng quan trọng với an toàn.
- **AFRL/AFRH:** 4 bit mỗi chân, chọn AF0–AF15; chân 0–7 ở `AFRL` (`AFR[0]`), 8–15 ở `AFRH` (`AFR[1]`). Chỉ có tác dụng khi `MODER = 10`.

**Chân chưa dùng:** để input floating có thể làm dòng rò tăng; nên cấu hình analog hoặc input có pull cho chân không nối (nhất là ứng dụng pin). Chân đầu vào để nổi gây nhiễu hoặc tiêu thụ thêm điện (Module 03).

### 3.2. Vì sao dùng BSRR

`ODR |= x` là đọc-sửa-ghi: nếu ngắt xảy ra giữa chừng và cũng ghi ODR, thay đổi bị mất. `BSRR` là ghi một lần, chỉ tác động bit được set; atomic với ngắt.

**Đọc-sửa-ghi trong C trông thế nào và vì sao đáng ngại.** `GPIOA->ODR |= (1u << 5)` biên dịch thành `ldr; orr; str` (đã kiểm ở Module 05): ba lệnh. Nếu ngắt xảy ra sau `ldr` và ISR thực hiện `GPIOA->ODR ^= (1u << 6)`, thì khi chương trình chính tiếp tục, nó ghi lại giá trị *cũ* của bit 6 và xóa thay đổi của ISR. Bug này chỉ xuất hiện với xác suất thấp và khó tái hiện. `BSRR` giải quyết: ghi `1` ở bit `n` (0–15) đặt chân n lên 1; ghi `1` ở bit `n+16` đặt chân n về 0; ghi `0` ở các bit khác *không* làm gì. Vì thế `GPIOA->BSRR = (1u << 5)` đặt PA5, `GPIOA->BSRR = (1u << (5 + 16))` xóa PA5, và `GPIOA->BSRR = (1u << 5) | (1u << (6 + 16))` đặt PA5 *đồng thời* xóa PA6 trong một chu kỳ bus: cách tạo bus song song hoặc đảo hai pha không bị xoắn.

**Toggle thì sao?** Không có thanh ghi toggle nguyên tử; phải dựa vào trạng thái hiện tại: `GPIOA->BSRR = (GPIOA->ODR & (1u << 5)) ? (1u << (5+16)) : (1u << 5);` có đọc `ODR` nhưng ghi nguyên tử, nhược điểm duy nhất là nếu ISR đổi cùng chân đó giữa đọc và ghi thì vẫn xung đột; nên mỗi chân chỉ do một ngữ cảnh (chính hoặc ISR) điều khiển. (Bit-banding trên M4 là cách khác nhưng không dùng được trên M7, Module 05.)

### 3.3. Clock source

- **HSI** 16 MHz RC nội (sai số vài %), **HSE** thạch anh/clock ngoài (chính xác), **LSE** 32.768 kHz (RTC), **LSI** ~32 kHz danh định (IWDG; dung sai rộng, xem Module 23).
- **PLL:** `f_VCO = f_in / M × N`; `SYSCLK = f_VCO / P`; `USB = f_VCO / Q` (cần 48 MHz).

**Bốn nguồn clock, so sánh.** `HSI` 16 MHz: không cần linh kiện ngoài, sẵn sàng ngay sau reset, nhưng sai số cỡ vài % tùy nhiệt độ và hiệu chuẩn (đủ cho blink/UART với dung sai baud lớn, không đủ cho USB hay giao tiếp tốc độ cao chính xác). `HSE` 4–26 MHz: thạch anh ngoài (hàng chục ppm) hoặc clock ngoài ở chế độ *bypass*. Trên NUCLEO-F446RE, HSE = 8 MHz do ST-LINK cấp qua chân MCO; cần `HSEBYP` đặt (ví dụ `RCC->CR |= RCC_CR_HSEBYP | RCC_CR_HSEON`, đặt `HSEBYP` *trước hoặc cùng lúc* `HSEON`); nên kiểm tra cấu hình cầu hàn trong UM1724 nếu board của bạn bị thay đổi. `LSE` 32.768 kHz cho RTC (chia 2¹⁵ ra đúng 1 Hz). `LSI` ~32 kHz RC nội, chỉ cho IWDG/tự đánh thức, sai số lớn (vài chục %).

**Sai số clock → sai số ngoại vi.** HSI sai ±1% làm baud UART lệch ±1% ngoài sai số chia số nguyên; giới hạn thực tế của UART là ±2–3% tổng cộng. Với `HSE ±50 ppm` nó không còn đáng kể. Với USB/CAN/Ethernet bắt buộc dùng HSE (hoặc bộ dao động có độ chính xác). Cẩn thận: dùng HSI để đếm "đúng 1 giây" cho phép sai số vài giây mỗi giờ.

**Tính PLL (nhắc lại Module 08):** `VCO_in = f_in/M ∈ [1,2] MHz`, `VCO = VCO_in·N ∈ [100,432] MHz`, `SYSCLK = VCO/P`, `USB = VCO/Q = 48 MHz`. Cặp `M=4, N=180, P=2` cho 180 MHz; cặp `Q=7` chỉ để PLLQ có giá trị hợp lệ (360/7 ≈ 51.4 MHz, *không* phải 48 MHz nên USB phải dùng PLLSAI).

### 3.4. Flash latency

Tần số CPU cao hơn tốc độ đọc flash → cần wait state. F446 (VDD 2.7–3.6 V): 0 WS ≤ 30 MHz, +1 WS mỗi 30 MHz; 180 MHz cần 5 WS. Bật prefetch, I-cache, D-cache của ART accelerator.

**Cơ chế wait state.** Flash đọc theo từ rộng (128 bit trên F4) với thời gian truy cập cố định cỡ vài chục ns; muốn CPU chạy nhanh hơn, phải đợi thêm chu kỳ. `FLASH->ACR.LATENCY = n` thêm `n` wait state. Công thức xấp xỉ ở 2.7–3.6 V là `n = ceil(HCLK / 30 MHz) − 1`: 180 MHz → `ceil(6) − 1 = 5`; 168 MHz → `ceil(5.6) − 1 = 5`; 90 MHz → 2. Điện áp thấp hơn (2.1–2.4 V) làm ngưỡng nhỏ hơn nên cần nhiều wait state hơn; xem bảng trong RM0390.

**Ba cờ của ART.** `PRFTEN` (prefetch lệnh kế), `ICEN` (bộ đệm lệnh), `DCEN` (bộ đệm dữ liệu cho hằng trong flash). Bật cả ba cho hiệu năng tốt nhất; có thể làm thời gian chạy *kém tất định* hơn (Module 05, Mục 3.3). Lưu ý: ART có thể bị **xóa (reset)** bằng `ICRST`/`DCRST` (chỉ khi cache tắt) sau khi ghi/xóa flash để tránh đọc lệnh cũ.

## 4. Deep Dive

### 4.1. Trình tự cấu hình 180 MHz

1. Bật HSE (bypass nếu nguồn từ ST-LINK), đợi `HSERDY`.
2. Bật clock PWR; đặt VOS Scale 1; bật Over-drive (`ODEN`), đợi `ODRDY`, bật `ODSWEN`, đợi `ODSWRDY`.
3. Đặt `FLASH->ACR`: LATENCY = 5, PRFTEN, ICEN, DCEN.
4. Đặt prescaler: AHB /1, APB1 /4, APB2 /2.
5. Cấu hình PLL (M, N, P, nguồn HSE), bật PLL, đợi `PLLRDY`.
6. Chọn SYSCLK = PLL, đợi `SWS` = PLL.

Thứ tự quan trọng: tăng wait state **trước** khi tăng tần số; giảm wait state **sau** khi giảm tần số.

**Giải thích lý do cho từng bước (4.1).**

- *Vì sao bật PWR trước Over-drive:* các bit `VOS`/`ODEN` nằm trong `PWR->CR`, mà ngoại vi PWR có clock gating (`RCC->APB1ENR.PWREN`); không bật thì ghi không có tác dụng (Mục 4.2).
- *Vì sao Over-drive:* ở 180 MHz lõi cần điện áp lõi cao hơn mức Scale 1 thông thường. Over-drive tăng điện áp nội của miền 1.2 V tối đa; tần số cao nhất cho phép: ≤ 168 MHz không cần over-drive, 168–180 MHz bắt buộc có (kiểm giá trị chính xác trong bảng của RM0390).
- *Vì sao latency trước prescaler/PLL:* khi SYSCLK tăng lên mà wait state còn thấp, lệnh lấy từ flash bị sai. Ngược lại khi giảm tần số, giảm wait state *sau*.
- *Vì sao prescaler APB trước khi chuyển sang PLL:* khi SYSCLK nhảy lên 180 MHz, nếu APB1 vẫn chia 1 thì PCLK1 = 180 MHz > 45 MHz tối đa cho ngoại vi APB1 (vi phạm giới hạn trong vài chu kỳ).
- *Vì sao đợi `SWS`:* chuyển SYSCLK không tức thời; chỉ khi `SWS` báo PLL thì mới thực sự chạy bằng PLL.

**Một lưu ý về đoạn code mẫu.** `RCC->PLLCFGR = ...` ghi đè cả thanh ghi: các trường không nhắc tới (ví dụ `PLLR` trên F446) bị đặt về 0. Trên F446 `PLLR` chỉ ảnh hưởng clock của một số ngoại vi (I2S/SAI/SPDIF-Rx) và giá trị 0 không hợp lệ; nếu dùng các ngoại vi này, đặt `PLLR` hợp lệ (ví dụ 2) và kiểm tra tên macro trong `stm32f446xx.h`. Với ứng dụng chỉ dùng GPIO/UART/timer thì không bị ảnh hưởng. Phiên bản CubeMX sinh ra đặt đủ các trường này.

**Thêm timeout.** Mọi vòng `while (!(... RDY)) {}` ở trên đều có nguy cơ treo vĩnh viễn nếu phần cứng không đáp ứng (HSE hỏng, thạch anh chưa có). Bản chuẩn đếm số lần hoặc đọc `SysTick`/DWT và trả mã lỗi `CLOCK_ERR_HSE`, rồi *rơi về HSI* (hàm `clock_set_hsi_fallback` ở Mục 9).

### 4.2. Clock gating

Peripheral không có clock thì thanh ghi không ghi được (đọc ra 0). Quên bật `RCC->AHB1ENR`/`APBxENR` là lỗi hàng đầu của người mới. Sau khi bật clock nên đọc lại thanh ghi (hoặc dùng `__DSB`) để chắc clock đã ổn định trước khi truy cập.

### 4.3. CSS

Khi bật `CSSON`, mất HSE sẽ chuyển sang HSI và sinh NMI; handler phải xử lý (báo lỗi, vào safe state).

**Các trường hợp CSS xử lý.** CSS (`RCC->CR.CSSON`) giám sát HSE: nếu HSE mất (thạch anh hỏng, hở mạch), phần cứng *tự chuyển SYSCLK về HSI*, tắt PLL nếu đang chạy từ HSE, và phát **NMI** (ngắt không che được); handler `NMI_Handler` nên xóa cờ (`RCC->CIR.CSSC`), ghi nhận lỗi, và đưa hệ thống vào trạng thái an toàn hoặc chạy suy giảm. Lúc này tần số đã đổi (16 MHz thay vì 180 MHz) nên *mọi baud rate, timer, PWM đều sai* trừ khi bạn tính lại; trong hệ thống an toàn phải tắt tải hoặc báo lỗi, không tiếp tục như bình thường.

## 5. STM32 Implementation

API driver:

```c
typedef enum { GPIO_IN, GPIO_OUT, GPIO_AF, GPIO_ANALOG } gpio_mode_t;
typedef enum { GPIO_PUSH_PULL, GPIO_OPEN_DRAIN } gpio_otype_t;
typedef enum { GPIO_PULL_NONE, GPIO_PULL_UP, GPIO_PULL_DOWN } gpio_pull_t;
typedef enum { GPIO_SPEED_LOW, GPIO_SPEED_MED, GPIO_SPEED_FAST, GPIO_SPEED_HIGH } gpio_speed_t;

typedef struct { gpio_mode_t mode; gpio_otype_t otype; gpio_pull_t pull; gpio_speed_t speed; uint8_t af; } gpio_cfg_t;

typedef struct { void *port; uint8_t pin; } gpio_pin_t;

int  gpio_init(gpio_pin_t p, const gpio_cfg_t *cfg);
void gpio_write(gpio_pin_t p, bool level);
bool gpio_read(gpio_pin_t p);
void gpio_toggle(gpio_pin_t p);
```

BSP map (`board_f446.h`): `#define LED_LD2 ((gpio_pin_t){GPIOA, 5})`, `#define BTN_B1 ((gpio_pin_t){GPIOC, 13})`. Application chỉ biết `LED_LD2`. BSP là gì, gồm gì và test thế nào: Module 14, Mục 3.6.

## 6. Register-level Implementation

Dùng CMSIS device header chỉ để có định nghĩa thanh ghi (`stm32f446xx.h`), không dùng HAL.

```c
void gpio_init_pin(GPIO_TypeDef *g, uint8_t pin, uint8_t mode, uint8_t otype, uint8_t pull, uint8_t speed, uint8_t af)
{
    g->MODER   = (g->MODER   & ~(3u << (pin * 2u))) | ((uint32_t)mode  << (pin * 2u));
    g->OTYPER  = (g->OTYPER  & ~(1u << pin))        | ((uint32_t)otype << pin);
    g->OSPEEDR = (g->OSPEEDR & ~(3u << (pin * 2u))) | ((uint32_t)speed << (pin * 2u));
    g->PUPDR   = (g->PUPDR   & ~(3u << (pin * 2u))) | ((uint32_t)pull  << (pin * 2u));
    uint32_t idx = pin >> 3, sh = (pin & 7u) * 4u;
    g->AFR[idx] = (g->AFR[idx] & ~(0xFu << sh)) | ((uint32_t)af << sh);
}
static inline void gpio_set(GPIO_TypeDef *g, uint8_t pin)   { g->BSRR = 1u << pin; }
static inline void gpio_clear(GPIO_TypeDef *g, uint8_t pin) { g->BSRR = 1u << (pin + 16u); }
```

Cấu hình clock 180 MHz:

```c
void clock_180mhz(void)
{
    RCC->CR |= RCC_CR_HSEBYP | RCC_CR_HSEON;
    while (!(RCC->CR & RCC_CR_HSERDY)) { }

    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    PWR->CR |= PWR_CR_VOS;                                   // Scale 1
    PWR->CR |= PWR_CR_ODEN;      while (!(PWR->CSR & PWR_CSR_ODRDY)) { }
    PWR->CR |= PWR_CR_ODSWEN;    while (!(PWR->CSR & PWR_CSR_ODSWRDY)) { }

    FLASH->ACR = FLASH_ACR_LATENCY_5WS | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;

    RCC->CFGR = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;

    RCC->PLLCFGR = (4u << RCC_PLLCFGR_PLLM_Pos) | (180u << RCC_PLLCFGR_PLLN_Pos)
                 | (0u << RCC_PLLCFGR_PLLP_Pos)            /* P = 2 */
                 | RCC_PLLCFGR_PLLSRC_HSE | (7u << RCC_PLLCFGR_PLLQ_Pos);
    RCC->CR |= RCC_CR_PLLON;     while (!(RCC->CR & RCC_CR_PLLRDY)) { }

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }
}
```

Xuất clock ra PA8 (MCO1, AF0) để đo: `RCC->CFGR |= (0x3u << RCC_CFGR_MCO1_Pos) | (0x6u << RCC_CFGR_MCO1PRE_Pos)` (nguồn PLL, chia 4 → 45 MHz; kiểm tra tần số tối đa chân xuất, thường nên chia để ≤ 50 MHz).

**Giải thích `gpio_init_pin`.** Mỗi dòng dùng mẫu "xóa trường rồi ghi trường": `(reg & ~(mask << shift)) | (val << shift)`: tránh ảnh hưởng chân khác. `idx = pin >> 3` chọn `AFRL` (pin 0–7) hay `AFRH` (8–15); `(pin & 7) * 4` là vị trí 4 bit trong thanh ghi đó. Đã kiểm bằng tính toán: PA2 với AF7 → `AFR[0]` trường `[11:8] = 7`, giá trị `0x700`; PA5 output → `MODER` thêm `0x400` (như ví dụ Mục 3.1). Thứ tự đúng khi bật một chân AF *đang có tín hiệu*: đặt `AFR` và các thuộc tính (`otype`, `speed`, `pull`) *trước*, đổi `MODER` *cuối cùng* để chân không phát xung giả trong lúc cấu hình dở; với output, ghi mức ban đầu vào `ODR`/`BSRR` trước khi đổi `MODER` sang output để tránh một "glitch" (ví dụ relay chạm một xung); đây là điểm hay bị bỏ qua.

**Về `clock_180mhz` và MCO.** Dòng MCO1: `MCO1[22:21] = 0b11` chọn nguồn PLL, `MCO1PRE[26:24] = 0b110` chia 4: `180/4 = 45 MHz`. Nhưng bạn phải *đồng thời* bật clock GPIOA, đặt PA8 ở AF0, và tốc độ `High`, nếu không chân chỉ xuất ra xung méo. Với 45 MHz, dây nối dài và probe thông thường đã làm méo dạng sóng; nên chọn chia 5 (36 MHz) hoặc xuất HSE (8 MHz) để kiểm tra trước. Đo bằng logic analyzer cần tần số lấy mẫu ít nhất gấp 4–5 lần tín hiệu.

**API `gpio_pin_t { void *port; uint8_t pin; }`.** Dùng `void *` để API không phụ thuộc header của chip, và để test host dùng `fake_gpio_t` thay thế (Lab 09.6); nhược điểm là mất kiểm tra kiểu. Một biến thể dùng `struct gpio_port_ops` hoặc "bảng cổng" cho phép thay phần cứng giả/thật khi chạy mà không đổi mã ứng dụng. Gợi ý test host: khởi tạo cấu trúc giả `{MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, AFR[2]}` và mô phỏng BSRR (set/reset) rồi kiểm tra `ODR` suy ra; kiểm tra các `pin` biên 0 và 15 và việc không chạm các chân khác.

## 7. HAL/LL Comparison

| Việc | Register | LL | HAL |
|---|---|---|---|
| Đặt chân | `GPIOA->BSRR = 1<<5` | `LL_GPIO_SetOutputPin` | `HAL_GPIO_WritePin` |
| Cấu hình | MODER/OTYPER/... | `LL_GPIO_Init` | `HAL_GPIO_Init` |
| Clock | RCC register | `LL_RCC_*`, `LL_UTILS_*` | `HAL_RCC_OscConfig` + `HAL_RCC_ClockConfig` |

So sánh: kích thước code (`size`), số chu kỳ của `write` (DWT), số lệnh ở `-Os`. Điền bảng ở Module 00 mục 7.

**Cách đo hiệu năng toggle công bằng (cho Lab 09.1 và Thử thách 1).** Dùng cùng chân, cùng clock và `-O2`, chạy hàm toggle 1 triệu lần trong vòng lặp *không có gì khác* rồi đo bằng DWT CYCCNT; so sánh chu kỳ/lần. Kỳ vọng định tính: BSRR (một `str`) nhanh nhất; `ODR ^= x` (ba lệnh) chậm hơn; `HAL_GPIO_TogglePin` còn thêm lời gọi hàm và kiểm tra tham số nên chậm hơn nữa. Tần số sóng vuông đo trên chân luôn thấp hơn tốc độ lệnh vì còn phí vòng lặp và nhánh; kích thước slew (`OSPEEDR`) và tải điện dung của dây/probe quyết định dạng cạnh, không phải số lệnh. *Đừng* ghi số cụ thể vào báo cáo nếu bạn chưa đo.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 09.1 | Blink LED bằng register (BSRR) | Tần số blink đúng 1 Hz ±1%; đo toggle tối đa bằng logic analyzer |
| 09.2 | Đọc nút bằng polling + chống dội (Module 03) | Không đếm sai khi nhấn nhanh 100 lần |
| 09.3 | `ODR` đọc-sửa-ghi so với `BSRR` khi ISR (SysTick) ghi cùng port | Phát hiện được bit bị ghi đè khi main dùng `ODR`; không còn khi dùng `BSRR` |
| 09.4 | Điều khiển relay qua GPIO + transistor + diode flyback | Relay đóng/ngắt đúng; đo spike với/không diode |
| 09.5 | Clock 180 MHz bằng register; xuất MCO | Đo tần số khớp tính toán |
| 09.6 | Thư viện GPIO driver dùng chung | Có API, test host (thanh ghi giả), chạy cho cả LD2 và relay |

**Gợi ý thực hiện từng lab:**

- *09.1:* LD2 là PA5 (nối LED qua điện trở trên NUCLEO). Bật `RCC->AHB1ENR.GPIOAEN`, đặt `MODER` PA5 output, rồi chu kỳ SysTick (tick 1 ms: `LOAD = 179 999` ở 180 MHz) đảo `BSRR` mỗi 500 ms. Sai số ±1% trên 1 Hz nghĩa là nửa chu kỳ trong 495–505 ms; kiểm bằng logic analyzer chứ không bằng mắt.
- *09.2:* PC13 là nút B1, **kéo lên và nhấn = mức thấp** (kiểm schematic UM1724). Áp dụng bộ chống dội của Module 03 (`debounce_*`) mỗi 1 ms; kiểm "nhấn nhanh 100 lần" bằng đếm sự kiện trên màn hình/UART và so với số lần bạn nhấn (hoặc dùng tín hiệu giả lập từ chân khác).
- *09.3:* main lặp `GPIOA->ODR ^= ...` trên một chân, ISR SysTick tần số cao đổi một chân khác cùng port bằng `BSRR`, và ở lần vào ISR kế tiếp kiểm xem bit đó có còn như lúc nó để lại không; cửa sổ tranh chấp chỉ vài chu kỳ nên cần chạy lâu và đếm. EXTI cho nút nhấn để ở Lab 10.1, sau khi học NVIC.
- *09.4:* relay cuộn 5 V cần transistor và diode flyback (Module 03): đo spike bằng oscilloscope, chụp cả hai trường hợp có và không có diode. Không nối thẳng cuộn relay vào GPIO.
- *09.5:* kiểm chứng thứ tự trong Mục 4.1, xuất MCO (chia 5 an toàn) và so tần số với tính toán; thử *đảo thứ tự* (đặt latency sau) có chủ đích để thấy lỗi.
- *09.6:* viết hàm thao tác `gpio_*` theo con trỏ `GPIO_TypeDef`, tách mã phụ thuộc phần cứng để test host bằng struct giả (xem `labs/module-00` về mẫu host test).

## 9. Engineering Challenges

1. Đo tần số toggle tối đa bằng ODR vs BSRR vs HAL; giải thích khác biệt.
2. Triển khai `clock_set_hsi_fallback()` khi HSE lỗi (CSS NMI), đảm bảo UART vẫn chạy với baud khác.
3. Viết mô phỏng host kiểm tra các ràng buộc PLL (VCO range, M, N, P hợp lệ) và tự tìm cấu hình để đạt tần số cho trước.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích BSRR, AF, flash latency, clock gating |
| L2 | Tự cấu hình GPIO và clock 180 MHz |
| L3 | Debug peripheral "không phản hồi" do clock/AF sai |
| L4 | Driver GPIO/RCC có API, test, tài liệu, dùng ở các module sau |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *Ghi `GPIOA->BSRR = 0x00200020` làm gì?* Bit 5 (set PA5) và bit 21 (reset PA5) cùng bằng 1. Theo RM, nếu cả set và reset được đặt cho cùng một chân thì **set thắng** (ưu tiên set); cần kiểm tra mô tả BSRR trong RM0390 trước khi dựa vào điều này.
2. *PA5 đang là output; đọc `IDR` bit 5 trả về gì?* Mức thật của chân (thường bằng ODR nếu không bị kéo ngược).
3. *Ghi `GPIOA->MODER = 0x00000400` có vấn đề gì?* Ghi đè cả thanh ghi: PA13/PA14 mất chế độ AF (SWD) → mất kết nối debugger.
4. *Cấu hình 168 MHz cần bao nhiêu wait state ở VDD 3.3 V?* 5.
5. *Chuỗi bật: PWR clock, Over-drive, latency, prescaler, PLL, SW; vì sao latency phải trước SW?* Nếu không, flash không kịp trả lệnh ở tần số mới.
6. *CSS phát hiện HSE chết, chuyện gì xảy ra?* Tự chuyển về HSI, sinh NMI; tần số đổi nên baud/timer sai.

