#ifndef FIXED_H
#define FIXED_H

#include <stdint.h>

/* Số cố định có dấu, mọi phép toán BÃO HÒA (saturate) thay vì quay vòng.
 *   q15_t : Q0.15  , dải [-1, 1 - 2^-15]    , 1 LSB = 2^-15
 *   q16_t : Q16.16 , dải [-32768, 32768 - 2^-16], 1 LSB = 2^-16
 * Nhân/chia làm tròn về giá trị gần nhất; sai số so với phép toán double không quá 1 LSB
 * (trước khi bão hòa). Chia cho 0: 0/0 = 0; a/0 = giá trị lớn nhất nếu a > 0, nhỏ nhất nếu a < 0.
 * from_double làm tròn gần nhất, bão hòa, NaN -> 0.
 */
typedef int16_t q15_t;
typedef int32_t q16_t;

#define Q15_MAX  ((q15_t)32767)
#define Q15_MIN  ((q15_t)-32768)
#define Q16_MAX  ((q16_t)2147483647)
#define Q16_MIN  ((q16_t)(-2147483647 - 1))

q15_t  q15_sat(int32_t x);
q15_t  q15_add(q15_t a, q15_t b);
q15_t  q15_sub(q15_t a, q15_t b);
q15_t  q15_mul(q15_t a, q15_t b);
q15_t  q15_div(q15_t a, q15_t b);
q15_t  q15_from_double(double x);
double q15_to_double(q15_t q);

q16_t  q16_sat(int64_t x);
q16_t  q16_add(q16_t a, q16_t b);
q16_t  q16_sub(q16_t a, q16_t b);
q16_t  q16_mul(q16_t a, q16_t b);
q16_t  q16_div(q16_t a, q16_t b);
q16_t  q16_from_double(double x);
double q16_to_double(q16_t q);

#endif
