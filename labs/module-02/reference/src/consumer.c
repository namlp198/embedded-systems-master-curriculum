#include "consumer.h"

void consumer_init(consumer_t *c, const uint32_t *buf, size_t n)
{
    c->buf = buf;
    c->n = n;
    atomic_init(&c->pending, 0u);
    atomic_init(&c->overruns, 0u);
    c->expected = 0u;
    c->samples = 0u;
    c->errors_gap = 0u;
}

/* "ISR": chỉ ghi nhận. fetch_or vừa đặt cờ vừa cho biết cờ đó đã chờ từ trước hay chưa (nửa trước chưa xử lý). */
void consumer_on_dma(void *ctx, uint32_t flags)
{
    consumer_t *c = ctx;
    const uint32_t before = atomic_fetch_or(&c->pending, flags);
    if ((before & flags) != 0u) {
        atomic_fetch_add(&c->overruns, 1u);
    }
}

static size_t process_half(consumer_t *c, size_t first)
{
    const size_t half_len = c->n / 2u;
    for (size_t i = 0; i < half_len; i++) {
        const uint32_t v = c->buf[first + i];
        if (v != c->expected) {
            c->errors_gap++;
            c->expected = v;                   /* đồng bộ lại để một lỗi không sinh ra hàng loạt lỗi */
        }
        c->expected++;
    }
    c->samples += half_len;
    return half_len;
}

size_t consumer_poll(consumer_t *c)
{
    /* exchange lấy cờ và xóa trong một bước nguyên tử: cờ đến SAU đó thuộc về lần poll kế tiếp. */
    const uint32_t flags = atomic_exchange(&c->pending, 0u);
    size_t done = 0;
    if ((flags & DMA_HT) != 0u) { done += process_half(c, 0u); }
    if ((flags & DMA_TC) != 0u) { done += process_half(c, c->n / 2u); }
    return done;
}
