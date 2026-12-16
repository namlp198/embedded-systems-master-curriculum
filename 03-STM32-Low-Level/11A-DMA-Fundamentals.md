# Module 11A. DMA Fundamentals

> **Track:** Core · **Thời lượng:** ~25 giờ · **Tiên quyết:** Module 10, 11

## 0. Module Info

**Deliverable:** DMA driver register-level có API start/stop/callback; báo cáo đo throughput DMA so với `memcpy`; circular buffer không mất dữ liệu.

**Tiêu chí đạt:**
- Memory-to-memory 4 KB bằng DMA2 hoàn tất đúng; so sánh thời gian với `memcpy` bằng DWT (có số liệu).
- Timer-triggered DMA ghi bảng 64 giá trị ra GPIO BSRR tạo waveform ổn định (đo bằng logic analyzer).
- Circular buffer với half/full-transfer interrupt, chạy 10 phút, mẫu đếm tăng không mất/trùng.

Module này đặt trước ADC (Module 12) và giao tiếp (Module 13), vì cả hai cần DMA. Phần hiệu năng cao, cache và STM32H7 ở Module 18.

## 1. Learning Objectives

1. Giải thích DMA giải phóng CPU như thế nào và khi nào không có lợi.
2. Cấu hình stream/channel DMA trên F4 ở mức register.
3. Dùng normal, circular mode, half-transfer/transfer-complete interrupt.
4. Xử lý lỗi transfer; hiểu quyền sở hữu buffer giữa CPU và DMA.
5. So sánh DMA F4 (stream/channel) với DMAMUX của G4/H7.

## 2. Prerequisites

Module 10 (ngắt), Module 11 (timer; DMA request từ timer), Module 02 (ring buffer).

## 3. Core Theory

### 3.1. Vì sao DMA

Không có DMA: CPU đọc `DR` mỗi lần ngoại vi có dữ liệu → tốn chu kỳ + latency ngắt. Có DMA: bộ điều khiển DMA là một bus master khác tự chuyển dữ liệu giữa ngoại vi và RAM; CPU chỉ cấu hình và nhận ngắt khi xong (hoặc nửa chừng).

**Con số cho thấy khi nào cần DMA.** UART 115200 baud = 11.5 kB/s: ngắt từng byte tốn khoảng vài trăm chu kỳ mỗi byte nên vẫn ổn ở CPU 180 MHz, nhưng ở 3 Mbaud (300 kB/s) CPU gần như bị chiếm. ADC 1 MSPS × 2 byte = 2 MB/s: ngắt mỗi mẫu *không khả thi*; DMA vào buffer rồi ngắt mỗi nửa buffer là cách đúng. Quy tắc: DMA có lợi khi *tốc độ dữ liệu cao*, *khối lớn* hoặc *cần thời gian tất định* (không bị ngắt khác làm chậm). Không có lợi khi dữ liệu ít, ngắn (chi phí cấu hình DMA vài chục chu kỳ), hoặc cấu trúc chuyển phức tạp khó cấu hình.

**DMA không phải phép màu về băng thông bus.** DMA chia sẻ bus với CPU (Mục 4.4); khi DMA chạy mạnh CPU có thể chậm vài %–vài chục %. Nó cũng không *xử lý* dữ liệu: chỉ chép. Muốn lọc/biến đổi phải có CPU (hoặc ngoại vi như CRC, DMA2D trên chip khác).

### 3.2. DMA F446

- 2 controller: **DMA1** (APB1 peripherals) và **DMA2** (APB2 + memory-to-memory), mỗi cái 8 stream; mỗi stream chọn 1 trong 8 **channel** (request) bằng `CHSEL`.
- Bảng request cố định (RM0390 mục DMA request mapping). Ví dụ: USART2_RX = DMA1 Stream5 Channel4; USART2_TX = DMA1 Stream6 Channel4; TIM2_UP = DMA1 Stream1 Channel3; ADC1 = DMA2 Stream0 Channel0 hoặc Stream4 Channel0.
- Mỗi stream có FIFO 4 từ; có thể dùng direct mode (không FIFO).
- Chiều: peripheral→memory, memory→peripheral, memory→memory (chỉ DMA2).

**Đọc bảng request.** Mỗi *ngoại vi + sự kiện* chỉ nối được với *một số stream/channel cố định*. Ví dụ USART2_RX = DMA1 Stream5 Channel4; USART2_TX = DMA1 Stream6 Channel4; TIM2_UP = DMA1 Stream1 *hoặc* Stream7 Channel3. Ràng buộc quan trọng khi thiết kế: hai ngoại vi cần cùng một stream không chạy đồng thời. Nên *lập bảng phân bổ stream* ngay từ đầu dự án (kiểu bảng ngoại vi ở Module 08), tránh phát hiện xung đột lúc đang tích hợp. Ngoài ra, **DMA1 chỉ nối APB1/bộ nhớ; DMA2 nối được cả APB2/AHB và có mem→mem**; ADC (APB2) vì vậy dùng DMA2.

**Điều kiện để một request tới DMA.** Ngoài bật stream DMA, *ngoại vi cũng phải bật yêu cầu DMA*: USART `CR3.DMAR/DMAT`, ADC `CR2.DMA` (+ `DDS` để liên tục), TIMx `DIER.UDE/CCxDE`, SPI `CR2.RXDMAEN/TXDMAEN`. Quên bit này là lỗi hàng đầu khi "DMA không chạy". Thứ tự khuyến nghị: cấu hình stream (chưa EN) → bật ngoại vi cấp request → bật stream (`EN`) → bật ngoại vi hoạt động (ví dụ `CEN`, `ADON`) để không bỏ sót request đầu.

### 3.3. Thanh ghi stream x

| Thanh ghi | Vai trò |
|---|---|
| `SxCR` | EN, DIR, CIRC, PINC, MINC, PSIZE, MSIZE, PL, CHSEL, TCIE/HTIE/TEIE |
| `SxNDTR` | Số phần tử còn lại (giảm dần) |
| `SxPAR` | Địa chỉ ngoại vi (hoặc nguồn khi mem→mem) |
| `SxM0AR`, `SxM1AR` | Địa chỉ bộ nhớ (M1 dùng cho double buffer) |
| `SxFCR` | FIFO control |
| `LISR/HISR`, `LIFCR/HIFCR` | Cờ trạng thái và xóa cờ (streams 0–3 / 4–7) |

Cờ mỗi stream: FEIF, DMEIF, TEIF, HTIF, TCIF. Phải **xóa hết cờ** của stream trước khi bật lại (`EN`), nếu không DMA không chạy.

**`NDTR` đếm *phần tử*, không phải byte.** Kích thước chuyển thật = `NDTR × MSIZE` (hoặc `PSIZE` tùy chế độ). Buffer 512 phần tử `uint16_t` → `NDTR = 512` (1024 byte). Giá trị `NDTR` giảm sau mỗi lần chuyển; ở normal mode về 0 thì stream tự tắt, ở circular mode nạp lại. Thanh ghi này *chỉ ghi được khi stream tắt*.

**Cờ trạng thái.** Mỗi stream có 5 cờ: `FEIF` (FIFO error: tràn/cạn FIFO), `DMEIF` (direct-mode error), `TEIF` (transfer error: địa chỉ sai/bus lỗi, stream tự tắt), `HTIF` (nửa), `TCIF` (xong). Với stream 0–3 nằm trong `LISR`/`LIFCR`, stream 4–7 ở `HISR`/`HIFCR`; vị trí bit mỗi stream cách nhau 6 bit (0, 6, 16, 22 cho stream 0–3). Mặt nạ xóa mọi cờ stream 0 là `0x3D` (bit 0, 2, 3, 4, 5; bit 1 dự trữ); đoạn mã dùng `0x3F` vẫn chạy được vì ghi bit dự trữ vô hại, nhưng tốt hơn dùng mặt nạ macro (`DMA_LIFCR_CTCIF0 | ...`).

### 3.4. Chế độ

- **Normal:** chạy hết `NDTR` rồi dừng (EN tự xóa).
- **Circular:** nạp lại `NDTR` và địa chỉ, chạy vô hạn. HTIF ở nửa buffer, TCIF ở cuối → xử lý nửa này trong khi DMA ghi nửa kia (ping-pong).
- **Double buffer:** hai buffer M0/M1, hoán đổi tự động; có cờ `CT` cho biết buffer hiện hành.

**Circular mode và ping-pong, ví dụ có số.** ADC 100 kSPS, buffer `N = 512` mẫu 16 bit, circular. Mỗi nửa = 256 mẫu = **2.56 ms**. HTIF xảy ra mỗi 2.56 ms ở nửa đầu xong; CPU có tối đa 2.56 ms để xử lý 256 mẫu trước khi DMA quay lại ghi nửa đó. Nếu xử lý mất 3 ms → *overrun*: dữ liệu bị ghi đè khi đang đọc. Do đó hãy chọn `N` theo công thức: `thời gian nửa buffer ≥ (thời gian xử lý tồi nhất + jitter ngắt)` với biên ≥ 2×.

**Nhận UART độ dài bất định.** Circular mode với buffer cố định nhưng gói tin ngắn hơn: dùng ngắt **IDLE** của USART (xảy ra khi đường truyền im một khung): trong ISR đọc `NDTR` để biết đã nhận bao nhiêu byte kể từ lần trước (`write_idx = N − NDTR`), xử lý đoạn từ `read_idx` tới `write_idx` (có xử lý vòng). Kết hợp HT/TC để không bỏ lỡ khi gói tin dài hơn nửa buffer. Đây là mẫu phổ biến nhất cho UART RX bằng DMA.

**Double-buffer mode.** Hai địa chỉ `M0AR`/`M1AR`; phần cứng đổi qua lại sau mỗi `TC`; cờ `CT` cho biết buffer đang dùng; CPU được phép đổi địa chỉ của buffer *không hoạt động* (bất kỳ lúc nào) để có buffer động; ưu điểm so với circular nửa buffer là hai buffer có thể ở hai vùng RAM khác nhau và mỗi buffer có thể có kích thước tùy ý đến 65535 phần tử.

### 3.5. Quyền sở hữu buffer

Trong lúc DMA ghi, CPU không được đọc phần đang bị ghi. Quy tắc: HTIF → CPU sở hữu nửa đầu; TCIF → CPU sở hữu nửa sau. CPU phải xử lý xong nửa buffer trước khi DMA quay lại ghi vào nó (xử lý chậm → overrun, mất dữ liệu).

**Cách chứng minh và kiểm tra overrun.** Một biến đếm `pending`: HT/TC ISR tăng; hàm xử lý giảm; nếu `pending > 1` thì CPU xử lý chậm hơn DMA ghi và đã bỏ lỡ một nửa buffer; ghi lỗi (Thử thách 2). Cũng có thể giữ `lost_blocks = events_isr − events_processed`. Ở sản phẩm, luôn có số đếm này vì lỗi chỉ lộ ở tải nặng.

**Cache (chip có D-cache như F7/H7).** DMA ghi trực tiếp vào RAM, bỏ qua cache CPU; nếu dữ liệu cũ nằm trong cache, CPU thấy dữ liệu cũ (cần *invalidate* trước khi đọc), và dữ liệu CPU ghi (cần gửi bằng DMA) có thể còn nằm trong cache chưa ghi ra RAM (cần *clean* trước khi bật DMA). F446 không có D-cache nên không gặp, nhưng code muốn portable lên H7 cần các lệnh này (Module 18): căn buffer DMA theo 32 byte (một dòng cache).

## 4. Deep Dive

### 4.1. Căn hàng và độ rộng dữ liệu

`PSIZE/MSIZE` (byte/halfword/word) phải khớp độ rộng thanh ghi ngoại vi (ADC DR 16 bit: halfword). Địa chỉ bộ nhớ căn theo MSIZE.

### 4.2. Mem-to-mem và FIFO

Memory-to-memory yêu cầu **FIFO bật** (direct mode không hỗ trợ). Nguồn = `PAR`, đích = `M0AR`. Thường chậm hơn `memcpy` cho khối nhỏ vì chi phí cấu hình; có lợi khi khối lớn và CPU cần làm việc khác.

**Bốn tham số quyết định thành công của mem→mem.** (1) Độ rộng: `PSIZE = MSIZE = 32 bit` cho tốc độ tối đa; địa chỉ căn 4. (2) FIFO bật với ngưỡng (ở mã mẫu: `FTH = 3` = đầy 4 từ). (3) Không dùng `CIRC` và `DMDIS` bắt buộc = 1 (tắt direct mode, vì m2m không có direct mode). (4) Địa chỉ nguồn/đích *đều phải* DMA2 truy cập được. Bất kỳ cấu hình sai nào cũng cho `TEIF`/`FEIF`: kiểm cờ sau khi chạy.

**Khi nào mem→mem đáng dùng?** Chi phí cấu hình khoảng vài chục đến một trăm chu kỳ; với 1024 từ (4 KiB) DMA thường thắng ở số chu kỳ CPU *bị chiếm* (gần 0 trong lúc DMA chạy), nhưng không nhất thiết thắng về thời gian *hoàn thành* so với `memcpy` tối ưu. Đo bằng DWT (Lab 11A.1) ở ba kích thước và đưa ngưỡng vào bảng; đừng kết luận trước khi đo.

### 4.3. Vùng nhớ DMA truy cập được

Trên các chip có CCM RAM (F405/407), DMA **không** truy cập được CCM; trên H7, mỗi DMA chỉ thấy một số vùng SRAM nhất định (Module 18). F446 không có CCM, nhưng luôn kiểm tra bảng bus matrix.

### 4.4. Tranh chấp bus

DMA và CPU cùng truy cập RAM/ngoại vi; DMA băng thông cao làm chậm CPU. Đặt priority stream (PL) và, nếu cần, tách buffer vào SRAM1/SRAM2 khác nhau.

**Thứ tự ưu tiên stream.** `CR.PL` (4 mức) quyết định stream nào thắng khi nhiều stream cùng đòi một master; cùng PL thì stream số nhỏ thắng. Ví dụ UART RX (dữ liệu không thể chờ) nên PL cao hơn mem→mem bulk. Nếu dữ liệu của ngoại vi tốc độ cao (ADC 1 MSPS) bị tụt khi có DMA khác chiếm bus, tăng PL hoặc đổi sang DMA khác.

### 4.5. DMAMUX (G4/H7)

Mọi request qua bộ ghép kênh DMAMUX → có thể gán bất kỳ request cho bất kỳ channel; thêm request generator và synchronization. Code F4 không portable sang G4/H7 ở phần cấu hình.

## 5. STM32 Implementation

Driver DMA tổng quát:

```c
typedef void (*dma_cb_t)(void *ctx, uint32_t flags);   // flags: DMA_HT | DMA_TC | DMA_TE

typedef struct {
    DMA_Stream_TypeDef *stream; uint8_t channel;
    uint32_t periph, mem; uint16_t count;
    uint8_t dir, psize, msize, circular, pinc, minc, prio;
    dma_cb_t cb; void *ctx;
} dma_cfg_t;

int  dma_start(const dma_cfg_t *c);
void dma_stop(DMA_Stream_TypeDef *s);
uint16_t dma_remaining(DMA_Stream_TypeDef *s);   // NDTR → dùng để tính vị trí ghi hiện tại
```

## 6. Register-level Implementation

Memory-to-memory bằng DMA2 Stream0 (copy 1024 từ):

```c
RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;
DMA2_Stream0->CR &= ~DMA_SxCR_EN; while (DMA2_Stream0->CR & DMA_SxCR_EN) { }
DMA2->LIFCR = 0x3Fu;                                      // xóa mọi cờ stream 0
DMA2_Stream0->PAR  = (uint32_t)src;
DMA2_Stream0->M0AR = (uint32_t)dst;
DMA2_Stream0->NDTR = 1024;
DMA2_Stream0->FCR  = DMA_SxFCR_DMDIS | (3u << DMA_SxFCR_FTH_Pos);   // FIFO bật, ngưỡng đầy
DMA2_Stream0->CR   = (2u << DMA_SxCR_DIR_Pos)             // memory-to-memory
                   | DMA_SxCR_PINC | DMA_SxCR_MINC
                   | (2u << DMA_SxCR_PSIZE_Pos) | (2u << DMA_SxCR_MSIZE_Pos)   // 32 bit
                   | DMA_SxCR_TCIE;
DMA2_Stream0->CR |= DMA_SxCR_EN;
```

Timer trigger DMA ghi BSRR (tạo waveform): `TIM2->DIER |= TIM_DIER_UDE;` rồi DMA1 Stream1 Channel3, `PAR = &GPIOB->BSRR`, `MINC`, `DIR = mem→periph`, `CIRC`, `PSIZE = MSIZE = 32 bit`. Bảng waveform: mỗi phần tử là giá trị BSRR (set bit n hoặc reset bit n+16).

Circular + half/full interrupt:

```c
void DMA1_Stream5_IRQHandler(void)
{
    uint32_t hisr = DMA1->HISR;
    if (hisr & DMA_HISR_HTIF5) { DMA1->HIFCR = DMA_HIFCR_CHTIF5; process(&buf[0],          N/2); }
    if (hisr & DMA_HISR_TCIF5) { DMA1->HIFCR = DMA_HIFCR_CTCIF5; process(&buf[N/2],        N/2); }
    if (hisr & DMA_HISR_TEIF5) { DMA1->HIFCR = DMA_HIFCR_CTEIF5; dma_error_count++; }
}
```

Vị trí ghi hiện tại: `write_idx = N - DMA1_Stream5->NDTR`.

**Giải thích waveform bằng timer + DMA.** Mỗi UEV của TIM2 phát một request, DMA ghi *một* giá trị từ bảng vào `GPIOB->BSRR` (và tăng con trỏ bộ nhớ). Mẫu bảng: `{1<<0, 1<<16, 1<<1, 1<<17, ...}`: bit thấp đặt chân, bit +16 xóa chân. Tần số cập nhật bằng tần số UEV, có thể lên tới hàng MHz mà không dùng CPU; jitter nhỏ (vài chu kỳ bus) so với ISR. Ứng dụng: sinh xung PWM bit-banged nhiều kênh, giao thức đặc thù (ví dụ điều khiển LED WS2812 với chu kỳ 1.25 µs là bài toán kinh điển cho cách này). Nhớ rằng *nếu dùng circular* bảng được phát lặp lại vô hạn; dừng bằng cách xóa `EN`.

## 7. HAL/LL Comparison

HAL: `HAL_DMA_Start_IT`, `HAL_DMA_RegisterCallback`; handle `DMA_HandleTypeDef`. LL: `LL_DMA_*` theo stream. So sánh: HAL dùng `HAL_DMA_IRQHandler` và các callback `XferHalfCpltCallback`/`XferCpltCallback`; đo độ trễ từ cờ HTIF đến callback so với ISR tự viết.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 11A.1 | Mem-to-mem DMA2 vs `memcpy` (256 B, 4 KB, 64 KB) | Bảng chu kỳ DWT; xác định ngưỡng DMA có lợi |
| 11A.2 | Timer → DMA → GPIO BSRR phát waveform | Waveform đúng mẫu, jitter đo được |
| 11A.3 | Circular buffer + half/full interrupt (ví dụ UART2 RX) | 10 phút, mẫu đếm tăng không mất/trùng |
| 11A.4 | Gây transfer error (địa chỉ không hợp lệ) | TEIF được phát hiện, DMA dừng, driver báo lỗi |
| 11A.5 | Đo ảnh hưởng của DMA băng thông cao lên tốc độ CPU | CPU chạy chậm hơn bao nhiêu %, giải thích |

**Gợi ý thực hiện từng lab:**

- *11A.1:* đo bằng `DWT->CYCCNT` trước `memcpy`/sau khi cờ `TCIF` bật (polling); đo cả *thời gian CPU rảnh* (cho CPU chạy vòng đếm trong lúc DMA chạy: số vòng đếm đạt được so với khi `memcpy`).
- *11A.2:* bảng 8 phần tử `uint32_t` BSRR, `CIRC`, `MINC`, `PSIZE = MSIZE = 32`; kiểm bằng logic analyzer tại 1 MHz và đo jitter.
- *11A.3:* gắn một chương trình (hoặc dùng chân TX/RX nối vòng) gửi byte đếm tăng 0..255; CPU kiểm tra liên tục `last + 1 == current`; chạy 10 phút và in số lần lệch.
- *11A.4:* đặt `M0AR` vào địa chỉ không ánh xạ (ví dụ `0x30000000`, nhớ không dùng trên chip khác) để sinh `TEIF`; kiểm `EN` tự xóa và driver trả lỗi.
- *11A.5:* chạy DMA mem→mem liên tục trong lúc CPU đếm vòng lặp cố định bằng DWT; so số chu kỳ/vòng khi có và không có DMA.

## 9. Engineering Challenges

1. Viết driver DMA có API độc lập chip, mock được để test logic callback trên host.
2. Mô phỏng overrun (xử lý nửa buffer chậm) và thêm cơ chế phát hiện (đếm số lần HTIF/TCIF chưa xử lý).
3. Port cấu hình DMA sang G474 (DMAMUX) và ghi lại phần phải viết lại.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích stream/channel, circular, HT/TC, quyền sở hữu buffer |
| L2 | Tự cấu hình DMA register-level cho mem→mem, periph→mem, mem→periph |
| L3 | Tìm nguyên nhân DMA không chạy (quên xóa cờ, sai channel, sai độ rộng) |
| L4 | Driver DMA có API, test, tài liệu, dùng trong Module 12–13 |

Yêu cầu qua module: L4 (module trọng tâm).

### Câu hỏi tự kiểm tra

1. *ADC 100 kSPS, buffer 1024 mẫu, circular. Bao lâu một lần HTIF?* 5.12 ms (nửa = 512 mẫu).
2. *`NDTR` của buffer `uint16_t buf[300]` cho ADC?* 300 (đếm phần tử).
3. *DMA không chạy dù đã `EN`. Ba nguyên nhân thường gặp?* Chưa xóa cờ cũ; ngoại vi chưa bật yêu cầu DMA; sai stream/channel hoặc độ rộng.
4. *Vì sao mem→mem phải dùng DMA2?* DMA1 không có đường nối đến mọi vùng AHB và không hỗ trợ mem→mem trên F4.
5. *Nhận UART độ dài bất kỳ: dùng cơ chế nào?* DMA circular + ngắt IDLE.
6. *Chip có D-cache, DMA ghi vào buffer. CPU cần làm gì trước khi đọc?* Invalidate cache cho vùng buffer.

