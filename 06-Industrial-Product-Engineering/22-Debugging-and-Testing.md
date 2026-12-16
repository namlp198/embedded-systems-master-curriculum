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

### 3.4. CI/CD cho firmware

```
push/PR → [container có toolchain] → build (nhiều BOARD) → unit test host → static analysis
        → kiểm tra kích thước (fail nếu vượt ngưỡng) → artifact (.bin/.elf/.map) có version
        → (tùy chọn) runner tự lưu trữ nối board: nạp + HIL smoke test
```

Container Docker cố định phiên bản toolchain → build tái lập được. Bắt buộc phiên bản hóa artifact (tag/commit hash nhúng vào firmware).

## 4. Deep Dive

### 4.1. Watchpoint bắt kẻ ghi bộ nhớ

```gdb
(gdb) watch *(uint32_t*)0x20001A40     # DWT comparator; dừng khi bị ghi
(gdb) continue
(gdb) bt
```

M4 có 4 comparator DWT (một số dùng cho data watch). Dùng khi một biến "tự nhiên đổi giá trị".

### 4.2. Stack canary và guard region

Tô đáy stack bằng 0xA5A5A5A5; kiểm tra định kỳ; MPU vùng 32 byte read-only dưới đáy stack để bắt tràn ngay lập tức bằng MemManage fault (có thể dùng tên vùng trong linker script).

### 4.3. ITM/SWO

```c
void itm_putc(char c) { if ((ITM->TCR & ITM_TCR_ITMENA_Msk) && (ITM->TER & 1u)) { while (!ITM->PORT[0].u32) {} ITM->PORT[0].u8 = (uint8_t)c; } }
```

Cấu hình SWO clock (tần số lõi) ở OpenOCD (`tpiu config internal ...`); đọc bằng `openocd -c "itm port 0 on"` hoặc STM32CubeIDE SWV.

### 4.4. Test tự động trên target

Firmware có "test mode" nhận lệnh qua UART (`RUN test_x`), thực thi, trả `PASS/FAIL + dữ liệu`; script Python (pytest + pyserial) điều khiển: nạp, chạy, thu kết quả, xuất JUnit XML cho CI. HIL: thêm relay cắt nguồn, máy phát hàm/DAC để kích ADC, CAN tool để gửi message.

### 4.5. Coverage và chất lượng

Coverage dòng/nhánh chỉ cho thấy *code đã chạy*, không chứng minh đúng. Kết hợp test biên, property-based/fuzz, review. Cho phần mềm an toàn (IEC 61508, ISO 26262) yêu cầu MC/DC ở mức SIL/ASIL cao.

### 4.6. Quy trình debug có hệ thống

1. Tái hiện ổn định (kịch bản, tần suất).
2. Thu hẹp: bật/tắt module, bisect commit (`git bisect`).
3. Đặt giả thuyết → đo để chứng minh/bác bỏ (không "thử đại").
4. Sửa nguyên nhân gốc, thêm test hồi quy, ghi lại bài học.

## 5. STM32 Implementation

- ITM/SWO bật trên NUCLEO-F446RE (SB nối SWO của ST-LINK; kiểm tra solder bridge).
- Test runner UART trên F446; pytest chạy trên PC.
- Docker image: `arm-none-eabi-gcc`, CMake, Ninja, cppcheck, clang-tidy, Python.

## 6. Register-level Implementation

Lỗi có chủ đích để phân tích (Lab 22.1):

```c
void bug_badaddr(void)   { (void)*(volatile uint32_t *)0x30000000u; }          // BusFault PRECISERR (địa chỉ không ánh xạ; NULL là alias Flash nên không chắc gây fault)
void bug_div0(void)      { volatile int z = 0; volatile int x = 1 / z; (void)x; }   // UsageFault (bật DIV_0_TRP)
void bug_unaligned(void) { volatile uint8_t b[8]; (void)*(volatile uint64_t *)(b + 1); }
void bug_stack(void)     { volatile char big[4096]; for (int i = 0; i < 4096; i++) big[i] = (char)i; bug_stack(); }
void bug_overflow(void)  { char buf[8]; strcpy(buf, "this string is too long"); }
```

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

## 9. Engineering Challenges

1. Chạy firmware (hoặc phần lõi) trên **Renode/QEMU** trong CI để làm SIL.
2. Dựng HIL tối thiểu: Raspberry Pi/PC + relay + DAC + CAN adapter tự động chạy bộ test mỗi đêm.
3. Viết hậu kiểm tự động: đọc dump fault từ `.noinit` sau reset và gửi báo cáo kèm commit hash.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích debug port, trace, các loại test, CI |
| L2 | Tự dựng test host/target và CI chạy được |
| L3 | Chẩn đoán lỗi khó (corruption, race, timing) bằng quy trình có hệ thống |
| L4 | Bộ test và CI đủ tin cậy để chặn lỗi hồi quy |

Yêu cầu qua module: L3.
