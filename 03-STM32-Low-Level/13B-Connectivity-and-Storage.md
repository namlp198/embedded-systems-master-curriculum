# Module 13B. High-Speed Connectivity & Non-Volatile Storage

> **Track:** Core · **Thời lượng:** ~60 giờ · **Tiên quyết:** Module 13, 14; học song song Module 15–16

## 0. Module Info

**Deliverable:** USB CDC, TCP server trên LwIP và lớp lưu cấu hình chịu mất điện, mỗi phần nằm sau interface không phụ thuộc middleware.

**Tiêu chí đạt tổng:**
- Vẽ được đường đi của dữ liệu từ thanh ghi/DMA qua middleware tới ứng dụng.
- Rút nguồn ngẫu nhiên khi đang ghi, cấu hình không bao giờ hỏng.
- Ứng dụng không include header của USB stack, LwIP hay file system.

Module này học ở **đầu giai đoạn B**: USB, TCP/IP và file system là middleware lớn, có state machine và buffer riêng, nên tích hợp khi đã có kiến trúc phân tầng (Module 14). Không yêu cầu tự viết các stack này từ thanh ghi.

## 1. Learning Objectives

1. Giải thích enumeration, endpoint và các class USB thường dùng.
2. Đưa được LwIP lên board, hiểu DMA descriptor và các vùng nhớ của stack.
3. Thiết kế lưu trữ chịu mất điện trên Flash nội và bộ nhớ ngoài.
4. Bọc middleware sau interface để thay thế và test được.

## 2. Prerequisites

Module 13 (SPI, I2C, UART), Module 11A (DMA), Module 14 (phân tầng, interface), Module 07 (linker, bố cục flash). Module 15 (CRC, ring buffer) học song song.

## 3. Core Theory

### A. USB

- Host điều khiển; device phản hồi. **Enumeration:** reset → gán địa chỉ → đọc Device/Configuration/String descriptor → chọn configuration.
- **Endpoint:** EP0 control (bắt buộc), EP bulk (dữ liệu lớn, không đảm bảo băng thông), interrupt (độ trễ giới hạn), isochronous.
- **Class:** CDC (cổng COM ảo: 2 interface, EP notify + bulk IN/OUT), HID (chuột/bàn phím), MSC (ổ đĩa), composite.
- F446: USB OTG FS có PHY tích hợp; cần clock 48 MHz chính xác (PLL Q hoặc PLLSAI) và HSE (HSI không đủ chính xác), chân PA11/PA12 (AF10). Dùng USB device stack của ST (Middleware) hoặc TinyUSB; tự viết ở mức register không nằm trong phạm vi bắt buộc.

### B. Ethernet

- MAC (trong MCU) + PHY (ngoài, ví dụ LAN8742) nối qua **RMII** (thường) hoặc MII; **MDIO/MDC** để cấu hình PHY.
- DMA descriptor (chuỗi hoặc vòng) cho TX/RX; buffer và descriptor phải ở vùng DMA truy cập được, và trên H7 cần cấu hình **MPU** non-cacheable cho vùng này (Module 18).
- Giao thức: ARP (IP → MAC), IPv4, ICMP, UDP, TCP; DHCP hoặc static IP.
- **LwIP** là stack TCP/IP nhẹ; chế độ NO_SYS (callback/raw API) hoặc có RTOS (sockets/netconn). Cấu hình `MEM_SIZE`, `PBUF_POOL_SIZE`, `TCP_SND_BUF` cho đúng bộ nhớ; theo dõi heap để phát hiện rò.
- Board: NUCLEO-H755ZI-Q có sẵn PHY và RJ45 (F446 không có Ethernet).

### C. External Memory & Non-volatile Storage

- **Flash nội làm storage:** xóa theo sector (F446: 16K/64K/128K), ghi theo word sau mở khóa; thời gian xóa dài và **CPU bị treo khi đọc flash cùng bank trong lúc xóa** (trừ khi code chạy trong RAM); dùng sector riêng hoàn toàn tách khỏi code.
- **EEPROM emulation + wear leveling:** ghi dạng log (append) vào hai trang xoay vòng; đọc = bản ghi hợp lệ mới nhất; xóa trang cũ khi đầy.
- **Cấu hình/calibration an toàn khi mất điện:** hai bản sao (A/B) + version + CRC; ghi bản mới vào slot không dùng, kiểm tra, rồi mới đánh dấu hợp lệ; khi boot, chọn bản hợp lệ có version cao nhất.
- **SPI NOR (W25Q):** lệnh 0x9F (JEDEC ID, W25Q128: EF 40 18), 0x06 (write enable), 0x02 (page program 256 B), 0x20 (sector erase 4 KB), 0x03 (read); phải đợi `BUSY` (đọc status 0x05) sau ghi/xóa.
- **I2C EEPROM (24Cxx):** ghi theo page, chờ ACK polling sau ghi (write cycle ~5 ms).
- **QSPI/OCTOSPI:** memory-mapped mode cho phép CPU đọc flash ngoài như bộ nhớ (xip).
- **SD card:** SPI mode hoặc SDIO/SDMMC; file system FatFS (tương thích PC) hoặc LittleFS (chịu mất điện, wear leveling).

## 4. Deep Dive

### 4.1. Bọc middleware sau interface

Ứng dụng chỉ thấy interface của mình (`link_send`, `link_recv`, `storage_load`, `storage_save`); adapter gọi USB stack, LwIP hay LittleFS. Lợi ích: đổi USB sang TCP không sửa ứng dụng; test trên host bằng fake (Module 02). Quy tắc: callback của stack chỉ chép dữ liệu vào buffer/queue rồi trả về; xử lý ở task hoặc main loop. Mỗi buffer phải rõ ai sở hữu tại từng thời điểm.

### 4.2. Bản ghi cấu hình hai slot (A/B)

Ghi bản mới vào slot **không** chứa bản đang dùng; chỉ xóa bản cũ ở lần lưu sau. CRC đặt cuối nên ghi dở sẽ không hợp lệ. Code đã biên dịch bằng gcc host với `-Wall -Wextra -Wconversion -Wshadow -Wpedantic -Werror` và test: giá trị kiểm CRC-32 `0xCBF43926`, hai slot trống, `seq` quay vòng, ghi dở ở mọi vị trí byte.

```c
#define CFG_MAGIC 0x31474643u            /* "CFG1" */

typedef struct {
    uint32_t magic;
    uint32_t seq;                        /* tăng 1 sau mỗi lần lưu */
    uint8_t  data[32];
    uint32_t crc;                        /* phải là trường cuối */
} cfg_rec_t;

static uint32_t crc32_ieee(const void *p, size_t n)
{
    const uint8_t *b = p;
    uint32_t c = 0xFFFFFFFFu;
    while (n--) {
        c ^= *b++;
        for (int i = 0; i < 8; i++) { c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u))); }
    }
    return ~c;
}

static int cfg_valid(const cfg_rec_t *r)
{
    return r->magic == CFG_MAGIC && r->crc == crc32_ieee(r, offsetof(cfg_rec_t, crc));
}

/* Trả 0 hoặc 1: slot mới nhất còn hợp lệ; -1 nếu cả hai hỏng (dùng mặc định). */
static int cfg_pick(const cfg_rec_t *a, const cfg_rec_t *b)
{
    int va = cfg_valid(a), vb = cfg_valid(b);
    if (va && vb) { return ((int32_t)(b->seq - a->seq) > 0) ? 1 : 0; }  /* chịu được seq quay vòng */
    if (va) { return 0; }
    return vb ? 1 : -1;
}
```

Giới hạn của test host: nó chỉ mô phỏng ghi dở theo thứ tự byte. Mất điện giữa lúc **xóa** hoặc lập trình một word có thể để lại bit ở trạng thái không ổn định; vì thế vẫn cần lab rút nguồn thật. CRC cũng không chống sửa cố ý (Module 23).

## 5. STM32 Implementation

| Chức năng | Board | Chân / tài nguyên | Ghi chú |
|---|---|---|---|
| USB FS device | NUCLEO-F446RE | PA11 DM, PA12 DP (AF10) | Không có cổng USB cho chip đích trên board: cần nối ngoài; xung đột với CAN PA11/PA12 |
| Ethernet | NUCLEO-H755ZI-Q | RMII tới PHY trên board, RJ45 | F446 không có Ethernet MAC |
| SPI NOR | NUCLEO-F446RE | SPI2 PB13/14/15 + CS GPIO | Driver từ Lab 13.4 |
| Flash nội | NUCLEO-F446RE | Sector 6, 7 (128 KB, từ `0x08040000` và `0x08060000`) làm hai slot | Phải loại hai sector này khỏi vùng `FLASH` trong linker script |

## 6. Register-level Implementation

Chỉ Flash nội làm ở mức thanh ghi trong module này. Code sau đã **biên dịch** bằng `arm-none-eabi-gcc` 13.3 (`-O2 -Wall -Wextra -Werror`), **chưa chạy trên board**:

```c
#include <stdint.h>
#include <stddef.h>
#include "stm32f4xx.h"

#define FLASH_ERR_MASK (FLASH_SR_WRPERR | FLASH_SR_PGAERR | FLASH_SR_PGPERR | FLASH_SR_PGSERR)

static int flash_wait(void)
{
    while (FLASH->SR & FLASH_SR_BSY) { }     /* bản thật: thêm timeout */
    if (FLASH->SR & FLASH_ERR_MASK) { FLASH->SR = FLASH_ERR_MASK; return -1; }
    return 0;
}

static void flash_unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK) { FLASH->KEYR = 0x45670123u; FLASH->KEYR = 0xCDEF89ABu; }
}

/* Xóa một sector rồi ghi `words` word vào đầu sector. VDD 2.7–3.6 V (PSIZE = x32). */
int flash_store(uint32_t sector, uint32_t addr, const uint32_t *src, size_t words)
{
    flash_unlock();
    int rc = flash_wait();
    if (rc == 0) {
        FLASH->CR = FLASH_CR_PSIZE_1 | FLASH_CR_SER | (sector << FLASH_CR_SNB_Pos);
        FLASH->CR |= FLASH_CR_STRT;
        __DSB();
        rc = flash_wait();
    }
    if (rc == 0) {
        FLASH->CR = FLASH_CR_PSIZE_1 | FLASH_CR_PG;
        for (size_t i = 0; i < words && rc == 0; i++) {
            ((volatile uint32_t *)addr)[i] = src[i];
            __DSB();
            rc = flash_wait();
        }
    }
    FLASH->CR = FLASH_CR_LOCK;
    return rc;
}
```

Trong lúc xóa/ghi, CPU bị dừng khi đọc lệnh từ flash: ngắt cũng bị hoãn, có thể tới hàng giây với sector 128 KB (xem datasheet). Không lưu cấu hình khi vòng điều khiển đang chạy, hoặc đặt ISR và vector table quan trọng trong RAM. Sau khi ghi, đọc lại và kiểm CRC; nếu bật data cache của flash, reset cache sau khi xóa.

USB OTG và Ethernet MAC: đọc các chương tương ứng trong Reference Manual để hiểu FIFO và descriptor, không yêu cầu tự viết driver.

## 7. HAL/LL Comparison

| Thành phần | Thư viện | Việc nên đọc |
|---|---|---|
| USB | USB Device Library (CDC) | Đọc `usbd_cdc_if.c` để thấy luồng dữ liệu |
| Ethernet | HAL ETH + LwIP | Luồng descriptor, MPU/cache (H7) |
| Flash | `HAL_FLASHEx_Erase`, `HAL_FLASH_Program` | So với code mục 6: kiểm lỗi, timeout, khóa |
| File system | FatFs, LittleFS | Hàm đọc/ghi/xóa block phải tự cung cấp (`diskio`, `lfs_config`) |

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 13B.1 | USB CDC virtual COM | Enumerate trên Windows và Linux; truyền liên tục không lỗi |
| 13B.2 | Ethernet TCP server (LwIP trên H755) | Phục vụ 10 client tuần tự, heap ổn định (không rò) |
| 13B.3 | Lưu cấu hình power-fail safe (Flash nội hoặc LittleFS) | Rút nguồn ngẫu nhiên 100 lần khi ghi, cấu hình không bao giờ hỏng |
| 13B.4 | Multi-protocol sensor gateway | Tích hợp ≥ 3 giao thức, có log lỗi và counter |

**Gợi ý thực hiện:**

- *13B.1:* bắt đầu từ ví dụ CDC của USB stack; gửi khối lớn loopback và so CRC trên PC.
- *13B.2:* kiểm link và ping trước, rồi mới TCP; theo dõi thống kê `memp`/heap sau mỗi kết nối.
- *13B.3:* dùng khóa nguồn tự động (relay/MOSFET điều khiển bằng board thứ hai) để rút nguồn ngẫu nhiên; kiểm cấu hình hợp lệ sau mỗi lần; ≥ 100 lần.
- *13B.4:* định nghĩa một kiểu message chung giữa các adapter, có counter drop ở mỗi hàng đợi. Đây là bước đệm cho Project 03.

## 9. Engineering Challenges

1. Rút cáp mạng hoặc USB giữa lúc truyền: hệ thống phải phục hồi mà không cần reset.
2. So sánh FatFs và LittleFS khi mất điện lúc đang ghi: đếm số lần hỏng.
3. Mở rộng bridge của Module 13 thành CAN ↔ Modbus RTU ↔ TCP, đo độ trễ từng chặng.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích enumeration, RMII/MDIO, vì sao phải có hai slot cấu hình |
| L2 | Đưa được USB CDC và TCP server chạy trên board |
| L3 | Tìm nguyên nhân rò buffer, mất gói hoặc hỏng cấu hình bằng số liệu đo |
| L4 | Middleware nằm sau interface, có test host và đếm lỗi |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *Vì sao không ghi đè trực tiếp slot đang dùng?* Mất điện giữa chừng sẽ mất cả bản cũ lẫn bản mới.
2. *`(int32_t)(b->seq - a->seq) > 0` giải quyết gì?* So đúng thứ tự khi `seq` quay vòng.
3. *Vì sao callback của LwIP không nên xử lý lâu?* Nó chạy trong ngữ cảnh của stack và chặn việc xử lý gói tiếp theo.
4. *EP0 dùng để làm gì?* Control transfer: enumeration và cấu hình.
