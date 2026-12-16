# Module 23. Reliability, Safety & Security

> **Track:** Advanced · **Thời lượng:** ~40 giờ · **Tiên quyết:** Module 19, 22

## 0. Module Info

**Deliverable:** FMEA cho board ở Module 24; bootloader của Project 06 có kiểm tra chữ ký số; chiến lược watchdog và safe state được tài liệu hóa và kiểm thử.

**Tiêu chí đạt:**
- FMEA tối thiểu 20 chế độ lỗi, có mức độ nghiêm trọng/khả năng xảy ra/phát hiện, biện pháp giảm thiểu và test kiểm chứng.
- Bootloader từ chối image sai chữ ký (100% ca thử) và image có version thấp hơn (anti-rollback).
- Fault injection: treo task, mất cảm biến, mất CAN, brown-out → hệ thống vào **safe state** đúng thời gian (đo được).

> Không cần học thuộc các tiêu chuẩn. Phải hiểu chúng giải quyết vấn đề gì, phạm vi áp dụng và cách chuyển yêu cầu thành thiết kế kỹ thuật.

## 1. Learning Objectives

1. Thiết kế watchdog, reset, safe state, graceful degradation.
2. Thực hiện FMEA và phân tích nguy cơ cơ bản.
3. Hiểu EMC/EMI và biện pháp ở mức thiết kế/layout.
4. Áp dụng cryptography đúng cách: hash, MAC, chữ ký, mã hóa; secure boot, bảo vệ debug.
5. Đọc yêu cầu từ tiêu chuẩn (IEC 61508, ISO 13849, IEC 62443, ISO 26262, IEC 61000, IEC 60204-1, ISO 10218, IEC 60730) và ánh xạ sang thiết kế.

## 2. Prerequisites

Module 19 (bootloader, header, CRC), Module 22 (fault injection, test), Module 17 (task watchdog).

## 3. Core Theory

### A. Reliability

**Watchdog:**
- **IWDG** (Independent): clock LSI độc lập, **không tắt được** sau khi bật (trừ option byte), phát hiện treo toàn hệ thống.
- **WWDG** (Window): chỉ nạp trong cửa sổ thời gian → phát hiện cả chương trình chạy quá nhanh/mất nhịp.
- **Chiến lược:** chỉ nạp watchdog ở **một nơi** (supervisor) khi **mọi** điều kiện sống còn thỏa (task heartbeat, kiểm tra stack, kiểm tra dữ liệu). Không nạp trong ISR hay timer tự do (sẽ nạp cả khi chương trình đã hỏng).
- Sau reset, đọc nguyên nhân (`RCC->CSR`: IWDGRSTF, WWDGRSTF, BORRSTF, PINRSTF, PORRSTF, SFTRSTF) và ghi nhật ký.

**Reset & nguồn:** POR/PDR, **BOR** (brown-out reset, chọn ngưỡng bằng option byte), **PVD** (cảnh báo sớm khi áp tụt để lưu dữ liệu). Giám sát điện áp VDDA/VBAT.

**Safe state:** trạng thái an toàn của đầu ra khi lỗi: ví dụ động cơ thả/phanh, relay mở, van đóng. Phải được **phần cứng đảm bảo mặc định** (pull-down, ngõ ra reset = an toàn) trước cả khi firmware chạy.

**Graceful degradation:** mất cảm biến phụ → giảm chức năng thay vì dừng; mất giao tiếp → giữ lệnh cuối trong thời hạn rồi dừng.

**Redundancy:** đo trùng + so sánh (2oo2, 2oo3), watchdog độc lập ngoài (IC), kiểm tra chéo hai MCU.

**Self-test:** RAM test (March), Flash CRC, kiểm tra clock, kiểm tra ADC; ST có X-CUBE-CLASSB/X-CUBE-STL (IEC 60730 Class B / IEC 61508) [Awareness].

**FMEA:** liệt kê thành phần → chế độ lỗi → hậu quả → nguyên nhân → mức nghiêm trọng (S), khả năng xảy ra (O), khả năng phát hiện (D) → `RPN = S·O·D` → biện pháp → kiểm chứng.

### B. EMC / EMI

| Khái niệm | Ý nghĩa |
|---|---|
| Conducted emission | Nhiễu truyền ra qua dây nguồn |
| Radiated emission | Bức xạ ra không gian (dải 30 MHz–1 GHz) |
| ESD | Phóng tĩnh điện (IEC 61000-4-2: ±4/8 kV tiếp xúc/không khí) |
| EFT/Burst | Xung nhanh (IEC 61000-4-4) |
| Surge | Xung năng lượng lớn (IEC 61000-4-5) |

Biện pháp: mặt phẳng đất liên tục, vòng dòng nhỏ, tụ decoupling sát chân, lọc nguồn (LC, ferrite, CMC), TVS/varistor ở cổng, che chắn, **không cắt mặt phẳng đất** dưới tín hiệu nhanh, đường clock ngắn, điện trở nối tiếp giảm tốc độ cạnh, spread-spectrum clock (nếu có). **Thiết kế EMC từ đầu**: sửa sau rất tốn.

### C. Security

**Mục tiêu:** bảo mật (confidentiality), toàn vẹn (integrity), xác thực (authenticity), sẵn sàng (availability).

| Thành phần | Công cụ |
|---|---|
| Hash | SHA-256 |
| MAC | HMAC-SHA256 (khóa đối xứng) |
| Mã hóa | AES-128/256 (CBC/CTR/GCM; GCM có xác thực) |
| Chữ ký số | ECDSA P-256 / Ed25519 (khóa công khai trên thiết bị; khóa bí mật chỉ ở nhà phát triển/HSM) |
| Khóa | Lưu an toàn (OTP, vùng bảo vệ, secure element); không nhúng khóa bí mật trong firmware |

**Secure boot:** Root of Trust (ROM/OTP bất biến) → xác thực bootloader → bootloader xác thực application bằng **chữ ký** (kiểm tra `image_crc32` **không** đủ vì kẻ tấn công tự tính lại CRC) → chỉ chạy nếu hợp lệ.
**Anti-rollback:** version đơn điệu lưu ở nơi không xóa được (OTP, option bytes, counter bảo mật); từ chối version thấp hơn.
**Bảo vệ debug:** **RDP** Level 1 (chặn đọc Flash qua debug; có thể gỡ nhưng xóa Flash) và Level 2 (**không đảo ngược**, tắt debug) — cân nhắc kỹ trước khi dùng Level 2. Tắt debug port trong sản xuất theo yêu cầu; WRP (write protection) cho bootloader.
**Secure firmware update:** mã hóa (bảo vệ IP) + chữ ký (xác thực) + version.
**TrustZone (Cortex-M33: L5/U5/H5)** [Deep]: tách Secure/Non-secure.
**Tham khảo:** MCUboot, X-CUBE-SBSFU, TF-M [Awareness].

Bảo mật không thay thế an toàn chức năng, nhưng thiếu bảo mật có thể phá vỡ an toàn chức năng (lệnh giả điều khiển động cơ).

### D. Tiêu chuẩn

| Tiêu chuẩn | Phạm vi | Ý chính |
|---|---|---|
| IEC 61508 | An toàn chức năng chung (SIL 1–4) | Vòng đời, phân tích nguy cơ, kỹ thuật phần mềm theo SIL |
| ISO 13849 | An toàn máy móc, bộ phận điều khiển (PL a–e) | Kiến trúc Category B,1,2,3,4; MTTFd, DC |
| IEC 62061 | An toàn máy móc (SIL) | Tương đương ISO 13849 theo hướng SIL |
| IEC 62443 | An ninh mạng công nghiệp | Vùng/ống dẫn, mức bảo mật (SL), quy trình phát triển an toàn |
| ISO 26262 | Ô tô (ASIL A–D) | Hazard analysis, ASIL decomposition |
| IEC 61000 | EMC | Phát xạ và miễn nhiễm |
| **IEC 60204-1** | Thiết bị điện của máy | Dừng khẩn **stop category 0/1/2**; E-stop phải cắt năng lượng độc lập firmware |
| **ISO 10218** | Robot công nghiệp | Yêu cầu an toàn robot và tích hợp |
| **IEC 60730** | Điều khiển tự động gia dụng | Phần mềm **Class A/B/C**; Class B yêu cầu self-test |

## 4. Deep Dive

### 4.1. Chuỗi quyết định safe state

```
Lỗi phát hiện → phân loại (nguy hiểm? có thể phục hồi?) →
  nguy hiểm: ngắt năng lượng/đầu ra về mặc định (ưu tiên phần cứng) → thông báo → khóa chờ reset thủ công
  phục hồi: giảm chức năng → thử lại có giới hạn → nếu thất bại → safe state
```

Ghi rõ **thời gian phát hiện + thời gian phản ứng** (fault reaction time) và kiểm chứng bằng đo.

### 4.2. Emergency stop

E-stop là mạch **phần cứng** (rơ-le an toàn/contactor hai kênh) cắt năng lượng tới bộ chấp hành, **độc lập firmware**; MCU chỉ giám sát trạng thái. Stop category 0: cắt năng lượng ngay; 1: giảm tốc có kiểm soát rồi cắt; 2: giữ năng lượng, dừng có kiểm soát. Firmware đọc E-stop từ chân vào **riêng** (có ngắt cao nhất) và **thêm** tắt PWM (BREAK input của timer, Module 11).

### 4.3. Phân tích ví dụ: lỗi cảm biến vị trí

Lỗi: encoder mất tín hiệu → tốc độ đọc = 0 → PID tăng ga cực đại → mất kiểm soát. Giảm thiểu: kiểm tra hợp lý (vận tốc ước tính từ dòng/điện áp), giới hạn tối đa dòng/PWM, phát hiện xung kẹt, timeout cập nhật encoder; test bằng cách rút dây encoder khi chạy.

### 4.4. Chữ ký số trong bootloader

```
Máy build: sk (bí mật) → ký SHA-256(image) → signature (64 byte ECDSA P-256)
Thiết bị: pk (công khai, trong bootloader/OTP) → verify(signature, SHA-256(image))
```

Dùng thư viện đã kiểm chứng (mbedTLS, micro-ecc, tinycrypt, phần cứng PKA trên U5/H5); **không tự viết crypto**. Kiểm tra thời gian hằng (constant-time) cho so sánh bí mật.

## 5. STM32 Implementation

- IWDG: chu kỳ ~1 s, nạp chỉ từ supervisor task; trong debug có thể đóng băng IWDG bằng `DBGMCU->APB1FZ`.
- BOR level 3 (ngưỡng ~2.7 V); PVD ngắt khi áp tụt dưới ngưỡng → lưu trạng thái, tắt tải.
- RDP Level 1 thử trên board dự phòng; **không dùng Level 2** khi chưa chắc.
- Verify chữ ký trong bootloader (Module 19).

## 6. Register-level Implementation

```c
void iwdg_init(uint32_t timeout_ms)
{
    IWDG->KR = 0x5555u;                              // mở khóa ghi PR/RLR
    IWDG->PR = 4u;                                   // prescaler /64: 32 kHz/64 = 500 Hz
    IWDG->RLR = (timeout_ms * 500u / 1000u) - 1u;
    while (IWDG->SR) { }
    IWDG->KR = 0xAAAAu;                              // nạp
    IWDG->KR = 0xCCCCu;                              // bật (không tắt được)
}
static inline void iwdg_kick(void) { IWDG->KR = 0xAAAAu; }

reset_cause_t reset_cause(void)
{
    uint32_t c = RCC->CSR; RCC->CSR |= RCC_CSR_RMVF;  // xóa cờ sau khi đọc
    if (c & RCC_CSR_IWDGRSTF) return RC_IWDG;
    if (c & RCC_CSR_WWDGRSTF) return RC_WWDG;
    if (c & RCC_CSR_BORRSTF)  return RC_BOR;
    if (c & RCC_CSR_SFTRSTF)  return RC_SOFT;
    if (c & RCC_CSR_PORRSTF)  return RC_POR;
    return RC_PIN;
}
```

Supervisor:

```c
#define ALL_ALIVE (BIT_SENSOR | BIT_COMM | BIT_CONTROL)
void supervisor_task(void *arg)
{
    for (;;) {
        EventBits_t b = xEventGroupWaitBits(alive, ALL_ALIVE, pdTRUE, pdTRUE, pdMS_TO_TICKS(500));
        if ((b & ALL_ALIVE) == ALL_ALIVE && stack_ok() && heap_ok()) iwdg_kick();
        else enter_safe_state();                       // không nạp → IWDG sẽ reset nếu safe state không đủ
    }
}
```

## 7. HAL/LL Comparison

HAL: `HAL_IWDG_Init/Refresh`, `HAL_PWR_ConfigPVD`; thư viện STL/Class B của ST. Kiểm tra mức bảo vệ RDP bằng `HAL_FLASHEx_OBProgram`. So sánh với register: kích thước, tính hiển thị của thao tác không đảo ngược (RDP2).

## 8. Laboratory Exercises

| Lab | Nội dung | Tiêu chí đạt |
|---|---|---|
| 23.1 | Watchdog supervisor (IWDG + event group) | Task treo → reset trong ≤ 1.2 s |
| 23.2 | Ghi nhật ký nguyên nhân reset vào `.noinit`/backup | Đọc đúng sau 5 loại reset |
| 23.3 | BOR/PVD: giảm điện áp nguồn thử | Lưu dữ liệu và vào safe state trước khi reset |
| 23.4 | Safe state của ngõ ra (relay/PWM) | Mặc định an toàn kể cả khi MCU reset/đang bootloader |
| 23.5 | FMEA board Module 24 | ≥ 20 chế độ lỗi, mỗi ca có test |
| 23.6 | Fault injection: rút encoder, mất CAN, treo task | Phản ứng đúng, đo thời gian |
| 23.7 | Ký/verify image (ECDSA P-256) trong bootloader | 100% ca ký sai/ sửa 1 bit bị từ chối |
| 23.8 | Anti-rollback bằng version đơn điệu | Image cũ bị từ chối |
| 23.9 | RDP Level 1 trên board thử | Debug không đọc được Flash |
| 23.10 | Đánh giá EMC sơ bộ (đo nhiễu bằng probe cận trường/ESD gun nếu có) | Danh sách điểm yếu + cải tiến layout |

## 9. Engineering Challenges

1. Chuyển yêu cầu "E-stop trong ≤ 20 ms" thành thiết kế: mạch phần cứng, ngắt, tắt PWM, chứng minh bằng đo.
2. Thiết kế kiến trúc 2 kênh (hai MCU hoặc MCU + watchdog ngoài) cho chức năng an toàn; phân tích diagnostic coverage đơn giản.
3. Đọc một mục của IEC 61508/ISO 13849 và viết tóm tắt yêu cầu phần mềm tương ứng với dự án của bạn.

## 10. Assessment

| Mức | Yêu cầu |
|---|---|
| L1 | Giải thích watchdog, safe state, FMEA, secure boot, các tiêu chuẩn |
| L2 | Tự dựng watchdog/safe state/verify chữ ký |
| L3 | Dùng fault injection chứng minh hệ thống phản ứng đúng |
| L4 | Hồ sơ an toàn/bảo mật (FMEA, kiến trúc, test) đủ để review bởi người ngoài |

Yêu cầu qua module: L3.
