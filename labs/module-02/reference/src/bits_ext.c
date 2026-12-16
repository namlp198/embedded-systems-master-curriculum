#include "bits_ext.h"

unsigned bits_count(uint32_t x)
{
    /* SWAR: cộng song song theo nhóm 2, 4, 8 bit rồi gom về một số; không có nhánh, không có vòng lặp. */
    x = x - ((x >> 1) & 0x55555555u);
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
    x = (x + (x >> 4)) & 0x0F0F0F0Fu;
    return (unsigned)((x * 0x01010101u) >> 24);
}

uint32_t bits_reverse(uint32_t x)
{
    x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1);
    x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);
    x = ((x >> 4) & 0x0F0F0F0Fu) | ((x & 0x0F0F0F0Fu) << 4);
    x = ((x >> 8) & 0x00FF00FFu) | ((x & 0x00FF00FFu) << 8);
    return (x >> 16) | (x << 16);
}

/* Mặt nạ n & 31 vừa tránh dịch >= 32 (UB), vừa cho n = 0 an toàn: (-n & 31) = 0 nên không bao giờ dịch 32. */
uint32_t bits_rotl(uint32_t x, unsigned n)
{
    n &= 31u;
    return (x << n) | (x >> ((0u - n) & 31u));
}

uint32_t bits_rotr(uint32_t x, unsigned n)
{
    n &= 31u;
    return (x >> n) | (x << ((0u - n) & 31u));
}
