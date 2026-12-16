#include "quad.h"

#include <stddef.h>

static uint8_t pack(uint8_t a, uint8_t b)
{
    return (uint8_t)(((a != 0u) ? 2u : 0u) | ((b != 0u) ? 1u : 0u));
}

void quad_init(quad_t *q, uint8_t a, uint8_t b)
{
    if (q == NULL) { return; }
    q->state = pack(a, b);
    q->position = 0;
    q->errors = 0;
}

int quad_update(quad_t *q, uint8_t a, uint8_t b)
{
    if (q == NULL) { return 0; }
    /* bảng chuyển trạng thái, chỉ số = (cũ << 2) | mới;  2 = lỗi (nhảy 2 bước) */
    static const int8_t table[16] = {
        /* cũ 00 */  0, -1, +1, 2,
        /* cũ 01 */ +1,  0,  2, -1,
        /* cũ 10 */ -1,  2,  0, +1,
        /* cũ 11 */  2, +1, -1,  0,
    };
    const uint8_t next = pack(a, b);
    const int8_t step = table[(q->state << 2) | next];
    q->state = next;
    if (step == 2) {
        q->errors++;
        return 0;
    }
    q->position = (int32_t)((uint32_t)q->position + (uint32_t)(int32_t)step);   /* tràn quấn vòng, không UB */
    return step;
}

double quad_rev_per_s(int32_t delta_counts, double dt_s, uint32_t ppr)
{
    if (ppr == 0u || dt_s <= 0.0) { return 0.0; }
    return (double)delta_counts / (4.0 * (double)ppr) / dt_s;
}
