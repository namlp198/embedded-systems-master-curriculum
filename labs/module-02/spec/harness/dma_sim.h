#ifndef DMA_SIM_H
#define DMA_SIM_H

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* "Phần cứng" DMA vòng, cho sẵn: KHÔNG sửa. Mỗi bước ghi một nửa buffer bằng các giá trị 0, 1, 2, ... liên tục
 * rồi gọi cb với DMA_HT (xong nửa đầu) hoặc DMA_TC (xong nửa sau), y như cờ HTIF/TCIF của DMA thật.
 * Cũng như DMA thật, nó KHÔNG chờ CPU: nếu CPU chưa xử lý xong, nửa buffer đó bị ghi đè. */
#define DMA_HT 1u
#define DMA_TC 2u

typedef void (*dma_cb_t)(void *ctx, uint32_t flags);

typedef struct {
    uint32_t *buf;
    size_t n;                   /* tổng số phần tử, chẵn */
    uint32_t next_value;
    unsigned half;              /* nửa sẽ được ghi ở bước tới: 0 hoặc 1 */
    dma_cb_t cb;
    void *ctx;
    /* chế độ có luồng */
    pthread_t thread;
    size_t halves_to_run;
    unsigned half_period_us;
    _Atomic int done;
    int started;
} dma_sim_t;

void dma_sim_init(dma_sim_t *d, uint32_t *buf, size_t n, dma_cb_t cb, void *ctx);

/* Đồng bộ, tất định: ghi một nửa rồi gọi cb ngay trong luồng gọi. Dùng cho test chính xác từng bước. */
void dma_sim_step_half(dma_sim_t *d);

/* Có luồng: chạy `halves` bước, mỗi bước cách nhau ~half_period_us. */
void dma_sim_start(dma_sim_t *d, size_t halves, unsigned half_period_us);
bool dma_sim_done(const dma_sim_t *d);
void dma_sim_join(dma_sim_t *d);

#endif
