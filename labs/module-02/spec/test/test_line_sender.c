#include <string.h>
#include "unity.h"
#include "line_sender.h"
#include "uart_mock.h"

void setUp(void) { uart_mock_reset(); }
void tearDown(void) {}

static void check_data(const char *expected)
{
    TEST_ASSERT_EQUAL_UINT(strlen(expected), uart_mock_len());
    TEST_ASSERT_EQUAL_MEMORY(expected, uart_mock_data(), strlen(expected));
}

static void test_open_calls_init(void)
{
    TEST_ASSERT_EQUAL_INT(LINE_OK, line_open(&uart_mock_ops));
    TEST_ASSERT_EQUAL_UINT(1u, uart_mock_init_calls());
}

static void test_open_reports_init_failure(void)
{
    uart_mock_set_init_result(-5);
    TEST_ASSERT_EQUAL_INT(LINE_ERR_INIT, line_open(&uart_mock_ops));
}

static void test_invalid_arguments(void)
{
    static const uart_ops_t no_write = { .init = NULL, .write = NULL };
    TEST_ASSERT_EQUAL_INT(LINE_ERR_ARG, line_send(NULL, "x"));
    TEST_ASSERT_EQUAL_INT(LINE_ERR_ARG, line_send(&uart_mock_ops, NULL));
    TEST_ASSERT_EQUAL_INT(LINE_ERR_ARG, line_send(&no_write, "x"));
    TEST_ASSERT_EQUAL_INT(LINE_ERR_ARG, line_open(NULL));
    TEST_ASSERT_EQUAL_INT(LINE_ERR_ARG, line_open(&no_write));
    TEST_ASSERT_EQUAL_UINT(0u, uart_mock_len());
}

static void test_send_appends_crlf(void)
{
    TEST_ASSERT_EQUAL_INT(LINE_OK, line_send(&uart_mock_ops, "hello"));
    check_data("hello\r\n");
    uart_mock_reset();
    TEST_ASSERT_EQUAL_INT(LINE_OK, line_send(&uart_mock_ops, ""));
    check_data("\r\n");
}

/* Mock chỉ nhận 1 byte mỗi lần: line_send phải lặp đến khi gửi đủ. */
static void test_short_writes_are_completed(void)
{
    uart_mock_set_max_write(1u);
    TEST_ASSERT_EQUAL_INT(LINE_OK, line_send(&uart_mock_ops, "abc"));
    check_data("abc\r\n");
    TEST_ASSERT_EQUAL_UINT(5u, uart_mock_write_calls());

    uart_mock_reset();
    uart_mock_set_max_write(3u);
    TEST_ASSERT_EQUAL_INT(LINE_OK, line_send(&uart_mock_ops, "0123456789"));
    check_data("0123456789\r\n");
}

static void test_write_error_stops_and_reports(void)
{
    uart_mock_fail_after(2u);
    TEST_ASSERT_EQUAL_INT(LINE_ERR_WRITE, line_send(&uart_mock_ops, "ABCDE"));
    check_data("AB");                       /* không gửi thêm sau lỗi */
}

static int zero_write(const uint8_t *d, size_t n) { (void)d; (void)n; return 0; }

static void test_zero_progress_does_not_loop_forever(void)
{
    static const uart_ops_t stuck = { .init = NULL, .write = zero_write };
    TEST_ASSERT_EQUAL_INT(LINE_ERR_WRITE, line_send(&stuck, "x"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_open_calls_init);
    RUN_TEST(test_open_reports_init_failure);
    RUN_TEST(test_invalid_arguments);
    RUN_TEST(test_send_appends_crlf);
    RUN_TEST(test_short_writes_are_completed);
    RUN_TEST(test_write_error_stops_and_reports);
    RUN_TEST(test_zero_progress_does_not_loop_forever);
    return UNITY_END();
}
