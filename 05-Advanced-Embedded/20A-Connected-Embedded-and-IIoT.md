# Module 20A. Connected Embedded & IIoT Communication

> **Track:** Elective · **Thời lượng:** ~35 giờ · **Tiên quyết:** Module 13B, 17, 20

## 0. Module Info

**Deliverable:** một node IIoT gửi telemetry và nhận lệnh qua MQTT trên TLS, chịu được mất mạng; hoặc cấu hình tại chỗ qua BLE.

**Tiêu chí đạt:**
- Rút cáp mạng 10 phút: dữ liệu được đệm và gửi bù khi có mạng lại, số bản ghi mất (nếu có) được đếm và báo.
- Trong lúc handshake TLS, kết nối lại hoặc mất mạng, task điều khiển không trễ deadline đã đặt (đo bằng GPIO hoặc trace).
- Thiết bị từ chối server có chứng chỉ sai.

Module tự chọn cho người làm thiết bị kết nối. Không nằm trên đường găng; bỏ qua được nếu chỉ làm điều khiển máy và fieldbus nội bộ. Code trong module đã test trên PC; phần mạng **chưa chạy trên board**.

## 1. Learning Objectives

1. Tách miền điều khiển thời gian thực khỏi miền mạng.
2. Dùng MQTT đúng: topic, QoS, retain, Last Will, keep-alive.
3. Đưa TLS lên MCU và hiểu chi phí RAM, entropy, chứng chỉ, thời gian.
4. Thiết kế store-and-forward và kết nối lại không gây dồn tải.
5. Biết cấu trúc cơ bản của BLE GATT.

## 2. Prerequisites

Module 13B (Ethernet, lưu trữ), Module 17 (task, queue), Module 20 (message, ACK, versioning). Cập nhật firmware từ xa cần thêm Module 19 và chữ ký số (Module 23).

## 3. Core Theory

### 3.1. Kiến trúc thiết bị kết nối

| Mô hình | Ví dụ | Đặc điểm |
|---|---|---|
| MCU chạy stack mạng | STM32H755 + Ethernet + LwIP + mbedTLS | Kiểm soát toàn bộ, tốn RAM/flash |
| MCU + network co-processor | UART/SPI tới module Wi-Fi hoặc cellular (AT, PPP) | MCU nhẹ hơn; phải xử lý module treo, firmware module cần cập nhật riêng |
| SoC không dây | STM32WB / WBA (BLE, 802.15.4) | Một chip; stack radio chiếm tài nguyên và có ràng buộc riêng |

**Quy tắc chính:** miền điều khiển không bao giờ chờ miền mạng. Giao tiếp qua queue không chặn; queue đầy thì bỏ và đếm. Lệnh từ mạng là dữ liệu **không tin cậy**: kiểm độ dài, dải giá trị, trạng thái máy trước khi thực thi. Dừng khẩn cấp không được phụ thuộc đường mạng.

### 3.2. MQTT

Client kết nối tới **broker**; publish/subscribe theo topic.

| Khái niệm | Ý nghĩa |
|---|---|
| QoS 0 | Gửi tối đa một lần, không xác nhận |
| QoS 1 | Ít nhất một lần, có `PUBACK`; **có thể trùng** nên message phải idempotent hoặc có `seq` |
| QoS 2 | Đúng một lần giữa client và broker; 4 bước, tốn trạng thái |
| Retain | Broker giữ message cuối cho subscriber mới; hợp với trạng thái, không hợp với lệnh |
| Last Will | Broker publish hộ khi client mất kết nối bất thường (ví dụ `offline`) |
| Keep-alive | Broker ngắt client nếu quá 1,5 lần khoảng này không nhận được gói nào |

Cây topic gợi ý: `site/{site}/device/{id}/state`, `.../telemetry`, `.../command`, `.../ack`. Đưa phiên bản schema vào payload. QoS 1 chỉ xác nhận **broker** đã nhận, không phải ứng dụng phía sau đã xử lý; cần xác nhận đầu cuối thì dùng `ack` ở tầng ứng dụng.

### 3.3. TLS trên vi điều khiển

- TLS cho mã hóa, toàn vẹn và xác thực server. **mTLS** xác thực thêm thiết bị bằng chứng chỉ riêng của từng thiết bị.
- Phải **kiểm chứng chỉ server** và tên server. Tắt kiểm (`VERIFY_NONE`) chỉ để thử, không bao giờ để trong bản phát hành.
- RAM: mbedTLS mặc định cấp buffer record vào và ra khoảng 16 KB mỗi chiều, chưa kể handshake. Giảm được bằng cấu hình và tiện ích max fragment length nếu server hỗ trợ; đo đỉnh heap thay vì đoán.
- **Entropy:** cần nguồn ngẫu nhiên phần cứng. STM32F446 không có khối RNG; không thay bằng `rand()` hay giá trị ADC chưa đánh giá. Kiểm datasheet của chip được chọn.
- **Thời gian:** kiểm hạn chứng chỉ cần giờ đúng (RTC đồng bộ qua SNTP hoặc nguồn tin cậy).
- Khóa riêng: hạn chế đọc ra (RDP, secure element), và có kế hoạch đổi chứng chỉ trước khi hết hạn.

### 3.4. BLE (nhận biết)

Peripheral quảng bá (advertising), central kết nối; dữ liệu tổ chức theo GATT: service → characteristic (đọc, ghi, notify). ATT MTU mặc định 23 byte, tức tối đa 20 byte dữ liệu mỗi notify cho tới khi hai bên thương lượng MTU lớn hơn. Connection interval ngắn thì trễ thấp nhưng tốn điện. Dùng cho commissioning và chẩn đoán: yêu cầu pairing có xác thực trước khi cho ghi cấu hình.

### 3.5. Serialization

JSON dễ đọc nhưng dài; CBOR nhị phân, tự mô tả; Protocol Buffers (`nanopb`) gọn và có schema, hai bên phải quản lý phiên bản `.proto`.

## 4. Deep Dive

### 4.1. State machine kết nối

`DOWN → LINK_UP → IP_OK → TCP_OK → TLS_OK → MQTT_OK`. Lỗi ở tầng nào thì đóng đúng cách và quay lại trạng thái thấp hơn; mỗi bước có timeout. Lưu nguyên nhân lỗi cuối cùng và bộ đếm kết nối lại.

**Backoff có jitter.** Sau mất điện diện rộng, hàng nghìn thiết bị cùng kết nối lại sẽ đánh sập broker. Tăng thời gian chờ theo hàm mũ và lấy ngẫu nhiên trong khoảng đó; đặt lại bộ đếm chỉ khi kết nối đã ổn định một lúc.

```c
/* Exponential backoff với "full jitter": chờ ngẫu nhiên trong [0, min(max, base*2^attempt)]. */
static uint32_t backoff_ms(uint32_t attempt, uint32_t base_ms, uint32_t max_ms, uint32_t random)
{
    uint64_t lim = base_ms;
    while (attempt-- > 0 && lim < max_ms) { lim *= 2; }
    if (lim > max_ms) { lim = max_ms; }
    return (uint32_t)(random % (lim + 1));
}
```

`random` lấy từ RNG hoặc PRNG được seed khác nhau cho từng thiết bị; cùng seed thì jitter vô tác dụng.

### 4.2. Store-and-forward

Bản ghi có `seq` và timestamp; chỉ xóa khi đã được xác nhận; server loại trùng theo `seq`. Bộ đệm hữu hạn nên phải quyết định trước khi đầy thì bỏ gì (cũ nhất cho telemetry; từ chối mới cho nhật ký sự kiện) và đếm số đã bỏ.

```c
/* Store-and-forward: chỉ bỏ bản ghi khi server đã xác nhận. */
#define SF_CAP 4u                        /* lũy thừa của 2 */
typedef struct { uint32_t seq; int32_t value; } sample_t;
typedef struct { sample_t q[SF_CAP]; uint32_t head, tail, next_seq, dropped; } sf_t;

static void sf_push(sf_t *s, int32_t value)
{
    if (s->head - s->tail == SF_CAP) { s->tail++; s->dropped++; }   /* đầy: bỏ cũ nhất, có đếm */
    s->q[s->head % SF_CAP] = (sample_t){ .seq = s->next_seq++, .value = value };
    s->head++;
}

static int sf_peek(const sf_t *s, sample_t *out)
{
    if (s->head == s->tail) { return 0; }
    *out = s->q[s->tail % SF_CAP];
    return 1;
}

static void sf_ack(sf_t *s, uint32_t seq)
{
    if (s->head != s->tail && s->q[s->tail % SF_CAP].seq == seq) { s->tail++; }
}
```

Bản này nằm trong RAM, mất khi reset. Bản bền dùng ring log trên LittleFS (Module 13B), ghi theo lô để giảm mòn flash, và lưu `seq` kế tiếp qua reset. Hàm không tự an toàn giữa nhiều task: cho một task sở hữu, task khác gửi qua queue.

### 4.3. OTA qua mạng

Tải theo từng khối vào slot phụ, tiếp tục được sau khi mất mạng, kiểm hash và **chữ ký** toàn ảnh, rồi giao cho bootloader (Module 19) với rollback. TLS bảo vệ đường truyền, không thay cho chữ ký firmware.

## 5. STM32 Implementation

| Phương án | Phần cứng | Ghi chú |
|---|---|---|
| Ethernet | NUCLEO-H755ZI-Q | LwIP + mbedTLS; có RNG |
| Co-processor | NUCLEO-F446RE + module Wi-Fi/cellular qua UART | Để TLS chạy trong module; kiểm tài liệu module về việc xác thực chứng chỉ |
| BLE | NUCLEO-WB55RG | Dùng stack của ST |

Phân task: `control` (ưu tiên cao, không gọi API mạng), `net` (TCP/TLS/MQTT, một mình sở hữu socket), `store` (ghi flash, ưu tiên thấp). Ghi flash nội làm CPU dừng đọc lệnh: dùng flash ngoài cho bộ đệm (Module 13B).

## 6. Register-level Implementation

Không yêu cầu tự viết stack mạng từ thanh ghi. Phần nên tự làm một lần để hiểu giao thức là đóng gói gói MQTT. Code đã biên dịch bằng gcc host với `-Wall -Wextra -Wconversion -Wshadow -Wpedantic -Werror` và so với gói tính tay; chưa thử với broker thật (lab 20A.1 làm việc đó).

```c
/* Đóng gói PUBLISH của MQTT 3.1.1, QoS 0 hoặc 1. Trả số byte, 0 nếu không đủ chỗ/tham số sai. */
static size_t mqtt_publish(uint8_t *out, size_t cap, const char *topic,
                           const uint8_t *payload, size_t n, int qos, uint16_t packet_id)
{
    size_t tl = strlen(topic);
    if (qos < 0 || qos > 1 || tl == 0 || tl > 0xFFFFu || n > 0x0FFFFFFFu) { return 0; }
    if (qos == 1 && packet_id == 0) { return 0; }               /* id 0 không hợp lệ */
    size_t rem = 2 + tl + (qos ? 2u : 0u) + n;
    if (rem > 0x0FFFFFFFu) { return 0; }
    size_t len_bytes = 1;
    for (size_t v = rem; v > 127; v >>= 7) { len_bytes++; }
    if (cap < 1 + len_bytes + rem) { return 0; }

    size_t i = 0;
    out[i++] = (uint8_t)(0x30 | (qos << 1));
    size_t v = rem;
    do {                                                        /* remaining length: 7 bit mỗi byte */
        uint8_t b = (uint8_t)(v & 0x7Fu);
        v >>= 7;
        out[i++] = (uint8_t)(v ? (b | 0x80u) : b);
    } while (v);
    out[i++] = (uint8_t)(tl >> 8);
    out[i++] = (uint8_t)tl;
    memcpy(&out[i], topic, tl);
    i += tl;
    if (qos) { out[i++] = (uint8_t)(packet_id >> 8); out[i++] = (uint8_t)packet_id; }
    if (n) { memcpy(&out[i], payload, n); }
    return i + n;
}
```

## 7. HAL/LL Comparison

| Lớp | Lựa chọn | Cân nhắc |
|---|---|---|
| MQTT | client trong LwIP, coreMQTT, Eclipse Paho Embedded C | Hỗ trợ QoS, cách tích hợp TLS, có chặn không |
| TLS | mbedTLS, wolfSSL | RAM/flash, giấy phép, dùng được bộ tăng tốc phần cứng |
| Stack trong module | AT command có TLS | Ít code, khó chẩn đoán, phụ thuộc firmware module |

Kiểm giấy phép và phiên bản đang được bảo trì trên trang dự án trước khi chọn.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 20A.1 | Đóng gói CONNECT/PUBLISH trên PC, gửi tới Mosquitto cục bộ | Broker chấp nhận; Wireshark giải mã đúng |
| 20A.2 | MQTT client trên board (không TLS, mạng lab) | Telemetry 1 Hz, nhận lệnh, Last Will hoạt động khi rút cáp |
| 20A.3 | Bật TLS có xác thực | Kết nối được; chứng chỉ sai hoặc hết hạn bị từ chối; ghi lại đỉnh heap |
| 20A.4 | Store-and-forward | Rút cáp 10 phút, gửi bù đủ theo `seq`; jitter task điều khiển trong ngưỡng |
| 20A.5 | (Tùy chọn) Tải firmware vào slot phụ và cập nhật | Ngắt mạng giữa chừng vẫn tiếp tục được; ảnh sai chữ ký bị từ chối |

**Gợi ý:** làm từng tầng, không bật TLS trước khi MQTT thường đã chạy. Broker không TLS chỉ để trong mạng lab cách ly.

## 9. Engineering Challenges

1. Chạy 24 giờ với mạng bị ngắt ngẫu nhiên: không rò heap, không mất bản ghi ngoài số đã đếm.
2. Mô phỏng 100 client kết nối lại cùng lúc (script PC) có và không có jitter, vẽ số kết nối theo thời gian.
3. Viết threat model một trang: ai tấn công được gì qua mạng, và biện pháp.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích QoS, retain, Last Will, vì sao cần kiểm chứng chỉ |
| L2 | Node gửi và nhận được qua MQTT |
| L3 | Chẩn đoán lỗi kết nối, handshake, rò bộ nhớ bằng số liệu |
| L4 | TLS, store-and-forward, state machine có test và bộ đếm lỗi |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *QoS 1 có thể gửi trùng, xử lý thế nào?* Dùng `seq` để loại trùng hoặc thiết kế lệnh idempotent.
2. *Vì sao không retain lệnh?* Thiết bị kết nối lại sẽ nhận và thực thi lại lệnh cũ.
3. *Kiểm chứng chỉ cần gì ngoài CA?* Tên server khớp và thời gian hiện tại đúng.
4. *Jitter để làm gì?* Tránh các thiết bị kết nối lại cùng một thời điểm.
