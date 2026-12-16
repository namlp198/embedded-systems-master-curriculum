#ifndef MINI_PRINTF_H
#define MINI_PRINTF_H

#include <stddef.h>

/* snprintf tối giản, không dùng heap, không dùng thư viện printf.
 * Hỗ trợ: %d (int), %u (unsigned), %x (unsigned, chữ thường), %s (const char*, NULL in "(null)"), %c (int), %%.
 * Không hỗ trợ độ rộng, độ chính xác, cờ, tiền tố độ dài. Ký tự sau '%' không nhận ra: in nguyên "%" rồi ký tự đó.
 * Hành vi như snprintf: ghi tối đa size-1 ký tự rồi '\0' (size = 0: không ghi gì), và trả TỔNG số ký tự
 * lẽ ra được ghi (không tính '\0'), dù bị cắt. */
int mini_snprintf(char *out, size_t size, const char *fmt, ...);

#endif
