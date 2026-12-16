#include "bits.h"

static uint32_t mask(unsigned width) { return (width >= 32u) ? 0xFFFFFFFFu : ((1u << width) - 1u); }

void bits_set(uint32_t *reg, unsigned n)    { *reg |=  (1u << n); }
void bits_clear(uint32_t *reg, unsigned n)  { *reg &= ~(1u << n); }
void bits_toggle(uint32_t *reg, unsigned n) { *reg ^=  (1u << n); }

uint32_t bits_get_field(uint32_t reg, unsigned pos, unsigned width)
{
    return (reg >> pos) & mask(width);
}

void bits_set_field(uint32_t *reg, unsigned pos, unsigned width, uint32_t value)
{
    uint32_t m = mask(width) << pos;
    *reg = (*reg & ~m) | ((value << pos) & m);
}
