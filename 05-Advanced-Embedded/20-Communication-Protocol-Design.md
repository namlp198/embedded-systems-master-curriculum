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

Module 13 (UART, CAN, Ethernet), Module 15 (parser, CRC).

## 3. Core Theory

### 3.1. Phân tầng

```
Application  : lệnh/ trạng thái (Message ID, payload)
Session/Reliability : sequence, ACK, retry, flow control   (tùy chọn)
Framing + Integrity : SOF, LEN, CRC
Transport    : UART / CAN / Ethernet (UDP/TCP)
```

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

### 3.3. Độ tin cậy

| Thành phần | Mục đích |
|---|---|
| Sequence number | Phát hiện mất/trùng/đảo gói |
| ACK/NAK | Xác nhận nhận được |
| Timeout + retry | Gửi lại khi không có ACK; giới hạn số lần |
| Flow control | Tránh tràn buffer bên nhận (window, credit, XON/XOFF) |
| Heartbeat | Phát hiện mất kết nối (Project 09) |

Chọn theo kênh: UART ngắn không ACK được (telemetry mất vài gói chấp nhận); lệnh điều khiển cần ACK; CAN đã có ACK mức bit nhưng không có ACK mức ứng dụng.

### 3.4. CRC

CRC-16/CCITT hoặc MODBUS cho khung ngắn; CRC-32 cho ảnh firmware (Module 19). Với khung ≤ 64 byte CRC-16 phát hiện lỗi tới Hamming distance ~4. Ghi **biến thể chính xác** (đa thức, init, refin/refout, xorout) trong spec và test vector.

### 3.5. Versioning và tương thích

- Trường `PROTO_VER` ở handshake hoặc trong header.
- Quy tắc: thêm trường vào **cuối** payload; bên cũ bỏ qua phần thừa (dựa vào `LEN`); bên mới dùng giá trị mặc định khi thiếu.
- ID message chỉ **thêm**, không tái sử dụng; đánh dấu deprecated.
- Thay đổi phá vỡ → tăng MAJOR, hỗ trợ song song hoặc negotiation.

### 3.6. Phục hồi lỗi

Mất đồng bộ: quét lại từ SOF kế tiếp; reset parser sau timeout giữa byte; thống kê lỗi (CRC fail, len fail, timeout, seq gap) để chẩn đoán.

## 4. Deep Dive

### 4.1. CAN không có khung dài

Frame CAN chỉ 8 byte (64 với CAN FD): để chạy protocol trên CAN dùng ID để mã hóa `message ID + nguồn/đích + ưu tiên` và thêm **segmentation**. Tham khảo ISO-TP (ISO 15765-2): Single Frame / First Frame / Consecutive Frame / Flow Control. Với J1939/CANopen: có sẵn quy ước ID, cân nhắc dùng chuẩn có sẵn thay vì tự chế khi cần tương thích công nghiệp.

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
