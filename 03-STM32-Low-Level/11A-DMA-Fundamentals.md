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

### 3.2. DMA F446

- 2 controller: **DMA1** (APB1 peripherals) và **DMA2** (APB2 + memory-to-memory), mỗi cái 8 stream; mỗi stream chọn 1 trong 8 **channel** (request) bằng `CHSEL`.
- Bảng request cố định (RM0390 mục DMA request mapping). Ví dụ: USART2_RX = DMA1 Stream5 Channel4; USART2_TX = DMA1 Stream6 Channel4; TIM2_UP = DMA1 Stream1 Channel3; ADC1 = DMA2 Stream0 Channel0 hoặc Stream4 Channel0.
- Mỗi stream có FIFO 4 từ; có thể dùng direct mode (không FIFO).
- Chiều: peripheral→memory, memory→peripheral, memory→memory (chỉ DMA2).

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

### 3.4. Chế độ

- **Normal:** chạy hết `NDTR` rồi dừng (EN tự xóa).
- **Circular:** nạp lại `NDTR` và địa chỉ, chạy vô hạn. HTIF ở nửa buffer, TCIF ở cuối → xử lý nửa này trong khi DMA ghi nửa kia (ping-pong).
- **Double buffer:** hai buffer M0/M1, hoán đổi tự động; có cờ `CT` cho biết buffer hiện hành.

### 3.5. Quyền sở hữu buffer

Trong lúc DMA ghi, CPU không được đọc phần đang bị ghi. Quy tắc: HTIF → CPU sở hữu nửa đầu; TCIF → CPU sở hữu nửa sau. CPU phải xử lý xong nửa buffer trước khi DMA quay lại ghi vào nó (xử lý chậm → overrun, mất dữ liệu).

## 4. Deep Dive

### 4.1. Căn hàng và độ rộng dữ liệu

`PSIZE/MSIZE` (byte/halfword/word) phải khớp độ rộng thanh ghi ngoại vi (ADC DR 16 bit: halfword). Địa chỉ bộ nhớ căn theo MSIZE.

### 4.2. Mem-to-mem và FIFO

Memory-to-memory yêu cầu **FIFO bật** (direct mode không hỗ trợ). Nguồn = `PAR`, đích = `M0AR`. Thường chậm hơn `memcpy` cho khối nhỏ vì chi phí cấu hình; có lợi khi khối lớn và CPU cần làm việc khác.

### 4.3. Vùng nhớ DMA truy cập được

Trên các chip có CCM RAM (F405/407), DMA **không** truy cập được CCM; trên H7, mỗi DMA chỉ thấy một số vùng SRAM nhất định (Module 18). F446 không có CCM, nhưng luôn kiểm tra bảng bus matrix.

### 4.4. Tranh chấp bus

DMA và CPU cùng truy cập RAM/ngoại vi; DMA băng thông cao làm chậm CPU. Đặt priority stream (PL) và, nếu cần, tách buffer vào SRAM1/SRAM2 khác nhau.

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
