#include "mini_printf.h"

#include <stdarg.h>
#include <stdint.h>

/* Bộ ghi đếm: luôn đếm đủ, chỉ ghi khi còn chỗ (chừa 1 byte cho '\0'). */
typedef struct { char *out; size_t size; size_t total; } sink_t;

static void put(sink_t *s, char c)
{
    if (s->out != NULL && s->size > 0u && s->total + 1u < s->size) {
        s->out[s->total] = c;
    }
    s->total++;
}

static void put_str(sink_t *s, const char *str)
{
    while (*str != '\0') { put(s, *str++); }
}

/* In số không dấu theo cơ số 10 hoặc 16, không dùng chia số có dấu hay bộ đệm lớn. */
static void put_unsigned(sink_t *s, uint32_t v, uint32_t base)
{
    char tmp[10];                               /* UINT32_MAX = 4294967295: 10 chữ số */
    unsigned n = 0;
    do {
        const uint32_t d = v % base;
        tmp[n++] = (char)(d < 10u ? '0' + d : 'a' + (d - 10u));
        v /= base;
    } while (v != 0u);
    while (n > 0u) { put(s, tmp[--n]); }
}

int mini_snprintf(char *out, size_t size, const char *fmt, ...)
{
    sink_t s = { out, size, 0 };
    va_list ap;
    va_start(ap, fmt);

    for (const char *p = fmt; *p != '\0'; p++) {
        if (*p != '%') { put(&s, *p); continue; }
        p++;
        switch (*p) {
        case 'd': {
            const int v = va_arg(ap, int);
            if (v < 0) {
                put(&s, '-');
                put_unsigned(&s, 0u - (uint32_t)v, 10u);    /* đúng cả với INT_MIN, không có -INT_MIN */
            } else {
                put_unsigned(&s, (uint32_t)v, 10u);
            }
            break;
        }
        case 'u': put_unsigned(&s, va_arg(ap, unsigned), 10u); break;
        case 'x': put_unsigned(&s, va_arg(ap, unsigned), 16u); break;
        case 's': {
            const char *str = va_arg(ap, const char *);
            put_str(&s, str != NULL ? str : "(null)");
            break;
        }
        case 'c': put(&s, (char)va_arg(ap, int)); break;
        case '%': put(&s, '%'); break;
        case '\0': put(&s, '%'); p--; break;             /* '%' đơn độc ở cuối chuỗi */
        default: put(&s, '%'); put(&s, *p); break;
        }
    }
    va_end(ap);

    if (out != NULL && size > 0u) {
        out[(s.total < size) ? s.total : size - 1u] = '\0';
    }
    return (int)s.total;
}
