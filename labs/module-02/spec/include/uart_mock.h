#ifndef UART_MOCK_H
#define UART_MOCK_H

#include <stddef.h>
#include <stdint.h>

#include "uart_ops.h"

/* UART giả: ghi mọi byte được "gửi" vào bộ đệm 1024 byte để test đọc lại. */
extern const uart_ops_t uart_mock_ops;

/* Đưa mock về trạng thái ban đầu: xóa bộ đệm và bộ đếm; init trả 0; không giới hạn độ dài ghi; không lỗi. */
void uart_mock_reset(void);

const uint8_t *uart_mock_data(void);   /* các byte đã nhận */
size_t uart_mock_len(void);
unsigned uart_mock_init_calls(void);
unsigned uart_mock_write_calls(void);

void uart_mock_set_init_result(int result);     /* giá trị init() sẽ trả về */
void uart_mock_set_max_write(size_t n);         /* mỗi lần write nhận tối đa n byte (0 = không giới hạn): ghi dở */
void uart_mock_fail_after(size_t total_bytes);  /* sau khi đã nhận total_bytes, write trả -1 (SIZE_MAX = không bao giờ) */

#endif
