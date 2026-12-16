#include <limits.h>
#include "unity.h"
#include "quad.h"

void setUp(void) {}
void tearDown(void) {}

static const uint8_t FWD[4] = { 0, 2, 3, 1 };      /* 00 -> 10 -> 11 -> 01 */

static void step_to(quad_t *q, uint8_t state, int *ret)
{
    *ret = quad_update(q, (uint8_t)(state >> 1), (uint8_t)(state & 1u));
}

static void test_forward_four_counts_per_cycle(void)
{
    quad_t q;
    int r;
    quad_init(&q, 0, 0);
    for (int cycle = 0; cycle < 10; cycle++) {
        for (int i = 1; i <= 4; i++) {
            step_to(&q, FWD[i % 4], &r);
            TEST_ASSERT_EQUAL_INT(1, r);
        }
    }
    TEST_ASSERT_EQUAL_INT32(40, q.position);
    TEST_ASSERT_EQUAL_UINT32(0u, q.errors);
}

static void test_reverse_counts_down(void)
{
    quad_t q;
    int r;
    quad_init(&q, 0, 0);
    for (int i = 3; i >= 0; i--) {
        step_to(&q, FWD[i], &r);
        TEST_ASSERT_EQUAL_INT(-1, r);
    }
    TEST_ASSERT_EQUAL_INT32(-4, q.position);
}

static void test_no_change_returns_zero(void)
{
    quad_t q;
    quad_init(&q, 1, 1);
    for (int i = 0; i < 100; i++) { TEST_ASSERT_EQUAL_INT(0, quad_update(&q, 1, 1)); }
    TEST_ASSERT_EQUAL_INT32(0, q.position);
    TEST_ASSERT_EQUAL_UINT32(0u, q.errors);
}

/* Rung quanh một cạnh: +1 rồi -1 phải triệt tiêu, không tích lũy */
static void test_edge_jitter_cancels(void)
{
    quad_t q;
    quad_init(&q, 0, 0);
    for (int i = 0; i < 1000; i++) {
        TEST_ASSERT_EQUAL_INT(1, quad_update(&q, 1, 0));
        TEST_ASSERT_EQUAL_INT(-1, quad_update(&q, 0, 0));
    }
    TEST_ASSERT_EQUAL_INT32(0, q.position);
    TEST_ASSERT_EQUAL_UINT32(0u, q.errors);
}

static void test_double_step_is_error_but_resyncs(void)
{
    quad_t q;
    quad_init(&q, 0, 0);
    TEST_ASSERT_EQUAL_INT(0, quad_update(&q, 1, 1));            /* 00 -> 11 */
    TEST_ASSERT_EQUAL_UINT32(1u, q.errors);
    TEST_ASSERT_EQUAL_INT32(0, q.position);
    TEST_ASSERT_EQUAL_INT(+1, quad_update(&q, 0, 1));           /* 11 -> 01 thuận: đã đồng bộ lại */
    TEST_ASSERT_EQUAL_INT(0, quad_update(&q, 1, 0));            /* 01 -> 10: lỗi */
    TEST_ASSERT_EQUAL_UINT32(2u, q.errors);
    TEST_ASSERT_EQUAL_INT32(1, q.position);
}

static void test_all_sixteen_transitions(void)
{
    /* thuận = +1, nghịch = -1, giữ = 0, nhảy đôi = lỗi (vị trí không đổi) */
    for (uint8_t from = 0; from < 4; from++) {
        for (uint8_t to = 0; to < 4; to++) {
            quad_t q;
            quad_init(&q, (uint8_t)(from >> 1), (uint8_t)(from & 1u));
            const int r = quad_update(&q, (uint8_t)(to >> 1), (uint8_t)(to & 1u));
            int fi = 0, ti = 0;
            for (int k = 0; k < 4; k++) { if (FWD[k] == from) { fi = k; } if (FWD[k] == to) { ti = k; } }
            const int d = (ti - fi + 4) % 4;
            const int expect = (d == 0) ? 0 : (d == 1) ? 1 : (d == 3) ? -1 : 0;
            TEST_ASSERT_EQUAL_INT_MESSAGE(expect, r, "chuyen trang thai");
            TEST_ASSERT_EQUAL_UINT32((d == 2) ? 1u : 0u, q.errors);
            TEST_ASSERT_EQUAL_INT32(expect, q.position);
        }
    }
}

static void test_nonzero_inputs_are_one_and_null_safe(void)
{
    quad_t q;
    quad_init(&q, 5, 0);                                        /* A = 1, B = 0 */
    TEST_ASSERT_EQUAL_UINT8(2u, q.state);
    TEST_ASSERT_EQUAL_INT(1, quad_update(&q, 200, 77));         /* 10 -> 11 */
    quad_init(NULL, 0, 0);
    TEST_ASSERT_EQUAL_INT(0, quad_update(NULL, 1, 0));
}

static void test_position_wraps_without_ub(void)
{
    quad_t q;
    quad_init(&q, 0, 0);
    q.position = INT32_MAX;
    TEST_ASSERT_EQUAL_INT(1, quad_update(&q, 1, 0));
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, q.position);
}

static void test_velocity(void)
{
    /* 600 xung/vòng/kênh: một vòng = 2400 đếm; 2400 đếm trong 1 s = 1 vòng/s */
    TEST_ASSERT_EQUAL_DOUBLE(1.0, quad_rev_per_s(2400, 1.0, 600u));
    TEST_ASSERT_EQUAL_DOUBLE(-0.5, quad_rev_per_s(-600, 0.5, 600u));
    TEST_ASSERT_EQUAL_DOUBLE(0.0, quad_rev_per_s(100, 0.0, 600u));
    TEST_ASSERT_EQUAL_DOUBLE(0.0, quad_rev_per_s(100, 1.0, 0u));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_forward_four_counts_per_cycle);
    RUN_TEST(test_reverse_counts_down);
    RUN_TEST(test_no_change_returns_zero);
    RUN_TEST(test_edge_jitter_cancels);
    RUN_TEST(test_double_step_is_error_but_resyncs);
    RUN_TEST(test_all_sixteen_transitions);
    RUN_TEST(test_nonzero_inputs_are_one_and_null_safe);
    RUN_TEST(test_position_wraps_without_ub);
    RUN_TEST(test_velocity);
    return UNITY_END();
}
