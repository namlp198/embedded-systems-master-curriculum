# Module 18. High-Performance & Low-Power Embedded Systems

> **Track:** Advanced · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 07, 11A, 17

## 0. Module Info

**Deliverable:** pipeline thu dữ liệu trên STM32H7 không lỗi cache (kiểm chứng bằng pattern test); báo cáo dòng tiêu thụ ở từng power mode, đối chiếu datasheet.

**Tiêu chí đạt:**
- ADC + DMA + double buffering trên H755 liên tục 10 phút, mẫu đếm tăng không mất/trùng, **với D-cache bật**.
- Buffer DMA đặt đúng vùng nhớ mà DMA truy cập được; MPU/cache được cấu hình có chủ đích (ghi lại lý do).
- Đo dòng ở Run, Sleep, Stop, Standby; thiết bị đọc cảm biến mỗi 10 s có tuổi thọ pin ước tính kèm phép tính.

> DMA cơ bản đã học ở Module 11A. Module này tập trung vào hiệu năng, hệ thống có cache và công suất.

## 1. Learning Objectives

1. Thiết kế pipeline dữ liệu tốc độ cao zero-copy, double-buffer.
2. Xử lý cache coherency (clean/invalidate), MPU (non-cacheable), căn hàng.
3. Hiểu kiến trúc bộ nhớ và bus của STM32H7 (domain D1/D2/D3, AXI/AHB, TCM).
4. Phân tích băng thông và profile hiệu năng.
5. Thiết kế firmware low-power và đo dòng thực.

## 2. Prerequisites

Module 07 (memory/linker), Module 11A (DMA), Module 17 (RTOS, tickless).

## 3. Core Theory

### A. Hiệu năng cao

**Double buffering:** DMA ghi buffer A trong khi CPU xử lý B; hoán đổi khi xong. Dùng chế độ double-buffer của DMA hoặc ping-pong bằng HT/TC.

**Cache (Cortex-M7):** I-cache và D-cache (16 KB mỗi cái trên H7, dòng cache 32 byte). DMA ghi thẳng RAM, **không qua cache** → CPU có thể đọc dữ liệu cũ trong cache.

| Tình huống | Hành động |
|---|---|
| DMA **ghi** buffer, CPU **đọc** | `SCB_InvalidateDCache_by_Addr(buf, len)` **trước** khi đọc |
| CPU **ghi** buffer, DMA **đọc** | `SCB_CleanDCache_by_Addr(buf, len)` **trước** khi kích DMA |
| Vùng chia sẻ thường xuyên | Đặt vào vùng **non-cacheable** bằng MPU (hoặc dùng TCM/ SRAM không cache) |

Địa chỉ và độ dài phải **căn 32 byte** (dòng cache), nếu không invalidate có thể xóa dữ liệu lân cận (hỏng biến kề buffer). Dùng `__attribute__((aligned(32)))` và kích thước bội 32.

**MPU:** cấu hình vùng (địa chỉ, kích thước lũy thừa 2, quyền, thuộc tính cacheable/bufferable/shareable, XN). Vùng buffer DMA/descriptor Ethernet thường đặt non-cacheable (`TEX=1, C=0, B=0`, hoặc Device/Strongly-ordered).

**Memory barrier:** `__DSB()` đảm bảo ghi đã hoàn tất trước lệnh tiếp; `__ISB()` xả pipeline; `__DMB()` thứ tự truy cập. Cần khi cấu hình MPU/VTOR, hoặc ghi thanh ghi rồi kích DMA.

### B. STM32H7 (H743/H755)

| Domain | Bộ nhớ chính | Ghi chú |
|---|---|---|
| D1 (AXI) | AXI SRAM 512 KB, Flash, QSPI, FMC | CPU M7 truy cập nhanh; DMA2D, MDMA, SDMMC1 |
| D2 (AHB) | SRAM1/2/3 (128 + 128 + 32 KB) | DMA1/DMA2/ETH/USB đặt buffer ở đây |
| D3 (AHB) | SRAM4 64 KB, backup SRAM | BDMA (cho SPI6, I2C4, ADC3, LPUART) |
| Core | DTCM 128 KB, ITCM 64 KB | Nhanh nhất (0 wait state); **DMA1/2 không truy cập DTCM**, MDMA thì có |

Khả năng truy cập của DMA (kiểm tra lại bảng "bus matrix / DMA accessibility" trong RM0399 cho chip cụ thể): DMA1/DMA2 truy cập được AXI SRAM và SRAM1–4 nhưng **không** truy cập DTCM/ITCM; BDMA chỉ thấy SRAM4, backup SRAM và ngoại vi D3; MDMA truy cập hầu hết bộ nhớ kể cả TCM. Đặt buffer sai vùng → DMA báo lỗi hoặc không chạy. Dùng linker section riêng (`.dma_buf` ở SRAM1/2) và MPU non-cacheable.

DMAMUX trên H7 ghép request cho DMA1/2/BDMA; MDMA có chế độ linked-list.

**Bandwidth analysis:** `băng thông yêu cầu = fs · số kênh · byte/mẫu`; so với băng thông bus/DMA (ví dụ SPI 50 Mbit/s ≈ 6 MB/s). Tính margin 30–50%.

### C. Low-power

- **Công suất:** `P = V·I`; CMOS: động (∝ C·V²·f) + tĩnh (rò, tăng theo nhiệt độ). Giảm: hạ tần số/điện áp khi nhàn rỗi, tắt clock peripheral, ngủ nhiều nhất có thể.
- **Power mode F4/H7:**

| Mode | Ý nghĩa |
|---|---|
| Run | Bình thường |
| Sleep | Tắt clock CPU, ngoại vi chạy; thoát bằng bất kỳ ngắt |
| Stop | Tắt clock hầu hết, giữ SRAM/thanh ghi; thoát bằng EXTI/RTC |
| Standby | Gần như tắt hết, mất SRAM (trừ backup); thoát bằng WKUP/RTC/reset |

- **Nguồn đánh thức:** EXTI, RTC alarm/wakeup, LPTIM, LPUART (L4/U5).
- Đưa GPIO không dùng về **analog**; tắt clock ngoại vi; giảm tần số; tắt PLL khi ngủ.
- **FreeRTOS tickless idle:** tắt SysTick và đưa CPU vào Stop/Sleep đến sự kiện kế, bù tick khi thức.
- **Đo dòng:** ampe kế (µA), shunt + oscilloscope (dòng xung), hoặc Power Profiler (Nordic PPK2, ST X-NUCLEO-LPM01A); dùng jumper IDD trên Nucleo. Dòng trung bình = `Σ(I_i·t_i)/T`.
- **Ước lượng pin:** `thời_gian = dung_lượng / dòng_TB` (trừ tự xả và hiệu suất).

## 4. Deep Dive

### 4.1. Chu trình chuẩn của thiết bị đo chạy pin

```
Ngủ Stop (RTC báo) → thức (clock HSI nhanh) → bật cảm biến → đọc → xử lý → gửi (nếu cần) → tắt tất cả → ngủ
```

Dòng trung bình bị chi phối bởi **thời gian thức × dòng thức** nhiều hơn dòng ngủ; tối ưu thời gian thức (đo bằng GPIO/logic analyzer, giữ ngắn nhất).

### 4.2. Debug và low-power

Debugger giữ clock debug → đo dòng sai. Tắt debug khi đo (`DBGMCU->CR` = 0) hoặc rút ST-LINK ra khỏi nguồn.

### 4.3. Profiling hiệu năng

DWT CYCCNT, bộ đếm event (`CPI`, `LSU`, `FOLD`) trên M7; công cụ SystemView/Tracealyzer. Đo: CPU load, thời gian ISR, băng thông DMA thực.

## 5. STM32 Implementation

- ADC1/2 trên H755 (M7) + DMA1 Stream0 + DMAMUX; buffer ở SRAM1 (D2), non-cacheable qua MPU.
- Cấu hình MPU vùng SRAM1 (32 KB đầu): `Normal, non-cacheable`.
- Xử lý bằng M7, in kết quả qua UART3 (VCP của Nucleo-H755).
- Low-power: dùng F446 hoặc H755 (Stop mode D1/D2), RTC wake-up 10 s.

## 6. Register-level Implementation

MPU: đặt vùng 32 KB non-cacheable tại 0x30000000:

```c
MPU->CTRL = 0;                                         // tắt trước khi cấu hình
MPU->RNR  = 0;
MPU->RBAR = 0x30000000u;
MPU->RASR = (1u << MPU_RASR_XN_Pos)                    // không thực thi
          | (3u << MPU_RASR_AP_Pos)                    // full access
          | (1u << MPU_RASR_TEX_Pos)                   // Normal, non-cacheable
          | (14u << MPU_RASR_SIZE_Pos)                 // size = 2^(14+1) = 32 KB
          | MPU_RASR_ENABLE_Msk;
MPU->CTRL = MPU_CTRL_PRIVDEFENA_Msk | MPU_CTRL_ENABLE_Msk;
__DSB(); __ISB();
SCB_EnableICache(); SCB_EnableDCache();
```

Xử lý buffer có cache (nếu **không** dùng MPU non-cacheable):

```c
static uint16_t adc_buf[2][1024] __attribute__((aligned(32), section(".dma_buf")));
void on_half(void) { SCB_InvalidateDCache_by_Addr((uint32_t *)adc_buf[0], sizeof adc_buf[0]); process(adc_buf[0]); }
```

Vào Stop mode (F4, regulator chế độ thấp):

```c
SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
PWR->CR  |= PWR_CR_LPDS;               // regulator low-power trong Stop
PWR->CR  &= ~PWR_CR_PDDS;              // Stop thay vì Standby
__WFI();
/* sau khi thức: cấu hình lại clock (hệ thống quay về HSI) */
clock_180mhz();
```

## 7. HAL/LL Comparison

`HAL_PWR_EnterSTOPMode`, `HAL_PWREx_EnterSTOP2Mode`; HAL cache: `SCB_*` từ CMSIS, MPU: `HAL_MPU_ConfigRegion`. So sánh dòng tiêu thụ khi dùng HAL tick (SysTick 1 ms) làm thức mỗi ms với bản tắt tick. CubeMX có ví dụ low-power; đo thực tế khác ví dụ.

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 18.1 | ADC + DMA + circular buffer (H755) | 10 phút không mất mẫu |
| 18.2 | Double-buffered acquisition, đo CPU load | Bảng CPU load theo tần số lấy mẫu |
| 18.3 | Gây lỗi cache có chủ đích (bỏ invalidate) rồi sửa | Chứng minh dữ liệu cũ, rồi hết sau sửa |
| 18.4 | MPU non-cacheable cho buffer DMA | So sánh tốc độ với cache + invalidate |
| 18.5 | SPI DMA tốc độ cao (đọc ADC ngoài/flash) | Throughput ≥ 80% lý thuyết |
| 18.6 | Đo dòng Run/Sleep/Stop/Standby | Bảng số, đối chiếu datasheet |
| 18.7 | Thiết bị đọc cảm biến 10 s, ngủ Stop | Dòng TB, tuổi thọ pin ước tính |
| 18.8 | FreeRTOS tickless idle | So sánh dòng trước/sau |

## 9. Engineering Challenges

1. Xây pipeline zero-copy ADC → xử lý (FIR) → UART/Ethernet mà không sao chép dữ liệu; chứng minh bằng đếm `memcpy`.
2. Dùng DTCM/ITCM cho vòng điều khiển; đo cải thiện latency/jitter so với AXI SRAM/Flash.
3. Tối ưu thời gian thức để đạt dòng TB ≤ 20 µA tại chu kỳ 10 s (nếu phần cứng cho phép); phân tích từng đóng góp.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích cache coherency, domain H7, các power mode |
| L2 | Tự dựng pipeline DMA có cache đúng; tự cấu hình MPU |
| L3 | Chẩn đoán lỗi cache/DMA, đo và giải thích dòng tiêu thụ |
| L4 | Pipeline và firmware low-power có số liệu, tài liệu, test |

Yêu cầu qua module: L3.
