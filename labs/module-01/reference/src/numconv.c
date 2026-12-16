#include <stddef.h>
#include "numconv.h"

#include <stdbool.h>

static int digit_value(char c)
{
    if (c >= '0' && c <= '9') { return c - '0'; }
    if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
    if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
    return -1;
}

/* acc = acc * base + d, trả false nếu vượt UINT64_MAX (không quay vòng). */
static bool accumulate(uint64_t *acc, unsigned base, unsigned d)
{
    if (*acc > (UINT64_MAX - d) / base) { return false; }
    *acc = *acc * base + d;
    return true;
}

static bool valid_width(unsigned w) { return w == 8u || w == 16u || w == 32u; }

nc_status_t nc_parse(const char *s, unsigned width, uint32_t *bits)
{
    if (s == NULL || bits == NULL || !valid_width(width)) { return NC_ERR_ARG; }

    unsigned base = 10u;
    bool negative = false;
    const char *p = s;
    if (*p == '+' || *p == '-') {
        negative = (*p == '-');
        p++;
    } else if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        base = 16u;
        p += 2;
    } else if (p[0] == '0' && (p[1] == 'b' || p[1] == 'B')) {
        base = 2u;
        p += 2;
    }
    if (*p == '\0') { return NC_ERR_SYNTAX; }

    uint64_t mag = 0;
    bool overflow = false;
    for (; *p != '\0'; p++) {
        int d = digit_value(*p);
        if (d < 0 || (unsigned)d >= base) { return NC_ERR_SYNTAX; }  /* lỗi cú pháp ưu tiên hơn tràn */
        if (!accumulate(&mag, base, (unsigned)d)) { overflow = true; }
    }

    const uint64_t umax = (width == 32u) ? 0xFFFFFFFFull : ((1ull << width) - 1ull);
    if (overflow) { return NC_ERR_RANGE; }
    if (negative) {
        if (mag > (1ull << (width - 1u))) { return NC_ERR_RANGE; }
        *bits = (uint32_t)((0u - (uint32_t)mag) & umax);
    } else {
        if (mag > umax) { return NC_ERR_RANGE; }
        *bits = (uint32_t)mag;
    }
    return NC_OK;
}

/* Ghi v theo cơ số base vào out, trả con trỏ ngay sau chữ số cuối. Tự viết thay snprintf để kích thước
 * buffer là hiển nhiên đúng: 20 chữ số cho UINT64, 16 cho hex 64 bit. */
static char *put_unsigned(char *out, uint64_t v, unsigned base, unsigned min_digits)
{
    char tmp[20];
    unsigned n = 0;
    do {
        const unsigned d = (unsigned)(v % base);
        tmp[n++] = (char)(d < 10u ? '0' + d : 'A' + (d - 10u));
        v /= base;
    } while (v != 0u);
    while (n < min_digits) { tmp[n++] = '0'; }
    while (n > 0u) { *out++ = tmp[--n]; }
    return out;
}

void nc_format(uint32_t bits, unsigned width, nc_text_t *out)
{
    if (out == NULL || !valid_width(width)) { return; }

    const uint64_t umax = (width == 32u) ? 0xFFFFFFFFull : ((1ull << width) - 1ull);
    const uint64_t u = bits & umax;
    const bool negative = (u >> (width - 1u)) != 0u;

    char *p = out->dec_signed;
    if (negative) {
        *p++ = '-';
        p = put_unsigned(p, (1ull << width) - u, 10u, 1u);      /* |giá trị| = 2^width - u */
    } else {
        p = put_unsigned(p, u, 10u, 1u);
    }
    *p = '\0';

    p = put_unsigned(out->dec_unsigned, u, 10u, 1u);
    *p = '\0';

    out->hex[0] = '0';
    out->hex[1] = 'x';
    p = put_unsigned(out->hex + 2, u, 16u, width / 4u);
    *p = '\0';

    out->bin[0] = '0';
    out->bin[1] = 'b';
    for (unsigned i = 0; i < width; i++) {
        out->bin[2u + i] = ((u >> (width - 1u - i)) & 1u) ? '1' : '0';
    }
    out->bin[2u + width] = '\0';
}
