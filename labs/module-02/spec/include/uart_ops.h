#ifndef UART_OPS_H
#define UART_OPS_H

#include <stddef.h>
#include <stdint.h>

/* Giao diện driver UART dùng chung cho bản thật (thanh ghi) và bản giả (test).
 * init : trả 0 nếu thành công, khác 0 nếu lỗi.
 * write: trả SỐ BYTE ĐÃ GHI (có thể ít hơn len: ghi dở), hoặc số âm nếu lỗi. */
typedef struct {
    int (*init)(void);
    int (*write)(const uint8_t *data, size_t len);
} uart_ops_t;

#endif
