# Module 19. Bootloader & Firmware Update

> **Track:** Core · **Thời lượng:** ~45 giờ · **Tiên quyết:** Module 07, 13, 15

## 0. Module Info

**Deliverable:** bootloader riêng cho STM32 update qua UART, có kiểm tra CRC, version, rollback.

**Tiêu chí đạt:**
- Rút nguồn ngẫu nhiên **50 lần** trong lúc update: thiết bị luôn boot được vào một image hợp lệ (bootloader không bao giờ bị hỏng).
- Image sai CRC hoặc version cũ hơn bị từ chối, giữ nguyên image đang chạy.
- Application tự xác nhận "boot OK" sau khi chạy ổn; nếu không, bootloader rollback về image trước.

## 1. Learning Objectives

1. Thiết kế flash layout cho bootloader + application (+ slot dự phòng) + metadata + cấu hình.
2. Nhảy từ bootloader sang application đúng cách (VTOR, MSP, tắt ngắt/peripheral).
3. Thiết kế firmware header, CRC, versioning.
4. Thiết kế quy trình update fail-safe, rollback, recovery.
5. Chuẩn bị chỗ cho secure boot (Module 23).

## 2. Prerequisites

Module 07 (linker, vector, VTOR), Module 13 (UART, flash nội), Module 15 (CRC, protocol).

## 3. Core Theory

### 3.1. Quá trình boot STM32

1. Reset → lấy MSP và Reset vector từ địa chỉ boot (tùy BOOT0/option bytes: Flash chính 0x08000000, System memory — **bootloader của ST** (UART/I2C/SPI/USB DFU/CAN, xem AN2606), hoặc SRAM).
2. Bootloader của bạn chạy từ Flash chính, quyết định chạy application hay vào chế độ update.

### 3.2. Flash layout (F446, sector 16K×4, 64K, 128K×3)

```
0x0800_0000  Bootloader            sector 0–1   (32 KB)
0x0800_8000  Config / Calibration  sector 2     (16 KB, ghi A/B)
0x0800_C000  Firmware metadata     sector 3     (16 KB)
0x0801_0000  Application A         sector 4–5 ...
0x0804_0000  Application B (slot dự phòng) ...
```

Chọn ranh giới theo **sector** (chỉ xóa được theo sector). Application link ở địa chỉ riêng (`FLASH ORIGIN = 0x08010000`) và đặt `SCB->VTOR` tương ứng (căn 0x200, Module 07). Với A/B tại các địa chỉ khác nhau cần hai bản link hoặc code **position-independent** (khó với bare-metal GCC) — thực tế dùng một bản link cho một slot "chạy" và slot kia là "tải về" rồi bootloader **copy** sang slot chạy sau khi xác thực.

### 3.3. Image và header

```c
#define FW_HDR_SIZE 512u     // bội của 0x200 để vector table ngay sau header đúng căn VTOR

typedef struct __attribute__((packed)) {
    uint32_t magic;          // 0x464D5757 "FWMW"
    uint16_t hdr_version;    // phiên bản định dạng header
    uint16_t hdr_size;
    uint32_t fw_version;     // major<<24 | minor<<16 | patch
    uint32_t image_size;     // byte
    uint32_t load_addr;      // địa chỉ vector table của application
    uint32_t image_crc32;    // CRC toàn bộ phần thân
    uint8_t  signature[64];  // dành cho chữ ký số (Module 23); 0 nếu chưa dùng
    uint8_t  reserved[FW_HDR_SIZE - 92u];   // đệm cho đủ 512 byte, ghi 0
    uint32_t hdr_crc32;      // CRC của header (trừ trường này)
} fw_header_t;
_Static_assert(sizeof(fw_header_t) == FW_HDR_SIZE, "fw_header_t phai dung 512 byte");
```

**Vì sao 512 byte:** các trường chỉ chiếm 92 byte. Nếu vector table nằm ngay sau 92 byte đó (0x0801005C), nó vi phạm yêu cầu căn 0x200 của VTOR (Module 07) và ngắt sẽ nạp sai vector. Đệm header lên 512 byte đưa vector table tới 0x08010200:

```
0x0801_0000  fw_header_t (512 byte)
0x0801_0200  vector table   ← load_addr, giá trị VTOR, tham số của boot_jump()
             .text, .rodata, .data
```

Linker script của application đặt section `.fw_header` ở đầu `FLASH` và `. = ALIGN(0x200);` trước `.isr_vector`.

Header đặt đầu image (hoặc vùng metadata riêng). Nhúng version vào firmware bằng linker (`.fw_header`) và sinh CRC bằng script post-build (Python hoặc `srec_cat`).

### 3.4. Nhảy sang application

```c
/* vectors = địa chỉ vector table của application = slot + FW_HDR_SIZE, KHÔNG phải đầu slot */
__attribute__((noreturn)) void boot_jump(uint32_t vectors)
{
    uint32_t sp = *(volatile uint32_t *)vectors;
    uint32_t pc = *(volatile uint32_t *)(vectors + 4u);
    __disable_irq();
    SysTick->CTRL = 0; SysTick->LOAD = 0; SysTick->VAL = 0;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;
    for (int i = 0; i < 8; i++) { NVIC->ICER[i] = 0xFFFFFFFFu; NVIC->ICPR[i] = 0xFFFFFFFFu; }
    /* tắt/deinit mọi peripheral đã bật; RCC về trạng thái reset hoặc để app tự cấu hình */
    SCB->VTOR = vectors;
    __DSB(); __ISB();
    __enable_irq();          /* trả PRIMASK về 0 như sau reset; an toàn vì mọi nguồn ngắt đã tắt và xóa pending */
    __asm volatile("msr msp, %0\n bx %1" :: "r"(sp), "r"(pc));
    __builtin_unreachable();
}
```

Hai lỗi hay gặp: (1) quên `__enable_irq()` — `PRIMASK` vẫn bằng 1, application chạy `main` nhưng **không nhận ngắt nào**; startup của ST không tự bật lại. (2) Đổi MSP bằng một lệnh C rồi mới gọi hàm — biến cục bộ có thể nằm trên stack cũ; gộp `msr msp` và `bx` vào một khối asm để không phụ thuộc mức tối ưu.

Kiểm tra trước khi nhảy: `sp` nằm trong RAM, `pc` nằm trong flash của slot, image CRC đúng. Nếu app dùng PSP/FPU/MPU cần trả về trạng thái reset (CONTROL=0).

### 3.5. Giao thức update qua UART (ví dụ)

```
Host                            Bootloader
  ── START(version, size, crc) ──►  kiểm tra version, kích thước, xóa slot đích
  ◄── ACK ─────────────────────
  ── DATA(seq, n bytes, crc16) ─►  ghi flash; ACK(seq) / NAK(seq) → gửi lại
  ── END ───────────────────────►  kiểm tra CRC32 toàn ảnh, ghi metadata, reset
```

Có sequence number, timeout, retry, kích thước khối cố định (ví dụ 256 B), xác nhận từng khối. Ghi flash phải căn word và đợi `BSY=0`; không ngắt khi đang ghi nếu code chạy cùng bank.

### 3.6. Fail-safe, rollback, recovery

- **Không bao giờ** xóa/ghi đè image đang chạy khi chưa có image mới hợp lệ (A/B).
- **Cờ trạng thái** trong metadata (ghi theo kiểu chỉ-xóa-bit, mỗi cờ một word): `NEW`, `TESTING`, `CONFIRMED`, `INVALID`. Bootloader: nếu `NEW` → đặt `TESTING`, chạy; app gọi `confirm()` → `CONFIRMED`; nếu reset khi còn `TESTING` quá N lần → đánh `INVALID`, rollback.
- **Recovery mode:** nếu không có image hợp lệ, bootloader ở lại chờ update (UART/CAN/USB), vẫn đáp ứng được.
- **Watchdog** bật trong bootloader để không treo vĩnh viễn.
- **Anti-brick:** bootloader không tự update (hoặc update bằng quy trình riêng cực cẩn thận, có bản dự phòng).

## 4. Deep Dive

### 4.1. Ghi flash an toàn

Mở khóa `FLASH->KEYR` (0x45670123, 0xCDEF89AB), đặt `PSIZE` theo VDD, `PG`, ghi, đợi `BSY`. Kiểm tra lỗi `PGAERR/PGPERR/PGSERR/WRPERR`. Xác minh bằng đọc lại (compare). Xóa theo sector bằng `SER` + `SNB`. Thời gian xóa sector 128 KB có thể ~1–2 s: giữ watchdog nạp.

### 4.2. Update qua các kênh khác

| Kênh | Lưu ý |
|---|---|
| UART | Đơn giản; cần flow control hoặc ACK từng khối |
| CAN | 8 byte/frame → segmentation (ISO-TP); nhiều node: broadcast hoặc từng node theo ID; Project 09 |
| USB | DFU class hoặc CDC; cần stack USB trong bootloader (kích thước) |
| Ethernet | TFTP/HTTP; bootloader lớn hơn nhiều |

### 4.3. Dual-bank flash

Chip có hai bank (F42x/F43x/F469, H7) cho phép ghi bank này khi chạy bank kia và **đổi bank bằng bit** (`SWAP_BANK`/`BFB2`) — update nguyên tử, rollback đơn giản. F446 một bank.

### 4.4. Bảo mật (tham chiếu)

Secure boot (ROM kiểm tra bootloader, bootloader kiểm tra application bằng chữ ký), mã hóa image, anti-rollback bằng version đơn điệu lưu trong OTP/option bytes, **Root of Trust**, RDP — học ở Module 23. Ở module này bootloader chỉ cần **có chỗ** cho các bước đó: header có trường signature, hàm `verify_image()` thay thế được, version không giảm.

Tham khảo: MCUboot, X-CUBE-SBSFU [Awareness].

## 5. STM32 Implementation

- Bootloader 32 KB, link ở 0x08000000, dùng UART2 115200 (hoặc 921600) + CRC.
- Application: header ở 0x08010000, vector table ở 0x08010200, `VTOR = 0x08010200`.
- Script Python `fwtool.py`: tạo header (version, CRC32), gửi image qua UART theo giao thức trên, hiển thị tiến độ.

## 6. Register-level Implementation

```c
bool image_valid(uint32_t base)
{
    const fw_header_t *h = (const fw_header_t *)base;
    if (h->magic != FW_MAGIC) return false;
    if (crc32((const uint8_t *)h, offsetof(fw_header_t, hdr_crc32)) != h->hdr_crc32) return false;
    if (h->image_size == 0 || h->image_size > SLOT_SIZE - sizeof *h) return false;
    if (crc32((const uint8_t *)(base + sizeof *h), h->image_size) != h->image_crc32) return false;
    uint32_t sp = *(const uint32_t *)(base + sizeof *h);
    return (sp >= 0x20000000u) && (sp <= 0x20020000u);
}
```

CRC32 phải khớp bản Python (`zlib.crc32`) dùng ở host; kiểm tra bằng test vector (Module 15).

## 7. HAL/LL Comparison

So sánh với bootloader hệ thống của ST (AN2606: UART/USB DFU/CAN) — dùng được để nạp lần đầu nhưng không có rollback/version. Đọc `HAL_FLASH_Program`, `HAL_FLASHEx_Erase` để xem xử lý lỗi/timeout. X-CUBE-SBSFU / MCUboot như tham khảo kiến trúc đầy đủ.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 19.1 | Flash layout + linker script cho bootloader và app | App chạy đúng ở địa chỉ mới, VTOR đúng |
| 19.2 | Nhảy bootloader → app | Không treo, ngắt app hoạt động |
| 19.3 | Header + script post-build sinh CRC/version | CRC khớp giữa Python và MCU |
| 19.4 | UART update (có ACK/NAK/timeout/retry) | Update 64 KB, chèn lỗi bit, vẫn thành công |
| 19.5 | Xác thực image, từ chối sai CRC/version cũ | 100% test ca xấu bị từ chối |
| 19.6 | A/B + cờ NEW/TESTING/CONFIRMED + rollback | App lỗi khởi động → quay lại bản cũ |
| 19.7 | Power-fail test tự động (rơ-le cắt nguồn ngẫu nhiên) | 50/50 lần boot vào image hợp lệ |
| 19.8 | CAN bootloader (nếu có phần cứng) | Update một node qua CAN |

## 9. Engineering Challenges

1. Cho phép update bootloader an toàn (copy-to-RAM + double copy).
2. Thêm chữ ký ECDSA P-256 vào header, verify bằng thư viện (mbedTLS/uECC) — nối Module 23.
3. Update **tiếp tục** được sau khi mất kết nối (resume theo seq).
4. Dùng dual-bank (H755) cho update nguyên tử.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích boot sequence, VTOR, A/B, rollback |
| L2 | Tự viết bootloader nhảy app và nạp qua UART |
| L3 | Chẩn đoán brick, app không chạy sau nhảy, CRC không khớp |
| L4 | Bootloader fail-safe có test mất nguồn tự động và tài liệu |

Yêu cầu qua module: L4 (module trọng tâm).
