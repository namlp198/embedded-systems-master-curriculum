# Module 13. Communication Peripherals & Storage

> **Track:** Core · **Thời lượng:** ~140 giờ · **Tiên quyết:** Module 09, 10, 11A; học song song Module 15

## 0. Module Info

**Deliverable:** bộ driver UART, SPI, I2C, CAN ở mức register (có timeout và xử lý lỗi); tích hợp USB CDC, Ethernet/LwIP, file system; lab có tiêu chí đạt riêng ở mục 8.

**Tiêu chí đạt tổng:**
- Giải thích được mọi dạng sóng giao tiếp bắt bằng logic analyzer (bit time, frame, ACK, arbitration).
- Driver UART DMA nhận liên tục 921600 baud trong 1 giờ không mất byte.
- Mỗi driver có API độc lập, test host (mock register), đếm lỗi, và README.

Module lớn nhất của chương trình, chia thành 8 phần A–H. Học theo thứ tự A → H. Phần F (USB), G (Ethernet), H (Storage) có thể học sâu sau nếu project chưa cần.

## 1. Learning Objectives

1. Triển khai UART/SPI/I2C/CAN ở mức register: cấu hình, truyền/nhận, ngắt, DMA, lỗi.
2. Thiết kế driver có API không phụ thuộc chip, có timeout, không chặn vô hạn.
3. Dùng RS-485/Modbus RTU với điều khiển DE/RE đúng thời gian.
4. Hiểu USB (enumeration, descriptor, CDC), Ethernet/LwIP ở mức tích hợp.
5. Lưu cấu hình/calibration an toàn khi mất điện.

## 2. Prerequisites

Module 09 (GPIO, clock), Module 10 (ngắt), Module 11A (DMA), Module 02 (ring buffer, parser).

## 3. Core Theory

### A. UART / USART

**Khung 8N1:** start (0), 8 bit dữ liệu LSB trước, (parity), stop (1). Bit time = 1/baud; lấy mẫu giữa bit (oversampling 16×: mẫu tại 8, 9, 10; dùng 3 mẫu bầu chọn → cờ NF nếu lệch).

**Baud rate:** `BRR = f_PCLK / (8·(2−OVER8)·baud)` (dạng mantissa/fraction). USART2 trên APB1 45 MHz: 115200 → `45e6/115200 = 390.625` → mantissa 390 (0x186), fraction 0.625×16 = 10 (0xA) → `BRR = 0x186A`. USART1 (APB2 90 MHz): `781.25` → 0x30D, frac 4 → `0x30D4`. Sai số baud nên < 2%; hai đầu sai lệch cộng lại phải < ~3–4%.

**Cờ:** RXNE, TXE, TC, IDLE, ORE (overrun), FE (framing), NF (noise), PE (parity). ORE xảy ra khi RXNE chưa được đọc mà byte mới đến; xóa bằng đọc SR rồi DR.

**Nhận bằng DMA circular + IDLE:** DMA ghi liên tục vào ring; ngắt IDLE báo "đường truyền nghỉ" → tính độ dài từ `NDTR` → đẩy cho parser mà không cần biết trước độ dài gói.

**Đóng khung gói (packet framing):** SOF + LEN + payload + CRC (Module 20), hoặc dùng byte-stuffing/COBS cho dữ liệu nhị phân. Parser phải chịu byte rác và gói bị cắt, tự đồng bộ lại.

### B. RS-485 & Modbus RTU

- **RS-485:** tín hiệu vi sai A/B, half-duplex, tới 32 tải (hoặc nhiều hơn với transceiver ¼/⅛ tải), 1200 m ở tốc độ thấp.
- Transceiver (MAX485, SN65HVD72): điều khiển **DE** (driver enable) và **/RE** (receiver enable). Phải bật DE **trước** khi gửi byte đầu và tắt **sau** khi bit stop cuối thực sự ra khỏi (cờ `TC`, không phải `TXE`).
- F446 USART không có DE phần cứng (G4/H7/F0 có `DEM` với `DEAT/DEDT`); trên F4 điều khiển bằng GPIO trong ISR `TC`.
- Termination 120 Ω ở hai đầu; bias (fail-safe) kéo A lên, B xuống khi bus rảnh; cách ly (ADM2587, ISO1410) khi cần.
- **Modbus RTU:** `[Addr:1][Func:1][Data:N][CRC16:2 (low trước)]`. Khoảng nghỉ ≥ 3.5 ký tự giữa các frame, ≤ 1.5 ký tự giữa các byte trong một frame (khi baud > 19200 dùng cố định 1.75 ms / 750 µs). Function code thường dùng: 03 (read holding), 04 (read input), 06 (write single), 16/0x10 (write multiple). Phản hồi lỗi: `Func | 0x80` + exception code.
- CRC-16 Modbus: đa thức 0xA001 (phản chiếu của 0x8005), khởi tạo 0xFFFF.

```c
uint16_t crc16_modbus(const uint8_t *p, size_t n)
{ uint16_t c = 0xFFFFu; while (n--) { c ^= *p++; for (int i = 0; i < 8; i++) c = (c & 1u) ? (uint16_t)((c >> 1) ^ 0xA001u) : (uint16_t)(c >> 1); } return c; }
```

### C. SPI

- Bốn dây: SCK, MOSI, MISO, CS (NSS). Master tạo clock, full-duplex: mỗi bit gửi đồng thời nhận một bit.
- **CPOL:** mức rảnh của SCK. **CPHA:** lấy mẫu ở cạnh thứ nhất (0) hay thứ hai (1).

| Mode | CPOL | CPHA | Lấy mẫu |
|---|---|---|---|
| 0 | 0 | 0 | Cạnh lên |
| 1 | 0 | 1 | Cạnh xuống |
| 2 | 1 | 0 | Cạnh xuống |
| 3 | 1 | 1 | Cạnh lên |

- Tốc độ: `f_SCK = f_PCLK / 2^(BR+1)`. SPI1 (APB2 90 MHz) tối đa 45 MHz; SPI2/3 (APB1 45 MHz) tối đa 22.5 MHz.
- CS điều khiển bằng GPIO (software NSS: `SSM=1, SSI=1`), giữ CS thấp suốt giao dịch; lỗi thường gặp là thả CS khi `BSY` còn bật.
- Nhiều slave: mỗi slave một CS, MISO của slave không chọn phải Hi-Z.
- DMA: cần **hai** channel (TX và RX) cho full-duplex; để đọc phải gửi dummy byte.

### D. I2C

- Hai dây SDA/SCL open-drain + pull-up ngoài (2.2–10 kΩ; càng nhanh càng nhỏ). START = SDA xuống khi SCL cao; STOP = SDA lên khi SCL cao. Byte 8 bit MSB trước + ACK (slave kéo SDA thấp ở bit thứ 9).
- Địa chỉ 7 bit + bit R/W. Repeated START để đổi chiều không nhả bus (đọc thanh ghi: ghi địa chỉ thanh ghi → Sr → đọc).
- **Clock stretching:** slave giữ SCL thấp để kéo dài. **Arbitration:** nhiều master, ai ghi 1 mà thấy 0 thì thua.
- **Bus recovery:** slave kẹt giữ SDA thấp giữa chừng → master tắt peripheral, bẻ SCL thủ công đến 9 xung cho đến khi SDA nhả, rồi tạo STOP.

> **IP I2C:** F446 dùng IP **cũ** (thanh ghi `CR1/CR2/OAR/DR/SR1/SR2/CCR/TRISE`, xử lý từng sự kiện SB → ADDR → TXE/RXNE → BTF → STOP, có errata). F0/G4/H7 dùng IP **mới** (`TIMINGR`, `ISR`, `NBYTES`, `AUTOEND`) đơn giản và ổn định hơn nhiều. Nên đọc errata ES0432, làm bản F446 rồi làm lại trên G474/H755 để so sánh.

Cấu hình thời gian (IP cũ, APB1 = 45 MHz): `CR2.FREQ = 45`; Standard 100 kHz: `CCR = 45e6/(2·100e3) = 225`, `TRISE = 45 + 1 = 46`. Fast 400 kHz (DUTY = 0): `CCR = 45e6/(3·400e3) = 37.5 → 38` (sai số ~1%), `TRISE = 14`.

### E. CAN / FDCAN

- Bus vi sai CANH/CANL, mức dominant (0) thắng recessive (1). Frame: SOF, ID (11 bit standard / 29 bit extended), RTR, DLC (0–8; CAN FD tới 64 byte), dữ liệu, CRC, ACK, EOF.
- **Arbitration:** ID nhỏ = ưu tiên cao; thắng không cần gửi lại. **Bit stuffing:** sau 5 bit giống nhau chèn bit đảo → tối đa 5 bit đồng mức liên tiếp (phát hiện lỗi).
- **Bit timing:** `bit = SYNC_SEG(1) + BS1 + BS2` tq; sample point = `(1+BS1)/(1+BS1+BS2)` (khuyến nghị ~87.5% ở tốc độ cao, ~80% ở 500 kbps). Ví dụ APB1 45 MHz, 500 kbps: BRP = 9 → 5 MHz, 10 tq/bit, BS1 = 7, BS2 = 2 → sample point 80%; `BTR = (BRP−1) | ((BS1−1)<<16) | ((BS2−1)<<20) | ((SJW−1)<<24)`.
- **Filter:** acceptance filter theo ID/mask hoặc danh sách; F446 bxCAN có 28 bank, 2 FIFO RX 3 mailbox mỗi cái, 3 mailbox TX.
- **Lỗi:** bộ đếm TEC/REC; error active → error passive (≥128) → **bus-off** (TEC > 255); recover bằng chuỗi 128×11 bit recessive (hoặc tự động `ABOM`).
- **Phần cứng:** NUCLEO-F446RE **không** có CAN transceiver; thêm SN65HVD230 (3.3 V) hoặc TJA1051T/3, 120 Ω termination ở hai đầu.
- **bxCAN vs FDCAN:** bxCAN (F4): chỉ CAN 2.0, mailbox cố định. FDCAN (G4/H7): CAN FD (data phase nhanh hơn, 64 byte), **Message RAM** cấu hình (filter, RX FIFO0/1, TX FIFO/queue, TX event), kernel clock riêng; bit timing có **nominal** và **data** riêng; cần **transceiver delay compensation** ở tốc độ data cao (≥ 2–5 Mbps).

### F. USB

- Host điều khiển; device phản hồi. **Enumeration:** reset → gán địa chỉ → đọc Device/Configuration/String descriptor → chọn configuration.
- **Endpoint:** EP0 control (bắt buộc), EP bulk (dữ liệu lớn, không đảm bảo băng thông), interrupt (độ trễ giới hạn), isochronous.
- **Class:** CDC (cổng COM ảo: 2 interface, EP notify + bulk IN/OUT), HID (chuột/bàn phím), MSC (ổ đĩa), composite.
- F446: USB OTG FS có PHY tích hợp; cần clock 48 MHz chính xác (PLL Q hoặc PLLSAI) và HSE (HSI không đủ chính xác), chân PA11/PA12 (AF10). Dùng USB device stack của ST (Middleware) hoặc TinyUSB; tự viết ở mức register không nằm trong phạm vi bắt buộc.

### G. Ethernet

- MAC (trong MCU) + PHY (ngoài, ví dụ LAN8742) nối qua **RMII** (thường) hoặc MII; **MDIO/MDC** để cấu hình PHY.
- DMA descriptor (chuỗi hoặc vòng) cho TX/RX; buffer và descriptor phải ở vùng DMA truy cập được, và trên H7 cần cấu hình **MPU** non-cacheable cho vùng này (Module 18).
- Giao thức: ARP (IP → MAC), IPv4, ICMP, UDP, TCP; DHCP hoặc static IP.
- **LwIP** là stack TCP/IP nhẹ; chế độ NO_SYS (callback/raw API) hoặc có RTOS (sockets/netconn). Cấu hình `MEM_SIZE`, `PBUF_POOL_SIZE`, `TCP_SND_BUF` cho đúng bộ nhớ; theo dõi heap để phát hiện rò.
- Board: NUCLEO-H755ZI-Q có sẵn PHY và RJ45 (F446 không có Ethernet).

### H. External Memory & Non-volatile Storage

- **Flash nội làm storage:** xóa theo sector (F446: 16K/64K/128K), ghi theo word sau mở khóa; thời gian xóa dài và **CPU bị treo khi đọc flash cùng bank trong lúc xóa** (trừ khi code chạy trong RAM); dùng sector riêng hoàn toàn tách khỏi code.
- **EEPROM emulation + wear leveling:** ghi dạng log (append) vào hai trang xoay vòng; đọc = bản ghi hợp lệ mới nhất; xóa trang cũ khi đầy.
- **Cấu hình/calibration an toàn khi mất điện:** hai bản sao (A/B) + version + CRC; ghi bản mới vào slot không dùng, kiểm tra, rồi mới đánh dấu hợp lệ; khi boot, chọn bản hợp lệ có version cao nhất.
- **SPI NOR (W25Q):** lệnh 0x9F (JEDEC ID, W25Q128: EF 40 18), 0x06 (write enable), 0x02 (page program 256 B), 0x20 (sector erase 4 KB), 0x03 (read); phải đợi `BUSY` (đọc status 0x05) sau ghi/xóa.
- **I2C EEPROM (24Cxx):** ghi theo page, chờ ACK polling sau ghi (write cycle ~5 ms).
- **QSPI/OCTOSPI:** memory-mapped mode cho phép CPU đọc flash ngoài như bộ nhớ (xip).
- **SD card:** SPI mode hoặc SDIO/SDMMC; file system FatFS (tương thích PC) hoặc LittleFS (chịu mất điện, wear leveling).

## 4. Deep Dive

### 4.1. Thiết kế driver

```c
typedef struct uart_drv uart_drv_t;
typedef struct {
    uint32_t baud; uint8_t databits, stopbits, parity;
    uint8_t *rx_buf; uint16_t rx_len;      // ring buffer do người dùng cấp (cấp phát tĩnh)
    uint8_t *tx_buf; uint16_t tx_len;
} uart_cfg_t;

int      uart_open(uart_drv_t *u, uint8_t port, const uart_cfg_t *cfg);
int      uart_write(uart_drv_t *u, const uint8_t *p, size_t n, uint32_t timeout_ms);
size_t   uart_read(uart_drv_t *u, uint8_t *p, size_t max);          // không chặn
size_t   uart_available(const uart_drv_t *u);
uart_err_t uart_errors(uart_drv_t *u, uart_stats_t *out);            // đếm ORE/FE/NF/PE
```

Nguyên tắc chung cho mọi driver: không chặn vô hạn (luôn có timeout), mọi lỗi phần cứng được **đếm** và báo, buffer do caller cấp (cấp phát tĩnh), tách `hw_*` (register) khỏi logic để mock được.

### 4.2. Chiến lược nhận dữ liệu

| Cách | Khi nào | Nhược điểm |
|---|---|---|
| Polling | Debug, tốc độ thấp | Mất byte nếu CPU bận |
| Ngắt từng byte | ≤ 115200 baud, ít lưu lượng | ISR tần suất cao (11520/s ở 115200; 92160/s ở 921600) |
| DMA circular + IDLE | Tốc độ cao, độ dài thay đổi | Phải xử lý wrap và quyền sở hữu buffer |

Ở 921600 baud: 1 byte ≈ 10.9 µs → ngắt từng byte tốn ~92k ISR/s; DMA hầu như không tốn CPU.

### 4.3. Xử lý lỗi và phục hồi

- UART: ORE → xóa, đếm, đồng bộ lại parser. FE liên tục → baud sai hoặc đường nhiễu.
- SPI: kiểm tra `MODF`, `OVR`; luôn đợi `BSY = 0` trước khi thả CS và tắt SPI.
- I2C: timeout mọi chờ cờ; NACK → STOP và báo; bus kẹt → recovery.
- CAN: theo dõi `ESR` (EWGF, EPVF, BOFF); tự phục hồi sau bus-off bằng giới hạn số lần thử.

### 4.4. Debug bằng logic analyzer

Giải mã giao thức (UART, SPI, I2C, CAN) trên logic analyzer; so sánh với dữ liệu firmware nhận được. UART: kiểm tra baud đo thực tế; SPI: mode và độ rộng clock; I2C: ACK/NACK, repeated START; CAN: dùng analyzer vi sai hoặc đo CANH/CANL bằng oscilloscope.

## 5. STM32 Implementation

Chân mặc định trên NUCLEO-F446RE (tránh xung đột):

| Giao tiếp | Peripheral | Chân (AF) | Ghi chú |
|---|---|---|---|
| UART (VCP) | USART2 | PA2 TX, PA3 RX (AF7) | Nối ST-LINK, ra cổng COM ảo |
| UART khác | USART1 | PA9, PA10 (AF7) | |
| SPI | SPI2 | PB13 SCK, PB14 MISO, PB15 MOSI (AF5) | Tránh SPI1 vì PA5 trùng LD2 |
| I2C | I2C1 | PB6 SCL, PB7 SDA (AF4) | Pull-up ngoài 4.7 kΩ; tránh PB8/PB9 vì dành cho CAN |
| CAN | CAN1 | PB8/PB9 (AF9) hoặc PA11/PA12 (AF9) | Chọn một cặp, cần transceiver |
| RS-485 | USART6 | PC6 TX, PC7 RX (AF8) + DE/RE trên GPIO | Cần transceiver |
| USB | OTG FS | PA11 DM, PA12 DP (AF10) | Xung đột với CAN PA11/PA12 |

## 6. Register-level Implementation

UART2 115200 8N1, ngắt RX vào ring buffer:

```c
RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
gpio_init_pin(GPIOA, 2, GPIO_AF, GPIO_PUSH_PULL, GPIO_PULL_UP, GPIO_SPEED_HIGH, 7);
gpio_init_pin(GPIOA, 3, GPIO_AF, GPIO_PUSH_PULL, GPIO_PULL_UP, GPIO_SPEED_HIGH, 7);
USART2->BRR = 0x186Au;                                   // PCLK1 45 MHz, 115200
USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE | USART_CR1_UE;
NVIC_EnableIRQ(USART2_IRQn);

void USART2_IRQHandler(void)
{
    uint32_t sr = USART2->SR;
    if (sr & (USART_SR_ORE | USART_SR_FE | USART_SR_NE)) { uart2_errors++; (void)USART2->DR; }
    else if (sr & USART_SR_RXNE) { rb_put(&uart2_rx, (uint8_t)USART2->DR); }
}
void uart2_putc(uint8_t c) { while (!(USART2->SR & USART_SR_TXE)) { } USART2->DR = c; }
```

SPI master (SPI2, mode 0, ≈ 5.6 MHz với PCLK1 45 MHz, BR = 0b010 → /8):

```c
RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
SPI2->CR1 = SPI_CR1_MSTR | (2u << SPI_CR1_BR_Pos) | SPI_CR1_SSM | SPI_CR1_SSI;
SPI2->CR1 |= SPI_CR1_SPE;
uint8_t spi_xfer(uint8_t b) { while (!(SPI2->SR & SPI_SR_TXE)) {} *(volatile uint8_t *)&SPI2->DR = b;
                               while (!(SPI2->SR & SPI_SR_RXNE)) {} return *(volatile uint8_t *)&SPI2->DR; }
```

I2C (IP cũ) đọc thanh ghi từ slave — chuỗi sự kiện:

```c
// START → ghi địa chỉ (W) → ghi reg → Sr → địa chỉ (R) → đọc → NACK+STOP
I2C1->CR1 |= I2C_CR1_START;                         wait(SR1.SB);
I2C1->DR = addr << 1;                                wait(SR1.ADDR); (void)I2C1->SR2;
I2C1->DR = reg;                                      wait(SR1.TXE | BTF);
I2C1->CR1 |= I2C_CR1_START;                         wait(SR1.SB);
I2C1->DR = (addr << 1) | 1;                          // 1 byte: tắt ACK trước khi xóa ADDR
I2C1->CR1 &= ~I2C_CR1_ACK; wait(SR1.ADDR); (void)I2C1->SR2; I2C1->CR1 |= I2C_CR1_STOP;
wait(SR1.RXNE); data = I2C1->DR;
```

Mọi `wait()` phải có timeout. Trường hợp đọc 2 byte hoặc nhiều byte có quy trình khác (xem RM0390 mục "master receiver"). Đây là lý do nên làm lại bằng IP mới trên G4/H7.

CAN1 500 kbps (APB1 45 MHz), chế độ loopback để thử:

```c
RCC->APB1ENR |= RCC_APB1ENR_CAN1EN;
CAN1->MCR &= ~CAN_MCR_SLEEP; CAN1->MCR |= CAN_MCR_INRQ; while (!(CAN1->MSR & CAN_MSR_INAK)) { }
CAN1->BTR = CAN_BTR_LBKM | (8u) | (6u << 16) | (1u << 20) | (0u << 24);   // BRP=9, BS1=7, BS2=2, SJW=1
CAN1->FMR |= CAN_FMR_FINIT;  /* cấu hình filter bank 0 cho nhận tất cả */  CAN1->FMR &= ~CAN_FMR_FINIT;
CAN1->MCR &= ~CAN_MCR_INRQ; while (CAN1->MSR & CAN_MSR_INAK) { }
```

Bỏ `CAN_BTR_LBKM` khi nối transceiver.

## 7. HAL/LL Comparison

| Giao tiếp | HAL | So sánh gợi ý |
|---|---|---|
| UART | `HAL_UARTEx_ReceiveToIdle_DMA` | Cách HAL xử lý IDLE + DMA; callback `RxEventCallback` |
| SPI | `HAL_SPI_TransmitReceive_DMA` | Ghép TX/RX DMA, độ trễ khởi động |
| I2C | `HAL_I2C_Mem_Read` | Độ dài code, thời gian chặn, xử lý lỗi/timeout |
| CAN | `HAL_CAN_AddTxMessage`, `HAL_CAN_ConfigFilter` | Cách HAL cấu hình filter bank |
| USB | USB Device Library (CDC) | Đọc `usbd_cdc_if.c` để thấy luồng dữ liệu |
| Ethernet | HAL ETH + LwIP | Luồng descriptor, MPU/cache (H7) |

Với mỗi giao tiếp ghi lại: kích thước code, độ trễ, hành vi khi lỗi, lỗi/errata đã biết trong HAL.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 13.1 | UART register-level driver (ngắt + ring buffer) | 115200–921600 baud; đếm framing/overrun/noise error |
| 13.2 | UART DMA circular + IDLE detection | Nhận liên tục 921600 baud trong 1 giờ, không mất byte (script Python kiểm tra) |
| 13.3 | RS-485 Modbus RTU slave | Đáp ứng đúng FC 03/06/16 với master trên PC; xử lý exception và timeout |
| 13.4 | SPI giao tiếp NOR Flash | Đọc JEDEC ID; erase/program/verify toàn chip; đo throughput |
| 13.5 | I2C giao tiếp IMU + bus recovery | Đọc IMU ở tần số cố định; tự phục hồi khi SDA bị kẹt giữa chừng |
| 13.6 | CAN node-to-node (bxCAN trên F446) | Hai node trao đổi dữ liệu, filter đúng ID, tự phục hồi sau bus-off |
| 13.7 | CAN FD (FDCAN trên H755 hoặc G474) | Data phase nhanh hơn arbitration phase, xác minh bằng logic analyzer |
| 13.8 | USB CDC virtual COM | Enumerate trên Windows và Linux; truyền liên tục không lỗi |
| 13.9 | Ethernet TCP server (LwIP trên H755) | Phục vụ 10 client tuần tự, heap ổn định (không rò) |
| 13.10 | Lưu cấu hình power-fail safe (Flash nội hoặc LittleFS) | Rút nguồn ngẫu nhiên 100 lần khi ghi, cấu hình không bao giờ hỏng |
| 13.11 | Multi-protocol sensor gateway | Tích hợp ≥ 3 giao thức, có log lỗi và counter |

## 9. Engineering Challenges

1. UART mất dữ liệu: lần lượt kiểm tra baud, clock, độ trễ ngắt, DMA, kích thước buffer, tín hiệu điện (đo), và viết báo cáo nguyên nhân gốc (áp dụng nguyên tắc Hardware-first).
2. Viết mock UART/SPI/I2C để test parser và state machine trên host với kịch bản lỗi (byte rác, NACK, timeout, bus-off).
3. Xây gateway: CAN ↔ Modbus RTU ↔ TCP, chuyển tiếp không mất gói, đo độ trễ từng chặng.
4. So sánh I2C IP cũ (F446) và IP mới (G4/H7): số dòng code, độ tin cậy, xử lý lỗi.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích khung UART, CPOL/CPHA, START/ACK I2C, arbitration/bit-stuffing CAN |
| L2 | Tự viết driver UART, SPI, I2C, CAN register-level chạy được |
| L3 | Phân tích dạng sóng bằng logic analyzer, tìm nguyên nhân mất gói/NACK/bus-off |
| L4 | Driver có API, test (mock), đếm lỗi, tài liệu; tích hợp được vào gateway |

Yêu cầu qua module: L4 (module trọng tâm).
