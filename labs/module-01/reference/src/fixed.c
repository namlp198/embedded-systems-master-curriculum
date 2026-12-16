#include "fixed.h"

#include <math.h>

/* ---- Q15 ---- */
q15_t q15_sat(int32_t x)
{
    if (x > Q15_MAX) { return Q15_MAX; }
    if (x < Q15_MIN) { return Q15_MIN; }
    return (q15_t)x;
}

q15_t q15_add(q15_t a, q15_t b) { return q15_sat((int32_t)a + (int32_t)b); }
q15_t q15_sub(q15_t a, q15_t b) { return q15_sat((int32_t)a - (int32_t)b); }

q15_t q15_mul(q15_t a, q15_t b)
{
    /* |a*b| <= 2^30: không tràn int32. Cộng 2^14 rồi dịch phải 15 = làm tròn gần nhất
     * (dịch phải số âm là arithmetic shift trên mọi compiler dùng cho ARM/x86). */
    int32_t p = (int32_t)a * (int32_t)b;
    return q15_sat((p + (1 << 14)) >> 15);
}

q15_t q15_div(q15_t a, q15_t b)
{
    if (b == 0) { return (a > 0) ? Q15_MAX : (a < 0) ? Q15_MIN : 0; }
    int32_t num = (int32_t)a * 32768;               /* không dùng << với số âm */
    int32_t den = (int32_t)b;
    int32_t q = num / den;
    int32_t r = num % den;
    int32_t twice = (r < 0 ? -r : r) * 2;           /* |r| < 2^15 nên không tràn */
    int32_t aden = (den < 0) ? -den : den;
    if (twice >= aden) { q += ((num < 0) != (den < 0)) ? -1 : 1; }
    return q15_sat(q);
}

q15_t q15_from_double(double x)
{
    if (isnan(x)) { return 0; }
    double v = floor(x * 32768.0 + 0.5);
    if (v >= 32767.0) { return Q15_MAX; }
    if (v <= -32768.0) { return Q15_MIN; }
    return (q15_t)v;
}

double q15_to_double(q15_t q) { return (double)q / 32768.0; }

/* ---- Q16.16 ---- */
q16_t q16_sat(int64_t x)
{
    if (x > (int64_t)Q16_MAX) { return Q16_MAX; }
    if (x < (int64_t)Q16_MIN) { return Q16_MIN; }
    return (q16_t)x;
}

q16_t q16_add(q16_t a, q16_t b) { return q16_sat((int64_t)a + (int64_t)b); }
q16_t q16_sub(q16_t a, q16_t b) { return q16_sat((int64_t)a - (int64_t)b); }

q16_t q16_mul(q16_t a, q16_t b)
{
    int64_t p = (int64_t)a * (int64_t)b;            /* |p| <= 2^62 */
    return q16_sat((p + (1 << 15)) >> 16);
}

q16_t q16_div(q16_t a, q16_t b)
{
    if (b == 0) { return (a > 0) ? Q16_MAX : (a < 0) ? Q16_MIN : 0; }
    int64_t num = (int64_t)a * 65536;
    int64_t den = (int64_t)b;
    int64_t q = num / den;
    int64_t r = num % den;
    int64_t twice = (r < 0 ? -r : r) * 2;
    int64_t aden = (den < 0) ? -den : den;
    if (twice >= aden) { q += ((num < 0) != (den < 0)) ? -1 : 1; }
    return q16_sat(q);
}

q16_t q16_from_double(double x)
{
    if (isnan(x)) { return 0; }
    double v = floor(x * 65536.0 + 0.5);
    if (v >= 2147483647.0) { return Q16_MAX; }
    if (v <= -2147483648.0) { return Q16_MIN; }
    return (q16_t)v;
}

double q16_to_double(q16_t q) { return (double)q / 65536.0; }
