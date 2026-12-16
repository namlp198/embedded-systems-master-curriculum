# Module 15. Data Structures & Algorithms for Embedded

> **Track:** Core · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 02; học song song Module 13–14

## 0. Module Info

**Deliverable:** thư viện CRC-16/CRC-32 khớp test vector chuẩn; event queue zero-copy; bảng WCET đo được cho parser và dispatcher.

**Tiêu chí đạt:**
- CRC-16/MODBUS("123456789") = 0x4B37, CRC-32 = 0xCBF43926 (test vector chuẩn).
- Parser UART xử lý 10⁶ byte ngẫu nhiên + 1000 gói hợp lệ chèn vào: nhận đủ 1000 gói, không treo.
- Mỗi cấu trúc dữ liệu có WCET và mức RAM tĩnh ghi trong README.

> Các lab trùng tên với Module 02 (packet parser, memory pool) là **Iteration 2**: chuyển từ bản host sang tích hợp với ISR/DMA trên MCU, đo WCET và RAM.

## 1. Learning Objectives

1. Chọn cấu trúc dữ liệu theo worst-case time và bộ nhớ, không theo trung bình.
2. Triển khai queue, ring buffer, pool, bảng băm tĩnh, priority queue.
3. Triển khai CRC (bit, bảng), checksum; chọn loại phù hợp.
4. Thiết kế parser/serializer an toàn với dữ liệu không tin cậy.
5. Đo WCET bằng DWT.

## 2. Prerequisites

Module 02 (C, memory, ring buffer), Module 01 (bit, CRC cơ bản).

## 3. Core Theory

### 3.1. Nguyên tắc thiết kế trong embedded

- **Cấp phát tĩnh:** kích thước biết lúc compile; không `malloc` sau khởi động (phân mảnh, thời gian không xác định, thất bại không dự đoán).
- **Giới hạn mọi thứ:** số phần tử, độ dài chuỗi, độ sâu đệ quy (tránh đệ quy).
- **WCET:** `O(1)`/`O(log n)` có biên rõ ràng hơn trung bình.
- **Zero-copy:** truyền con trỏ/chỉ số thay vì sao chép khi có thể; sở hữu buffer phải rõ ràng.

### 3.2. Cấu trúc dữ liệu

| Cấu trúc | Dùng cho | Lưu ý |
|---|---|---|
| Mảng, ring buffer | Luồng byte, mẫu cảm biến | Độ dài lũy thừa 2, SPSC lock-free |
| Queue/FIFO phần tử struct | Sự kiện, lệnh | Kích thước phần tử cố định; copy hoặc con trỏ vào pool |
| Stack | Quay lui, parse lồng | Có giới hạn độ sâu |
| Linked list tĩnh (mảng chỉ số) | Danh sách động không malloc | Dùng chỉ số thay con trỏ |
| Memory/Object pool | Cấp phát khối cố định O(1) | Free-list; kiểm tra double-free |
| Hash table tĩnh | Tra ID → handler | Open addressing, kích thước cố định |
| Binary heap | Priority queue, timer wheel đơn giản | O(log n), mảng tĩnh |
| Bitmap | Cờ trạng thái, cấp phát | `__builtin_ctz`/`CLZ` tìm bit nhanh |

### 3.3. CRC và checksum

- **Checksum cộng** (đơn giản): phát hiện kém (không phát hiện hoán vị).
- **CRC-n:** chia đa thức trong GF(2); phát hiện mọi lỗi burst ≤ n bit.
- Tham số: đa thức, giá trị khởi tạo, phản chiếu vào/ra, XOR cuối. **Hai bên phải dùng cùng một biến thể.**

| Biến thể | Đa thức | Init | Refin/out | XorOut | Check("123456789") |
|---|---|---|---|---|---|
| CRC-16/MODBUS | 0x8005 | 0xFFFF | có | 0x0000 | 0x4B37 |
| CRC-16/CCITT-FALSE | 0x1021 | 0xFFFF | không | 0x0000 | 0x29B1 |
| CRC-32 (Ethernet/zlib) | 0x04C11DB7 | 0xFFFFFFFF | có | 0xFFFFFFFF | 0xCBF43926 |

STM32 có CRC unit phần cứng (CRC-32 đa thức 0x04C11DB7, không phản chiếu theo mặc định ở F4) — **khác** CRC-32 zlib nếu không cấu hình phản chiếu/XOR (G4/H7 có thể cấu hình).

### 3.4. Parser và serialization

- Máy trạng thái byte-by-byte: `WAIT_SOF → LEN → PAYLOAD → CRC → DISPATCH`; sai CRC/LEN → quay về `WAIT_SOF` và **quét lại** từ byte sau SOF cũ (không bỏ qua cả gói).
- Giới hạn `LEN ≤ MAX`; timeout giữa byte để thoát khi gói bị cắt.
- Serialization: ghi từng trường bằng dịch bit (độc lập endianness và padding); không ép struct lên buffer.

## 4. Deep Dive

### 4.1. Memory pool

```c
typedef struct { uint8_t *mem; uint16_t blk_size, n; uint16_t free_head; uint16_t used; } pool_t;
// free-list lưu chỉ số khối kế ngay trong khối rảnh → O(1) alloc/free, không phân mảnh
```

Kiểm tra: con trỏ `free` thuộc pool, căn khối, không double-free (đánh dấu hoặc quét free-list ở build debug).

### 4.2. Timer/sự kiện theo thời gian

Danh sách timer sắp xếp theo thời điểm hết hạn (heap/mảng có thứ tự); so sánh thời gian bằng `(int32_t)(a - b) < 0` để chịu quay vòng bộ đếm.

### 4.3. Lock-free và đa lõi (nâng cao)

SPSC ring an toàn với 1 ISR + 1 main. MPSC/MPMC hoặc đa lõi cần `LDREX/STREX` hoặc mutex; trên M7/đa lõi phải xét cache và barrier (Module 18, 21).

### 4.4. Đo WCET

```c
static inline uint32_t cyc(void) { return DWT->CYCCNT; }
uint32_t t0 = cyc(); parser_feed(&p, byte); uint32_t dt = cyc() - t0;
// lặp với dữ liệu xấu nhất (gói dài nhất, CRC cuối cùng); lấy max qua nhiều lần chạy, vô hiệu ngắt khi đo
```

WCET đo được chỉ là cận dưới của WCET thật; cộng biên an toàn (ví dụ 20–50%) và xét ảnh hưởng của cache/wait state.

## 5. STM32 Implementation

Chạy parser/queue/pool trong firmware thật: UART DMA → ring → parser → event queue → dispatcher. Đo WCET từng khâu bằng DWT; xuất báo cáo qua UART.

## 6. Register-level Implementation

CRC-16/MODBUS theo bảng (nhanh hơn bit-by-bit):

```c
static uint16_t tbl[256];
void crc16_init(void) { for (int i = 0; i < 256; i++) { uint16_t c = (uint16_t)i; for (int k = 0; k < 8; k++) c = (c & 1u) ? (uint16_t)((c >> 1) ^ 0xA001u) : (uint16_t)(c >> 1); tbl[i] = c; } }
uint16_t crc16_update(uint16_t c, const uint8_t *p, size_t n) { while (n--) c = (uint16_t)((c >> 8) ^ tbl[(c ^ *p++) & 0xFFu]); return c; }
```

Bảng 512 byte RAM/Flash đổi lấy tốc độ ~8×; trên MCU nhỏ cân nhắc bảng 16 phần tử (nibble) hoặc CRC phần cứng.

## 7. HAL/LL Comparison

`HAL_CRC_Calculate` dùng CRC unit phần cứng: so sánh kết quả với CRC-32 phần mềm (khác phản chiếu/XOR) và thời gian trên khối 1 KB.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 15.1 | UART packet parser trên MCU (DMA + IDLE) | Test host + test target; fuzz 10⁶ byte |
| 15.2 | CAN message dispatcher (ID → handler, hash tĩnh) | O(1) tra cứu; WCET ghi nhận |
| 15.3 | Memory/object pool | Không rò sau 10⁷ chu kỳ alloc/free |
| 15.4 | Event queue (SPSC, zero-copy qua pool) | Không mất sự kiện, đo độ trễ ISR→handler |
| 15.5 | Command parser (chuỗi lệnh dạng văn bản) | Giới hạn độ dài, không tràn buffer |
| 15.6 | Binary protocol serializer/deserializer | Round-trip test mọi kiểu dữ liệu, độc lập endianness |
| 15.7 | CRC-16/32 phần mềm và phần cứng | Khớp test vector; bảng so sánh tốc độ |

## 9. Engineering Challenges

1. Fuzz parser bằng `libFuzzer`/AFL trên host; sửa mọi crash.
2. Thiết kế timer wheel hoặc heap timer chịu quay vòng 32 bit, chứng minh bằng test biên.
3. So sánh CRC bit-by-bit, bảng 256, bảng nibble, phần cứng về RAM/Flash/chu kỳ và chọn cho ngân sách cho trước.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích WCET, zero-copy, CRC, vì sao tránh malloc |
| L2 | Tự viết các cấu trúc và CRC đúng test vector |
| L3 | Tìm lỗi tràn/đồng bộ trong parser bằng fuzz và đo |
| L4 | Thư viện có API, test, bảng WCET/RAM, tài liệu |

Yêu cầu qua module: L3.
