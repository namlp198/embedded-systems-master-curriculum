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

**Ví dụ cỡ buffer và thời hạn xử lý.** ADC 200 kSPS, 16 bit, buffer ping-pong mỗi nửa 2048 mẫu → mỗi nửa mất `2048/200k = 10.24 ms` để DMA lấp đầy. CPU phải xử lý xong nửa kia (FIR, FFT...) trong < 10.24 ms *kể cả khi* có ngắt và DMA khác tranh bus; giữ biên 2×, tức mục tiêu < 5 ms. Nếu nửa buffer lớn hơn thì độ trễ đầu ra lớn hơn: chọn kích thước dựa trên *độ trễ chấp nhận được*, không chỉ hiệu suất.

**Vì sao cache gây lỗi "ma".** D-cache giữ bản sao dòng 32 byte của RAM. Hai hướng sai: (1) *DMA ghi, CPU đọc:* CPU đọc từ cache dòng cũ → thấy dữ liệu cũ. Sửa: `SCB_InvalidateDCache_by_Addr` *sau* khi DMA báo xong, *trước* khi CPU đọc. (2) *CPU ghi, DMA đọc:* dữ liệu mới còn nằm trong cache chưa ghi ra RAM → DMA gửi dữ liệu cũ. Sửa: `SCB_CleanDCache_by_Addr` *trước* khi kích DMA. Bẫy thứ ba, tinh vi: nếu CPU *đã ghi* vào vùng buffer nhận (dòng bị "dirty"), rồi DMA ghi dữ liệu mới, sau đó dòng dirty bị đẩy ra RAM do thay thế cache sẽ *ghi đè dữ liệu DMA bằng dữ liệu cũ*. Do đó trước khi bật DMA nhận, dùng *clean + invalidate* (hoặc chỉ invalidate nếu chắc chắn CPU chưa ghi), và căn buffer theo 32 byte để dòng không chứa biến khác. Đã tính: buffer 2 KiB = 64 dòng; cost invalidate tỷ lệ số dòng (vài chục chu kỳ mỗi dòng, đo bằng DWT).

**Chọn: invalidate hay non-cacheable?** Invalidate/clean: giữ lợi ích cache khi CPU xử lý dữ liệu nhiều lần, nhưng dễ quên và cần căn lề. Vùng non-cacheable: đơn giản hơn nhưng *mọi* truy cập CPU đều chậm (đi thẳng RAM); phù hợp cho descriptor Ethernet và buffer nhỏ. Quy tắc: buffer lớn CPU đọc nhiều lần → cache + invalidate; descriptor/biến điều khiển nhỏ chia sẻ → non-cacheable. Luôn kiểm chứng bằng Lab 18.3 (bỏ invalidate và xem lỗi).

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

**Đọc bảng domain như bản đồ đường đi dữ liệu.** Một đường dữ liệu đi qua nhiều domain sẽ qua nhiều cầu, mỗi cầu thêm độ trễ và có thể là nút cổ chai. Ví dụ: ADC1 (D2, AHB) → DMA1 (D2) → SRAM1 (D2): *toàn bộ trong D2*, không đi qua D1, nên không tranh chấp với CPU ở AXI SRAM. Ngược lại, nếu buffer đặt ở AXI SRAM (D1) thì DMA D2 phải qua cầu AHB→AXI. Chọn vùng nhớ theo *ngoại vi nguồn và DMA*, không chỉ theo dung lượng. Ví dụ ADC3/SPI6/I2C4 ở D3 dùng BDMA và SRAM4. `DTCM` nhanh nhất cho CPU (vòng điều khiển, stack ngắt) nhưng DMA1/2 không thấy; muốn DMA vào DTCM phải dùng MDMA hoặc chép từ SRAM.

**Phân tích băng thông, ví dụ.** SPI 50 Mbit/s = 6.25 MB/s (lý thuyết, chưa tính overhead CS và khoảng nghỉ). Thu 4 kênh × 100 kSPS × 2 byte = 800 kB/s = **12.8%** băng thông SPI: dư biên. Thu 4 kênh × 1 MSPS × 2 byte = 8 MB/s > 6.25 MB/s: *không đủ* dù code hoàn hảo; phải tăng tốc SPI hoặc giảm tốc độ lấy mẫu hoặc dùng bus rộng hơn (QSPI/FMC). Làm phép tính này *trước* khi chọn linh kiện; lab 18.5 yêu cầu throughput ≥ 80% lý thuyết nên cần đo overhead thật.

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

**Số liệu minh họa về công suất động.** `P_dyn ∝ C·V²·f`. Giảm điện áp lõi từ 1.2 V xuống 1.0 V (nếu chip hỗ trợ ở tần số thấp hơn) giảm công suất động còn `(1.0/1.2)² = 69%`; 0.9 V còn 56%. Hạ *chỉ* tần số thì công suất giảm tuyến tính nhưng thời gian làm xong cũng tăng tuyến tính nên năng lượng cho một tác vụ gần như không đổi (phần động); lợi thực sự đến từ hạ *điện áp* hoặc từ việc *ngủ sớm hơn* (race-to-sleep) khi dòng tĩnh/ngủ nhỏ. Vì vậy chiến lược thông thường: chạy nhanh, xong rồi ngủ ngay, chứ không chạy chậm kéo dài.

**Chọn mode ngủ, bảng đánh đổi.** *Sleep:* thức dậy ngay (vài chu kỳ), ngoại vi còn chạy, tiết kiệm vừa. *Stop:* dòng cỡ µA đến vài trăm µA (tùy dòng chip/regulator; kiểm datasheet), thức dậy mất thời gian khởi động clock (HSI vài µs; PLL phải bật lại); RAM/thanh ghi giữ nguyên nên *tiếp tục* chương trình. *Standby:* dòng thấp nhất, mất RAM, thức dậy như reset (khởi động lại từ đầu, chỉ còn backup SRAM/RTC). Quy tắc chọn: thời gian ngủ ngắn (< vài ms) → Sleep; dài hơn nhưng phải giữ trạng thái → Stop; rất dài và có thể khởi động lại → Standby. Phải cộng *năng lượng thức dậy* (bật clock, ổn định cảm biến) vào ngân sách.

## 4. Deep Dive

### 4.1. Chu trình chuẩn của thiết bị đo chạy pin

```
Ngủ Stop (RTC báo) → thức (clock HSI nhanh) → bật cảm biến → đọc → xử lý → gửi (nếu cần) → tắt tất cả → ngủ
```

Dòng trung bình bị chi phối bởi **thời gian thức × dòng thức** nhiều hơn dòng ngủ; tối ưu thời gian thức (đo bằng GPIO/logic analyzer, giữ ngắn nhất).

**Ngân sách năng lượng, ví dụ đã tính.** Chu kỳ 10 s; ngủ Stop ở 2 µA (giả sử); thức `t_w` ở 20 mA. Dòng trung bình `I_avg = (I_w·t_w + I_s·(T − t_w))/T`: `t_w = 5 ms` → **12 µA**; `20 ms` → 42 µA; `50 ms` → 102 µA. Pin CR2032 220 mAh (chỉ minh họa, thực tế dung lượng giảm khi dòng xung lớn và nội trở cao) cho `220 mAh/12 µA ≈ 764 ngày` ở 5 ms nhưng chỉ ≈ 90 ngày ở 50 ms: *thời gian thức quyết định*. Mục tiêu "TB ≤ 20 µA ở chu kỳ 10 s" với 15 mA khi thức, 2 µA khi ngủ cho `t_w ≤ 12 ms` (đã tính). Mỗi mili-giây tiết kiệm lúc thức đáng giá hơn nhiều so với giảm vài µA dòng ngủ. Cách làm: dùng GPIO đánh dấu từng pha (cảm biến ổn định, ADC, xử lý, TX) và đo bằng PPK2/oscilloscope để thấy pha nào chiếm năng lượng.

**Cách đo dòng đúng.** Đặt ampe kế/PPK2 nối tiếp *tại jumper IDD* (bỏ jumper); tắt ST-LINK nguồn cấp phần MCU nếu có thể (nối nguồn ngoài); đặt `DBGMCU->CR = 0` hoặc rút debugger; thay LED/phụ kiện có dòng nền. Sai lầm hay gặp: để chân GPIO nổi hoặc nối pull-up ở mức thấp gây dòng rò, để LED bật, hoặc để cảm biến tiếp tục chạy. Kiểm tra bằng cách *tắt từng thành phần một* và quan sát dòng.

### 4.2. Debug và low-power

Debugger giữ clock debug → đo dòng sai. Tắt debug khi đo (`DBGMCU->CR` = 0) hoặc rút ST-LINK ra khỏi nguồn.

**Đảm bảo thức dậy xong mới hoạt động.** Sau Stop, F4 quay về HSI 16 MHz: phải cấu hình lại PLL (như `clock_180mhz()` ở Mục 6), mất vài trăm µs. Nếu không cần 180 MHz thì chạy tiếp bằng HSI để tiết kiệm thời gian/năng lượng. Peripheral có thể cần khởi tạo lại; thanh ghi SysTick giữ nguyên nhưng tick bị dừng. Với FreeRTOS tickless idle, kernel tính thời gian ngủ (`expected idle time`) và đặt lại tick khi thức; cẩn thận ngắt phải đánh thức đúng (EXTI/RTC) và `configPRE_SLEEP_PROCESSING`/`configPOST_SLEEP_PROCESSING` để tắt/bật clock.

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

**Gợi ý thực hiện từng lab:**

- *18.1–18.2:* H755 chạy core M7 chính; bật clock D2 SRAM (`RCC->AHB2ENR`) trước khi dùng SRAM1/2; ghi nhật ký `NDTR` để thấy vị trí DMA. CPU load = `thời gian xử lý / thời gian một nửa buffer`.
- *18.3:* thử trước khi bật cache để biết hành vi đúng; bật D-cache rồi bỏ `Invalidate`; dùng một mẫu xác định (đếm tăng) để thấy giá trị cũ/lỗi.
- *18.4:* so sánh cùng khối xử lý với (a) cache + invalidate và (b) non-cacheable; đo chu kỳ bằng DWT; ghi kích thước buffer.
- *18.6:* đo ít nhất 30 giây mỗi mode; ghi điều kiện (nhiệt độ, VDD, tần số, ngoại vi bật); đối chiếu với bảng datasheet (ở điều kiện tương đương) và giải thích chênh lệch.
- *18.7–18.8:* ghi lại đồ thị dòng (PPK2/oscilloscope + shunt); tính `I_avg` bằng công thức ở Mục 4.1 và so với đo.
- *Lưu ý:* các lab 18.1–18.5 trên H755 cần phần cứng mà NUCLEO-F446RE không có; có thể chuyển phần Low-power (18.6–18.8) sang F446.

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

### Câu hỏi tự kiểm tra

1. *DMA ghi vào buffer, CPU đọc thấy dữ liệu cũ. Nguyên nhân và cách sửa?* D-cache giữ bản cũ; invalidate vùng đó (căn 32 byte) trước khi đọc, hoặc đặt buffer non-cacheable.
2. *Buffer DMA 1000 byte không căn 32 byte, invalidate gây hỏng biến kề. Vì sao?* Invalidate xóa cả dòng 32 byte chứa các byte ngoài buffer (có thể là dữ liệu CPU chưa ghi ra RAM).
3. *`T = 10 s`, ngủ 2 µA, thức 15 mA trong 8 ms: `I_avg`?* `(15e-3·8e-3 + 2e-6·9.992)/10 ≈ 12 µA + 2 µA ≈ 14 µA`.
4. *Buffer SPI4 cần đặt ở đâu trên H7 để DMA1 truy cập?* SRAM1–3 (D2) hoặc AXI SRAM, không phải DTCM.
5. *Vì sao đo dòng khi đang debug sai?* Debugger giữ clock debug, nên MCU không thật sự ngủ.
6. *Race-to-sleep nghĩa là gì?* Chạy nhanh để xong sớm rồi ngủ sâu, vì năng lượng động cho tác vụ gần như không đổi theo tần số, còn ngủ tiết kiệm phần tĩnh.

