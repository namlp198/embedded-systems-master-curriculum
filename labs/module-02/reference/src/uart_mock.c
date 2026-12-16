#include "uart_mock.h"

#include <stdint.h>
#include <string.h>

#define MOCK_CAP 1024u

static uint8_t g_data[MOCK_CAP];
static size_t g_len;
static unsigned g_init_calls, g_write_calls;
static int g_init_result;
static size_t g_max_write;
static size_t g_fail_after;

static int mock_init(void)
{
    g_init_calls++;
    return g_init_result;
}

static int mock_write(const uint8_t *data, size_t len)
{
    g_write_calls++;
    size_t allowed = len;
    if (g_max_write != 0u && allowed > g_max_write) { allowed = g_max_write; }
    if (g_fail_after != SIZE_MAX && g_len + allowed > g_fail_after) { allowed = g_fail_after - g_len; }
    if (g_len + allowed > MOCK_CAP) { allowed = MOCK_CAP - g_len; }
    if (allowed == 0u && len != 0u) { return -1; }          /* hết đường: lỗi, không phải "ghi 0 byte" */
    memcpy(&g_data[g_len], data, allowed);
    g_len += allowed;
    return (int)allowed;
}

const uart_ops_t uart_mock_ops = { .init = mock_init, .write = mock_write };

void uart_mock_reset(void)
{
    g_len = 0;
    g_init_calls = g_write_calls = 0;
    g_init_result = 0;
    g_max_write = 0;
    g_fail_after = SIZE_MAX;
    memset(g_data, 0, sizeof g_data);
}

const uint8_t *uart_mock_data(void) { return g_data; }
size_t uart_mock_len(void) { return g_len; }
unsigned uart_mock_init_calls(void) { return g_init_calls; }
unsigned uart_mock_write_calls(void) { return g_write_calls; }
void uart_mock_set_init_result(int result) { g_init_result = result; }
void uart_mock_set_max_write(size_t n) { g_max_write = n; }
void uart_mock_fail_after(size_t total_bytes) { g_fail_after = total_bytes; }
