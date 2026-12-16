#include <stddef.h>
#include "rb.h"

bool rb_init(rb_t *r, uint8_t *storage, uint32_t size)
{
    if (r == NULL || storage == NULL || size < 2u || (size & (size - 1u)) != 0u) {
        return false;
    }
    r->buf = storage;
    r->mask = size - 1u;
    atomic_init(&r->head, 0u);
    atomic_init(&r->tail, 0u);
    return true;
}

bool rb_put(rb_t *r, uint8_t b)
{
    if (r == NULL) { return false; }
    const uint32_t h = atomic_load_explicit(&r->head, memory_order_relaxed);   /* chỉ bên ghi sửa head */
    const uint32_t t = atomic_load_explicit(&r->tail, memory_order_acquire);
    if (((h + 1u) & r->mask) == t) { return false; }                            /* đầy */
    r->buf[h] = b;
    atomic_store_explicit(&r->head, (h + 1u) & r->mask, memory_order_release);  /* publish SAU khi ghi dữ liệu */
    return true;
}

bool rb_get(rb_t *r, uint8_t *out)
{
    if (r == NULL || out == NULL) { return false; }
    const uint32_t t = atomic_load_explicit(&r->tail, memory_order_relaxed);   /* chỉ bên đọc sửa tail */
    const uint32_t h = atomic_load_explicit(&r->head, memory_order_acquire);
    if (t == h) { return false; }                                               /* rỗng */
    *out = r->buf[t];
    atomic_store_explicit(&r->tail, (t + 1u) & r->mask, memory_order_release);  /* trả ô lại SAU khi đọc xong */
    return true;
}

uint32_t rb_count(const rb_t *r)
{
    if (r == NULL) { return 0u; }
    const uint32_t t = atomic_load_explicit(&r->tail, memory_order_acquire);
    const uint32_t h = atomic_load_explicit(&r->head, memory_order_acquire);
    return (h - t) & r->mask;
}

uint32_t rb_capacity(const rb_t *r)
{
    return (r == NULL) ? 0u : r->mask;
}
