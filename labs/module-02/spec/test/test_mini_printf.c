#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "unity.h"
#include "mini_printf.h"

void setUp(void) {}
void tearDown(void) {}

#define SAME(...) do {                                                   \
        char a_[96], b_[96];                                              \
        int ra_ = mini_snprintf(a_, sizeof a_, __VA_ARGS__);              \
        int rb_ = snprintf(b_, sizeof b_, __VA_ARGS__);                   \
        TEST_ASSERT_EQUAL_INT(rb_, ra_);                                  \
        TEST_ASSERT_EQUAL_STRING(b_, a_);                                 \
    } while (0)

static void test_matches_snprintf(void)
{
    SAME("%d", 0);
    SAME("%d", 42);
    SAME("%d", -42);
    SAME("%d", INT_MAX);
    SAME("%d", INT_MIN);
    SAME("%u", 0u);
    SAME("%u", UINT_MAX);
    SAME("%x", 0u);
    SAME("%x", 0xDEADBEEFu);
    SAME("%x", 255u);
    SAME("%s", "hello");
    SAME("%s", "");
    SAME("%c%c", 'o', 'k');
    SAME("100%%");
    SAME("no format at all");
    SAME("T=%d C, id=0x%x, name=%s, %u%%", -5, 0xABu, "sensor", 99u);
}

static void test_null_string(void)
{
    char out[16];
    TEST_ASSERT_EQUAL_INT(6, mini_snprintf(out, sizeof out, "%s", (const char *)NULL));
    TEST_ASSERT_EQUAL_STRING("(null)", out);
}

static void test_truncation_follows_snprintf(void)
{
    char out[6];
    TEST_ASSERT_EQUAL_INT(11, mini_snprintf(out, sizeof out, "%s", "hello world"));
    TEST_ASSERT_EQUAL_STRING("hello", out);
    char one[1] = { 'x' };
    TEST_ASSERT_EQUAL_INT(11, mini_snprintf(one, sizeof one, "%s", "hello world"));
    TEST_ASSERT_EQUAL_CHAR('\0', one[0]);
    char sentinel[4] = { 'a', 'b', 'c', 'd' };
    TEST_ASSERT_EQUAL_INT(5, mini_snprintf(sentinel, 0, "%d", 12345));
    TEST_ASSERT_EQUAL_MEMORY("abcd", sentinel, 4);                      /* size 0: không ghi gì */
    TEST_ASSERT_EQUAL_INT(5, mini_snprintf(NULL, 0, "%d", 12345));
}

static void test_unknown_specifier_and_trailing_percent(void)
{
    char out[16];
    TEST_ASSERT_EQUAL_INT(2, mini_snprintf(out, sizeof out, "%q"));
    TEST_ASSERT_EQUAL_STRING("%q", out);
    TEST_ASSERT_EQUAL_INT(2, mini_snprintf(out, sizeof out, "a%"));
    TEST_ASSERT_EQUAL_STRING("a%", out);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_matches_snprintf);
    RUN_TEST(test_null_string);
    RUN_TEST(test_truncation_follows_snprintf);
    RUN_TEST(test_unknown_specifier_and_trailing_percent);
    return UNITY_END();
}
