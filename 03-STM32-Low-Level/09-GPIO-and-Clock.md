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

### 3.2. Vì sao dùng BSRR

`ODR |= x` là đọc-sửa-ghi: nếu ngắt xảy ra giữa chừng và cũng ghi ODR, thay đổi bị mất. `BSRR` là ghi một lần, chỉ tác động bit được set; atomic với ngắt.

### 3.3. Clock source

- **HSI** 16 MHz RC nội (sai số vài %), **HSE** thạch anh/clock ngoài (chính xác), **LSE** 32.768 kHz (RTC), **LSI** ~32 kHz (IWDG).
- **PLL:** `f_VCO = f_in / M × N`; `SYSCLK = f_VCO / P`; `USB = f_VCO / Q` (cần 48 MHz).

### 3.4. Flash latency

Tần số CPU cao hơn tốc độ đọc flash → cần wait state. F446 (VDD 2.7–3.6 V): 0 WS ≤ 30 MHz, +1 WS mỗi 30 MHz; 180 MHz cần 5 WS. Bật prefetch, I-cache, D-cache của ART accelerator.

## 4. Deep Dive

### 4.1. Trình tự cấu hình 180 MHz

1. Bật HSE (bypass nếu nguồn từ ST-LINK), đợi `HSERDY`.
2. Bật clock PWR; đặt VOS Scale 1; bật Over-drive (`ODEN`), đợi `ODRDY`, bật `ODSWEN`, đợi `ODSWRDY`.
3. Đặt `FLASH->ACR`: LATENCY = 5, PRFTEN, ICEN, DCEN.
4. Đặt prescaler: AHB /1, APB1 /4, APB2 /2.
5. Cấu hình PLL (M, N, P, nguồn HSE), bật PLL, đợi `PLLRDY`.
6. Chọn SYSCLK = PLL, đợi `SWS` = PLL.

Thứ tự quan trọng: tăng wait state **trước** khi tăng tần số; giảm wait state **sau** khi giảm tần số.

### 4.2. Clock gating

Peripheral không có clock thì thanh ghi không ghi được (đọc ra 0). Quên bật `RCC->AHB1ENR`/`APBxENR` là lỗi hàng đầu của người mới. Sau khi bật clock nên đọc lại thanh ghi (hoặc dùng `__DSB`) để chắc clock đã ổn định trước khi truy cập.

### 4.3. CSS

Khi bật `CSSON`, mất HSE sẽ chuyển sang HSI và sinh NMI; handler phải xử lý (báo lỗi, vào safe state).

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

BSP map (`board_f446.h`): `#define LED_LD2 ((gpio_pin_t){GPIOA, 5})`, `#define BTN_B1 ((gpio_pin_t){GPIOC, 13})`. Application chỉ biết `LED_LD2`.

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

## 7. HAL/LL Comparison

| Việc | Register | LL | HAL |
|---|---|---|---|
| Đặt chân | `GPIOA->BSRR = 1<<5` | `LL_GPIO_SetOutputPin` | `HAL_GPIO_WritePin` |
| Cấu hình | MODER/OTYPER/... | `LL_GPIO_Init` | `HAL_GPIO_Init` |
| Clock | RCC register | `LL_RCC_*`, `LL_UTILS_*` | `HAL_RCC_OscConfig` + `HAL_RCC_ClockConfig` |

So sánh: kích thước code (`size`), số chu kỳ của `write` (DWT), số lệnh ở `-Os`. Điền bảng ở Module 00 mục 7.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 09.1 | Blink LED bằng register (BSRR) | Tần số blink đúng 1 Hz ±1%; đo toggle tối đa bằng logic analyzer |
| 09.2 | Đọc nút bằng polling + chống dội (Module 03) | Không đếm sai khi nhấn nhanh 100 lần |
| 09.3 | EXTI trên PC13 (chuẩn bị cho Module 10) | Ngắt xảy ra đúng một lần mỗi lần nhấn |
| 09.4 | Điều khiển relay qua GPIO + transistor + diode flyback | Relay đóng/ngắt đúng; đo spike với/không diode |
| 09.5 | Clock 180 MHz bằng register; xuất MCO | Đo tần số khớp tính toán |
| 09.6 | Thư viện GPIO driver dùng chung | Có API, test host (thanh ghi giả), chạy cho cả LD2 và relay |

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
