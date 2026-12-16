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

**Baud rate:** `BRR = f_PCLK / (8·(2−OVER8)·baud)` (dạng mantissa/fraction). Với `OVER8 = 0`: `USARTDIV = f_PCLK / (16·baud)`; mantissa = phần nguyên (bit 15:4), fraction = phần lẻ × 16 làm tròn (bit 3:0). USART2 trên APB1 45 MHz, 115200: `45e6/(16·115200) = 24.414` → mantissa 24 (0x18), fraction `0.414×16 = 6.6 → 7` → `BRR = 0x187` → baud thực `45e6/(16·24.4375) = 115 089` (sai −0.10%). USART1 trên APB2 90 MHz: `48.828` → mantissa 48 (0x30), fraction 13 (0xD) → `BRR = 0x30D`, baud thực 115 237 (+0.03%). Sai số baud nên < 2%; hai đầu sai lệch cộng lại phải < ~3–4%.

**Bảng BRR đã tính (OVER8 = 0) và sai số thực.** Đây là bài học "đừng tin baud danh nghĩa": ở tần số cao PCLK1 = 45 MHz không chia đều.

| Baud | PCLK1 45 MHz: BRR / sai số | PCLK2 90 MHz: BRR / sai số |
|---|---|---|
| 9600 | `0x1250` / −0.01% | `0x249F` / 0.00% |
| 115200 | `0x187` / −0.10% | `0x30D` / +0.03% |
| 460800 | `0x62` / −0.35% | `0xC3` / +0.16% |
| 921600 | `0x31` / −0.35% | `0x62` / −0.35% |
| 2 000 000 | `0x16` / **+2.27%** | `0x2D` / 0.00% |

Kết luận: USART2 ở 2 Mbaud trên PCLK1 = 45 MHz sai +2.27%: *vượt ngưỡng 2%* nên dễ lỗi; chuyển sang USART1/6 (APB2) hoặc dùng `OVER8 = 1` (khác BRR). Với thạch anh HSE chính xác vẫn dùng được; với HSI (sai số ±1%) phải thận trọng.

**Thời gian một byte** (8N1 = 10 bit): 9600 baud = 1.04 ms; 115200 = 86.8 µs; 921600 = 10.85 µs. Dùng để đặt timeout (ví dụ gói 64 byte ở 115200 = 5.6 ms) và ngưỡng IDLE.

**Chân phần cứng NUCLEO.** USART2 (PA2/PA3) nối tới ST-LINK VCP → cổng COM ảo trên PC: dùng để log và test. Nếu thấy rác, kiểm tra baud ở terminal, và `HCLK/PCLK` thực (cấu hình clock Module 09).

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

**Ví dụ khung Modbus RTU đã tính CRC.** Master hỏi slave 1, function 03 (đọc holding), địa chỉ bắt đầu 0, số thanh ghi 2: `01 03 00 00 00 02` + CRC. CRC-16 (0xA001, init 0xFFFF) = `0x0BC4`, gửi **byte thấp trước**: `C4 0B` → frame đầy đủ `01 03 00 00 00 02 C4 0B`. Slave trả hai thanh ghi giá trị `0x000A`, `0x0014`: `01 03 04 00 0A 00 14` + CRC (`DA 3E` theo tính toán). Mẹo kiểm: CRC tính trên *cả frame kể cả CRC* phải bằng 0 (đã kiểm: `0x0000`). Slave bắt buộc bỏ qua frame sai CRC hoặc địa chỉ khác, *không trả lời lỗi* (chỉ trả exception cho frame hợp lệ nhưng yêu cầu sai).

**Khoảng nghỉ 3.5 ký tự.** Ở 9600 baud, 8E1 (11 bit/ký tự): `3.5 × 11 / 9600 = 4.0 ms`. Triển khai bằng timer đặt lại mỗi byte nhận; timeout xảy ra thì frame kết thúc. Với ngắt IDLE của USART có thể phát hiện nghỉ ≥ 1 ký tự, còn timer để đạt 3.5 ký tự. Sai khoảng nghỉ là lỗi thường gặp khi slave "thỉnh thoảng không trả lời".

**Điều khiển DE bằng phần mềm (F446).** Đặt DE → ghi byte → khi cờ `TC` (byte cuối xong hoàn toàn) bật thì hạ DE. Nếu hạ DE ở `TXE`, byte cuối bị cắt. Ở 9600 baud, trễ ngắt 100 µs đã bằng ~10% bit; ở tốc độ cao dùng DMA + ngắt `TC`, hoặc chuyển sang chip có DE phần cứng.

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

**Bốn mode SPI trong thực tế.** Tra datasheet của slave: ghi "CPOL = 0, CPHA = 0" hay "mode 0" hay mô tả dạng sóng; nhiều chip (ví dụ W25Q) hỗ trợ mode 0 và 3. Nếu dữ liệu đọc lệch một bit hoặc toàn `0xFF`/`0x00`: nghi mode sai, CS chưa kéo thấp, hoặc MISO không nối. Dùng logic analyzer xem cạnh nào dữ liệu ổn định. *Tốc độ:* SPI2 ở PCLK1 45 MHz với `BR = 010` (/8) cho 5.625 MHz; với `BR = 000` (/2) là 22.5 MHz: đủ nhanh nhưng yêu cầu dây ngắn và PCB tốt.

**Thời gian ví dụ:** ghi một page 256 byte vào W25Q ở 20 MHz: `(4 + 256) × 8 / 20 MHz = 104 µs` truyền dữ liệu, cộng thời gian page program nội bộ (datasheet, cỡ ms) mà phải đợi `BUSY = 0` (đọc status `0x05`). Quy trình ghi luôn: `0x06` (write enable) → `0x02` + 3 byte địa chỉ + dữ liệu (CS lên cao kết thúc lệnh) → polling `0x05` đến hết `BUSY`. Quên *write enable* hoặc thả CS sớm khiến dữ liệu không ghi.

### D. I2C

- Hai dây SDA/SCL open-drain + pull-up ngoài (2.2–10 kΩ; càng nhanh càng nhỏ). START = SDA xuống khi SCL cao; STOP = SDA lên khi SCL cao. Byte 8 bit MSB trước + ACK (slave kéo SDA thấp ở bit thứ 9).
- Địa chỉ 7 bit + bit R/W. Repeated START để đổi chiều không nhả bus (đọc thanh ghi: ghi địa chỉ thanh ghi → Sr → đọc).
- **Clock stretching:** slave giữ SCL thấp để kéo dài. **Arbitration:** nhiều master, ai ghi 1 mà thấy 0 thì thua.
- **Bus recovery:** slave kẹt giữ SDA thấp giữa chừng → master tắt peripheral, bẻ SCL thủ công đến 9 xung cho đến khi SDA nhả, rồi tạo STOP.

> **IP I2C:** F446 dùng IP **cũ** (thanh ghi `CR1/CR2/OAR/DR/SR1/SR2/CCR/TRISE`, xử lý từng sự kiện SB → ADDR → TXE/RXNE → BTF → STOP, có errata). F0/G4/H7 dùng IP **mới** (`TIMINGR`, `ISR`, `NBYTES`, `AUTOEND`) đơn giản và ổn định hơn nhiều. Nên đọc errata ES0432, làm bản F446 rồi làm lại trên G474/H755 để so sánh.

Cấu hình thời gian (IP cũ, APB1 = 45 MHz): `CR2.FREQ = 45`; Standard 100 kHz: `CCR = 45e6/(2·100e3) = 225`, `TRISE = 45 + 1 = 46`. Fast 400 kHz (DUTY = 0): `CCR = 45e6/(3·400e3) = 37.5 → 38` (sai số ~1%), `TRISE = 14`.

**Giao dịch I2C đọc 2 byte từ thanh ghi, tính thời gian.** Chuỗi: `START` → `[addr<<1|W]` ACK → `[reg]` ACK → `Sr` → `[addr<<1|R]` ACK → `[byte0]` ACK → `[byte1]` NACK → `STOP`. Số bit trên dây ≈ 9 + 9 + 9 + 18 = 45 bit (+ START/STOP): 0.45 ms ở 100 kHz, 112 µs ở 400 kHz. Nghĩa là đọc IMU 1 kHz với 14 byte thanh ghi cần ≳ 0.4 ms ở 400 kHz *cho riêng giao dịch*: nên dùng DMA hoặc đọc burst.

**Chọn điện trở pull-up.** `R_pu` nhỏ → cạnh lên nhanh nhưng dòng kéo xuống lớn (≤ 3 mA cho chuẩn); `R_pu` lớn → cạnh lên chậm do `RC` với điện dung bus (ví dụ 200 pF × 4.7 kΩ ≈ τ = 0.94 µs; thời gian lên 30%→70% ≈ 0.85τ ≈ 0.8 µs, đạt 100 kHz nhưng vượt giới hạn 300 ns của 400 kHz Fast mode). Công thức tính khoảng giá trị ở Module 03 (khoảng 0.97–11.8 kΩ cho ví dụ ở đó). Nhiều bus lỗi chỉ do pull-up sai: đo bằng oscilloscope.

### E. CAN / FDCAN

- Bus vi sai CANH/CANL, mức dominant (0) thắng recessive (1). Frame: SOF, ID (11 bit standard / 29 bit extended), RTR, DLC (0–8; CAN FD tới 64 byte), dữ liệu, CRC, ACK, EOF.
- **Arbitration:** ID nhỏ = ưu tiên cao; thắng không cần gửi lại. **Bit stuffing:** sau 5 bit giống nhau chèn bit đảo → tối đa 5 bit đồng mức liên tiếp (phát hiện lỗi).
- **Bit timing:** `bit = SYNC_SEG(1) + BS1 + BS2` tq; sample point = `(1+BS1)/(1+BS1+BS2)` (khuyến nghị ~87.5% ở tốc độ cao, ~80% ở 500 kbps). Ví dụ APB1 45 MHz, 500 kbps: BRP = 9 → 5 MHz, 10 tq/bit, BS1 = 7, BS2 = 2 → sample point 80%; `BTR = (BRP−1) | ((BS1−1)<<16) | ((BS2−1)<<20) | ((SJW−1)<<24)`.
- **Filter:** acceptance filter theo ID/mask hoặc danh sách; F446 bxCAN có 28 bank, 2 FIFO RX 3 mailbox mỗi cái, 3 mailbox TX.
- **Lỗi:** bộ đếm TEC/REC; error active → error passive (≥128) → **bus-off** (TEC > 255); recover bằng chuỗi 128×11 bit recessive (hoặc tự động `ABOM`).
- **Phần cứng:** NUCLEO-F446RE **không** có CAN transceiver; thêm SN65HVD230 (3.3 V) hoặc TJA1051T/3, 120 Ω termination ở hai đầu.
- **bxCAN vs FDCAN:** bxCAN (F4): chỉ CAN 2.0, mailbox cố định. FDCAN (G4/H7): CAN FD (data phase nhanh hơn, 64 byte), **Message RAM** cấu hình (filter, RX FIFO0/1, TX FIFO/queue, TX event), kernel clock riêng; bit timing có **nominal** và **data** riêng; cần **transceiver delay compensation** ở tốc độ data cao (≥ 2–5 Mbps).

**Frame CAN, ví dụ thời gian.** Frame standard 8 byte dữ liệu: khoảng 47 bit cố định + 64 bit dữ liệu = 111 bit trước bit-stuffing; ở 500 kbps = **222 µs** (thêm tối đa ~20% do stuffing, khoảng 270 µs xấu nhất). 100 frame/s như vậy chiếm `100 × 222 µs = 2.2%` băng thông. Dùng để tính tải bus (mục tiêu < 50–70% với hệ thời gian thực) và độ trễ xấu nhất của ID ưu tiên thấp.

**Arbitration, ví dụ.** Hai node cùng bắt đầu gửi ID `0x123` (`00100100011`) và `0x124` (`00100100100`), MSB trước. Chín bit đầu giống nhau; ở bit thứ 9 node `0x123` gửi `0` (dominant) còn node `0x124` gửi `1` (recessive) nhưng đọc lại thấy bus = `0` → `0x124` *thua* và chuyển sang chế độ nhận, `0x123` tiếp tục không mất dữ liệu. ID nhỏ thắng, nên đặt ID theo độ khẩn cấp (E-stop nhỏ nhất).

**Bit timing bằng số:** với sample point 80% và 10 tq/bit, mỗi tq = 200 ns; `SJW = 1` cho phép đồng bộ ±1 tq; dung sai oscillator tổng cộng cần < ~1.5% cho cấu hình điển hình (dùng HSE, không dùng HSI khi nhiều node). Kiểm bằng `candump`/analyzer; nếu node ở trạng thái error passive/bus-off, thường do bit timing sai hoặc thiếu terminator 120 Ω (đo bằng ohm kế khi tắt nguồn: giữa CANH và CANL phải ≈ 60 Ω).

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
USART2->BRR = 0x187u;                                    // PCLK1 45 MHz, 115200 (24 + 7/16)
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

**Gợi ý thực hiện từng lab (chọn lọc):**

- *13.1–13.2:* dùng bảng BRR trên; test bằng script Python gửi bộ đếm 0..255 lặp và kiểm trên PC phản hồi (loopback echo). Đo số `ORE/FE/NF` sau 1 giờ ở 921600; nếu có lỗi, kiểm sai số baud (mục BRR) và dây.
- *13.3:* test với `pymodbus` hoặc `mbpoll` từ PC qua USB-RS485; thử các frame sai CRC, sai địa chỉ, function không hỗ trợ (exception `0x01`), dải địa chỉ sai (`0x02`).
- *13.4:* đọc JEDEC ID bằng `0x9F` trước (nên là `EF 40 18` với W25Q128); ghi/đọc một page; sau đó toàn chip. Đo throughput = byte/giây; so với giới hạn lý thuyết ở tốc độ SPI.
- *13.5:* mô phỏng SDA kẹt bằng cách giữ SDA thấp thủ công (dây nối GND qua điện trở) giữa giao dịch, xem recovery chạy 9 xung SCL.
- *13.6:* cần hai board và hai transceiver + terminator hai đầu 120 Ω. Dùng chế độ loopback của bxCAN (`BTR.LBKM`) để kiểm tra phần mềm trước khi nối thật.
- *13.10:* dùng khóa nguồn tự động (relay/MOSFET điều khiển bằng board thứ hai) để rút nguồn ngẫu nhiên; kiểm cấu hình hợp lệ sau mỗi lần; ≥ 100 lần.
- *13.7–13.9:* cần H755/G474 (không có trên NUCLEO-F446RE); nếu không có phần cứng, chỉ thực hiện phần lý thuyết và ghi rõ là chưa kiểm chứng.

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

### Câu hỏi tự kiểm tra

1. *USART1 (PCLK2 = 90 MHz), 9600 baud: BRR?* `585.9375` → mantissa 585 (0x249), fraction 15 (0xF) → `0x249F`.
2. *Vì sao RS-485 hạ DE ở cờ `TC` chứ không phải `TXE`?* `TXE` chỉ báo thanh ghi dữ liệu trống, byte cuối vẫn đang dịch ra dây.
3. *Frame Modbus `01 03 00 00 00 02`: CRC gửi theo thứ tự nào?* `C4 0B` (byte thấp trước).
4. *SPI nhận toàn `0xFF`: nghi ngờ gì?* MISO không nối/CS chưa kéo thấp/mode sai/slave chưa sẵn sàng.
5. *Ba node CAN cùng gửi, ID `0x100`, `0x200`, `0x080`. Node nào thắng?* `0x080` (nhỏ nhất).
6. *Vì sao I2C cần pull-up ngoài?* Open-drain: thiết bị chỉ kéo xuống; mức cao nhờ điện trở.

