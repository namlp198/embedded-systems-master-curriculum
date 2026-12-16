#include "unity.h"
#include "ticks.h"

void setUp(void) {}
void tearDown(void) {}

static void test_elapsed_no_wrap(void)
{
    TEST_ASSERT_EQUAL_UINT32(0u, tick_elapsed(100u, 100u));
    TEST_ASSERT_EQUAL_UINT32(50u, tick_elapsed(150u, 100u));
}

static void test_elapsed_across_wrap(void)
{
    TEST_ASSERT_EQUAL_UINT32(7u, tick_elapsed(5u, 0xFFFFFFFEu));
    TEST_ASSERT_EQUAL_UINT32(1u, tick_elapsed(0u, 0xFFFFFFFFu));
    TEST_ASSERT_EQUAL_UINT32(0u, tick_elapsed(0xFFFFFFFFu, 0xFFFFFFFFu));
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFFFu, tick_elapsed(0xFFFFFFFEu, 0xFFFFFFFFu));
}

static void test_reached_simple(void)
{
    TEST_ASSERT_TRUE(tick_reached(100u, 100u));
    TEST_ASSERT_TRUE(tick_reached(101u, 100u));
    TEST_ASSERT_FALSE(tick_reached(99u, 100u));
}

/* now >= deadline sai o ca hai truong hop nay. */
static void test_reached_across_wrap(void)
{
    TEST_ASSERT_TRUE(tick_reached(2u, 0xFFFFFFFFu));          /* deadline da qua 3 tick */
    TEST_ASSERT_FALSE(tick_reached(0xFFFFFFF0u, 5u));         /* con 21 tick nua */
    TEST_ASSERT_TRUE(tick_reached(5u, 5u));
    TEST_ASSERT_FALSE(tick_reached(0xFFFFFFFFu, 0u));         /* con 1 tick */
}

static void test_reached_boundary_of_half_range(void)
{
    TEST_ASSERT_TRUE(tick_reached(0x7FFFFFFFu, 0u));          /* 2^31 - 1 tick sau deadline */
    TEST_ASSERT_FALSE(tick_reached(0x80000000u, 0u));         /* tu day coi la "con o tuong lai" */
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_elapsed_no_wrap);
    RUN_TEST(test_elapsed_across_wrap);
    RUN_TEST(test_reached_simple);
    RUN_TEST(test_reached_across_wrap);
    RUN_TEST(test_reached_boundary_of_half_range);
    return UNITY_END();
}
