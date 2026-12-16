#include <stddef.h>
#include "debounce.h"

void debounce_init(debounce_t *d, uint8_t initial)
{
    if (d == NULL) { return; }
    d->last = (initial != 0u) ? 1u : 0u;
    d->stable = d->last;
    d->count = 0u;
}

bool debounce_update(debounce_t *d, uint8_t raw, uint8_t n)
{
    if (d == NULL) { return false; }
    const uint8_t level = (raw != 0u) ? 1u : 0u;
    const uint8_t need = (n == 0u) ? 1u : n;

    if (level == d->last) {
        if (d->count < UINT8_MAX) { d->count++; }
    } else {
        d->last = level;
        d->count = 1u;                       /* mẫu đầu tiên của mức mới đã tính là 1 */
    }
    if (d->count >= need && d->stable != level) {
        d->stable = level;
        return true;
    }
    return false;
}
