# Module 22. Embedded Debugging & Testing

> **Track:** Core · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 00, 10, 17

## 0. Module Info

**Deliverable:** CI pipeline cho repo chương trình học; báo cáo phân tích 3 lỗi có chủ đích (HardFault, stack overflow, memory corruption); test tự động trên target.

**Tiêu chí đạt:**
- CI (GitHub Actions/GitLab CI) build firmware trong Docker, chạy unit test host, static analysis, kiểm tra kích thước; **chặn merge** khi lỗi.
- Từ dump lỗi tìm ra dòng code gây HardFault, stack overflow, và ghi đè bộ nhớ (bằng watchpoint/canary), mỗi lỗi có báo cáo nguyên nhân gốc.
- Test tự động qua UART/SWD chạy trên board thật; firmware chạy liên tục 24–72 giờ có log.

> Debug cơ bản (GDB, breakpoint, nạp firmware) và unit test host đã học ở Module 00. Module này tập trung debug nâng cao, test trên target và tự động hóa.

## 1. Learning Objectives

1. Dùng SWD/JTAG, GDB, OpenOCD, trace (SWO/ITM/ETM) hiệu quả.
2. Chẩn đoán HardFault, stack overflow, memory corruption, race.
3. Thiết kế chiến lược test: unit, integration, HIL, SIL, regression, stress, fault injection, long-run.
4. Đo coverage; áp dụng CI/CD cho firmware.
5. Tạo test tự động trên target.

## 2. Prerequisites

Module 00 (toolchain, GDB, Unity, Git), Module 10 (fault), Module 17 (RTOS).

## 3. Core Theory

### 3.1. Debug port và công cụ

- **SWD** (2 dây) / **JTAG** (4–5 dây); ST-LINK, J-Link. Debug unit trong lõi: **FPB** (breakpoint phần cứng, 6–8), **DWT** (watchpoint, bộ đếm chu kỳ), **ITM** (printf qua SWO), **ETM** (trace lệnh, cần probe có trace port — có trên một số M4/M7).
- **GDB:** `break`, `watch`, `rwatch`, `awatch`, `x`, `info registers`, `bt`, `display`, script.
- **OpenOCD:** `monitor reset halt`, `flash write_image`, RTT/semihosting tùy cấu hình.
- **printf debugging:** ITM/SWO (nhanh, không chặn nhiều), RTT (SEGGER), UART (chậm, ngắt), ring buffer log trong RAM đọc bằng GDB.

**Debug khi MCU ngủ và khi đóng băng ngoại vi.** Mặc định, lúc MCU vào Sleep/Stop/Standby, clock debug bị tắt và debugger mất kết nối. Bit `DBG_SLEEP/DBG_STOP/DBG_STANDBY` trong `DBGMCU->CR` giữ clock debug để vẫn debug được nhưng *làm sai số đo dòng* (Module 18). Khi dừng ở breakpoint, các timer/watchdog vẫn chạy nếu không đóng băng: đặt các bit `DBG_..._STOP` trong `DBGMCU->APB1FZ/APB2FZ` (tên bit và vị trí: xem RM0390) cho IWDG/WWDG/TIM; nếu không IWDG sẽ reset khi bạn dừng ở breakpoint. Trước khi khẳng định "chương trình chạy sai", kiểm tra xem breakpoint có làm *thay đổi hành vi* (timer tiếp tục đếm, ngắt dồn lại) không.

**Thứ tự chọn công cụ khi gặp lỗi:** (1) log/printf ở ring buffer đọc bằng GDB: gần như không ảnh hưởng timing; (2) logic analyzer cho timing/giao thức; (3) watchpoint DWT cho "ai ghi vào biến này"; (4) trace (ETM) cho "chuỗi lệnh trước khi lỗi"; (5) oscilloscope cho tín hiệu analog/nguồn. Chọn công cụ *ít xâm lấn nhất* trả lời được câu hỏi.

### 3.2. Phân tích lỗi thường gặp

| Triệu chứng | Công cụ/hướng đi |
|---|---|
| HardFault | CFSR/HFSR/MMFAR/BFAR + stacked PC → `addr2line`; Module 10 |
| Treo (không fault) | Halt bằng GDB: xem `pc`, `bt`, task đang chạy; watchdog |
| Stack overflow | Canary, MPU guard, `uxTaskGetStackHighWaterMark`, `-fstack-usage` |
| Memory corruption | Watchpoint (DWT) trên biến/địa chỉ bị hỏng; canary quanh buffer; `-fsanitize` trên host |
| Race condition | Tái hiện bằng stress; GPIO/trace; đảo thứ tự ưu tiên; kiểm tra shared data |
| Chạy `-O0` đúng, `-O2` sai | UB, thiếu `volatile`, khởi tạo; so sánh assembly |
| Sai timing | Logic analyzer + DWT; ISR latency; cache/wait state |

**Giải mã CFSR (ARMv7-M, đã dùng ở Module 10).** `CFSR` (0xE000ED28) gồm ba nhóm: MMFSR (bit 0–7), BFSR (bit 8–15), UFSR (bit 16–31).

| Bit | Tên | Ý nghĩa thường gặp |
|---|---|---|
| 0 / 1 | IACCVIOL / DACCVIOL | MPU chặn lấy lệnh / truy cập dữ liệu |
| 7 | MMARVALID | `MMFAR` chứa địa chỉ lỗi |
| 8 | IBUSERR | Lỗi bus khi lấy lệnh (nhảy tới địa chỉ không ánh xạ) |
| 9 | PRECISERR | Lỗi bus *chính xác*: `BFAR` (nếu BFARVALID, bit 15) là địa chỉ, PC đã stack trỏ đúng lệnh |
| 10 | IMPRECISERR | Lỗi bus *không chính xác* (ghi qua write buffer): PC stack có thể đã *đi qua* lệnh gây lỗi |
| 16 | UNDEFINSTR | Lệnh không hợp lệ (thường do nhảy vào dữ liệu hoặc thiếu FPU/CP10) |
| 17 | INVSTATE | Chuyển sang trạng thái ARM (bit 0 của địa chỉ nhảy = 0) |
| 18 | INVPC | EXC_RETURN/PC không hợp lệ (stack hỏng) |
| 19 | NOCP | Dùng coprocessor (FPU) khi chưa bật |
| 24 | UNALIGNED | Truy cập không căn hàng (khi `UNALIGN_TRP` bật, hoặc lệnh LDRD/LDM) |
| 25 | DIVBYZERO | Chia cho 0 (khi `DIV_0_TRP` bật) |

Cần bật các fault thành phần (`SCB->SHCSR |= USGFAULTENA | BUSFAULTENA | MEMFAULTENA`); nếu không, UsageFault/BusFault/MemManage *leo thang* thành HardFault (cờ `HFSR.FORCED`). Quy trình chuẩn: lấy stack frame (R0–R3, R12, LR, PC, xPSR) → `PC` → `addr2line -e firmware.elf -f 0x...`; đọc `CFSR`/`BFAR` để biết *loại* lỗi; mở file `.map`/disassembly để kiểm tra lệnh.

**Cạm bẫy "chạy `-O0` đúng, `-O2` sai".** Ba nguyên nhân hay gặp: (1) hành vi không xác định (UB, tràn số có dấu, đọc chưa khởi tạo); (2) thiếu `volatile` cho biến dùng chung với ISR/thanh ghi; (3) mã giả định thứ tự thực thi/biến cục bộ tồn tại. *Cũng ngược lại:* mã *bắt lỗi* cố ý có thể biến mất ở `-O2` (xem Mục 6: 4 trong 5 hàm lỗi cố ý ban đầu không còn tạo ra lỗi mong muốn khi tối ưu). Luôn xem assembly khi nghi ngờ.

### 3.3. Testing

| Loại | Mục đích | Công cụ |
|---|---|---|
| Unit | Logic thuần, host | Unity, Ceedling, GoogleTest |
| Integration | Module + HAL/driver trên target | Test runner qua UART |
| **SIL** (Software-in-the-Loop) | Chạy firmware (hoặc lõi logic) với mô hình môi trường trên PC | Mô phỏng/mock, QEMU, Renode |
| **HIL** (Hardware-in-the-Loop) | Firmware trên MCU thật, môi trường mô phỏng bởi thiết bị | Board test, DAQ, CAN tool, relay |
| Regression | Chạy lại sau mọi thay đổi | CI |
| Boundary / Stress | Biên giá trị, tải cao, bão message | Script |
| Fault injection | Gây lỗi có chủ đích | Cắt nguồn, nhiễu bus, hỏng CRC, giả NACK |
| Long-duration | Rò bộ nhớ, trôi, lỗi hiếm | 24–72 giờ + log |
| Coverage | Phần code đã được test | gcov/lcov (host), mức MC/DC cho chuẩn an toàn |

**Kim tự tháp test và chi phí.** Nhiều unit test nhanh ở dưới (chạy trong giây trên host); ít integration test trên target (cần board); rất ít HIL/long-run ở trên (tốn giờ). Mục tiêu: lỗi bị bắt *ở tầng thấp nhất có thể*. Test host chỉ kiểm chứng logic, **không** chứng minh thời gian/độ nhiễu/ngắt trên chip; vì vậy các lỗi phụ thuộc phần cứng vẫn cần test trên target.

**Test double cho phần cứng.** Để unit test driver trên host, thay truy cập thanh ghi bằng *struct giả* (ví dụ `RCC`, `GPIOA` là biến RAM trên host) hoặc hàm HAL mock; kiểm tra *chuỗi ghi thanh ghi* (đặt bit đúng thứ tự) và xử lý lỗi (timeout, trạng thái lỗi). Cách này bắt được lỗi logic (thứ tự, mask sai), nhưng không bắt được lỗi do phần cứng khác tài liệu.

**Một test tốt có:** mục đích rõ (một hành vi), dữ liệu cố định hoặc seed ghi lại, kết quả mong đợi tính độc lập (không sao chép công thức từ code), và thông báo lỗi nói *giá trị thực và mong đợi*. Test không ổn định (flaky) là nợ kỹ thuật: tìm nguyên nhân (thường là timing hoặc trạng thái chung), không chạy lại cho "xanh".

### 3.4. CI/CD cho firmware

```
push/PR → [container có toolchain] → build (nhiều BOARD) → unit test host → static analysis
        → kiểm tra kích thước (fail nếu vượt ngưỡng) → artifact (.bin/.elf/.map) có version
        → (tùy chọn) runner tự lưu trữ nối board: nạp + HIL smoke test
```

Container Docker cố định phiên bản toolchain → build tái lập được. Bắt buộc phiên bản hóa artifact (tag/commit hash nhúng vào firmware).

**Bước CI, vì sao mỗi bước tồn tại.** *Build với `-Wall -Wextra -Werror`:* cảnh báo như `-Wmisleading-indentation`, `-Wstringop-overflow` bắt lỗi sớm (đã quan sát: GCC 13 cảnh báo ngay hàm `bug_overflow` ghi 24 byte vào buffer 8 byte). *Kiểm tra kích thước:* `tools/size_check.py` (trong repo này) đọc `arm-none-eabi-size` và trả mã 1 nếu flash/RAM vượt ngưỡng; thử với object ARM thật: `348 B flash, 8 B RAM` → qua ở ngưỡng 480K/120K và *thất bại (exit 1)* ở ngưỡng 100 B. Lưu ý RAM tĩnh (`data + bss`) chưa gồm heap/stack: để ngưỡng RAM chừa chỗ cho chúng. *Artifact có version:* nhúng `git describe --always --dirty` vào firmware (macro `FW_VERSION`) để mọi bản `.elf` trả lời được "đây là commit nào". *Build tái lập:* khóa phiên bản toolchain trong container; tránh nhúng thời gian build (hoặc dùng `SOURCE_DATE_EPOCH`) nếu muốn hai lần build ra file giống hệt.

## 4. Deep Dive

### 4.1. Watchpoint bắt kẻ ghi bộ nhớ

```gdb
(gdb) watch *(uint32_t*)0x20001A40     # DWT comparator; dừng khi bị ghi
(gdb) continue
(gdb) bt
```

M4 có 4 comparator DWT (một số dùng cho data watch). Dùng khi một biến "tự nhiên đổi giá trị".

**Giới hạn số watchpoint và cách dùng.** Số comparator DWT tùy lõi (đọc `DWT->CTRL.NUMCOMP`; Cortex-M4 trên F446 thường có 4). GDB `watch` dùng comparator phần cứng; vượt số này GDB chuyển sang single-step phần mềm (rất chậm). Dùng `watch -l` hoặc `watch *(uint32_t*)addr` với địa chỉ cụ thể; `rwatch`/`awatch` cho đọc/truy cập. Sau khi dừng, `bt` có thể chỉ đúng *hàm* nhưng dòng hơi trễ vài lệnh (lệnh ghi đã hoàn tất): xem lệnh *ngay trước* PC.

### 4.2. Stack canary và guard region

Tô đáy stack bằng 0xA5A5A5A5; kiểm tra định kỳ; MPU vùng 32 byte read-only dưới đáy stack để bắt tràn ngay lập tức bằng MemManage fault (có thể dùng tên vùng trong linker script).

**Canary kiểu "tô màu stack" và đo mức dùng.** Khi khởi động, tô vùng stack bằng `0xA5A5A5A5`; định kỳ quét từ đáy lên tới ô đầu tiên khác mẫu: số ô còn nguyên là *dự trữ* còn lại (high-water mark); mức dùng tối đa = kích thước − dự trữ. Công cụ tĩnh bổ sung: `-fstack-usage` sinh file `.su` với frame từng hàm (`bug_div0` 16 B, `bug_overflow` 16 B; nhưng `bug_stack` báo **9256 B** dù mảng khai báo chỉ 1 KiB ở `-O2`, có lẽ do trình biên dịch gộp (inline) vài mức đệ quy, chưa kiểm tra nguyên nhân: luôn kiểm số thực thay vì suy từ khai báo). Đệ quy và con trỏ hàm làm phân tích tĩnh không đầy đủ: hãy kết hợp đo thực với tải xấu nhất.

### 4.3. ITM/SWO

```c
void itm_putc(char c) { if ((ITM->TCR & ITM_TCR_ITMENA_Msk) && (ITM->TER & 1u)) { while (!ITM->PORT[0].u32) {} ITM->PORT[0].u8 = (uint8_t)c; } }
```

Cấu hình SWO clock (tần số lõi) ở OpenOCD (`tpiu config internal ...`); đọc bằng `openocd -c "itm port 0 on"` hoặc STM32CubeIDE SWV.

**SWO: những điều dễ sai.** (1) *Tần số lõi phải khớp:* nếu cấu hình SWO với tần số lõi sai (ví dụ giả sử 180 MHz nhưng chip chạy 16 MHz HSI) thì không nhận được gì. (2) Trên NUCLEO-F446RE chân SWO của ST-LINK nối với PB3 qua solder bridge; PB3 cũng có thể bị dùng cho chức năng khác (kiểm tra schematic UM1724 và SB tương ứng). (3) Cú pháp OpenOCD cho TPIU/ITM thay đổi giữa các phiên bản (`tpiu config ...` hay `tpiu create ...`): kiểm tra tài liệu phiên bản bạn dùng. (4) ITM nghẽn nếu in quá nhiều: `printf` dài trong ISR làm trễ ISR; ưu tiên log ring buffer ghi nhanh rồi xả ở vòng nền.

### 4.4. Test tự động trên target

Firmware có "test mode" nhận lệnh qua UART (`RUN test_x`), thực thi, trả `PASS/FAIL + dữ liệu`; script Python (pytest + pyserial) điều khiển: nạp, chạy, thu kết quả, xuất JUnit XML cho CI. HIL: thêm relay cắt nguồn, máy phát hàm/DAC để kích ADC, CAN tool để gửi message.

**Ví dụ giao thức test target (ý tưởng; chưa chạy với board thật).**

```
PC → MCU:  RUN adc_noise\n
MCU → PC:  PASS adc_noise mean=2048.3 sd=1.9\n      (hoặc FAIL adc_noise reason=sd_high sd=14.2\n)
```

Với pytest + pyserial: một fixture mở cổng, reset board (DTR hoặc ST-LINK), đợi dòng sẵn sàng `READY`; mỗi test gửi `RUN <tên>` và đọc dòng kết quả với timeout; `assert line.startswith("PASS")`; kết quả xuất JUnit XML (`pytest --junitxml=report.xml`) cho CI hiển thị. Quy tắc: mỗi test *tự reset trạng thái* (không phụ thuộc test trước), có timeout, và log dữ liệu thô khi lỗi để phân tích sau. Bộ test trên target cố ý nhỏ và nhanh (một lần chạy < vài phút), phần dài (24–72 giờ) tách thành job riêng.

### 4.5. Coverage và chất lượng

Coverage dòng/nhánh chỉ cho thấy *code đã chạy*, không chứng minh đúng. Kết hợp test biên, property-based/fuzz, review. Cho phần mềm an toàn (IEC 61508, ISO 26262) yêu cầu MC/DC ở mức SIL/ASIL cao.

### 4.6. Quy trình debug có hệ thống

1. Tái hiện ổn định (kịch bản, tần suất).
2. Thu hẹp: bật/tắt module, bisect commit (`git bisect`).
3. Đặt giả thuyết → đo để chứng minh/bác bỏ (không "thử đại").
4. Sửa nguyên nhân gốc, thêm test hồi quy, ghi lại bài học.

**Ví dụ áp dụng quy trình debug (lỗi "ma").** Triệu chứng: biến `g_count` thỉnh thoảng đổi giá trị. (1) Tái hiện: gây tải, ghi tần suất (1 lần/phút). (2) Thu hẹp: tắt từng module → hết lỗi khi tắt UART DMA. (3) Giả thuyết: DMA ghi tràn qua cuối buffer vào `g_count` nằm sau. (4) Chứng minh: watchpoint DWT trên địa chỉ `g_count` → dừng trong ISR DMA; `bt` + so sánh địa chỉ buffer. (5) Sửa: kích thước buffer đúng/`NDTR`; thêm canary quanh buffer và test hồi quy (gửi chuỗi đúng bằng kích thước buffer). Ghi lại nguyên nhân gốc trong tài liệu dự án; đó là tài sản của đội.

### 4.7. Post-mortem: lưu crash dump

Ở hiện trường không có debugger: thiết bị fault, watchdog reset, bằng chứng mất. Cách làm: trong fault handler chép thanh ghi, trạng thái fault, build ID và một phần stack vào RAM **không bị xóa khi reset** (`.noinit`, Module 07), rồi reset; lần khởi động sau đọc ra, ghi log hoặc gửi đi, và giải mã bằng đúng file `.elf` của bản đó.

Code sau đã **biên dịch** bằng `arm-none-eabi-gcc` 13.3 (`-O0`, `-O2`, `-Os`, `-Wall -Wextra -Werror`, header CMSIS F4) nhưng **chưa chạy trên board**:

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "stm32f4xx.h"

#define CRASH_MAGIC       0xC0DEDEADu
#define CRASH_STACK_WORDS 16u

typedef struct {
    uint32_t magic, build_id;
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
    uint32_t cfsr, hfsr, mmfar, bfar, exc_return, sp;
    uint32_t stack[CRASH_STACK_WORDS];
    uint32_t checksum;                         /* phải là trường cuối */
} crash_dump_t;

__attribute__((section(".noinit"))) static crash_dump_t g_crash;
extern uint32_t _estack;                       /* từ linker script */
extern const uint32_t g_build_id;              /* ví dụ: 8 hex đầu của git commit */

static uint32_t crash_checksum(const crash_dump_t *d)
{
    const uint32_t *w = (const uint32_t *)d;
    uint32_t sum = 0x5A5A5A5Au;
    for (size_t i = 0; i < offsetof(crash_dump_t, checksum) / 4u; i++)
        sum = ((sum << 1) | (sum >> 31)) ^ w[i];
    return sum;
}

__attribute__((used, noreturn)) static void crash_save(const uint32_t *frame, uint32_t exc_return)
{
    uint32_t lo = (uint32_t)frame, top = (uint32_t)&_estack;
    g_crash = (crash_dump_t){ .magic = CRASH_MAGIC, .build_id = g_build_id,
        .cfsr = SCB->CFSR, .hfsr = SCB->HFSR, .mmfar = SCB->MMFAR, .bfar = SCB->BFAR,
        .exc_return = exc_return, .sp = lo };
    /* SP hỏng thì không đọc frame, tránh fault lần hai (lockup) */
    if ((lo & 3u) == 0u && lo >= SRAM1_BASE && lo <= top - 32u) {
        g_crash.r0 = frame[0]; g_crash.r1 = frame[1]; g_crash.r2 = frame[2]; g_crash.r3 = frame[3];
        g_crash.r12 = frame[4]; g_crash.lr = frame[5]; g_crash.pc = frame[6]; g_crash.xpsr = frame[7];
        const uint32_t *p = frame + 8;
        for (size_t i = 0; i < CRASH_STACK_WORDS && (uint32_t)&p[i] < top; i++)
            g_crash.stack[i] = p[i];
    }
    g_crash.checksum = crash_checksum(&g_crash);
    __DSB();
    NVIC_SystemReset();
}

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "tst   lr, #4            \n"     /* bit 2 của EXC_RETURN: 0 = MSP, 1 = PSP */
        "ite   eq                \n"
        "mrseq r0, msp           \n"
        "mrsne r0, psp           \n"
        "mov   r1, lr            \n"
        "ldr   r2, =0x20000400   \n"     /* SP quá thấp/hỏng: dùng lại đỉnh stack */
        "cmp   r0, r2            \n"
        "bhs   1f                \n"
        "ldr   r2, =_estack      \n"
        "msr   msp, r2           \n"
        "1: b  crash_save        \n");
}

/* Gọi sớm trong main: true nếu lần chạy trước để lại dump hợp lệ; dump chỉ được đọc một lần. */
bool crash_dump_take(crash_dump_t *out)
{
    if (g_crash.magic != CRASH_MAGIC || g_crash.checksum != crash_checksum(&g_crash))
        return false;
    *out = g_crash;
    g_crash.magic = 0u;
    return true;
}
```

Linker script cần `.noinit (NOLOAD) : { *(.noinit*) } > RAM` đặt ngoài vùng startup xóa. Ứng dụng định nghĩa `const uint32_t g_build_id`.

**Các quyết định trong code.**
- Handler là `naked` để đọc đúng `MSP/PSP` và `EXC_RETURN` trước khi compiler đụng vào stack.
- Kiểm `frame` nằm trong RAM trước khi đọc: nếu SP đã hỏng (tràn stack), đọc bừa sẽ fault lần hai và CPU **lockup**, mất luôn dump. Ngưỡng `0x20000400` là giá trị chọn cho ví dụ; đặt theo bố cục RAM của bạn.
- `magic` + checksum: sau khi cấp nguồn, `.noinit` chứa rác; không kiểm sẽ báo crash giả.
- Đọc xong thì xóa `magic` để một lỗi không bị báo hai lần. Mất nguồn là mất dump; muốn giữ qua mất nguồn thì ghi sang Flash **ở lần khởi động sau**, không ghi Flash trong handler.
- Nếu `EXC_RETURN` bit 4 = 0 (frame có FPU), các word đầu của `stack[]` là thanh ghi FPU, không phải dữ liệu của hàm.

**Giải mã:** `arm-none-eabi-addr2line -f -e firmware.elf <pc> <lr>`. File `.elf` phải đúng build: lưu `.elf` của mọi bản phát hành và so `build_id`. Với BusFault không chính xác (`IMPRECISERR`), `pc` có thể trễ vài lệnh.

## 5. STM32 Implementation

- ITM/SWO bật trên NUCLEO-F446RE (SB nối SWO của ST-LINK; kiểm tra solder bridge).
- Test runner UART trên F446; pytest chạy trên PC.
- Docker image: `arm-none-eabi-gcc`, CMake, Ninja, cppcheck, clang-tidy, Python.

## 6. Register-level Implementation

Lỗi có chủ đích để phân tích (Lab 22.1). **Phiên bản đã sửa** sau khi biên dịch kiểm tra bằng `arm-none-eabi-gcc` 13.3 (`-mcpu=cortex-m4 -O0` và `-O2`):

```c
extern void use(char *p);   // định nghĩa ở file .c khác: trình biên dịch không biết nó làm gì nên giữ lại buf

void bug_badaddr(void)   { (void)*(volatile uint32_t *)0x30000000u; }   // BusFault PRECISERR (địa chỉ không ánh xạ; NULL là alias Flash nên không chắc gây fault)
void bug_div0(void)      { volatile int a = 1, z = 0; volatile int x = a / z; (void)x; }   // UsageFault DIVBYZERO; cần SCB->CCR |= SCB_CCR_DIV_0_TRP_Msk
void bug_unaligned(void) { static volatile uint8_t b[8] __attribute__((aligned(4)));
                           (void)*(volatile uint32_t *)(b + 1); }       // UsageFault UNALIGNED; cần SCB->CCR |= SCB_CCR_UNALIGN_TRP_Msk
int  bug_stack(int n)    { volatile char big[1024]; for (int i = 0; i < 1024; i++) big[i] = (char)i;
                           return bug_stack(n + 1) + big[0]; }          // tràn stack: lời gọi KHÔNG phải tail call
void bug_overflow(void)  { char buf[8]; strcpy(buf, "this string is too long"); use(buf); }   // ghi 24 byte vào 8 byte
```

**Vì sao phải sửa (bản đầu của tài liệu không tạo ra lỗi mong muốn).** Đã biên dịch bản đầu và đọc assembly:

| Hàm | Bản đầu | Hiện tượng thật | Sửa |
|---|---|---|---|
| `bug_div0` | `x = 1 / z` | GCC thay bằng phép so sánh (`adds r2,r3,#1; cmp r2,#2; it hi; movhi r3,#0`): **không có lệnh `sdiv`** nên không bao giờ gây DIVBYZERO, kể cả `-O0` | cả hai toán hạng `volatile`: sinh `sdiv` |
| `bug_unaligned` | ép `uint64_t*` | `-O0`: `ldrd` (luôn fault nếu không căn word); `-O2`: tách thành hai `ldr` không căn hàng, **không fault** nếu không bật `UNALIGN_TRP` | dùng `uint32_t` + bật `UNALIGN_TRP`: sinh `ldr r3,[r3,#1] @ unaligned` |
| `bug_stack` | đệ quy `bug_stack();` | `-O2`: tail call → vòng lặp vô hạn `b .L9`, **không tăng stack** | dùng kết quả sau lời gọi: sinh `bl bug_stack` |
| `bug_overflow` | `buf` không dùng | `-O2`: toàn thân hàm chỉ còn `bx lr` (mã bị loại bỏ) | đưa `buf` vào `use()`: giữ lại `ldm` sao chép 24 byte |

Chú ý trình biên dịch đã cảnh báo `-Wstringop-overflow` cho `bug_overflow`: đây là lý do nên giữ cảnh báo bật và coi là lỗi (`-Werror`) trong CI, nhưng với bài lab cố ý bạn có thể tắt cục bộ. Các kiểm tra trên là *đọc assembly và biên dịch*, không chạy trên chip: hành vi fault cụ thể (nhất là địa chỉ `0x30000000` trên F446) cần xác nhận bằng cách chạy Lab 22.1.

GitHub Actions (rút gọn):

```yaml
name: ci
on: [push, pull_request]
jobs:
  build:
    runs-on: ubuntu-latest
    container: ghcr.io/<you>/embedded-toolchain:1.0
    steps:
      - uses: actions/checkout@v4
      - run: cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
      - run: cmake --build build
      - run: python tools/size_check.py build/firmware.elf --flash-max 480K --ram-max 120K
      - run: cmake -S host-test -B build-host && cmake --build build-host && ctest --test-dir build-host --output-on-failure
      - run: cppcheck --enable=warning,style --error-exitcode=1 src/
      - uses: actions/upload-artifact@v4
        with: { name: firmware, path: build/firmware.* }
```

## 7. HAL/LL Comparison

Debug mã HAL: bật `USE_FULL_ASSERT`, đọc `hal_status`, xem handle `ErrorCode`. So sánh khả năng chẩn đoán lỗi giữa driver tự viết (counter lỗi) và HAL (mã lỗi, state machine). Ghi nhận các "bẫy" HAL (timeout, blocking, đệ quy callback).

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 22.1 | Debug HardFault có chủ đích (5 loại lỗi) | Mỗi lỗi: dump, dòng code, nguyên nhân, cách sửa |
| 22.2 | Phát hiện stack overflow (canary + MPU guard) | Phát hiện trong < 1 ms sau khi tràn |
| 22.3 | Phát hiện memory corruption bằng watchpoint | Tìm ra hàm ghi sai |
| 22.4 | Unit test cho driver (mock register) | ≥ 80% dòng, ≥ 70% nhánh của logic |
| 22.5 | Test tự động qua UART (pytest + pyserial) | Chạy 20 test trên board, xuất JUnit |
| 22.6 | CI pipeline đầy đủ | PR lỗi bị chặn; artifact có version |
| 22.7 | Chạy liên tục 24–72 giờ + log | Không reset ngoài ý muốn; heap/stack không trôi |
| 22.8 | Fault injection (cắt nguồn, nhiễu bus, hỏng CRC) | Hệ thống phục hồi theo thiết kế |
| 22.9 | Crash dump post-mortem (mục 4.7) | Gây 3 lỗi (BusFault, chia 0, tràn stack); sau reset đọc được dump và chỉ đúng hàm lỗi; cấp nguồn lại không báo crash giả |

**Gợi ý thực hiện từng lab:**

- *22.1:* với mỗi lỗi, ghi: `CFSR`, `HFSR`, `BFAR/MMFAR`, `PC` stacked, dòng code (`addr2line`), nguyên nhân gốc, cách sửa. Biên dịch *cả `-O0` và `-O2`* và so sánh (xem Mục 6).
- *22.2:* thực hiện canary + MPU guard; đo thời gian từ lúc tràn đến lúc phát hiện bằng GPIO.
- *22.3:* bài tập "ai ghi vào biến này": tạo một lỗi tràn buffer cố ý (tham số hàm sai) rồi tìm bằng watchpoint, không bằng đọc code.
- *22.4:* với driver dùng thanh ghi giả, đo coverage bằng gcov (`--coverage` trên host); mục tiêu 80% dòng/70% nhánh chỉ áp cho *logic*, không cho mã khởi tạo phần cứng.
- *22.5–22.6:* CI phải *thất bại thật* khi PR cố ý làm hỏng (thêm test đỏ, vượt ngưỡng kích thước, thêm cảnh báo): kiểm tra từng đường chặn, không chỉ đường xanh.
- *22.7:* log bộ đếm (uptime, heap min, stack high-water, số reset, số lỗi) mỗi phút; xem xu hướng, không chỉ giá trị cuối.
- *22.8:* tạo bảng "lỗi tiêm → phản ứng mong đợi → phản ứng thực → thời gian phục hồi".

## 9. Engineering Challenges

1. Chạy firmware (hoặc phần lõi) trên **Renode/QEMU** trong CI để làm SIL.
2. Dựng HIL tối thiểu: Raspberry Pi/PC + relay + DAC + CAN adapter tự động chạy bộ test mỗi đêm.
3. Tự động hóa tiếp Lab 22.9: thiết bị gửi dump sau reset, script trên PC chọn đúng `.elf` theo `build_id`, chạy `addr2line` và sinh báo cáo.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích debug port, trace, các loại test, CI |
| L2 | Tự dựng test host/target và CI chạy được |
| L3 | Chẩn đoán lỗi khó (corruption, race, timing) bằng quy trình có hệ thống |
| L4 | Bộ test và CI đủ tin cậy để chặn lỗi hồi quy |

Yêu cầu qua module: L3.

### Câu hỏi tự kiểm tra

1. *`CFSR` có bit IMPRECISERR. PC stacked có đáng tin không?* Không chắc: lỗi không chính xác do write buffer, PC có thể đã đi qua lệnh gây lỗi; tạm tắt write buffer (`ACTLR.DISDEFWBUF`) hoặc dùng `DSB` sau ghi nghi ngờ để chuyển thành lỗi chính xác.
2. *Vì sao `volatile int x = 1 / z;` với `z` là `volatile` vẫn có thể không tạo `sdiv` nếu `1` là hằng?* Trình biên dịch tối ưu `1/z` thành phép so sánh (kết quả chỉ có thể là −1, 0 hoặc 1 hay UB); cần dùng cả hai toán hạng `volatile` (đã kiểm tra: lúc đó mới sinh `sdiv`).
3. *Vì sao đệ quy tràn stack có thể không xảy ra ở `-O2`?* Đệ quy đuôi bị biến thành vòng lặp (tail call); cần dùng giá trị trả về sau lời gọi để ngăn điều đó.
4. *Dùng `strcpy` vào buffer 8 byte cục bộ, `-O2` không crash. Vì sao?* Có thể buffer không bao giờ được dùng nên toàn bộ mã bị loại bỏ; hãy đưa buffer ra hàm bên ngoài.
5. *Kiểm tra CI "chặn được PR lỗi" bằng cách nào?* Chủ động tạo PR cố ý lỗi (test đỏ, vượt ngưỡng) và xác nhận pipeline đỏ.
6. *Khi nào coverage 100% vẫn không chứng minh đúng?* Coverage chỉ cho biết dòng đã chạy; không kiểm chứng giá trị kết quả, thời gian, hoặc điều kiện biên chưa được test.

