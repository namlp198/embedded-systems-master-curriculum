#include "line_sender.h"

#include <string.h>

int line_open(const uart_ops_t *ops)
{
    if (ops == NULL || ops->init == NULL) { return LINE_ERR_ARG; }
    return (ops->init() == 0) ? LINE_OK : LINE_ERR_INIT;
}

/* Gửi hết `len` byte, lặp khi write ghi dở. Trả LINE_OK hoặc LINE_ERR_WRITE. */
static int write_all(const uart_ops_t *ops, const uint8_t *p, size_t len)
{
    while (len > 0u) {
        int n = ops->write(p, len);
        if (n <= 0 || (size_t)n > len) { return LINE_ERR_WRITE; }   /* lỗi, không tiến triển, hoặc trả quá số yêu cầu */
        p += n;
        len -= (size_t)n;
    }
    return LINE_OK;
}

int line_send(const uart_ops_t *ops, const char *line)
{
    if (ops == NULL || ops->write == NULL || line == NULL) { return LINE_ERR_ARG; }
    int rc = write_all(ops, (const uint8_t *)line, strlen(line));
    if (rc != LINE_OK) { return rc; }
    return write_all(ops, (const uint8_t *)"\r\n", 2u);
}
