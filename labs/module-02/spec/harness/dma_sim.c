#include "dma_sim.h"

#include <time.h>

void dma_sim_init(dma_sim_t *d, uint32_t *buf, size_t n, dma_cb_t cb, void *ctx)
{
    *d = (dma_sim_t){ .buf = buf, .n = n, .cb = cb, .ctx = ctx };
    atomic_init(&d->done, 0);
}

void dma_sim_step_half(dma_sim_t *d)
{
    const size_t half_len = d->n / 2u;
    uint32_t *dst = d->buf + (size_t)d->half * half_len;
    for (size_t i = 0; i < half_len; i++) {
        dst[i] = d->next_value++;
    }
    const uint32_t flag = (d->half == 0u) ? DMA_HT : DMA_TC;
    d->half ^= 1u;
    if (d->cb != NULL) {
        d->cb(d->ctx, flag);
    }
}

static void spin_us(unsigned us)
{
    struct timespec a, b;
    (void)timespec_get(&a, TIME_UTC);
    do {
        (void)timespec_get(&b, TIME_UTC);
    } while ((b.tv_sec - a.tv_sec) * 1000000L + (b.tv_nsec - a.tv_nsec) / 1000L < (long)us);
}

static void *run(void *arg)
{
    dma_sim_t *d = arg;
    for (size_t i = 0; i < d->halves_to_run; i++) {
        dma_sim_step_half(d);
        spin_us(d->half_period_us);
    }
    atomic_store(&d->done, 1);
    return NULL;
}

void dma_sim_start(dma_sim_t *d, size_t halves, unsigned half_period_us)
{
    d->halves_to_run = halves;
    d->half_period_us = half_period_us;
    atomic_store(&d->done, 0);
    d->started = (pthread_create(&d->thread, NULL, run, d) == 0);
}

bool dma_sim_done(const dma_sim_t *d) { return atomic_load(&d->done) != 0; }

void dma_sim_join(dma_sim_t *d)
{
    if (d->started) {
        (void)pthread_join(d->thread, NULL);
        d->started = 0;
    }
}
