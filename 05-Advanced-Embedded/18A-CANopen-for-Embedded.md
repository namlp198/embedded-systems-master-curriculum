# Module 18A. CANopen cho hệ thống nhúng

> **Track:** Advanced · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 13 (mục E: CAN), 14, 15; nên có Module 17 và 20

## 0. Module Info

**Deliverable:** một node CANopen chạy trên STM32 (bxCAN trên F446, hoặc FDCAN ở chế độ Classical CAN) với object dictionary và file EDS khớp nhau, NMT, heartbeat, SDO server, 2 TPDO + 2 RPDO, EMCY; một master trên PC (Python) cấu hình và điều khiển được node đó.

**Tiêu chí đạt:**
- Node gửi boot-up rồi heartbeat đúng chu kỳ ở `0x1017`; master phát hiện mất heartbeat sau 3 chu kỳ.
- Cấu hình lại PDO mapping bằng SDO theo đúng thứ tự cho phép; ghi sai (sai độ dài, đối tượng chỉ đọc, đối tượng không tồn tại) được trả về bằng mã SDO abort đúng, không treo.
- Bảng tính tải bus (Mục 4.2) khớp số đo bằng analyzer trong ±10%; tải đo được ≤ 50% ở điểm làm việc.
- Rút cáp rồi cắm lại, hoặc gây bus-off: node phát EMCY, tự phục hồi có giới hạn số lần, và đưa đầu ra về trạng thái an toàn khi mất master.
- Tham số lưu bằng `0x1010` vẫn đúng sau 50 lần mất nguồn ngẫu nhiên khi đang lưu.

Module cho bạn một hệ thống mạng CAN có chuẩn: cùng một nhóm thiết bị (driver, I/O, cảm biến) của nhiều hãng nói chuyện được với nhau, và công cụ cấu hình dùng chung. Đây cũng là nền cho nhánh CANopen của Module 19 (bootloader qua SDO).

## 1. Learning Objectives

1. Giải thích CANopen nằm ở đâu so với CAN thô, J1939 và ISO-TP; biết khi nào nên và không nên dùng.
2. Đọc và viết object dictionary (OD): index, subindex, kiểu, quyền truy cập; tạo EDS.
3. Mã hóa và giải mã tay các khung NMT, heartbeat, SDO (expedited, segmented, block), PDO, SYNC, EMCY.
4. Thiết kế PDO mapping và chu kỳ truyền; tính tải bus và độ trễ xấu nhất.
5. Tích hợp một stack CANopen vào firmware STM32 (driver, tick 1 ms, khóa OD), có RTOS hoặc không.
6. Thiết kế xử lý lỗi cấp mạng: heartbeat consumer, EMCY, bus-off, trạng thái an toàn.

## 2. Prerequisites

Module 13 mục E (frame, bit timing, filter, bus-off), Module 14 (tách tầng driver/ứng dụng), Module 15 (CRC, endianness). Module 17 giúp phần tích hợp RTOS (4.1). Module 20 giúp so sánh với giao thức tự thiết kế.

## 3. Core Theory

### 3.1. CANopen là gì và đứng ở đâu

CAN (ISO 11898) chỉ định nghĩa lớp vật lý và liên kết dữ liệu: khung, phân xử, CRC, lỗi. Nó **không** nói ID nghĩa là gì, cấu hình thiết bị thế nào, hay khởi động mạng ra sao. **CANopen** (CiA 301, do CAN in Automation duy trì) là lớp ứng dụng bổ sung đúng các phần đó:

| Việc | CAN thô | CANopen |
|---|---|---|
| Ý nghĩa của ID | Tự quy ước | Tập kết nối định sẵn (Mục 3.3) |
| Cấu hình thiết bị | Tự thiết kế | Object dictionary + SDO |
| Dữ liệu thời gian thực | Tự đóng gói | PDO có mapping cấu hình được |
| Trạng thái mạng | Không có | NMT, heartbeat |
| Thông báo lỗi thiết bị | Tự thiết kế | EMCY, `0x1001`, `0x1003` |
| Mô tả thiết bị | Tài liệu riêng | EDS/DCF (đọc được bằng máy) |
| Thiết bị cùng loại của hãng khác | Không thay thế được | Device profile (CiA 401, 402, ...) |

**Khi nào dùng.** Nhiều nút của nhiều nhà cung cấp (driver servo, I/O phân tán, cảm biến, bơm); cần công cụ cấu hình và chẩn đoán có sẵn; cần mạng chịu nhiễu, thời gian xác định, khoảng cách đến vài trăm mét; robot và máy công nghiệp (CiA 402 là chuẩn driver động cơ gần như mặc định).

**Khi nào không.** Hai MCU trên cùng một bo, vài tín hiệu cố định (CAN thô hoặc giao thức riêng nhẹ hơn nhiều); xe tải/nông nghiệp (J1939, có sẵn hệ sinh thái riêng); chẩn đoán xe (UDS trên ISO-TP); cần băng thông lớn (Ethernet, hoặc CAN FD/XL với giao thức khác). Chi phí CANopen là OD, stack, bộ nhớ và độ phức tạp cấu hình: một node không có lý do nói chuyện với bên thứ ba thì thường không đáng.

Giá trị lớn nhất của CANopen không nằm ở tốc độ mà ở **tính tương thích và khả năng cấu hình**: bạn viết một lần OD và EDS, rồi bất kỳ master chuẩn nào cũng khám phá, cấu hình và vận hành được node của bạn.

### 3.2. Object dictionary

Mọi thứ một node cho người ngoài thấy nằm trong **OD**: bảng các **object**, mỗi object có `index` 16 bit; object phức (array, record) có thêm `subindex` 8 bit. Mỗi mục có kiểu dữ liệu, quyền truy cập (`ro`, `wo`, `rw`, `const`) và có thể được ánh xạ vào PDO hay không.

| Dải index | Dùng cho |
|---|---|
| `0x1000`–`0x1FFF` | Communication profile (CiA 301): cấu hình truyền thông |
| `0x2000`–`0x5FFF` | Riêng của nhà sản xuất |
| `0x6000`–`0x9FFF` | Device profile chuẩn (CiA 401, 402, ...) |

Các object truyền thông bạn gặp ngay:

| Index | Tên | Ghi chú |
|---|---|---|
| `0x1000` | Device type | Mã profile (ví dụ 402 cho driver) |
| `0x1001` | Error register | Bit 0 = lỗi chung; các bit: dòng, áp, nhiệt độ, truyền thông, profile, nhà sản xuất |
| `0x1003` | Pre-defined error field | Lịch sử lỗi (EMCY) |
| `0x1005` | COB-ID SYNC | |
| `0x1006` | Communication cycle period | µs (master SYNC) |
| `0x1008`, `0x100A` | Tên thiết bị, phiên bản phần mềm | Chuỗi |
| `0x1010` | Store parameters | Ghi chữ ký `"save"` = `0x65766173` vào subindex tương ứng |
| `0x1011` | Restore default parameters | Chữ ký `"load"` = `0x64616F6C` |
| `0x1014` | COB-ID EMCY | |
| `0x1017` | Producer heartbeat time | ms; 0 = tắt |
| `0x1018` | Identity | 1 vendor-ID, 2 product code, 3 revision, 4 serial |
| `0x1200` | SDO server parameter | COB-ID hai chiều |
| `0x1400`–`0x15FF` / `0x1600`–`0x17FF` | RPDO communication / mapping | |
| `0x1800`–`0x19FF` / `0x1A00`–`0x1BFF` | TPDO communication / mapping | |

`0x1018` đặc biệt quan trọng: vendor-ID do CiA cấp (đăng ký), cặp (vendor, product, revision, serial) định danh duy nhất một thiết bị và là khóa của LSS (Mục 3.8) lẫn công cụ cập nhật firmware (Module 19).

**EDS** (Electronic Data Sheet) là tệp INI mô tả OD của một *loại* thiết bị; **DCF** là EDS đã điền giá trị cho một node cụ thể (node-ID, mapping đã cấu hình). Công cụ nên **sinh code OD từ EDS** (hoặc sinh cả hai từ cùng nguồn) để firmware và tài liệu không bao giờ lệch nhau: một EDS viết tay lệch OD là nguồn lỗi tích hợp phổ biến nhất.

### 3.3. COB-ID và tập kết nối định sẵn

COB-ID (communication object identifier) chính là CAN ID. Với khung 11 bit, **tập kết nối định sẵn** chia: 4 bit mã chức năng cao + 7 bit node-ID (1–127). Mã chức năng càng nhỏ, ID càng nhỏ, **ưu tiên càng cao**:

| Đối tượng | COB-ID | Ưu tiên |
|---|---|---|
| NMT (lệnh) | `0x000` | Cao nhất |
| SYNC | `0x080` | |
| EMCY | `0x080 + id` | |
| TIME | `0x100` | |
| TPDO1 / RPDO1 | `0x180 + id` / `0x200 + id` | |
| TPDO2 / RPDO2 | `0x280 + id` / `0x300 + id` | |
| TPDO3 / RPDO3 | `0x380 + id` / `0x400 + id` | |
| TPDO4 / RPDO4 | `0x480 + id` / `0x500 + id` | |
| SDO server → client | `0x580 + id` | |
| SDO client → server | `0x600 + id` | |
| Heartbeat / boot-up | `0x700 + id` | |
| LSS | `0x7E4` (slave → master), `0x7E5` (master → slave) | Thấp nhất |

Tên PDO tính theo **góc nhìn của thiết bị**: TPDO = node *phát*, RPDO = node *nhận*. Hai hệ quả thiết kế: (1) SDO (cấu hình, cập nhật firmware) có ưu tiên **thấp hơn** PDO, nên truyền dữ liệu lớn bằng SDO làm chậm bản thân nó chứ không chặn điều khiển; (2) mọi nút phải có node-ID **khác nhau** (hai nút cùng ID sẽ xung đột phân xử ở các bit dữ liệu mà không phát hiện được: lỗi bit/CRC hàng loạt).

### 3.4. NMT: trạng thái mạng, boot-up, heartbeat

```mermaid
stateDiagram-v2
    [*] --> Initialisation: bật nguồn / reset
    Initialisation --> PreOperational: tự động, gửi boot-up (0x700+id, 1 byte 0x00)
    PreOperational --> Operational: NMT 0x01
    Operational --> PreOperational: NMT 0x80
    PreOperational --> Stopped: NMT 0x02
    Operational --> Stopped: NMT 0x02
    Stopped --> Operational: NMT 0x01
    Stopped --> PreOperational: NMT 0x80
```

- Khung lệnh NMT: COB-ID `0x000`, 2 byte `[lệnh, node-ID]`; node-ID = 0 là quảng bá. Lệnh: `0x01` Start, `0x02` Stop, `0x80` Enter pre-operational, `0x81` Reset node (về mặc định rồi khởi động lại), `0x82` Reset communication (chỉ thiết lập lại tham số truyền thông).
- **Chỉ ở Operational mới được gửi/nhận PDO**; SDO dùng được ở cả Pre-operational và Operational; ở Stopped chỉ còn NMT và heartbeat. Đây là cơ chế an toàn: master chỉ cho phép nút chạy sau khi đã cấu hình xong.
- **Heartbeat**: node phát `0x700 + id` với 1 byte trạng thái mỗi `0x1017` ms: `0x04` Stopped, `0x05` Operational, `0x7F` Pre-operational; byte `0x00` chỉ dùng cho boot-up. Một node (thường master) là **consumer** đặt timeout ở `0x1016` cho từng nút; quá hạn thì báo lỗi (EMCY `0x8130`). Cơ chế cũ *node guarding* (master gửi RTR) không nên dùng cho thiết kế mới.

### 3.5. SDO: truy cập OD kiểu hỏi–đáp

SDO là kênh có xác nhận để đọc/ghi một mục OD; client (master) gửi tới `0x600 + id`, server (node) đáp `0x580 + id`. Byte 0 là lệnh, byte 1–2 index (little-endian), byte 3 subindex, byte 4–7 dữ liệu.

**Expedited (≤ 4 byte)**: một khung hỏi, một khung đáp.

| Thao tác | Khung hỏi (`0x600+id`) | Đáp (`0x580+id`) |
|---|---|---|
| Đọc `0x1018:1` | `40 18 10 01 00 00 00 00` | `43 18 10 01 <vendor 4 byte>` |
| Ghi 4/3/2/1 byte | byte 0 = `23` / `27` / `2B` / `2F` | `60 idx idx sub 00 00 00 00` |
| Lỗi | | `80 idx idx sub <mã 4 byte>` |

Ví dụ: đặt heartbeat của node 5 là 500 ms (`0x01F4`, 2 byte): `0x605: 2B 17 10 00 F4 01 00 00`; đáp `0x585: 60 17 10 00 00 00 00 00`.

**Segmented**: khung khởi đầu (`21`, kích thước ở byte 4–7, đáp `60`) rồi mỗi đoạn mang tối đa **7 byte**, cờ toggle đổi mỗi đoạn, mỗi đoạn có một khung xác nhận. Tức là **2 khung cho 7 byte**.

**Block**: dành cho khối lớn (firmware). Client khởi đầu (`C6 ...` với CRC), server nói **kích thước block** `blksize` (1–127 đoạn); client gửi liên tục `blksize` đoạn, mỗi đoạn `[seqno, 7 byte]` (bit 7 của `seqno` = đoạn cuối), rồi server xác nhận **một lần** (`A2 ackseq blksize`). Đoạn mất thì `ackseq` nhỏ hơn số đã gửi và client gửi lại từ đoạn sau `ackseq` ở block tiếp theo. Kết thúc: client gửi `C1 | n<<2` (n = số byte *không dùng* của đoạn cuối) kèm CRC-16, server đáp `A1`. CRC-16 là CCITT dạng XMODEM (poly `0x1021`, giá trị đầu 0, không đảo bit; `crc("123456789") = 0x31C3`), dùng khi cả hai phía hỗ trợ.

**Mã abort thường gặp** (khung `80`):

| Mã | Nghĩa |
|---|---|
| `0x05030000` | Toggle bit không đổi |
| `0x05040000` | SDO quá hạn |
| `0x05040001` | Lệnh không hợp lệ hoặc không biết |
| `0x05040002` / `0x05040003` | Kích thước block / số thứ tự không hợp lệ |
| `0x05040004` | Sai CRC (block) |
| `0x06010000` | Không hỗ trợ truy cập |
| `0x06010001` / `0x06010002` | Đọc đối tượng chỉ ghi / ghi đối tượng chỉ đọc |
| `0x06020000` | Đối tượng không có trong OD |
| `0x06040041` / `0x06040042` | Không ánh xạ được vào PDO / vượt chiều dài PDO |
| `0x06070010` | Sai kiểu hoặc độ dài |
| `0x06090011` | Subindex không tồn tại |
| `0x06090030` | Giá trị ngoài dải |
| `0x08000020` | Dữ liệu không truyền/lưu được |
| `0x08000022` | Không thực hiện được ở trạng thái thiết bị hiện tại |

Quy tắc server: **luôn trả abort đúng mã, không bao giờ im lặng**; một lệnh sai không được làm treo hoặc sai lệch trạng thái SDO của node.

**Hiệu suất SDO** (tính bằng mô phỏng `tools/canopen_sdo_sim.py`, khung 8 byte danh định 111 bit = 222 µs ở 500 kbit/s): segmented đạt khoảng **15.8 kB/s**, block khoảng **31.3 kB/s**, tức tải 64 KiB mất 4.16 s và 2.10 s ở 500 kbit/s. Block nhanh gấp đôi vì xác nhận một lần cho cả block thay vì từng đoạn.

### 3.6. PDO: dữ liệu thời gian thực

PDO là khung dữ liệu **không có giao thức**: 1–8 byte, không xác nhận, không header, ý nghĩa nằm hết ở cấu hình. Mỗi PDO có hai object:

- **Communication parameter** (`0x1400+n` RPDO, `0x1800+n` TPDO): subindex 1 = COB-ID (bit 31 = 1 nghĩa là PDO *không hợp lệ/tắt*), subindex 2 = **transmission type**, 3 = inhibit time (bội của 100 µs), 5 = event timer (ms), 6 = SYNC start value.
- **Mapping** (`0x1600+n`, `0x1A00+n`): subindex 0 = số mục, subindex 1..8 mỗi mục 32 bit `index<<16 | sub<<8 | độ dài bit`. Ví dụ `0x60410010` = statusword (`0x6041:0`, 16 bit).

| Transmission type | Hành vi (TPDO) |
|---|---|
| `0` | Đồng bộ, không chu kỳ: gửi ở SYNC kế tiếp *nếu* dữ liệu đã đổi |
| `1`–`240` | Đồng bộ, chu kỳ: gửi mỗi N SYNC |
| `254`, `255` | Theo sự kiện (thay đổi dữ liệu hoặc hết event timer), không chờ SYNC |

**Quy trình đổi mapping an toàn** (làm ở Pre-operational): (1) đặt bit 31 của COB-ID = 1 (tắt PDO); (2) ghi subindex 0 của mapping = 0; (3) ghi các mục mapping; (4) ghi subindex 0 = số mục; (5) ghi lại COB-ID với bit 31 = 0. Server phải từ chối đổi khi sai điều kiện (`0x08000022`) hoặc khi tổng độ dài vượt 8 byte (`0x06040042`).

Đặc điểm cần nhớ: PDO không có ACK; mất khung được che bởi CAN (tự gửi lại ở lớp liên kết), nhưng *mất dữ liệu ứng dụng* (nút ngừng gửi) chỉ phát hiện được qua heartbeat, event timer ở phía nhận, hoặc bộ đếm đi kèm trong dữ liệu. PDO đồng bộ (theo SYNC) cho **thời điểm lấy mẫu/áp dụng đồng thời** trên mọi nút: điều kiện cần cho phối hợp nhiều trục.

### 3.7. SYNC, TIME và EMCY

- **SYNC** (`0x080`, thường không dữ liệu): mốc thời gian chung. Chu kỳ ở `0x1006` của nút phát SYNC.
- **EMCY**: khi nút phát hiện lỗi mới (hoặc hết lỗi), phát `0x080 + id`, 8 byte: `[mã lỗi (2 byte, little-endian), error register (1 byte), 5 byte riêng của nhà sản xuất]`. Nhóm mã: `0x1000` chung, `0x2000` dòng, `0x3000` áp, `0x4000` nhiệt độ, `0x5000` phần cứng, `0x6000` phần mềm, `0x8100` truyền thông, `0x8110` tràn CAN, `0x8120` error passive, `0x8130` lỗi heartbeat/guard, `0x8140` phục hồi sau bus-off, `0xFF00` riêng thiết bị. Mã `0x0000` = lỗi đã được xóa. Lịch sử lỗi lưu ở `0x1003`.
- **TIME** (`0x100`): giờ trong ngày, hiếm dùng.

### 3.8. Khởi động mạng: node-ID, LSS

Node-ID đặt bằng DIP switch, chân cấu hình, giá trị lưu flash, hoặc **LSS** (Layer Setting Services, CiA 305): master dùng khung `0x7E5` (đáp `0x7E4`) để đặt node-ID và bit rate cho nút chưa cấu hình (node-ID 255), chọn nút bằng bộ bốn `0x1018` hoặc **Fast Scan** (dò từng bit của bộ bốn khi chưa biết nút nào có mặt). Lắp mới nút cùng loại không cần DIP switch: nút chưa có ID chờ LSS.

Trình tự khởi động mạng thường gặp: nút bật → boot-up → master đọc `0x1000`/`0x1018` (đúng thiết bị?) → master cấu hình bằng SDO (mapping, heartbeat, tham số) → master gửi NMT Start → PDO chạy.

### 3.9. Device profile và CANopen FD (nhận biết)

**CiA 401** (I/O tổng quát), **CiA 402** (driver, servo, biến tần: máy trạng thái điều khiển bằng controlword `0x6040`, statusword `0x6041`, chế độ `0x6060`, vận tốc đặt `0x60FF`, vị trí thực `0x6064`; xem cheatsheet 18). Dùng device profile nghĩa là thiết bị của bạn thay được bằng thiết bị cùng profile của hãng khác mà master hầu như không đổi.

**CANopen FD** (CiA 1301) mang mô hình trên lên CAN FD: PDO và SDO dùng được tải lớn hơn 8 byte. Hạ tầng và công cụ còn ít hơn nhiều so với CANopen cổ điển; để mức nhận biết [Awareness]. **CiA 304 / EN 50325-5** (CANopen Safety, SRDO) dành cho chức năng an toàn: dừng khẩn cấp **không** được dựa vào PDO thường (xem Module 23, Project 09).

## 4. Deep Dive

### 4.1. Tích hợp stack vào firmware

```
 ┌─────────────────────────────────────────────────────┐
 │ Ứng dụng: điều khiển, cảm biến, state machine       │
 ├─────────────────────────────────────────────────────┤
 │ OD (sinh từ EDS): biến ứng dụng ↔ index/subindex    │
 ├─────────────────────────────────────────────────────┤
 │ Stack: NMT · SDO · PDO · SYNC · EMCY · heartbeat    │
 ├─────────────────────────────────────────────────────┤
 │ Driver CAN: init, filter, TX queue, RX callback     │
 ├─────────────────────────────────────────────────────┤
 │ bxCAN / FDCAN + transceiver                         │
 └─────────────────────────────────────────────────────┘
```

Lựa chọn stack: **CANopenNode** (mã nguồn mở, C, Apache-2.0 từ bản 2.x — kiểm tra giấy phép của bản bạn dùng; có cổng STM32 và demo cho cả bxCAN lẫn FDCAN), tự viết bản tối thiểu (hợp cho bootloader, Module 19), hoặc stack thương mại (hỗ trợ, chứng nhận, đắt). Ghi lại vào thiết kế: stack nào, bản nào, ai bảo trì.

Hình dạng tích hợp với CANopenNode (tên hàm theo dòng 2.x; **đối chiếu header của bản bạn dùng** vì chữ ký hàm đã đổi giữa các bản):

- Driver: `CO_driver_target.h` (kiểu, endianness, macro khóa `CO_LOCK_CAN_SEND`, `CO_LOCK_EMCY`, `CO_LOCK_OD`) và hiện thực `CO_CANmodule_init`, `CO_CANrxBufferInit` (đăng ký COB-ID + mặt nạ + callback), `CO_CANtxBufferInit`, `CO_CANsend`, `CO_CANinterrupt` (gọi từ ISR).
- Khởi tạo: tạo đối tượng stack, `CO_CANinit`, `CO_CANopenInit` (NMT, EMCY, SDO, heartbeat; **PDO khởi tạo riêng** bằng `CO_CANopenInitPDO`), rồi `CO_CANsetNormalMode`.
- Vòng chạy: gọi `CO_process` định kỳ (thường mỗi 1 ms, hoặc theo `timerNext_us` nó trả về); ISR chỉ nhận khung và đẩy vào bộ đệm.
- Với SYNC/PDO: `CO_process_SYNC`, `CO_process_RPDO`, `CO_process_TPDO`.

**Quy tắc thời gian thực.**
- ISR CAN chỉ đọc khung ra hàng đợi/gọi callback ngắn; không xử lý SDO trong ISR.
- Truy cập OD từ hai ngữ cảnh (ứng dụng và stack) phải khóa (`CO_LOCK_OD`) hoặc dùng cùng một task; tránh giữ khóa lâu (ghi flash trong khi giữ khóa OD sẽ khóa cả PDO).
- Vòng điều khiển **đọc** dữ liệu RPDO sau SYNC và **ghi** dữ liệu TPDO trước SYNC kế tiếp; nếu để lệch pha, độ trễ tăng thêm đúng một chu kỳ SYNC.
- Có RTOS: một task `canopen` ưu tiên vừa phải gọi `CO_process`, ngắt đánh thức nó khi có khung; ứng dụng không gọi thẳng vào stack.

### 4.2. Ngân sách bus và độ trễ

Khung 8 byte danh định = 47 + 8·8 = **111 bit**; xấu nhất sau bit-stuffing ≈ **135 bit** (Module 13). Một khung `n` byte ≈ `47 + 8n` bit.

**Ví dụ: 8 trục, mỗi trục 1 RPDO + 1 TPDO 8 byte mỗi chu kỳ SYNC, 1 Mbit/s.**

`bit mỗi chu kỳ = SYNC (47) + 8 × (RPDO 111 + TPDO 111) = 1823 bit = 1.82 ms`

| Chu kỳ SYNC | Tải ở 1 Mbit/s | Tải ở 500 kbit/s |
|---|---|---|
| 1 ms | **182%** (không khả thi) | 365% |
| 2 ms | 91% | 182% |
| 5 ms | **36.5%** | 73% |

Kết luận phải rút ra từ phép tính chứ không từ cảm giác: **8 trục 1 kHz với PDO 8 byte hai chiều không vừa một bus 1 Mbit/s**. Cách chữa theo thứ tự: giảm payload (4 byte: 79 bit/khung), giảm số trục trên bus (chia thành hai bus), tăng chu kỳ, dùng CAN FD (Project 09), hoặc cho trục gửi theo sự kiện thay vì mỗi chu kỳ. Heartbeat 100 ms của 8 nút: `8 × 55 bit / 0.1 s = 4.4 kbit/s`, tức 0.44% ở 1 Mbit/s: không đáng kể.

**Độ trễ xấu nhất của một PDO** = thời gian chờ khung đang truyền xong (≤ 135 bit) + các khung ID nhỏ hơn đang xếp hàng. Đặt COB-ID theo độ khẩn: EMCY (`0x080+id`) và SYNC ưu tiên cao hơn PDO là đúng mong muốn; nếu cần PDO "khẩn" hơn PDO khác, đổi COB-ID ở `0x1400/0x1800` thay vì đổi mã chức năng. Mục tiêu tải thiết kế: < 50% (xem Module 13), kèm tính chu kỳ xấu nhất bằng bit-stuffing tối đa.

### 4.3. Tham số, lưu trữ và khởi động an toàn

`0x1010` cho phép master ra lệnh lưu cấu hình; `0x1011` khôi phục mặc định. Thiết kế đúng: lưu vào flash/EEPROM theo kiểu **ghi hai bản + CRC + số thứ tự** (cùng nguyên tắc cờ chỉ-xóa-bit của Module 19); không ghi flash trong vòng điều khiển; từ chối lưu khi đang Operational nếu việc lưu chặn CPU quá lâu (`0x08000022`); kiểm CRC lúc nạp, hỏng thì dùng mặc định và phát EMCY. Node-ID và bit rate lưu cùng vùng cấu hình với bootloader (Module 19, Mục 3.2) để cả hai đọc cùng một nguồn.

### 4.4. Xử lý lỗi cấp mạng

| Sự cố | Phát hiện | Hành động của node |
|---|---|---|
| Mất master | Heartbeat consumer quá hạn / không có SYNC trong `0x1006 × k` | Chuyển đầu ra về trạng thái an toàn, EMCY `0x8130` |
| Bus-off | Thanh ghi lỗi (TEC > 255) | Thử phục hồi có giới hạn số lần và có trễ lũy tiến; sau khi hồi phục phát EMCY `0x8140` |
| Tràn bộ nhận | Cờ overrun FIFO | Đếm, EMCY `0x8110`; kiểm filter, tăng ưu tiên task |
| SDO sai hoặc treo | Hết hạn, toggle sai, CRC sai | Hủy truyền (abort), giải phóng bộ đệm, không đổi OD khi ghi chưa xong |
| Node-ID trùng | Lỗi bit/CRC hàng loạt, hai heartbeat khác nội dung | Chỉ phát hiện được bằng cấu hình (bắt buộc DIP/LSS không trùng) và bằng analyzer |
| Cáp/đầu cuối | Ohm kế 60 Ω khi tắt nguồn, TEC/REC tăng | Chẩn đoán phần cứng, không phải phần mềm (Module 13) |

Với cấu hình chạy trên robot/máy, **trạng thái an toàn khi mất truyền thông phải xác định trước và kiểm bằng thử nghiệm** (rút cáp, tắt master), không chỉ ở phần mềm: dừng khẩn cấp vẫn là mạch phần cứng độc lập (Module 23).

### 4.5. Công cụ

| Việc | Công cụ |
|---|---|
| Soạn OD, sinh EDS và code C | CANopenEditor (đi kèm hệ sinh thái CANopenNode) hoặc công cụ của hãng stack |
| Master/script trên PC | `python-canopen` (đã kiểm với 2.4.1: `canopen.Network`, `network.add_node(id, eds)`, `node.sdo[...]`, `node.sdo.open(..., block_transfer=True)`) |
| Bắt và giải mã khung | `candump`/`cansend` (SocketCAN, Linux); `python-can` có `virtual` bus chạy trên PC không cần phần cứng |
| Phần cứng PC → CAN | Bộ chuyển USB–CAN (PCAN-USB, CANable, ...): ghi model và bit rate vào báo cáo lab |
| Phân tích dạng sóng | Oscilloscope vi sai, logic analyzer có giải mã CAN |

```python
import canopen
net = canopen.Network()
net.connect(interface="virtual", channel="lab", receive_own_messages=False)   # hoặc socketcan / pcan
node = net.add_node(5, "device.eds")
node.nmt.state = "PRE-OPERATIONAL"
node.sdo[0x1017].raw = 500                    # heartbeat 500 ms (kiểu U16)
print(hex(node.sdo[0x1018][1].raw))           # vendor-ID
node.tpdo.read(); node.tpdo[1].clear()
node.tpdo[1].add_variable(0x6041, 0)          # statusword
node.tpdo[1].trans_type = 1; node.tpdo[1].enabled = True
node.tpdo.save(); node.nmt.state = "OPERATIONAL"
```

Đoạn trên minh họa API; tên thuộc tính có thể đổi giữa các bản `python-canopen`: đối chiếu tài liệu bản bạn cài.

## 5. STM32 Implementation

- **Bit timing CANopen** thường lấy điểm lấy mẫu 87.5% (dải 85–90%). F446, APB1 = 45 MHz, 500 kbit/s: BRP = 6 → 7.5 MHz, 15 tq/bit, BS1 = 12, BS2 = 2 → điểm lấy mẫu 86.7% (cheatsheet 18, Module 13). `bxCAN->BTR = (BRP−1) | ((BS1−1)<<16) | ((BS2−1)<<20) | ((SJW−1)<<24)`.
- **Filter** chấp nhận tối thiểu: `0x000` (NMT), `0x080` (SYNC), RPDO của mình, `0x600 + id` (SDO), và (nếu là consumer) `0x700 + id` của các nút theo dõi. Dùng bank dạng list cho ID chính xác, bank mask cho dải.
- **Tick 1 ms** từ SysTick hoặc TIM6; gọi `CO_process` ở main loop hoặc task. Đo thời gian xử lý bằng chân GPIO.
- **Phần cứng:** NUCLEO-F446RE cần transceiver ngoài (SN65HVD230 hoặc TJA1051T/3) và 120 Ω ở hai đầu bus; hai board hoặc một board + bộ chuyển USB–CAN.
- **Không phần cứng:** chạy master và node ảo trên PC bằng `python-can` `virtual` bus để làm 18A.1–18A.4 trước.

## 6. Register-level Implementation

Phần cốt lõi của một **SDO server expedited**: tra OD bằng tìm nhị phân, kiểm quyền và độ dài, trả mã abort đúng. Đoạn mã dưới được biên dịch với `gcc -std=c11 -Wall -Wextra -Werror` và chạy đúng các `assert` cho đọc `0x1018:1`, ghi heartbeat, ghi sai độ dài, ghi vào đối tượng chỉ đọc, đối tượng/subindex không tồn tại (kiểm trên PC; chưa chạy trên board).

```c
enum { COB_NMT = 0x000, COB_SYNC = 0x080, COB_EMCY = 0x080, COB_TPDO1 = 0x180, COB_RPDO1 = 0x200,
       COB_TPDO2 = 0x280, COB_RPDO2 = 0x300, COB_SDO_TX = 0x580, COB_SDO_RX = 0x600, COB_HB = 0x700 };

enum { OD_RO = 1, OD_WO = 2, OD_RW = 3 };
typedef struct { uint16_t index; uint8_t sub, attr, size; void *data; } od_entry_t;

#define ABORT_WRITE_READ_ONLY 0x06010002u
#define ABORT_READ_WRITE_ONLY 0x06010001u
#define ABORT_NO_OBJECT       0x06020000u
#define ABORT_LENGTH_MISMATCH 0x06070010u
#define ABORT_NO_SUB          0x06090011u
#define ABORT_BAD_CS          0x05040001u

static uint16_t hb_time_ms = 1000;                       /* 0x1017:0 */
static const uint32_t vendor = 0x123u, product = 0xF446u;
static const od_entry_t od[] = {                          /* sắp tăng theo (index, sub) */
    { 0x1017, 0, OD_RW, 2, &hb_time_ms },
    { 0x1018, 1, OD_RO, 4, (void *)&vendor },
    { 0x1018, 2, OD_RO, 4, (void *)&product },
};

static const od_entry_t *od_find(uint16_t index, uint8_t sub, uint32_t *abort_code)
{
    size_t lo = 0, hi = sizeof od / sizeof od[0];
    uint32_t q = ((uint32_t)index << 8) | sub;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        uint32_t k = ((uint32_t)od[mid].index << 8) | od[mid].sub;
        if (k == q) return &od[mid];
        if (k < q) lo = mid + 1; else hi = mid;
    }
    *abort_code = ABORT_NO_OBJECT;                         /* phân biệt "không có index" và "không có sub" */
    for (size_t i = 0; i < sizeof od / sizeof od[0]; i++)
        if (od[i].index == index) *abort_code = ABORT_NO_SUB;
    return NULL;
}

static void put_abort(uint8_t tx[8], uint16_t index, uint8_t sub, uint32_t code)
{
    tx[0] = 0x80; tx[1] = (uint8_t)index; tx[2] = (uint8_t)(index >> 8); tx[3] = sub;
    memcpy(&tx[4], &code, 4);                              /* little-endian (Cortex-M) */
}

void sdo_expedited(const uint8_t rx[8], uint8_t tx[8])    /* rx: 0x600+id, tx: 0x580+id */
{
    uint8_t cmd = rx[0], sub = rx[3];
    uint16_t index = (uint16_t)(rx[1] | (rx[2] << 8));
    uint32_t code = 0;
    const od_entry_t *e = od_find(index, sub, &code);
    memset(tx, 0, 8);
    if (!e) { put_abort(tx, index, sub, code); return; }
    if (cmd == 0x40) {                                     /* upload (đọc) */
        if (!(e->attr & OD_RO)) { put_abort(tx, index, sub, ABORT_READ_WRITE_ONLY); return; }
        tx[0] = (uint8_t)(0x43 | ((4 - e->size) << 2));
        tx[1] = rx[1]; tx[2] = rx[2]; tx[3] = sub;
        memcpy(&tx[4], e->data, e->size);
    } else if ((cmd & 0xE3) == 0x23) {                     /* download expedited, e=1, s=1 */
        uint8_t n = 4 - ((cmd >> 2) & 3);
        if (!(e->attr & OD_WO)) { put_abort(tx, index, sub, ABORT_WRITE_READ_ONLY); return; }
        if (n != e->size)       { put_abort(tx, index, sub, ABORT_LENGTH_MISMATCH); return; }
        memcpy(e->data, &rx[4], n);
        tx[0] = 0x60; tx[1] = rx[1]; tx[2] = rx[2]; tx[3] = sub;
    } else {
        put_abort(tx, index, sub, ABORT_BAD_CS);
    }
}
```

Giới hạn: bản này không có segmented/block (đó là Module 19, Mục 3.7), không khóa OD, không kiểm miền giá trị (`0x06090030`) và không có callback "trước khi ghi" để áp dụng giá trị. Stack thật thêm các phần đó.

## 7. HAL/LL Comparison

`HAL_CAN_ConfigFilter`, `HAL_CAN_AddTxMessage`, `HAL_CAN_GetRxMessage` (bxCAN) và `HAL_FDCAN_*` (FDCAN) làm đúng việc của tầng driver ở Mục 4.1: đọc để thấy bank filter, mailbox, FIFO. Cổng STM32 của CANopenNode dùng HAL ở tầng driver, nên ranh giới "driver ↔ stack" rõ ràng: đổi sang register-level chỉ cần viết lại đúng tầng driver. So sánh với stack thương mại ở các tiêu chí: kích thước flash/RAM, giấy phép, chứng nhận (CiA conformance), hỗ trợ LSS/CiA 402, và công cụ OD.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 18A.1 | Giải mã tay một file `candump` (NMT, heartbeat, SDO, PDO, EMCY) | 100% khung giải mã đúng; chỉ ra COB-ID, node, chức năng |
| 18A.2 | OD + EDS cho node, sinh code; boot-up + heartbeat | Master thấy boot-up, heartbeat đúng chu kỳ ±5% |
| 18A.3 | SDO server (expedited + segmented) và master Python | Đọc/ghi đúng; mọi ca lỗi trả đúng mã abort |
| 18A.4 | 2 TPDO + 2 RPDO, SYNC; bảng tính tải bus và đo | Số đo khớp bảng tính ±10%; đổi mapping bằng SDO đúng quy trình |
| 18A.5 | Heartbeat consumer + trạng thái an toàn | Rút cáp master: đầu ra an toàn ≤ 3 chu kỳ heartbeat |
| 18A.6 | EMCY + bus-off + phục hồi (gây lỗi bằng đoản mạch/tắt terminator) | EMCY đúng mã; tự phục hồi có giới hạn; không lặp vô hạn |
| 18A.7 | `0x1010`/`0x1011` lưu tham số chịu mất nguồn | 50/50 lần mất nguồn: node boot được với tham số hợp lệ hoặc mặc định |
| 18A.8 | Giả lập một driver CiA 402 tối thiểu (controlword/statusword) | Máy trạng thái đúng thứ tự `Shutdown → Switch on → Enable operation` |

**Gợi ý thực hiện:**

- *18A.1:* dùng bảng ở Mục 3.3 và ví dụ ở Mục 3.5; viết script nhỏ giải mã COB-ID rồi so với tay.
- *18A.2:* sinh code từ EDS thay vì sửa tay; đổi `0x1017` bằng SDO và quan sát chu kỳ mới trên analyzer.
- *18A.3:* viết bảng ca thử: ghi vào RO, đọc WO, sai độ dài, index không có, subindex không có, lệnh lạ. Mỗi ca một mã abort mong đợi.
- *18A.4:* bắt đầu từ ví dụ 8 trục ở Mục 4.2 với số trục nhỏ hơn thực tế; thay payload và chu kỳ để thấy tải đổi. Đo bằng analyzer (đếm khung) chứ không bằng số lần gọi hàm gửi.
- *18A.5:* đo thời gian từ lúc ngắt master đến lúc GPIO đầu ra đổi; ghi cả giá trị chặn sau khi cắm lại (không tự chạy lại mà không có lệnh Start).
- *18A.6:* mô phỏng lỗi bằng cách nối ngắn CANH–CANL vài giây; đừng thử trên bus có nút khác đang điều khiển động cơ.
- *18A.7:* tái dùng cách ghi hai bản + CRC từ Module 19 (A/B); đối chứng với ghi một bản.
- *18A.8:* chỉ máy trạng thái và vài chế độ; không cần điều khiển động cơ thật.

## 9. Engineering Challenges

1. Viết bộ phân tích tải bus từ log `candump`: tải trung bình, đỉnh theo cửa sổ 10 ms, độ trễ xấu nhất theo từng COB-ID.
2. Thiết kế chế độ PDO theo sự kiện có chống dội (inhibit time + event timer) cho cảm biến; chứng minh bằng đo rằng tải bus giảm so với gửi theo chu kỳ.
3. Cài LSS slave (Fast Scan) và gán node-ID cho 3 board cùng loại không dùng DIP switch.
4. Chạy cùng OD trên FDCAN ở CAN FD (SDO/PDO lớn hơn 8 byte theo CANopen FD hoặc theo quy ước riêng, ghi rõ khác chuẩn nào) và so sánh tải.
5. Viết mô hình master tối thiểu (NMT + heartbeat consumer + SDO client) bằng C để chạy trên MCU thứ hai.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích OD, NMT, SDO, PDO, heartbeat và COB-ID định sẵn |
| L2 | Cấu hình và chạy một node với heartbeat, SDO, PDO |
| L3 | Tính tải bus, chẩn đoán lỗi mạng (bus-off, node-ID trùng, mapping sai), thiết kế trạng thái an toàn |
| L4 | Tích hợp stack vào firmware có RTOS, có test lỗi tự động và tài liệu EDS khớp OD |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *COB-ID của TPDO2 từ node `0x25`?* `0x280 + 0x25 = 0x2A5`.
2. *Khung SDO nào đọc `0x1018:1` của node 5, và đáp án mang dữ liệu 4 byte trông thế nào?* Hỏi `0x605: 40 18 10 01 00 00 00 00`; đáp `0x585: 43 18 10 01 <4 byte vendor-ID>`.
3. *Ghi `0x01F4` (2 byte) vào `0x1017:0` của node 5: byte 0 là gì?* `0x2B` (e = 1, s = 1, n = 2).
4. *Heartbeat byte `0x7F` nghĩa là gì, và `0x00`?* `0x7F` Pre-operational; `0x00` là khung boot-up.
5. *Vì sao truyền firmware bằng SDO không làm trễ PDO của các nút khác?* COB-ID của SDO (`0x580`/`0x600`) lớn hơn PDO, nên thua phân xử và bị trì hoãn thay vì chặn PDO.
6. *8 trục 1 kHz, PDO 8 byte hai chiều, 1 Mbit/s: có khả thi không?* Không: `1823 bit/chu kỳ = 1.82 ms > 1 ms` (tải 182%).
7. *Vì sao hai nút cùng node-ID nguy hiểm?* Chúng cùng phát ID giống nhau, phân xử không phân biệt được, dữ liệu va chạm gây lỗi bit/CRC thay vì thua phân xử bình thường.
8. *Vì sao đổi PDO mapping phải tắt PDO trước?* Để không có khung gửi ra với mapping nửa cũ nửa mới; server từ chối đổi khi PDO còn hợp lệ hoặc `0x08000022`.
