# Module 20. Embedded Communication Protocol Design

> **Track:** Advanced · **Thời lượng:** ~30 giờ · **Tiên quyết:** Module 13, 15

## 0. Module Info

**Deliverable:** protocol spec dạng tài liệu; implementation có fuzz test trên host; test chéo giữa UART và CAN.

**Tiêu chí đạt:**
- Spec đủ để người khác viết client độc lập và giao tiếp được (kiểm chứng bằng một bản implementation Python viết theo spec, không xem code C).
- Parser chịu fuzz 10⁷ đầu vào ngẫu nhiên: không crash, không treo, không tràn buffer.
- Cùng một payload chạy được trên UART và CAN (có segmentation); đo goodput và độ trễ mỗi transport.

## 1. Learning Objectives

1. Thiết kế khung truyền: framing, địa chỉ, message ID, sequence, ACK, timeout, retransmission.
2. Chọn kiểm tra lỗi (CRC) và xử lý lỗi/đồng bộ lại.
3. Thiết kế versioning và tương thích ngược.
4. Chạy cùng protocol trên nhiều transport.
5. Viết spec và test (fuzz, test chéo ngôn ngữ).

## 2. Prerequisites

Module 13 (UART, CAN), Module 13B.B (nếu dùng Ethernet), Module 15 (parser, CRC).

## 3. Core Theory

### 3.1. Phân tầng

```
Application  : lệnh/ trạng thái (Message ID, payload)
Session/Reliability : sequence, ACK, retry, flow control   (tùy chọn)
Framing + Integrity : SOF, LEN, CRC
Transport    : UART / CAN / Ethernet (UDP/TCP)
```

**Mỗi tầng giải quyết đúng một vấn đề.** Framing trả lời "khung bắt đầu và kết thúc ở đâu?"; integrity trả lời "dữ liệu có nguyên vẹn không?"; reliability trả lời "bên kia có nhận được không?"; application trả lời "nó có nghĩa gì?". Tách tầng giúp thay transport (UART → CAN → UDP) mà không đụng message, và test từng tầng riêng (parser khung test bằng byte thô, session test bằng mô hình mất gói). Lỗi thiết kế phổ biến là trộn tầng: ví dụ để ID message quyết định cách tách khung, nên khi thêm message mới parser phải sửa.

**Chọn mức tin cậy theo dữ liệu, không theo thói quen.** Telemetry nhiệt độ gửi mỗi 100 ms: mất 1 gói chẳng sao, không cần ACK. Lệnh `ESTOP`: cần ACK hoặc lặp lại đến khi xác nhận. Trạng thái (`STATE`) gửi định kỳ có thể không ACK vì gói sau thay thế gói trước. Quy tắc: *lệnh thay đổi trạng thái thế giới thật cần xác nhận; dữ liệu định kỳ thì không*.

### 3.2. Khung ví dụ

```
+--------+--------+--------+--------+---------+-------+
| SOF    | ID     | LEN    | SEQ    | PAYLOAD | CRC   |
| 1 byte | 1 byte | 1 byte | 1 byte | 0..N    | 2 byte|
+--------+--------+--------+--------+---------+-------+
```

- `SOF` đánh dấu đầu khung; có thể xuất hiện trong dữ liệu → cần **byte-stuffing/COBS** hoặc dựa vào `LEN` + `CRC` để đồng bộ lại.
- `LEN` không vượt `MAX_PAYLOAD`.
- `CRC` bao phủ từ `ID` đến hết payload (không gồm SOF).
- Endianness cố định trong spec (khuyến nghị little-endian cho nội bộ, big-endian nếu cần "network order").

**Ví dụ byte-by-byte (đã chạy và kiểm tra).** Quy ước: `SOF = 0x7E`, CRC-16/CCITT-FALSE (đa thức `0x1021`, init `0xFFFF`, không phản chiếu, xorout 0; giá trị kiểm tra của chuỗi `"123456789"` là `0x29B1`), CRC gửi **little-endian** (byte thấp trước). Khung `ID=0x10`, `SEQ=7`, payload `01 02 03 04`:

```
7E  10  04  07  01 02 03 04  C3 AA
SOF ID  LEN SEQ payload      CRC=0xAAC3 (byte thấp C3 trước)
```

CRC tính trên `10 04 07 01 02 03 04` (không gồm SOF và không gồm CRC). Đưa ví dụ này vào spec làm test vector: mọi bên cài đặt (C, Python, Rust...) phải sinh đúng 10 byte này.

**Overhead của khung.** Overhead cố định = SOF + ID + LEN + SEQ + CRC(2) = 6 byte. Hiệu suất = payload/(payload + 6): 4 byte → 40%; 16 byte → 72.7%; 32 byte → 84.2%. Với khung ngắn, overhead lớn; chấp nhận được nếu độ tin cậy quan trọng hơn băng thông, hoặc gộp nhiều mẫu vào một khung (`SAMPLE_BATCH`). Thời gian truyền khung 10 byte (8N1, 10 bit/byte): 0.87 ms ở 115200 baud; 0.11 ms ở 921600 baud, tức tối đa ≈ 9 200 khung/s ở 921600 (mới tính truyền, chưa tính xử lý).

**Vì sao cần LEN giới hạn và timeout giữa byte.** Nếu LEN = 255 do nhiễu mà parser tin, nó sẽ nuốt 255 byte kế tiếp (có thể gồm cả khung hợp lệ). Giới hạn `MAX_PAYLOAD` (phản ánh RAM) và timeout giữa byte (ví dụ 20 ms ở UART tốc độ vừa) giới hạn tổn thất của một lỗi.

### 3.3. Độ tin cậy

| Thành phần | Mục đích |
|---|---|
| Sequence number | Phát hiện mất/trùng/đảo gói |
| ACK/NAK | Xác nhận nhận được |
| Timeout + retry | Gửi lại khi không có ACK; giới hạn số lần |
| Flow control | Tránh tràn buffer bên nhận (window, credit, XON/XOFF) |
| Heartbeat | Phát hiện mất kết nối (Project 09) |

Chọn theo kênh: UART ngắn không ACK được (telemetry mất vài gói chấp nhận); lệnh điều khiển cần ACK; CAN đã có ACK mức bit nhưng không có ACK mức ứng dụng.

**Toán độ tin cậy của retry (đã tính).** Mất gói độc lập với xác suất `p`, tối đa `k` lần gửi. Chỉ tính chiều đi: `P_thành_công = 1 − p^k`: với `p = 10%`, `k = 3` → 99.9%; với `p = 30%`, `k = 3` → 97.3%, `k = 5` → 99.757%. Nhưng gói đi *và* ACK về đều phải đến nơi: xác suất một vòng thành công `q = (1−p)²`; `p = 10%`: `q = 81%`, `k = 3` → 99.31%, `k = 5` → 99.98%; `p = 30%`: `q = 49%`, `k = 3` → 86.7%, `k = 5` → 96.6%. Do đó mục tiêu Lab 20.5 ("mất 10–30% gói vẫn đạt độ tin cậy") phải *chọn rõ số lần retry và định nghĩa độ tin cậy*; ở 30% mất mỗi chiều, 3 lần thử chưa đủ nếu yêu cầu 99.9%.

**Mất ACK ≠ mất dữ liệu.** Nếu ACK mất, bên gửi gửi lại *cùng* `SEQ`; bên nhận phải nhận ra bản trùng (so với `SEQ` cuối đã xử lý), **không thực thi lệnh lần hai** nhưng vẫn *gửi lại ACK*. Lệnh `SET_SPEED` lặp vô hại, nhưng `INCREMENT_COUNTER` hay `FW_DATA` ghi flash thì không: thiết kế lệnh *idempotent* (đặt giá trị tuyệt đối, không "tăng thêm 1") giảm lỗi này. `SEQ` 8 bit quay vòng sau 256; chỉ dùng được với cửa sổ nhỏ (stop-and-wait chỉ cần 1 bit).

**Chọn timeout.** Timeout ≥ thời gian khung + xử lý bên nhận + thời gian ACK + dự phòng; đặt quá ngắn gây gửi lại không cần thiết (thêm tải, tạo bản trùng), quá dài làm chậm phục hồi. Dùng *backoff* (tăng gấp đôi sau mỗi lần) khi kênh có thể nghẽn, và giới hạn tổng thời gian (watchdog ứng dụng).

### 3.4. CRC

CRC-16/CCITT hoặc MODBUS cho khung ngắn; CRC-32 cho ảnh firmware (Module 19). Khả năng phát hiện lỗi của CRC-16 phụ thuộc đa thức và độ dài khung (xem ghi chú bên dưới). Ghi **biến thể chính xác** (đa thức, init, refin/refout, xorout) trong spec và test vector.

**Lưu ý về khả năng phát hiện lỗi.** Với lỗi ngẫu nhiên "nặng" (khung bị thay bằng rác), xác suất CRC-16 vẫn đúng một cách tình cờ ≈ 2⁻¹⁶ ≈ 1.5×10⁻⁵ trên mỗi khung rác; muốn thấp hơn cần CRC-32 hoặc kiểm tra thêm (LEN hợp lệ, ID hợp lệ, `SEQ` hợp lý). Khả năng phát hiện lỗi *bit đơn/burst ngắn* phụ thuộc đa thức và độ dài khung (Hamming distance thay đổi theo chiều dài); tra bảng của đa thức bạn chọn thay vì giả định một con số. Tất cả bên phải đồng ý *chính xác* biến thể: CRC-16/CCITT-FALSE (init `0xFFFF`) khác XMODEM (init 0) và khác MODBUS (đa thức phản chiếu `0xA001`, init `0xFFFF`, check value `"123456789"` = `0x4B37`). Sai một tham số cho kết quả khác hoàn toàn. Test vector `"123456789"` → `0x29B1` (CCITT-FALSE) là cách kiểm nhanh nhất.

### 3.5. Versioning và tương thích

- Trường `PROTO_VER` ở handshake hoặc trong header.
- Quy tắc: thêm trường vào **cuối** payload; bên cũ bỏ qua phần thừa (dựa vào `LEN`); bên mới dùng giá trị mặc định khi thiếu.
- ID message chỉ **thêm**, không tái sử dụng; đánh dấu deprecated.
- Thay đổi phá vỡ → tăng MAJOR, hỗ trợ song song hoặc negotiation.

**Ví dụ tương thích ngược (v1.0 ↔ v1.1).** `SET_SPEED` v1.0: payload `rpm:int16` (2 byte). v1.1 thêm `ramp_ms:uint16` ở *cuối* → 4 byte. Thiết bị v1.0 nhận khung từ host v1.1: đọc 2 byte đầu, bỏ qua phần thừa (dựa vào `LEN`) → vẫn chạy (không có ramp). Thiết bị v1.1 nhận từ host v1.0 (`LEN = 2`): thiếu trường → dùng mặc định `ramp_ms = 0`. Nếu thay đổi *kiểu* hoặc *thứ tự* trường (phá vỡ), phải tăng MAJOR và không được trộn. Quy tắc cứng: *không đổi nghĩa của trường đã phát hành; chỉ thêm ở cuối; ID chỉ thêm*. Handshake `HELLO{proto_major, proto_minor}` cho phép hai bên chọn mức chung thấp nhất.

### 3.6. Phục hồi lỗi

Mất đồng bộ: quét lại từ SOF kế tiếp; reset parser sau timeout giữa byte; thống kê lỗi (CRC fail, len fail, timeout, seq gap) để chẩn đoán.

**Thống kê để chẩn đoán.** Duy trì bộ đếm: `crc_err`, `len_err`, `timeout`, `seq_gap`, `dup`, `resync`, `rx_overrun` (UART). Quan sát tương quan giúp xác định nguyên nhân: nhiều `crc_err` + `resync` → nhiễu/baud lệch (kiểm sai số baud Module 13); nhiều `seq_gap` mà ít `crc_err` → mất gói do tràn buffer/ngắt chậm; nhiều `timeout` → đường về hỏng hoặc đối tác treo; `rx_overrun` → ISR/DMA không kịp. Gửi bộ đếm qua message `STATS` để đọc từ xa.

## 4. Deep Dive

### 4.1. CAN không có khung dài

Frame CAN chỉ 8 byte (64 với CAN FD): để chạy protocol trên CAN dùng ID để mã hóa `message ID + nguồn/đích + ưu tiên` và thêm **segmentation**. Tham khảo ISO-TP (ISO 15765-2): Single Frame / First Frame / Consecutive Frame / Flow Control. Với J1939/CANopen: có sẵn quy ước ID, cân nhắc dùng chuẩn có sẵn thay vì tự chế khi cần tương thích công nghiệp.

**Số khung ISO-TP cho 20 byte trên CAN cổ điển.** First Frame mang 6 byte dữ liệu (2 byte header: loại + độ dài 12 bit), mỗi Consecutive Frame mang 7 byte (1 byte header: loại + chỉ số 4 bit). 20 byte → 1 FF (6) + 2 CF (7 + 7) = **3 khung**; Flow Control do bên nhận gửi sau FF (cho phép gửi tiếp bao nhiêu khung, khoảng cách tối thiểu giữa các CF). Một khung CAN 8 byte tiêu chuẩn chiếm xấp xỉ 111 bit (chưa tính bit stuffing) ≈ 222 µs ở 500 kbit/s; bus bận bởi các node khác sẽ kéo dài hơn. Tránh gửi gói dài trên bus điều khiển thời gian thực nếu không cần: cân nhắc *ưu tiên thấp* (ID cao) cho dữ liệu lớn để không chặn khung điều khiển (arbitration: ID thấp thắng).

### 4.2. Ethernet

UDP: nhẹ, không đảm bảo, tự thêm sequence/ACK nếu cần; TCP: tin cậy nhưng luồng byte (cần framing độ dài); multicast cho phát hiện thiết bị.

### 4.3. Thiết kế message

| Nhóm | Ví dụ |
|---|---|
| Command | `SET_SPEED`, `ESTOP`, `RESET` |
| Status | `STATE`, `FAULT`, `HEARTBEAT` |
| Config | `GET_PARAM`, `SET_PARAM` |
| Data stream | `SAMPLE_BATCH` |
| Bootloader | `FW_START`, `FW_DATA`, `FW_END` (nối Module 19) |

Mỗi message: ID, hướng (host→device/ngược), payload (kiểu, đơn vị, phạm vi), tần suất, phản hồi, hành vi khi lỗi. Nên sinh code C và tài liệu từ **một nguồn mô tả** (YAML/JSON) để spec và code không lệch.

### 4.4. Fuzz và kiểm chứng spec

- Fuzz parser (libFuzzer/AFL) bằng đầu vào ngẫu nhiên và biến dị của khung hợp lệ.
- **Client độc lập bằng Python** viết chỉ từ spec — nếu không giao tiếp được, spec chưa đủ.
- Replay log thực để regression.

## 5. STM32 Implementation

- Protocol stack tách: `proto_frame.c` (khung/CRC), `proto_session.c` (seq/ACK/retry), `proto_msg.c` (message), `transport_uart.c`, `transport_can.c`, `transport_udp.c`.
- Transport implement interface: `send(buf, len)`, `poll()`/callback `on_bytes(buf, len)`.

## 6. Register-level Implementation

```c
typedef enum { S_SOF, S_ID, S_LEN, S_SEQ, S_PAYLOAD, S_CRC0, S_CRC1 } rx_state_t;
typedef struct { rx_state_t st; uint8_t id, len, seq, buf[MAX_PAYLOAD]; uint8_t n; uint16_t crc, rx_crc; uint32_t last_ms; } rx_t;

bool rx_feed(rx_t *r, uint8_t b, uint32_t now_ms, frame_cb_t cb)
{
    if (r->st != S_SOF && (now_ms - r->last_ms) > RX_BYTE_TIMEOUT_MS) r->st = S_SOF;   // timeout giữa byte
    r->last_ms = now_ms;
    switch (r->st) {
    case S_SOF:     if (b == SOF) { r->st = S_ID; r->crc = 0xFFFF; } break;
    case S_ID:      r->id = b; r->crc = crc16_step(r->crc, b); r->st = S_LEN; break;
    case S_LEN:     if (b > MAX_PAYLOAD) { r->st = S_SOF; stats.len_err++; break; }
                    r->len = b; r->crc = crc16_step(r->crc, b); r->st = S_SEQ; break;
    case S_SEQ:     r->seq = b; r->crc = crc16_step(r->crc, b); r->n = 0; r->st = r->len ? S_PAYLOAD : S_CRC0; break;
    case S_PAYLOAD: r->buf[r->n++] = b; r->crc = crc16_step(r->crc, b); if (r->n == r->len) r->st = S_CRC0; break;
    case S_CRC0:    r->rx_crc = b; r->st = S_CRC1; break;
    case S_CRC1:    r->rx_crc |= (uint16_t)b << 8; r->st = S_SOF;
                    if (r->rx_crc == r->crc) { cb(r->id, r->seq, r->buf, r->len); return true; }
                    stats.crc_err++; break;
    }
    return false;
}
```

Cải tiến: khi CRC sai, **quét lại** các byte đã nhận (từ byte sau SOF cũ) để tìm SOF thật — cần buffer lùi.

**Cải tiến "quét lại" (resync) — đã cài và chạy trên host.** Parser ở trên, khi CRC sai hoặc `LEN` quá lớn, bỏ toàn bộ byte đã nhận và quay về `S_SOF`; nếu byte `SOF` *thật* của khung kế tiếp nằm trong các byte vừa bỏ, khung kế tiếp mất theo. Giải pháp: giữ lại các byte thô của khung đang nhận (`raw[]`, tối đa `MAX_PAYLOAD + 6` byte); khi lỗi, **bỏ SOF cũ rồi nạp lại** các byte còn lại qua chính parser:

```c
static void rx_fail(rx_t *r, frame_cb_t cb)
{
    uint8_t tmp[RAW_MAX]; uint8_t n = (uint8_t)(r->rawn - 1u);
    memcpy(tmp, &r->raw[1], n);               // bỏ SOF cũ
    r->st = S_SOF; r->rawn = 0; stats.resync++;
    for (uint8_t i = 0; i < n; i++) rx_step(r, tmp[i], cb);   // nạp lại từ byte sau SOF cũ
}
```

(Mỗi byte nhận vào `raw[]` khi `st != S_SOF`; `rx_fail` được gọi ở nhánh `len > MAX_PAYLOAD` và nhánh CRC sai; đệ quy bị chặn vì mỗi lần nạp lại ít hơn ít nhất 1 byte.) Kết quả đo (biên dịch bằng gcc host với `-Wall -Wextra -Wconversion -Wshadow -Wpedantic -Werror`, mô hình đầu vào mô phỏng):

| Kịch bản (1000 khung 10 byte) | Parser cơ bản | Parser có resync |
|---|---|---|
| Rác ngẫu nhiên 0–4 byte chèn giữa các khung | nhận 996/1000 | **1000/1000** |
| 500 khung bị cắt 2 byte cuối, nối liền khung kế | nhận **9**/500 hoàn chỉnh | **500**/500 |
| 10⁷ byte ngẫu nhiên | — | 0 khung bị chấp nhận nhầm; không lỗi biên bộ nhớ quan sát được (không chạy sanitizer: MSYS2 ở đây thiếu thư viện asan/ubsan) |

Giá phải trả: thêm `raw[]` (≤ 38 byte với `MAX_PAYLOAD = 32`) và CPU nạp lại khi lỗi (chỉ khi lỗi, nên không ảnh hưởng đường thường). Parser này chưa chạy trên MCU; kiểm tra thời gian ISR/DMA bằng DWT khi đưa lên chip.

## 7. HAL/LL Comparison

Không có tương ứng HAL; so sánh với giao thức công nghiệp: **Modbus** (đơn giản, RTU/TCP), **CANopen** (object dictionary, PDO/SDO), **J1939**, **MQTT-SN/CoAP** (IoT). Ghi bảng ưu/nhược để biện minh khi tự thiết kế protocol riêng.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 20.1 | Viết protocol spec v1.0 (khung, message, lỗi, version) | Có ví dụ byte-by-byte và test vector CRC |
| 20.2 | Parser + serializer C, test host | 100% test vector pass |
| 20.3 | Client Python độc lập theo spec | Giao tiếp được với MCU, không đọc code C |
| 20.4 | Fuzz parser | 10⁷ đầu vào không lỗi |
| 20.5 | Session: seq, ACK, retry, timeout | Mất 10–30% gói ngẫu nhiên vẫn đạt độ tin cậy |
| 20.6 | Chạy trên UART, CAN (segmentation), UDP | Bảng goodput/độ trễ từng transport |
| 20.7 | Nâng cấp v1.1 (thêm trường) | Thiết bị v1.0 và host v1.1 vẫn giao tiếp |

**Gợi ý thực hiện từng lab:**

- *20.1:* spec phải có: sơ đồ khung, bảng message (ID, hướng, payload, đơn vị, phạm vi), biến thể CRC chính xác, endianness, timeout/retry mặc định, quy tắc version, *ít nhất 3 ví dụ byte-by-byte* và test vector CRC `"123456789"`. Cho người khác đọc và tự viết client mà không hỏi bạn: nếu họ phải hỏi, spec thiếu.
- *20.2:* test host: khung hợp lệ, CRC sai từng bit, LEN = 0/MAX/MAX+1, khung bị cắt, rác đầu/cuối, hai khung liền nhau, SOF trong payload.
- *20.3:* viết client Python *chỉ từ spec* (không đọc C); xung đột phát hiện là lỗi spec hoặc lỗi code, ghi lại.
- *20.4:* fuzz với libFuzzer/AFL (Linux/WSL) hoặc fuzzer Python tự viết trên host; chạy với sanitizer (ASan/UBSan) nếu có; nơi MSYS2 không có thư viện thì chạy trong WSL.
- *20.5:* mô hình mất gói (random drop 10–30% mỗi chiều) trong test host trước, rồi mới thử trên dây; so kết quả với công thức `1 − (1 − (1−p)²)^k`.
- *20.6:* đo goodput = payload hữu ích/giây, độ trễ trung bình và p99; so UART/CAN/UDP cùng tải; cần board có CAN transceiver/Ethernet (NUCLEO-F446RE chỉ UART trực tiếp; CAN cần transceiver ngoài).
- *20.7:* test chéo v1.0↔v1.1 cả hai chiều, theo ví dụ `SET_SPEED` ở trên.

## 9. Engineering Challenges

1. Sinh code C + tài liệu + client Python từ một file YAML mô tả message.
2. Triển khai ISO-TP và so sánh với segmentation tự chế.
3. Đo sát biên: tốc độ tối đa mà parser không mất gói ở 921600 baud với tải gói ngắn.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích framing, seq/ACK, versioning, ISO-TP |
| L2 | Tự thiết kế và cài protocol chạy trên 2 transport |
| L3 | Chẩn đoán mất gói/đồng bộ bằng thống kê và log |
| L4 | Spec + implementation + fuzz + client độc lập |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *Khung `7E 10 04 07 01 02 03 04 C3 AA` hợp lệ không? CRC bao phủ những byte nào?* Hợp lệ (CRC-16/CCITT-FALSE = 0xAAC3, gửi byte thấp trước); CRC phủ `ID, LEN, SEQ, payload`, không gồm SOF và CRC.
2. *Vì sao bên nhận phải gửi lại ACK khi nhận bản trùng?* Vì ACK trước đó có thể đã mất; nếu im lặng bên gửi sẽ gửi lại mãi.
3. *Tỷ lệ thành công nếu mất 10% mỗi chiều, tối đa 3 lần thử?* `q = 0.81`; `1 − 0.19³ ≈ 99.31%`.
4. *Vì sao `SET_SPEED` an toàn hơn `INCREMENT_SPEED` khi gửi lại?* Đặt giá trị tuyệt đối là idempotent.
5. *Tại sao không đổi nghĩa của trường đã phát hành?* Bên cũ vẫn dùng nghĩa cũ; đổi nghĩa phá tương thích; chỉ thêm trường ở cuối.
6. *Gửi 20 byte qua CAN cổ điển bằng ISO-TP cần bao nhiêu khung?* 3 (1 FF + 2 CF) cộng 1 Flow Control từ bên nhận.
7. *Nhiều `seq_gap` nhưng ít `crc_err` gợi ý gì?* Mất gói (tràn buffer/ISR chậm), không phải nhiễu bit.

