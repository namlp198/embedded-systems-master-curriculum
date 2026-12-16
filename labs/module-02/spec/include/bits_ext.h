#ifndef BITS_EXT_H
#define BITS_EXT_H

#include <stdint.h>

/* Mở rộng thư viện bit của Module 01. */

/* Số bit 1 trong x (0..32). */
unsigned bits_count(uint32_t x);

/* Đảo thứ tự bit: bit 0 <-> bit 31, bit 1 <-> bit 30... */
uint32_t bits_reverse(uint32_t x);

/* Quay trái/phải n bit, n bất kỳ (kể cả 0, 32, 100). Không được có UB khi n = 0 hoặc n >= 32. */
uint32_t bits_rotl(uint32_t x, unsigned n);
uint32_t bits_rotr(uint32_t x, unsigned n);

#endif
