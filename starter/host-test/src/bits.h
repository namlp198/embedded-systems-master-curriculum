#ifndef BITS_H
#define BITS_H
#include <stdint.h>

/* Đặt/xóa/đảo bit n của *reg. Chạy được trên host nên test được bằng Unity. */
void     bits_set(uint32_t *reg, unsigned n);
void     bits_clear(uint32_t *reg, unsigned n);
void     bits_toggle(uint32_t *reg, unsigned n);
uint32_t bits_get_field(uint32_t reg, unsigned pos, unsigned width);
void     bits_set_field(uint32_t *reg, unsigned pos, unsigned width, uint32_t value);

#endif
