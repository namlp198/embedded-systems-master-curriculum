# Module 19. Bootloader & Firmware Update

> **Track:** Core · **Thời lượng:** ~55 giờ (UART ~45 giờ + nhánh CANopen ~10 giờ) · **Tiên quyết:** Module 07, 13, 13B.C, 15; nhánh CANopen cần thêm Module 18A

## 0. Module Info

**Deliverable:** bootloader riêng cho STM32 update qua **UART** và qua **CANopen** (SDO block, đối tượng `0x1F50`/`0x1F51` của CiA 302-3), có kiểm tra CRC, version, rollback; hai kênh dùng chung một lõi xác thực, ghi flash và A/B.

**Tiêu chí đạt:**
- Rút nguồn ngẫu nhiên **50 lần** trong lúc update: thiết bị luôn boot được vào một image hợp lệ (bootloader không bao giờ bị hỏng).
- Image sai CRC hoặc version cũ hơn bị từ chối, giữ nguyên image đang chạy.
- Application tự xác nhận "boot OK" sau khi chạy ổn; nếu không, bootloader rollback về image trước.

**Tiêu chí đạt cho nhánh CANopen** (sau Module 18A):
- Tải ảnh 64 KiB bằng SDO block vào `0x1F50:1`: đúng CRC32 của ảnh, kể cả khi bộ chèn lỗi làm rơi 5% đoạn (mô phỏng host, Lab 19.8) hoặc ngắt/cắm lại cáp giữa chừng (phần cứng, Lab 19.9).
- Ảnh sai CRC, sai CRC-16 của block, version cũ, hoặc `product code` không khớp `0x1018:2` bị từ chối bằng mã SDO abort đúng; ảnh đang chạy không đổi.
- Từ ứng dụng đang chạy, lệnh `0x1F51:1 = 0` đưa node vào bootloader; sau update node gửi boot-up và `0x1018:3`/`0x100A` báo đúng phiên bản mới.
- Power-fail test 50 lần trong lúc update qua CANopen cũng luôn boot được vào image hợp lệ (dùng chung A/B với nhánh UART).

## 1. Learning Objectives

1. Thiết kế flash layout cho bootloader + application (+ slot dự phòng) + metadata + cấu hình.
2. Nhảy từ bootloader sang application đúng cách (VTOR, MSP, tắt ngắt/peripheral).
3. Thiết kế firmware header, CRC, versioning.
4. Thiết kế quy trình update fail-safe, rollback, recovery.
5. Chuẩn bị chỗ cho secure boot (Module 23).
6. Thiết kế bootloader nhiều kênh (UART, CANopen) dùng chung một lõi xác thực/ghi flash; cài SDO server tối thiểu và đối tượng chương trình `0x1F50`–`0x1F57` (CiA 302-3); tính thời gian và RAM của SDO block.

## 2. Prerequisites

Module 07 (linker, vector, VTOR), Module 13 (UART), Module 13B.C (flash nội), Module 15 (CRC, protocol). Nhánh CANopen (Mục 3.7, Lab 19.8–19.10) cần Module 18A (OD, NMT, SDO); phần UART học được độc lập.

## 3. Core Theory

### 3.1. Quá trình boot STM32

1. Reset → lấy MSP và Reset vector từ địa chỉ boot (tùy BOOT0/option bytes: Flash chính 0x08000000, System memory — **bootloader của ST** (UART/I2C/SPI/USB DFU/CAN, xem AN2606), hoặc SRAM).
2. Bootloader của bạn chạy từ Flash chính, quyết định chạy application hay vào chế độ update.

**Ai chạy trước?** Sau reset, ROM của chip đọc chân `BOOT0` (và option bytes) để chọn nơi lấy MSP/PC: flash chính (BOOT0 = 0), *System memory* (bootloader ROM của ST, BOOT0 = 1) hoặc SRAM. Bootloader *của bạn* là chương trình nằm ở flash chính, chạy ngay sau reset và quyết định có nhảy sang application hay không; nó không thay thế bootloader ROM của ST (ROM luôn còn đó như đường cứu hộ qua UART/USB DFU khi flash hỏng, xem AN2606). Chân BOOT0 trên NUCLEO có thể cấu hình bằng cầu nối/jumper; kiểm tra schematic UM1724 cho board của bạn.

**Hai mức "bootloader".** (1) ROM ST: không có rollback, không kiểm version, cần chân BOOT0; (2) bootloader của bạn: kiểm tra, có A/B, có giao thức riêng. Thiết kế tốt coi (1) là *đường cuối cùng* và (2) là đường chính; không được để firmware của bạn khóa được đường (1) (ví dụ đặt RDP Level 2: Module 08/23).

### 3.2. Flash layout (F446, sector 16K×4, 64K, 128K×3)

```
0x0800_0000  Bootloader            sector 0–1   (32 KB)
0x0800_8000  Config / Calibration  sector 2     (16 KB, ghi A/B)
0x0800_C000  Firmware metadata     sector 3     (16 KB)
0x0801_0000  Application A         sector 4–5 ...
0x0804_0000  Application B (slot dự phòng) ...
```

Chọn ranh giới theo **sector** (chỉ xóa được theo sector). Application link ở địa chỉ riêng (`FLASH ORIGIN = 0x08010000`) và đặt `SCB->VTOR` tương ứng (căn 0x200, Module 07). Với A/B tại các địa chỉ khác nhau cần hai bản link hoặc code **position-independent** (khó với bare-metal GCC) — thực tế dùng một bản link cho một slot "chạy" và slot kia là "tải về" rồi bootloader **copy** sang slot chạy sau khi xác thực.

**Bảng sector F446 đã tính (địa chỉ cuối là cận trên).**

| Sector | Địa chỉ | Kích thước | Dùng trong layout mẫu |
|---|---|---|---|
| 0–1 | `0x0800_0000`–`0x0800_7FFF` | 16 KB × 2 | Bootloader (32 KB) |
| 2 | `0x0800_8000`–`0x0800_BFFF` | 16 KB | Config A/B |
| 3 | `0x0800_C000`–`0x0800_FFFF` | 16 KB | Metadata |
| 4 | `0x0801_0000`–`0x0801_FFFF` | 64 KB | App slot A (một phần) |
| 5 | `0x0802_0000`–`0x0803_FFFF` | 128 KB | App slot A |
| 6–7 | `0x0804_0000`–`0x0807_FFFF` | 128 KB × 2 | App slot B (256 KB) |

Nhận xét: slot A (sector 4–5) = **192 KB**, slot B (sector 6–7) = **256 KB**: *không bằng nhau*. Ảnh phải vừa slot nhỏ hơn (≤ 192 KB trừ header), phần dư 64 KB của B bỏ trống; hoặc dùng sector 4–5 làm A (192 KB) và 6–7 làm B nhưng giới hạn kích thước ảnh theo A. Nếu ảnh có thể lớn hơn 192 KB thì layout này không đủ: khi đó cần chuyển bootloader nhỏ hơn hoặc dùng chip nhiều flash, dual-bank (H7), hoặc flash ngoài. F446 flash 512 KB chỉ đủ cho firmware cỡ nhỏ có A/B.

**Quy tắc ranh giới.** Mỗi vùng bắt đầu ở *đầu sector* vì xóa chỉ theo sector; metadata/config thay đổi thường xuyên nên đặt ở sector nhỏ (16 KB) để xóa nhanh; không để config chung sector với code (xóa config sẽ xóa code).

**Một slot chạy + một slot tải về (cách bootloader copy).** Application link ở một địa chỉ cố định (`0x0801_0000`). Bản mới tải về vùng "staging" (slot B), bootloader xác thực xong rồi *copy* sang slot chạy, nên một slot chạy duy nhất cần xóa+ghi trong lúc copy: có khoảng thời gian dễ tổn thương (mất điện lúc copy → ảnh hỏng). Cách an toàn: lưu cờ "đang copy"; khi boot lại nếu thấy cờ này mà slot chạy không hợp lệ thì *copy lại* từ staging (vì staging còn nguyên), nghĩa là copy phải *lặp lại được* (idempotent). Đây là lý do cần cả hai slot hợp lệ lâu hơn một chút, dù chỉ một slot "chạy".

### 3.3. Image và header

```c
#define FW_HDR_SIZE 512u     // bội của 0x200 để vector table ngay sau header đúng căn VTOR

typedef struct __attribute__((packed)) {
    uint32_t magic;          // 0x464D5757 = "FMWW" (đọc theo thứ tự byte hex; trong bộ nhớ little-endian là 57 57 4D 46)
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

**Sinh header bằng Python (đã kiểm: 512 byte).**

```python
import struct, zlib
HDR = 512
def make_header(body: bytes, ver=(1, 4, 2), load_addr=0x08010200):
    fw_version = (ver[0] << 24) | (ver[1] << 16) | ver[2]          # v1.4.2 → 0x01040002
    h = struct.pack("<IHHIIII64s", 0x464D5757, 1, HDR, fw_version,
                    len(body), load_addr, zlib.crc32(body), bytes(64))   # 88 byte
    h += bytes(HDR - len(h) - 4)                                    # reserved (0)
    return h + struct.pack("<I", zlib.crc32(h))                     # hdr_crc32 (trừ chính nó)
```

Kiểm tra với dữ liệu giả 1 KiB `bytes(range(256))*4`: `len(header) == 512`, `crc32(body) = 0xB70B4C26`, `hdr_crc32 = 0xFFC0B86C`; dùng giá trị này làm *test vector* chung cho Python và C (`image_valid`). Phía MCU dùng CRC32 phần mềm (zlib-compatible, Module 15), *không* dùng CRC unit phần cứng của F4 nếu không cấu hình lại phản chiếu/XOR.

**Phiên bản.** `major<<24 | minor<<16 | patch` so sánh được bằng so số nguyên không dấu; anti-rollback đơn giản: từ chối nếu `new_version < current_version`. Lưu ý cho phép *cùng version* chỉ khi đó là ảnh khôi phục có chủ đích.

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

**Danh sách "dọn dẹp trước khi nhảy" và tác hại nếu quên.**

| Việc | Nếu quên |
|---|---|
| Tắt SysTick và xóa pending | App bị ngắt ngay lập tức bằng `SysTick_Handler` mà bootloader đã đặt (có thể không tồn tại ở app mới) |
| Tắt/clear pending mọi NVIC | ISR của bootloader (không còn trong vector table app) hoặc ISR app chạy khi app chưa sẵn sàng |
| `SCB->VTOR` = vector table app | Ngắt vào vector của bootloader → hành vi lạ |
| Trả `PRIMASK = 0` | App chạy nhưng không nhận ngắt (xem lỗi (1) ở trên) |
| Deinit peripheral/DMA/clock đặc biệt | DMA còn chạy ghi vào RAM của app; clock sai làm UART app lệch baud |
| `CONTROL = 0`, `MSP` mới | App chạy bằng PSP/unprivileged hoặc stack cũ |
| Kiểm `sp` trong RAM và `pc` trong slot | Nhảy tới địa chỉ rác → HardFault, trông như "brick" |

**Chẩn đoán "app không chạy sau nhảy".** Đặt breakpoint ở `Reset_Handler` của app; nếu không tới được, kiểm `sp/pc` đọc từ vector table (`x/2wx 0x08010200`): `pc` phải có bit 0 = 1 và nằm trong slot; nếu tới được nhưng treo trước `main`, nghi ngờ startup (clock/`SystemInit` giả định trạng thái reset: nên cho bootloader trả RCC về trạng thái reset hoặc cho app tự cấu hình từ HSI).

### 3.5. Giao thức update qua UART (ví dụ)

```
Host                            Bootloader
  ── START(version, size, crc) ──►  kiểm tra version, kích thước, xóa slot đích
  ◄── ACK ─────────────────────
  ── DATA(seq, n bytes, crc16) ─►  ghi flash; ACK(seq) / NAK(seq) → gửi lại
  ── END ───────────────────────►  kiểm tra CRC32 toàn ảnh, ghi metadata, reset
```

Có sequence number, timeout, retry, kích thước khối cố định (ví dụ 256 B), xác nhận từng khối. Ghi flash phải căn word và đợi `BSY=0`; không ngắt khi đang ghi nếu code chạy cùng bank.

**Thời gian và độ tin cậy giao thức update.** Truyền 64 KB ở 115200 baud (10 bit/byte): `65 536 × 10 / 115 200 = 5.7 s` chỉ riêng truyền (chưa tính ACK, ghi flash, erase); ở 921 600 baud còn `0.71 s`. Với khối 256 byte có 256 khối; ACK từng khối thêm độ trễ vòng nên thực tế thường chậm hơn 20–50%. Chọn khối theo RAM của bootloader (đệm khối) và khối ghi flash (word/halfword). Quy tắc: *ghi khối n chỉ sau khi nhận đủ và CRC16 đúng*; ACK sau khi ghi và kiểm lại; nếu host gửi lại cùng `seq` (vì mất ACK), bootloader phải xử lý *idempotent* (ghi lại cùng dữ liệu vào cùng địa chỉ hoặc nhận biết đã ghi). Timeout đặt theo thời gian xóa sector (lên tới vài giây) cho khối đầu tiên, ngắn hơn cho các khối sau.

### 3.6. Fail-safe, rollback, recovery

- **Không bao giờ** xóa/ghi đè image đang chạy khi chưa có image mới hợp lệ (A/B).
- **Cờ trạng thái** trong metadata (ghi theo kiểu chỉ-xóa-bit, mỗi cờ một word): `NEW`, `TESTING`, `CONFIRMED`, `INVALID`. Bootloader: nếu `NEW` → đặt `TESTING`, chạy; app gọi `confirm()` → `CONFIRMED`; nếu reset khi còn `TESTING` quá N lần → đánh `INVALID`, rollback.
- **Recovery mode:** nếu không có image hợp lệ, bootloader ở lại chờ update (UART/CANopen/USB), vẫn đáp ứng được.
- **Watchdog** bật trong bootloader để không treo vĩnh viễn.
- **Anti-brick:** bootloader không tự update (hoặc update bằng quy trình riêng cực cẩn thận, có bản dự phòng).

**Mô phỏng chứng minh bằng thực nghiệm (Python, mô hình flash chỉ cho phép 1→0 và xóa cả slot; chạy lại bằng `python tools/ab_update_sim.py` và `--inplace`).** Quy trình A/B: (1) xóa slot B; (2) ghi từng byte ảnh mới vào B; (3) ghi cờ "commit" (một bit, chỉ xóa-bit) *sau cùng*. Bootloader chọn B nếu cờ commit đặt, CRC ảnh B đúng và version ≥ A; ngược lại chạy A. Thử cắt điện tại *từng* thao tác flash (40 thao tác → 41 điểm cắt): **41/41 lần** bootloader chọn được ảnh hợp lệ (40 lần ở bản cũ v1, 1 lần ở bản mới v2), *0 lần brick*. Đối chứng: cập nhật *đè lên slot đang chạy* (xóa A rồi ghi): **38/40 điểm cắt** để lại thiết bị không có ảnh hợp lệ (brick), chỉ 2 điểm còn sống. Đây là số liệu hỗ trợ trực tiếp cho nguyên tắc "không bao giờ xóa ảnh đang chạy trước khi có ảnh mới hợp lệ". Giới hạn của mô phỏng: mô hình đơn giản (không mô phỏng ghi dở một byte/bit, nhiễu nguồn, dữ liệu nửa chừng trong thanh ghi flash); Lab 19.7 phải xác nhận trên phần cứng với cắt nguồn thật.

**Hai điểm làm bootloader "đúng" trong thực tế.** (1) *Chỉ tin CRC của ảnh*, không tin cờ: nếu cờ commit đã đặt nhưng ảnh B hỏng (hiếm), vẫn rơi về A (như mô phỏng). (2) *Chọn theo version, không theo vị trí*: tránh lặp vô hạn giữa hai slot khi cả hai đều hợp lệ và có version bằng nhau (quy ước: ưu tiên slot đã commit).

### 3.7. Update qua CANopen (CiA 302-3)

Phần này dùng kiến thức của Module 18A (OD, NMT, SDO). Lõi (header, CRC, A/B, cờ trạng thái, `boot_jump`) giữ nguyên Mục 3.2–3.6; chỉ có **kênh truyền** đổi từ UART sang SDO.

**Vì sao CANopen cho bootloader.** (1) Nhiều node trên một bus, mỗi node có kênh SDO riêng chọn bằng node-ID: không cần tự thiết kế địa chỉ như ở UART. (2) SDO có xác nhận, có **kiểm soát luồng** (kích thước block do server quyết định) và CRC-16 cho block: đúng thứ bạn phải tự làm ở Mục 3.5. (3) CiA 302-3 (thiết bị lập trình được) định nghĩa sẵn đối tượng để điều khiển việc nạp chương trình nên master CANopen chuẩn dùng được. (4) Cùng `0x1018` (vendor, product, revision, serial) giữa bootloader và application: master chọn đúng ảnh cho đúng thiết bị.

**Đối tượng chương trình (kiểm theo CiA 302-3; các cài đặt tham khảo như `canopen_program.c` của Zephyr):**

| Index | Tên | Dùng để |
|---|---|---|
| `0x1F50:n` | Program data (DOMAIN) | Ghi ảnh firmware (subindex n = chương trình số n; thường `n = 1`) |
| `0x1F51:n` | Program control | Ghi `0` stop, `1` start, `2` reset, `3` clear (xóa vùng đích) |
| `0x1F56:n` | Application software identification | Đọc định danh ảnh đã nạp (dùng CRC32 hoặc version) |
| `0x1F57:n` | Flash status identification | Đọc trạng thái nạp: bit 0 = đang lập trình; các bit cao = mã lỗi (không có chương trình hợp lệ, lỗi định dạng, lỗi ghi, flash bị khóa) |

Không phải thiết bị nào cũng cài đủ bốn đối tượng (có hãng chỉ hỗ trợ "reset program"); với bootloader của bạn hãy cài đủ để lab kiểm được từng bước, và đối chiếu giá trị bit của `0x1F57` với văn bản CiA 302-3 bạn có.

**Trình tự update một node:**

```mermaid
sequenceDiagram
    participant M as Master (PC / DCU)
    participant A as Node (application)
    participant B as Node (bootloader)
    M->>A: SDO đọc 0x1018 (đúng product code?)
    M->>A: SDO ghi 0x1F51:1 = 0 (stop)
    A->>A: đặt cờ "vào bootloader", reset
    B-->>M: boot-up 0x700+id [00]
    M->>B: SDO ghi 0x1F51:1 = 3 (clear: xóa slot đích)
    B-->>M: đáp sau khi xóa xong (có thể vài giây)
    M->>B: SDO block download 0x1F50:1 (header + ảnh)
    B-->>M: ACK từng block; ghi flash sau mỗi block
    M->>B: SDO đọc 0x1F56:1, 0x1F57:1 (định danh, trạng thái)
    M->>B: SDO ghi 0x1F51:1 = 1 (start)
    B->>B: xác thực CRC32 + version, đặt cờ NEW, nhảy sang app
    B-->>M: (app) boot-up 0x700+id [00]
    M->>B: đọc 0x1018:3 / 0x100A (phiên bản mới)
```

Ứng dụng phải cài `0x1F51:1`: nhận `0` (stop) thì lưu cờ vào vùng giữ qua reset (thanh ghi backup, SRAM không khởi tạo, hoặc metadata flash) rồi reset; bootloader đọc cờ và ở lại. Khi cờ không có và ảnh hợp lệ thì bootloader nhảy thẳng sang app như bình thường.

**Khung thực tế, node 5, ảnh 66 048 byte (header 512 B + thân 64 KiB):**

| Hướng | COB-ID | Dữ liệu | Ý nghĩa |
|---|---|---|---|
| M → B | `0x605` | `C6 50 1F 01 00 02 01 00` | Block download khởi đầu, hỗ trợ CRC, kích thước 66 048 |
| B → M | `0x585` | `A4 50 1F 01 7F 00 00 00` | Chấp nhận, CRC được dùng, `blksize = 127` |
| M → B | `0x605` | `01 d0..d6` … `7F d0..d6` | 127 đoạn, mỗi đoạn `[seqno, 7 byte]` |
| B → M | `0x585` | `A2 7F 7F 00 00 00 00 00` | Ack: nhận đủ 127 đoạn, block kế tiếp tối đa 127 |
| M → B | `0x605` | `A6 d0..d6` | Đoạn cuối của block cuối (seqno 38, bit 7 = 1) |
| M → B | `0x605` | `D1 <crc lo> <crc hi> 00 ...` | Kết thúc: 4 byte đệm không dùng (`0xC1 + (4<<2) = 0xD1`), CRC-16 |
| B → M | `0x585` | `A1 00 ...` | Xác nhận kết thúc |

Số liệu: 66 048 byte là 9436 đoạn, tức 74 block đầy (127 đoạn) + 1 block 38 đoạn. Lệnh `0x1F51:1 = 3` và các khung ghi `0x1F50` đều là SDO của chuẩn nên bất kỳ master nào cũng dựng được chúng; `python-canopen` làm bằng `node.sdo.open(0x1F50, 1, "wb", size=n, block_transfer=True)`.

**Thời gian và RAM (mô phỏng `python tools/canopen_sdo_sim.py`, khung 8 byte danh định 222 µs ở 500 kbit/s; chưa tính xóa/ghi flash).**

| Ảnh | Bit rate | Segmented | Block (127) |
|---|---|---|---|
| 64 KiB | 500 kbit/s | 4.16 s | **2.10 s** |
| 128 KiB | 500 kbit/s | 8.32 s | 4.19 s |
| 128 KiB | 1 Mbit/s | 4.16 s | 2.10 s |

Hiệu dụng khoảng 15.8 kB/s (segmented) và 31.3 kB/s (block) ở 500 kbit/s, so với UART 921 600 baud (khoảng 92 kB/s lý thuyết, Mục 3.5) và 115 200 baud (11.5 kB/s). Nghĩa là CANopen block nhanh hơn UART 115 200 nhưng chậm hơn UART 921 600; ưu thế của nó là nhiều node, không cần thêm dây tín hiệu, và có chuẩn.

**Update nhiều node.** SDO là điểm-điểm (`0x600 + id`), không quảng bá. Bus bị bão hòa trong lúc block chạy (các đoạn gửi liên tiếp), nên cập nhật song song nhiều node không nhanh hơn tuần tự. 16 node × 128 KiB: `16 × 4.19 = 67 s` ở 500 kbit/s, `34 s` ở 1 Mbit/s (chưa tính xóa/ghi). Vì `0x580`/`0x600` ưu tiên thấp hơn PDO, các node đang chạy ứng dụng vẫn giữ được PDO và EMCY, chỉ có việc update bị chậm; node đang update ở bootloader không gửi PDO nên máy phải ở trạng thái an toàn cho trục đó (Module 23).

**Kích thước block: RAM đổi lấy độ bền khi mất khung.** Bootloader giữ cả block trong RAM (`blksize × 7` byte; 127 → 889 B) rồi **mới ghi flash và gửi ACK**. Lý do: lúc flash đang ghi, CPU có thể bị chặn, nếu khi đó vẫn có khung đến thì FIFO nhận (3 khung ở bxCAN) tràn và mất đoạn; ghi sau khi nhận đủ rồi mới ACK nghĩa là master đang chờ nên không có khung đến. Khi mất đoạn, server chỉ giữ phần liền mạch đầu block và ACK `ackseq` nhỏ hơn; client gửi lại từ đoạn kế tiếp. Mô phỏng 64 KiB ở 500 kbit/s với tỉ lệ rơi đoạn (không tính đoạn cuối):

| Rơi đoạn | `blksize` 127 | 64 | 32 | 16 | 8 |
|---|---|---|---|---|---|
| 0% | 2.10 s | 2.11 | 2.15 | 2.21 | 2.34 |
| 1% | 3.91 s | 2.93 | 2.53 | 2.41 | 2.45 |
| 5% | 14.01 s | 7.53 | 4.55 | 3.30 | 2.95 |

Kết quả đúng ở mọi ô (ảnh luôn khớp CRC32 sau khi tải). Rút ra: block càng lớn càng nhanh khi bus sạch nhưng **phạt nặng** khi mất đoạn vì mất cả phần còn lại của block; chọn `blksize` 16–32 (112–224 B RAM) khi bus nhiễu hoặc CPU hay bị chặn, và đo tỉ lệ ACK không đủ (`ackseq < blksize`) làm chỉ số chất lượng bus ngay trong `fwtool.py`. Bản thân CAN đã tự gửi lại khung lỗi, nên mất đoạn trong thực tế phần lớn do **tràn bộ nhận ở server**, không phải nhiễu.

**Xóa và timeout.** `0x1F51:1 = 3` làm xóa slot đích (sector 4–5 của F446 cỡ 192 KB, vài giây: Mục 4.1). Master phải đặt **timeout SDO ≥ thời gian xóa xấu nhất** cho riêng lệnh này (ví dụ 10 s) và ngắn hơn nhiều (ví dụ 1 s) cho các đoạn data; bootloader nạp watchdog trong lúc xóa (hoặc xóa theo từng sector và trả lời sau cùng). Khung đầu tiên sau lệnh xóa sai thời điểm là nguồn timeout "ngẫu nhiên" hay gặp.

**Cài tối thiểu trong bootloader** (đủ để lab chạy; kích thước còn phải vừa vùng 32 KB ở Mục 3.2, đo bằng `tools/size_check.py`):
- Driver CAN polling hoặc ngắt (bxCAN, 500 kbit/s như Module 18A), filter cho `0x000` (NMT) và `0x600 + id`.
- NMT tối thiểu: boot-up khi khởi động, heartbeat tùy chọn, nhận Reset node/Reset communication.
- SDO server expedited + **block download**; OD chỉ có `0x1000`, `0x1018`, `0x1F50`–`0x1F57`.
- Node-ID và bit rate đọc từ vùng cấu hình (Mục 3.2), ghi mặc định hợp lệ nếu vùng đó trống hoặc hỏng; LSS để chỗ cho khi cần [Awareness].
- Dùng lại `image_valid()` (Mục 6), A/B và cờ NEW/TESTING/CONFIRMED như nhánh UART. Quy tắc "chỉ tin CRC của ảnh, không tin cờ" áp dụng nguyên văn.

**An toàn và bảo mật.** SDO **không xác thực**: bất kỳ ai trên bus đều ghi được `0x1F50`. Hàng rào là (1) chữ ký ảnh kiểm bởi `verify_image()` (Module 23), (2) chỉ chấp nhận `0x1F50` khi node đang ở bootloader (ứng dụng phải trả `0x08000022` nếu ai đó ghi trực tiếp), (3) version không giảm, (4) khóa vật lý bus trong môi trường có nguy cơ. Dừng/khởi động lại một trục đang chạy bằng một lệnh SDO là hành động nguy hiểm: master chỉ làm khi máy đã ở trạng thái an toàn đã khai báo.

**Chọn kênh.**

| | UART | CANopen SDO block |
|---|---|---|
| Số node trên một dây | 1 (điểm–điểm) | nhiều (chọn bằng node-ID) |
| Tốc độ hiệu dụng | 11.5 kB/s (115 200) đến ~92 kB/s (921 600) | ~31 kB/s ở 500 kbit/s, ~62 kB/s ở 1 Mbit/s |
| Kiểm soát luồng và lỗi | Tự thiết kế (ACK/NAK, CRC16 từng khối) | Có sẵn trong SDO (block, CRC-16, abort) |
| Công cụ | Tự viết `fwtool.py` | Master CANopen chuẩn dùng được; `fwtool.py` mỏng hơn |
| Chi phí trong bootloader | Rất nhỏ | CAN driver + SDO server (lớn hơn) |
| Hợp với | Lần nạp đầu, bàn lab, một board | Máy nhiều nút, robot (Project 09) |

Cả hai kênh nên cùng tồn tại: UART là đường cứu hộ trên bàn, CANopen là đường chính trong máy.

## 4. Deep Dive

### 4.1. Ghi flash an toàn

Mở khóa `FLASH->KEYR` (0x45670123, 0xCDEF89AB), đặt `PSIZE` theo VDD, `PG`, ghi, đợi `BSY`. Kiểm tra lỗi `PGAERR/PGPERR/PGSERR/WRPERR`. Xác minh bằng đọc lại (compare). Xóa theo sector bằng `SER` + `SNB`. Thời gian xóa sector 128 KB có thể ~1–2 s: giữ watchdog nạp.

**Chi tiết lập trình flash F4.** `PSIZE` chọn độ rộng ghi theo VDD: ×8 (1.8–2.1 V), ×16 (2.1–2.7 V), ×32 (2.7–3.6 V, nhanh nhất), ×64 (cần VPP). Ghi sai độ rộng cho `PGPERR`. Địa chỉ ghi phải căn theo độ rộng đó. `FLASH->SR`: nhớ *xóa các cờ lỗi cũ* (ghi 1 để xóa) trước thao tác mới; kiểm `BSY` trước và sau; sau khi xóa/ghi nên xóa/invalidate ART (`ICRST/DCRST`) để không đọc lệnh/dữ liệu cũ. **Khi flash đang xóa/ghi, CPU lấy lệnh từ flash sẽ bị treo** (trừ khi dùng RAM): ngắt không phục vụ được; một cách giảm là đặt hàm ghi flash vào RAM (`.ramfunc`, Module 07) và giữ watchdog nạp trước khi vào xóa sector lớn (vài giây). Xóa chiếm phần lớn thời gian: thiết kế UX/giao thức cho phép dài.

### 4.2. Update qua các kênh khác

| Kênh | Lưu ý |
|---|---|
| UART | Đơn giản; cần flow control hoặc ACK từng khối |
| CAN | 8 byte/frame → cần segmentation. Hai hướng: **CANopen SDO block** (Mục 3.7, chuẩn, nhiều node) hoặc ISO-TP/giao thức riêng (Module 20). Project 09 |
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
- Nhánh CANopen: thêm lệnh con `fwtool.py canopen --node N --iface ...` dùng `python-canopen` (`node.sdo.open(0x1F50, 1, "wb", size=n, block_transfer=True)`), đọc `0x1018` trước khi nạp, hiển thị `0x1F57` và tỉ lệ ACK thiếu. Bootloader dùng bxCAN 500 kbit/s như Module 18A, chung lõi `image_valid()`/A/B với nhánh UART.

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
| 19.8 | SDO server + block download của bootloader, chạy trên PC với `tools/canopen_sdo_sim.py` làm chuẩn so sánh | Tải 64 KiB đúng CRC32 ở rơi 0%, 1%, 5% đoạn; ca CRC-16 sai và ảnh sai CRC32 bị từ chối bằng đúng mã abort |
| 19.9 | CANopen bootloader trên hai node (bxCAN) hoặc một node + bộ chuyển USB–CAN | Update một node qua `0x1F50`/`0x1F51`; vào bootloader từ app bằng `0x1F51:1 = 0` |
| 19.10 | Power-fail và rút cáp khi update qua CANopen | 50/50 lần boot vào image hợp lệ; rút cáp giữa chừng rồi cắm lại thì tải lại được từ đầu |

**Gợi ý thực hiện từng lab:**

- *19.1:* ghi *bản đồ flash* (bảng sector ở trên) vào tài liệu và vào linker script (`FLASH ORIGIN`/`LENGTH` cho từng ảnh); kiểm bằng `size` và `readelf -l` rằng địa chỉ ảnh app khớp.
- *19.2:* thử nghiệm *cố ý quên* từng mục trong bảng dọn dẹp để quan sát hậu quả (ví dụ quên `__enable_irq` → LED nháy bằng ngắt không chạy).
- *19.3:* dùng `make_header` ở trên; viết cùng test vector bằng C `image_valid` (host test với CRC32 zlib) rồi trên MCU.
- *19.4:* script host cố ý làm hỏng 1 bit mỗi N khối (CRC16 phải phát hiện) và bỏ ACK ngẫu nhiên (phải gửi lại); cập nhật 64 KB vẫn đúng CRC32.
- *19.5:* bảng ca xấu: magic sai, header CRC sai, kích thước 0, kích thước quá lớn, version thấp hơn, SP ngoài RAM, ảnh bị cắt. Mỗi ca phải bị từ chối.
- *19.6:* viết state machine NEW/TESTING/CONFIRMED/INVALID và test mọi chuyển trạng thái trên host; trên MCU chứng minh rollback bằng app cố ý treo trước `confirm()`.
- *19.7:* dùng relay/MOSFET điều khiển bằng board thứ hai tạo cắt nguồn ngẫu nhiên trong thời gian cập nhật (≥ 50 lần); *đối chứng* với bản "đè lên slot đang chạy" để thấy brick.
- *19.8:* viết server theo đặc tả ở Mục 3.7 và Module 18A (C, build trên PC với Unity như `labs/`); cho client giả (copy từ `canopen_sdo_sim.py` hoặc `python-canopen` qua `virtual` bus) chạy các ca: block đúng, mất đoạn, CRC-16 sai (`0x05040004`), `seqno` sai (`0x05040003`), ghi `0x1F50` khi chưa `clear` (`0x08000022`), ảnh sai CRC32 khi `start`. Đối chiếu từng khung với bảng ở Mục 3.7. Số liệu mô phỏng trong Mục 3.7 là mốc để so thời gian.
- *19.9:* cần hai board có transceiver (SN65HVD230 hoặc TJA1051T/3, 120 Ω hai đầu) hoặc một board + USB–CAN. Đo bằng analyzer: thời gian block thực so với mô phỏng; đặt chân GPIO ở đầu/cuối lần ghi flash để thấy khoảng CPU bị chặn; thử `blksize` 127 và 16 rồi so với bảng rơi đoạn.
- *19.10:* dùng lại relay của Lab 19.7; thêm ca rút cáp CAN. Đối chứng với "đè lên slot đang chạy" để thấy brick như ở UART.
- *Thử thách 4 (dual-bank):* cần H755 thật; không kiểm chứng được trên NUCLEO-F446RE một mình.

## 9. Engineering Challenges

1. Cho phép update bootloader an toàn (copy-to-RAM + double copy).
2. Thêm chữ ký ECDSA P-256 vào header, verify bằng thư viện (mbedTLS/uECC) — nối Module 23.
3. Update **tiếp tục** được sau khi mất kết nối (resume theo seq).
4. Dùng dual-bank (H755) cho update nguyên tử.
5. Cập nhật 4 node CANopen khác `product code` trong một lần chạy: `fwtool.py` đọc `0x1018` từng node, chọn đúng ảnh trong một manifest, từ chối nếu ảnh không khớp thiết bị, in báo cáo (thời gian, số ack thiếu, phiên bản trước/sau).
6. CANopen FD: SDO/block với tải lớn hơn 8 byte (CiA 1301 hoặc quy ước riêng, ghi rõ); tính lại thời gian của bảng ở Mục 3.7.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích boot sequence, VTOR, A/B, rollback |
| L2 | Tự viết bootloader nhảy app và nạp qua UART |
| L3 | Chẩn đoán brick, app không chạy sau nhảy, CRC không khớp |
| L4 | Bootloader fail-safe có test mất nguồn tự động và tài liệu; nhánh CANopen có test mất đoạn, rút cáp và tài liệu OD/EDS khớp |

Yêu cầu qua module: L4 (module trọng tâm).

### Câu hỏi tự kiểm tra

1. *Application ở `0x08010000` với header 512 byte; giá trị `VTOR` và `load_addr`?* `0x08010200`.
2. *Vì sao bootloader mới nhảy sang app nhưng app không nhận ngắt?* `PRIMASK = 1` chưa được xóa (hoặc VTOR/NVIC sai).
3. *Ảnh 256 KB có vừa layout A/B ở Mục 3.2 không?* Không: slot A chỉ 192 KB.
4. *Nêu điều kiện để cập nhật qua UART an toàn khi mất điện.* Ghi vào slot không chạy, xác thực CRC (và version), commit bằng cờ cuối cùng, bootloader có thể rơi về ảnh cũ.
5. *Vì sao không dùng CRC unit phần cứng của F4 cho CRC32 zlib?* Khác phản chiếu/XOR/xử lý từ 32 bit (Module 15).
6. *Truyền 128 KB ở 921600 baud mất tối thiểu bao lâu?* `128·1024·10/921600 ≈ 1.42 s` (chưa tính ACK/xóa/ghi).
7. *Vì sao bootloader CANopen ghi flash sau khi nhận đủ block rồi mới ACK?* Lúc ghi flash CPU có thể bị chặn; nếu khung vẫn đến thì FIFO nhận tràn và mất đoạn. ACK sau khi ghi khiến master chờ, nên không có khung đến.
8. *Nếu server chọn `blksize = 127` và đoạn thứ 3 bị mất, `ackseq` trả về là gì và client làm gì?* `ackseq = 2`; client gửi lại từ đoạn số 3 ở block tiếp theo, bắt đầu lại `seqno = 1`.
9. *Giá trị ghi vào `0x1F51:1` để xóa vùng đích, để chạy chương trình?* `3` (clear) và `1` (start); `0` stop, `2` reset.
10. *64 KiB qua SDO block ở 500 kbit/s mất khoảng bao lâu so với segmented?* Khoảng 2.1 s so với 4.2 s (chưa tính xóa/ghi flash).
11. *Ảnh 66 048 byte có bao nhiêu đoạn và đoạn cuối mang mấy byte?* 9436 đoạn; đoạn cuối mang 3 byte, nên 4 byte đệm (`n = 4`, byte kết thúc `0xD1`).

