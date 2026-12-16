#ifndef LINE_SENDER_H
#define LINE_SENDER_H

#include "uart_ops.h"

#define LINE_OK            0
#define LINE_ERR_ARG      (-1)   /* ops/line NULL, hoặc thiếu con trỏ hàm */
#define LINE_ERR_WRITE    (-2)   /* write lỗi hoặc không tiến triển (trả <= 0) */
#define LINE_ERR_INIT     (-3)

/* Gọi ops->init(). init trả khác 0 thì LINE_ERR_INIT. */
int line_open(const uart_ops_t *ops);

/* Gửi `line` rồi "\r\n". Phải gửi ĐỦ mọi byte kể cả khi write chỉ ghi dở từng phần.
 * write trả 0 hoặc số âm thì dừng và báo LINE_ERR_WRITE (không được lặp vô hạn). */
int line_send(const uart_ops_t *ops, const char *line);

#endif
