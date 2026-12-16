# Module 21. Multi-core & Advanced MCU Architecture

> **Track:** Elective · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 17, 18

## 0. Module Info

**Deliverable:** hệ thống chạy đồng thời Cortex-M7 và Cortex-M4 trên STM32H755 có IPC qua shared memory + HSEM; đo latency IPC.

**Tiêu chí đạt:**
- M7 xử lý application/điều khiển; M4 xử lý thu nhận/giao tiếp; dữ liệu qua shared memory không hỏng trong test 24 giờ.
- Đo độ trễ IPC (min/avg/max) và giải thích.
- Một core gặp lỗi (treo, HardFault) không làm core còn lại ngừng hoạt động; core còn lại phát hiện được (heartbeat).

> **Phạm vi kiểm chứng:** Module này cần board **NUCLEO-H755ZI-Q** (STM32H755), *không* chạy được trên NUCLEO-F446RE. Phần giải thích bên dưới được kiểm bằng mô hình trên máy tính (logic ring SPSC, mô phỏng race) chứ **chưa chạy trên chip H755**; các địa chỉ, tên thanh ghi và hành vi phần cứng của H755 (RCC/HSEM/option byte) cần đối chiếu RM0399 và schematic của board trước khi dựa vào.

## 1. Learning Objectives

1. Giải thích kiến trúc dual-core không đối xứng (M7 + M4), boot sequence, ownership.
2. Phân chia công việc giữa hai core có lý do.
3. Thiết kế IPC an toàn: shared memory, mailbox, HSEM, cache và barrier.
4. Debug đồng thời hai core.
5. Phân tích race condition giữa hai core.

## 2. Prerequisites

Module 17 (RTOS), Module 18 (cache, MPU, domain H7).

## 3. Core Theory

### 3.1. Kiến trúc STM32H755

- **CM7** @ 480 MHz (cache, TCM) và **CM4** @ 240 MHz, cùng một die, chia sẻ bus matrix và đa số ngoại vi.
- Mỗi core có **NVIC riêng**, vector table riêng, SysTick riêng.
- Bộ nhớ: Flash dùng chung (CM7 từ 0x08000000, CM4 thường từ 0x08100000 — bank 2), SRAM dùng chung (D1/D2/D3); TCM của CM7 riêng.
- Ngoại vi được **gán cho một core** (clock enable riêng cho từng core: `RCC->C1_...` / `C2_...`); hai core cùng ghi một ngoại vi dễ xung đột.

**Vì sao dùng hai core khác nhau.** Hai lý do chính: (1) *cô lập thời gian:* tác vụ thu nhận/giao tiếp (ngắt dày, deadline nhỏ) chạy riêng ở CM4 để không làm jitter vòng điều khiển ở CM7; (2) *cô lập lỗi:* treo một core không kéo theo core kia (Mục 4.3). Dual-core **không** tự làm nhanh hơn: hai core chia sẻ bus matrix và SRAM nên tranh chấp băng thông; chỉ có lợi khi công việc tách được và giao diện giữa hai core hẹp. Kiểm bằng Thử thách 3 (so sánh 1 core và 2 core).

**Bất đối xứng.** CM7 (480 MHz, cache, TCM, FPU double) và CM4 (240 MHz, không cache, FPU đơn) có tập lệnh gần giống nhau nhưng *hành vi bộ nhớ khác nhau* (cache). Mọi lỗi "ma" trong IPC thường đến từ khác biệt này, không phải từ logic ring.

**Ownership.** Quy tắc "một ngoại vi, một chủ" nên được ghi thành *bảng sở hữu* trong tài liệu (ngoại vi → core, clock enable, ngắt NVIC của core nào). Hai core cùng cấu hình một ngoại vi, hoặc cùng cho phép ngắt của cùng ngoại vi ở hai NVIC, là lỗi kiến trúc khó phát hiện bằng test thường.

### 3.2. Boot sequence

Mặc định CM7 chạy, CM4 **giữ ở trạng thái giữ reset/ngủ** (option byte `BCM4`). CM7 sau khi khởi tạo hệ thống (clock, bộ nhớ) đánh thức CM4 (hoặc để CM4 tự boot nếu option bật). Thứ tự: CM7 cấu hình clock tổng, bật clock domain D2/D3 → CM4 chạy → hai core đồng bộ qua HSEM ("boot handshake").

**Cách quan sát boot trong thực tế.** Dùng hai LED (một LED mỗi core) và log UART (chủ mỗi cổng một core): CM7 bật LED trước, chờ HSEM báo CM4 sẵn sàng; nếu CM4 không bao giờ chạy, kiểm tra option byte boot của CM4 và địa chỉ boot của nó (thường `0x08100000`, bank 2 trên H755; xác nhận trong RM0399 và trong linker script project CM4). Hệ quả thiết kế: nạp *cả hai* image, nếu chỉ nạp CM7 thì CM4 không có chương trình. Trong CubeIDE, project dual-core build hai ELF và một lần nạp.

### 3.3. IPC

| Cơ chế | Mô tả |
|---|---|
| **Shared memory** | Vùng SRAM cả hai thấy được (thường SRAM3/SRAM4); đặt struct dùng chung tại địa chỉ cố định trong linker script cả hai bên |
| **HSEM** (Hardware Semaphore) | 32 semaphore phần cứng, take/release nguyên tử, có ngắt khi giải phóng |
| **Mailbox** | Hàng đợi SPSC trong shared memory + ngắt báo (qua HSEM notification hoặc EXTI/ IPCC trên dòng khác) |
| **OpenAMP/RPMsg** | Khung chuẩn cho heterogeneous; STM32Cube cung cấp middleware |

**Ví dụ thất bại cổ điển và cách đọc nó.** Một core tăng biến chung `counter++` (đọc–cộng–ghi, 3 bước) trong khi core kia cũng tăng: hai cập nhật có thể đè nhau (lost update). Mô hình trên máy tính (hai luồng, mỗi luồng 5×10⁶ lần `++` trên biến `volatile` chung, không đồng bộ) cho kết quả **5 051 892** thay vì 10 000 000 (mất ~49% cập nhật); dùng phép cộng nguyên tử thì **10 000 000**. Số cụ thể trên H755 sẽ khác (do khác bus và core), nhưng cơ chế giống nhau; Lab 21.3 yêu cầu tái hiện và đo trên chip. **`volatile` không tạo tính nguyên tử và không tạo thứ tự giữa các core**: nó chỉ buộc trình biên dịch không tối ưu bỏ truy cập.

### 3.4. Cache và đồng bộ

- **CM7 có D-cache, CM4 không** → shared memory phải **non-cacheable** (MPU CM7) hoặc dùng clean/invalidate đúng lúc. Quên điều này = dữ liệu "ma".
- **Barrier:** `__DMB()` giữa ghi dữ liệu và ghi cờ báo; `__DSB()` trước khi báo bằng ngắt/HSEM.
- **Atomic:** `LDREX/STREX` trên vùng shared hoạt động nếu exclusive monitor toàn hệ thống hỗ trợ — **không** nên giả định; dùng HSEM cho độc quyền thật sự.
- **Thứ tự ghi:** payload trước, rồi mới cập nhật chỉ số/cờ "hợp lệ" (publish pattern).

### 3.5. Phân chia công việc

| Core | Phù hợp |
|---|---|
| CM7 | Điều khiển thời gian thực nặng tính toán, xử lý dữ liệu, ứng dụng, Ethernet |
| CM4 | Thu thập (ADC/DMA), giao tiếp CAN/UART, I/O, tác vụ nền |

Nguyên tắc: **một ngoại vi, một chủ**; luồng dữ liệu một chiều khi có thể; giao diện giữa hai core rõ ràng và hẹp.

## 4. Deep Dive

### 4.1. Layout shared memory

```c
typedef struct {
    volatile uint32_t magic, version;
    ipc_ring_t m4_to_m7;           // SPSC: M4 ghi, M7 đọc
    ipc_ring_t m7_to_m4;
    volatile uint32_t m7_heartbeat, m4_heartbeat;
    volatile uint32_t fault_flags;
} ipc_shared_t;
extern ipc_shared_t shared __attribute__((section(".ipc_shared")));   // SRAM4 0x38000000
```

Linker script của **cả hai** project phải đặt `.ipc_shared` cùng địa chỉ; cấu trúc dùng chung qua header chung (kiểm tra `static_assert(sizeof == …)`).

**Publish pattern, giải thích từng bước.** Producer: (1) ghi payload vào slot; (2) `__DMB()` đảm bảo payload hiện ra *trước* chỉ số; (3) cập nhật `head`. Consumer: (1) đọc `head`; nếu khác `tail` thì có dữ liệu; (2) `__DMB()`; (3) đọc payload; (4) `__DMB()`; (5) cập nhật `tail` để trả slot. Nếu thiếu DMB, CPU/bus có thể làm consumer thấy `head` mới nhưng payload cũ. Ring dùng `RING_N` là lũy thừa 2 để `& (RING_N−1)` thay phép chia và chừa 1 slot để phân biệt đầy với rỗng: ring `RING_N = 16` chỉ chứa **15** phần tử. *Single-producer/single-consumer:* chỉ một bên ghi `head`, chỉ một bên ghi `tail`; nhờ vậy không cần khóa. Hai producer vào cùng ring *không* an toàn nếu không có HSEM.

**Số liệu kích thước.** Với `RING_N = 16`, slot 32 byte: một ring = 8 + 16×32 = 520 byte; `ipc_shared_t` hai ring + 3 trường đầu/cuối = **1060 byte** (đã build trên host). Dùng `_Static_assert(sizeof(ipc_shared_t) == ...)` ở header chung để hai project không lệch bố cục. Đặt `head` và `tail` ở vùng khác nhau của cache line nếu vùng *cacheable* để tránh dính nhau (false sharing); với vùng non-cacheable, điều này ít quan trọng.

### 4.2. HSEM

```c
#define HSEM_ID_IPC 5
bool hsem_take(uint32_t id)    { return HSEM->RLR[id] == ((HSEM_CR_COREID_CURRENT) | HSEM_RLR_LOCK); }  // đọc RLR để lấy khóa
void hsem_release(uint32_t id) { HSEM->R[id] = HSEM_CR_COREID_CURRENT; }
```

(đúng tên/macro theo `stm32h7xx_hal_hsem.h`; một lần đọc RLR trả LOCK=1 nếu lấy được khóa.) Dùng HSEM notification để đánh thức core kia (`HAL_HSEM_ActivateNotification`) thay vì polling.

### 4.3. Phát hiện lỗi chéo

Mỗi core tăng heartbeat định kỳ; core kia kiểm tra; không đổi trong N chu kỳ → coi là chết → vào safe state hoặc reset core đó (`RCC->GCR` giữ/reset core). Nối với watchdog (Module 23): IWDG chỉ nạp khi **cả hai** heartbeat còn.

### 4.4. Debug hai core

OpenOCD cần hai target (`-c "targets"`, cổng GDB khác nhau cho CM7 :3333, CM4 :3334); STM32CubeIDE hỗ trợ debug dual-core. Breakpoint trên một core không dừng core kia (tùy cấu hình cross-trigger).

## 5. STM32 Implementation

- Board: NUCLEO-H755ZI-Q.
- Hai project: `CM7/`, `CM4/`, và `Common/` (header IPC, linker symbol dùng chung).
- Phân công: CM4 đọc ADC/IMU (Module 18) và đẩy mẫu qua ring; CM7 lọc, điều khiển, hiển thị/ghi.

## 6. Register-level Implementation

Gói/lấy mẫu qua ring SPSC (publish pattern):

```c
bool ipc_put(ipc_ring_t *r, const void *data, uint32_t len)
{
    if (len > SLOT_BYTES) return false;                    // không tràn slot
    uint32_t h = r->head, t = r->tail;
    if (((h + 1u) & (RING_N - 1u)) == t) return false;     // đầy
    memcpy(r->slot[h], data, len);
    __DMB();                                               // dữ liệu hiện thực trước chỉ số
    r->head = (h + 1u) & (RING_N - 1u);
    __DSB();
    return true;
}
```

Tắt cache cho vùng shared bằng MPU trên CM7 (Module 18); CM4 không có cache nên không cần.

**Kiểm tra bằng mô hình (host, không phải H755).** Ring SPSC ở Mục 6 (thêm kiểm tra `len ≤ SLOT_B` và hàm `ipc_get` đối xứng) chạy với hai luồng truyền 10⁷ từ đếm tăng: **0 sai khác**. Giới hạn: CPU x86 có thứ tự bộ nhớ mạnh nên kết quả này chỉ xác nhận *logic ring*, không xác nhận thứ tự bộ nhớ trên ARM; Lab 21.2 phải chạy lại trên H755 (CM7↔CM4) vì cache và bus khác.

## 7. HAL/LL Comparison

STM32CubeH7 có ví dụ `HSEM_ProcessSync`, `OpenAMP`. So sánh: độ trễ IPC bằng HSEM notification vs polling cờ; độ phức tạp OpenAMP vs ring tự viết.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 21.1 | Chạy M7 và M4 độc lập (hai project, blink khác LED) | Cả hai chạy, boot đúng thứ tự |
| 21.2 | Shared memory + ring SPSC | Truyền 10⁷ mẫu đếm tăng không mất/trùng |
| 21.3 | HSEM bảo vệ vùng ghi hai phía + notification | Không race; so sánh với không HSEM |
| 21.4 | Đo IPC latency (GPIO toggle ở hai core) | Bảng min/avg/max, giải thích |
| 21.5 | Gây lỗi cache có chủ đích (không MPU, không invalidate) | Chứng minh dữ liệu cũ, rồi sửa |
| 21.6 | Heartbeat chéo + safe state | Treo M4 có chủ đích → M7 phát hiện ≤ 100 ms |
| 21.7 | M7 điều khiển/ứng dụng, M4 thu nhận/giao tiếp (tích hợp) | Chạy 24 giờ không lỗi |

**Gợi ý thực hiện từng lab:**

- *21.1:* build cả CM7 và CM4 từ cùng workspace; ghi lại thứ tự bật LED; thử cố ý không nạp CM4 để thấy triệu chứng.
- *21.2:* trên H755, gửi số đếm tăng từ CM4 sang CM7 và kiểm liên tục; lặp thử nghiệm với (a) vùng shared cacheable không invalidate, (b) non-cacheable qua MPU.
- *21.3:* viết test tạo race (hai core cùng tăng một biến) → đo mất cập nhật → thêm HSEM → mất = 0; ghi cả chi phí thời gian của HSEM.
- *21.4:* IPC latency = thời gian từ GPIO toggle ở core gửi đến GPIO toggle ở core nhận; đo bằng logic analyzer/oscilloscope, ≥ 10⁴ mẫu; báo cáo min/avg/p99/max; so polling với HSEM notification.
- *21.5:* cố ý bật D-cache ở CM7 cho vùng shared mà không invalidate để thấy dữ liệu cũ.
- *21.6:* tạo treo CM4 bằng vòng lặp vô hạn trong ngắt; CM7 phát hiện heartbeat dừng trong ≤ 100 ms (kiểm bằng GPIO).
- *21.7:* chạy 24 giờ, ghi bộ đếm lỗi (sai khác, trùng, mất); điều kiện đạt: 0 lỗi dữ liệu.

## 9. Engineering Challenges

1. Phân tích race condition giữa hai core: thiết kế test tạo race (hai core cùng tăng một biến) và sửa bằng HSEM/atomic.
2. Cho M4 làm bootloader/giám sát update cho M7 (hoặc ngược lại).
3. So sánh hiệu năng hệ thống 1 core (M7 làm tất cả) và 2 core; chỉ ra khi nào dual-core có lợi.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích boot dual-core, ownership, cache/barrier, HSEM |
| L2 | Tự dựng IPC shared memory + HSEM chạy đúng |
| L3 | Chẩn đoán race/cache/ownership giữa hai core bằng đo |
| L4 | Kiến trúc dual-core có tài liệu, test 24 giờ, cô lập lỗi |

Yêu cầu qua module: L3 (Elective).

### Câu hỏi tự kiểm tra

1. *Vì sao shared memory giữa CM7 và CM4 phải non-cacheable (hoặc clean/invalidate)?* CM7 có D-cache, CM4 không: ghi của CM4 không làm cache CM7 vô hiệu → CM7 đọc dữ liệu cũ.
2. *Ring SPSC 16 slot chứa tối đa mấy phần tử? Vì sao?* 15; chừa 1 slot để phân biệt đầy (`next(head) == tail`) và rỗng (`head == tail`).
3. *`volatile uint32_t counter; counter++` ở hai core có an toàn không?* Không: đọc–cộng–ghi không nguyên tử, hai cập nhật có thể đè nhau; cần HSEM/atomic hợp lệ.
4. *Thứ tự đúng khi publish?* Ghi payload → DMB → cập nhật chỉ số/cờ → DSB trước khi báo bằng ngắt/HSEM.
5. *Khi nào dual-core không có lợi?* Khi hai core tranh chấp cùng bus/SRAM, hoặc công việc không tách được và IPC dày làm tốn hơn lợi ích.
6. *Làm sao biết core kia chết?* Heartbeat tăng định kỳ; không đổi trong N chu kỳ → chết; kèm watchdog chỉ nạp khi cả hai còn sống.

