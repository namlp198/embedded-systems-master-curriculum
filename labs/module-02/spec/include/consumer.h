#ifndef CONSUMER_H
#define CONSUMER_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#include "dma_sim.h"

/* Bên tiêu thụ của DMA vòng. Tách làm hai nửa y như firmware thật:
 *   consumer_on_dma : chạy trong "ngắt" (luồng DMA). CHỈ ghi nhận cờ HT/TC, không xử lý dữ liệu.
 *                     Nếu cờ của nửa đó vẫn đang chờ (nửa trước chưa được xử lý) => overruns++.
 *   consumer_poll   : chạy ở vòng lặp chính. Lấy và xóa cờ, xử lý nửa buffer tương ứng.
 *                     Với HT: nửa đầu (buf[0 .. n/2)), với TC: nửa sau. Nếu cả hai cờ cùng chờ, xử lý HT rồi TC.
 * Xử lý một nửa = kiểm tra các giá trị liên tiếp tăng dần 1 so với giá trị mong đợi.
 * Lệch => errors_gap++ và đồng bộ lại theo giá trị đọc được; mỗi phần tử luôn tính vào samples. */
typedef struct {
    const uint32_t *buf;
    size_t n;                       /* tổng số phần tử, chẵn */
    _Atomic uint32_t pending;       /* bit DMA_HT | DMA_TC chờ xử lý */
    _Atomic uint32_t overruns;
    uint32_t expected;              /* giá trị mong đợi của phần tử tiếp theo (bắt đầu từ 0) */
    uint64_t samples;
    uint32_t errors_gap;
} consumer_t;

void consumer_init(consumer_t *c, const uint32_t *buf, size_t n);

/* Chữ ký khớp dma_cb_t để đăng ký trực tiếp với dma_sim. ctx là consumer_t*. */
void consumer_on_dma(void *ctx, uint32_t flags);

/* Trả số phần tử đã xử lý trong lần gọi này. */
size_t consumer_poll(consumer_t *c);

#endif
