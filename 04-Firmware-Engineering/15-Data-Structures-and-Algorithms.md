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

**Vì sao "worst-case" chứ không "trung bình".** Hệ thời gian thực bị đánh giá bởi trường hợp *xấu nhất*: một lần chạy chậm làm lỡ deadline. Ví dụ bảng băm trung bình 1–2 lần dò nhưng xấu nhất có thể dò hết bảng; hàm `qsort` nhanh trung bình nhưng xấu nhất `O(n²)`. Hai kỹ thuật chính: chọn cấu trúc có cận rõ (mảng chỉ số, ring buffer, heap), và *giới hạn* mọi vòng lặp (số phần tử tối đa, độ dài chuỗi tối đa). Cấp phát động là vấn đề vì thời gian `malloc` không có cận, phân mảnh khiến thất bại *sau nhiều giờ chạy*, và thất bại khó xử lý ở nơi gọi.

**Zero-copy, ví dụ.** UART DMA nhận vào ring; thay vì chép gói vào buffer khác rồi parse, parser đọc trực tiếp từ ring qua chỉ số `read_idx` (xử lý wrap bằng mask). Sở hữu buffer rõ ràng: "ring thuộc DMA đến khi parser tiêu thụ xong, rồi giải phóng bằng cách tiến `read_idx`". Chỉ sao chép khi dữ liệu phải sống lâu hơn buffer (ví dụ đưa vào hàng đợi sự kiện).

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

**Ring buffer SPSC: lý do lũy thừa 2 và chỉ số tự do.** Kích thước `N = 2^k` cho phép `idx & (N−1)` thay phép chia. Giữ `head`, `tail` là bộ đếm *không bị cắt* (tăng mãi, kiểu `uint32_t`), `count = head − tail` đúng nhờ số học modulo 2³², và đầy khi `count == N`. Cách này phân biệt đầy/rỗng mà không cần "một ô trống" hay cờ phụ. Mỗi bên chỉ ghi biến của mình (producer ghi `head`, consumer ghi `tail`) nên không cần khóa; thứ tự: ghi dữ liệu *trước*, rồi mới tăng `head` (với M4 một core, `volatile` + một thứ tự là đủ; nhiều lõi/M7 cần barrier, Module 18). Ví dụ `N = 1024`, `head = 1030`, `tail = 6` → `count = 1024` (đầy), vị trí ghi tiếp theo `1030 & 1023 = 6`.

**Hash table tĩnh, ví dụ cho dispatcher CAN.** ID 11 bit (0–2047) → bảng 16 slot, `slot = id & 15`, open addressing tuyến tính. Với 12 mục (tải 75%) số lần dò trung bình lý thuyết ~2.5 (tìm thấy), ~8.5 (không có). Nghĩa là *tìm không thấy* (ID lạ) tốn gấp ba: dùng bảng thưa hơn (tải ≤ 50%) cho đường nóng, hoặc với ID dày đặc thì dùng *mảng tra trực tiếp* `handler[2048]` (2048 con trỏ = 8 KiB: đơn giản và O(1) tuyệt đối). Cho ID chuẩn 11 bit trên chip RAM đủ, mảng trực tiếp thường thắng.

**Bitmap tìm bit trống.** Cấp phát slot từ bitmap 32 bit: `idx = __builtin_ctz(~bitmap)`; M4 sinh `RBIT + CLZ` (2 lệnh); cẩn thận khi bitmap đầy (`~bitmap == 0` → hành vi `ctz(0)` không xác định: kiểm tra trước).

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

**Kiểm chứng bảng tham số CRC (đã tính bằng Python).** Với chuỗi ASCII `"123456789"`: CRC-16/MODBUS = `0x4B37`, CRC-16/CCITT-FALSE = `0x29B1`, CRC-32 (zlib) = `0xCBF43926` — khớp bảng ở trên; luôn dùng chuỗi này làm *test vector* trước khi tin một triển khai. Ba thứ hay sai: (1) thứ tự byte khi gửi (Modbus gửi byte thấp trước, Module 13); (2) phản chiếu bit (nhiều CRC dùng đa thức "phản chiếu" `0xA001` thay vì `0x8005` để tính ngay với LSB-first); (3) giá trị khởi tạo/XOR cuối.

**CRC unit phần cứng của F4 và vì sao không khớp zlib.** Đơn vị CRC chạy *CRC-32/MPEG-2*: đa thức `0x04C11DB7`, init `0xFFFFFFFF`, không phản chiếu, không XOR cuối, xử lý **từng từ 32 bit** (nạp qua `CRC->DR`). Với `"123456789"` xử lý từng byte theo MPEG-2 cho `0x0376E6E7` (đã tính), *khác* CRC-32 zlib `0xCBF43926`; và vì phần cứng nhận từ 32 bit nên thứ tự byte trong từ (little-endian của M4) làm kết quả khác nữa. Muốn khớp zlib trên F4 phải phản chiếu bit trong phần mềm; trên G4/H7 cấu hình `REFLECT_IN/OUT`, `INIT`, `POLY`, `XOR` được. Không giả định: tính tay một vector từ 32 bit (ví dụ từ `0x12345678` cho `0xDF8A8A2B` theo mô phỏng của tôi) rồi so với phần cứng thật.

**Chọn CRC theo độ dài và mức bảo vệ.** CRC-16 phát hiện mọi lỗi burst ≤ 16 bit và mọi lỗi 1 bit; mức phát hiện lỗi nhiều bit rải rác phụ thuộc đa thức và độ dài gói (tra tài liệu về Hamming distance của từng đa thức trước khi cam kết); gói dài hoặc cần xác suất bỏ sót rất thấp dùng CRC-32. CRC *không* bảo vệ trước kẻ tấn công cố ý (dùng HMAC/chữ ký, Module 23; Module 19 chỉ chừa chỗ cho chữ ký trong header).

### 3.4. Parser và serialization

- Máy trạng thái byte-by-byte: `WAIT_SOF → LEN → PAYLOAD → CRC → DISPATCH`; sai CRC/LEN → quay về `WAIT_SOF` và **quét lại** từ byte sau SOF cũ (không bỏ qua cả gói).
- Giới hạn `LEN ≤ MAX`; timeout giữa byte để thoát khi gói bị cắt.
- Serialization: ghi từng trường bằng dịch bit (độc lập endianness và padding); không ép struct lên buffer.

**Đóng khung nhị phân an toàn: COBS.** Dữ liệu nhị phân có thể chứa mọi byte nên khó dùng một byte làm dấu kết thúc. COBS (Consistent Overhead Byte Stuffing) biến mọi `0x00` thành byte đếm khoảng cách, nên frame không chứa `0x00` và có thể dùng `0x00` làm dấu phân cách. Ví dụ (đã tính): `11 00 22` → `02 11 02 22` + `00`; `00` → `01 01`; `11 22 33` → `04 11 22 33`. Chi phí cố định: tối đa 1 byte thêm mỗi 254 byte. Ưu điểm: parser tự đồng bộ lại sau lỗi chỉ cần đợi `00` kế tiếp (không phải đoán `LEN`). Cấu trúc gói đầy đủ: `COBS( LEN | TYPE | payload | CRC16 ) 00`.

**Parser nhiều lớp chống đầu vào xấu.** Kiểm theo thứ tự: (1) `LEN ≤ MAX` *trước khi* cấp phát/ghi; (2) CRC; (3) `TYPE` có hợp lệ; (4) từng trường nằm trong miền hợp lệ (ví dụ góc ∈ [0, 360]); không bao giờ tin `LEN` để lấy bộ nhớ hoặc lặp. Cẩn thận hơn: *mọi* phép cộng chỉ số/độ dài đều kiểm tràn (`idx + len > size`) theo dạng `len > size − idx` để tránh tràn số khi `len` lớn.

**Serializer độc lập endianness.** `put_u16_le(buf, v)` viết `buf[0] = v & 0xFF; buf[1] = v >> 8;` và `get_u16_le` đọc ngược; không `memcpy` struct vì padding và endianness khác nhau theo compiler/chip (Module 02). Test "round-trip" cho mọi kiểu, cả giá trị biên (`0`, `0xFFFF`, âm cho số có dấu).

## 4. Deep Dive

### 4.1. Memory pool

```c
typedef struct { uint8_t *mem; uint16_t blk_size, n; uint16_t free_head; uint16_t used; } pool_t;
// free-list lưu chỉ số khối kế ngay trong khối rảnh → O(1) alloc/free, không phân mảnh
```

Kiểm tra: con trỏ `free` thuộc pool, căn khối, không double-free (đánh dấu hoặc quét free-list ở build debug).

**Cấp phát pool bằng free-list, chi tiết.** Khối rảnh lưu *chỉ số khối kế* ngay trong chính nó (nên không tốn bộ nhớ phụ), `free_head` là chỉ số đầu danh sách. `alloc`: lấy `free_head`, đặt `free_head = *(uint16_t*)block`, tăng `used`; `free`: ghi `free_head` vào khối, đặt `free_head = idx`, giảm `used`. Cả hai O(1) và không phân mảnh vì mọi khối cùng kích thước. Ví dụ `blk_size = 32`, `n = 64` → 2048 byte. Trong môi trường ISR + main cần critical section ngắn quanh alloc/free (Module 10). Kiểm *double-free* ở build debug: điền mẫu `0xDD` vào khối khi free và kiểm khi alloc/free; hoặc giữ bitmap trạng thái.

### 4.2. Timer/sự kiện theo thời gian

Danh sách timer sắp xếp theo thời điểm hết hạn (heap/mảng có thứ tự); so sánh thời gian bằng `(int32_t)(a - b) < 0` để chịu quay vòng bộ đếm.

**Vì sao `(int32_t)(a − b) < 0`.** Bộ đếm 32 bit tràn sau ~49.7 ngày ở 1 kHz; nếu so sánh trực tiếp `a < b`, ngay sau khi tràn mọi deadline "trong tương lai" bỗng trông như đã qua. Số học modulo: `d = a − b` (không dấu), `(int32_t)d < 0` nghĩa là `a` đứng *trước* `b` trong vòng 2³¹ tick. Ví dụ `a = 0x10` (sau tràn), `b = 0xFFFFFFF0` (trước tràn): `a − b = 0x20 = 32 > 0` nên `a` *sau* `b` đúng 32 tick, dù `a < b` về số học thường. Giới hạn: khoảng cách giữa hai mốc phải < 2³¹ tick; nếu cần dài hơn, dùng bộ đếm 64 bit.

**Timer wheel hay heap.** Với số timer nhỏ (≤ 16) danh sách thứ tự hoặc mảng quét đơn giản đủ và dễ chứng minh đúng. Heap nhị phân O(log n) cho thêm/xóa, lấy mốc sớm nhất O(1). Timer wheel (vòng các "ngăn") cho thêm/hủy O(1) khi nhiều timer cùng độ phân giải: chọn theo số timer và yêu cầu hủy.

### 4.3. Lock-free và đa lõi (nâng cao)

SPSC ring an toàn với 1 ISR + 1 main. MPSC/MPMC hoặc đa lõi cần `LDREX/STREX` hoặc mutex; trên M7/đa lõi phải xét cache và barrier (Module 18, 21).

### 4.4. Đo WCET

```c
static inline uint32_t cyc(void) { return DWT->CYCCNT; }
uint32_t t0 = cyc(); parser_feed(&p, byte); uint32_t dt = cyc() - t0;
// lặp với dữ liệu xấu nhất (gói dài nhất, CRC cuối cùng); lấy max qua nhiều lần chạy, vô hiệu ngắt khi đo
```

WCET đo được chỉ là cận dưới của WCET thật; cộng biên an toàn (ví dụ 20–50%) và xét ảnh hưởng của cache/wait state.

**Cách đọc kết quả đo WCET.** Ví dụ ghi bảng: `parser_feed` byte thường ≈ x chu kỳ; byte cuối (tính CRC + dispatch) ≈ y chu kỳ; kết quả *y* là WCET. Với 100 000 lần chạy lấy max; nhân thêm 30% biên. Tải của ISR: `WCET/chu kỳ` (ví dụ ISR 2 µs ở 10 kHz = 2%). Lưu ý flash wait state và ART: lần chạy đầu (cache lạnh) thường chậm hơn, nên đo cả lần đầu và lần lặp; tắt ngắt trong lúc đo, vì ngắt xen vào làm sai lệch.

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

**Gợi ý thực hiện từng lab:**

- *15.1:* tái dùng parser của `labs/module-02` (nếu có) trên host, sau đó chạy cùng test trên MCU; fuzz host bằng 10⁶ byte ngẫu nhiên và chuỗi có cấu trúc sai (LEN lớn, CRC sai, SOF giữa gói). Trên target ghi WCET từng giai đoạn.
- *15.2:* thử hai cách: bảng băm và mảng trực tiếp `handler[2048]`; so sánh WCET (bằng DWT) và RAM; chọn bằng số liệu.
- *15.3:* thử cố ý double-free và free con trỏ ngoài pool; kiểm cơ chế phát hiện; lặp 10⁷ chu kỳ alloc/free và kiểm `used == 0` cuối cùng.
- *15.4:* đo độ trễ ISR → handler bằng GPIO/DWT (ghi dấu thời gian trong sự kiện).
- *15.5:* chuỗi lệnh dạng `"set kp 1.5\n"`: tách token có giới hạn, không `strtok` (dùng trạng thái toàn cục, không reentrant), không `sscanf` với `%s` không giới hạn.
- *15.6:* round-trip cho `u8/u16/u32/i16/float`; thêm test "sai đầu vào" (thiếu byte, LEN sai).
- *15.7:* đối chiếu với `"123456789"` (bảng ở Mục 3.3); đo cả CRC bit-by-bit, bảng 256 (512 byte), bảng nibble (32 byte với 16 phần tử `uint16_t`), phần cứng; ghi tốc độ (chu kỳ/byte) và RAM.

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

### Câu hỏi tự kiểm tra

1. *Ring buffer 256, `head = 300`, `tail = 100`: `count`, vị trí ghi tiếp theo?* `200`; `300 & 255 = 44`.
2. *CRC-16/MODBUS của `"123456789"`?* `0x4B37`.
3. *Vì sao CRC unit của F4 không cho kết quả giống zlib?* Khác phản chiếu/XOR cuối và xử lý theo từ 32 bit.
4. *Mã hóa COBS của `11 00 22`?* `02 11 02 22`.
5. *Deadline `a = 5` (đã qua điểm tràn), `now = 0xFFFFFFFE`: tính `(int32_t)(now − a)` và kết luận?* `0xFFFFFFFE − 5 = 0xFFFFFFF9 = −7` < 0 → `now` đứng trước deadline 7 tick, chưa tới hạn.
6. *Vì sao không dùng `strtok` trong firmware?* Có trạng thái tĩnh nên không reentrant; dùng parser tự viết có giới hạn.

