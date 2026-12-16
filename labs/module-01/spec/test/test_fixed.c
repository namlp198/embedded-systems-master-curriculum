#include <math.h>
#include "unity.h"
#include "fixed.h"

void setUp(void) {}
void tearDown(void) {}

/* LCG co dinh: ket qua giong nhau tren moi may. */
static uint32_t g_seed = 2024u;
static uint32_t rnd(void) { g_seed = g_seed * 1664525u + 1013904223u; return g_seed; }

static double clampd(double x, double lo, double hi) { return x < lo ? lo : (x > hi ? hi : x); }

/* ---------- Q15 ---------- */
static void test_q15_saturation(void)
{
    TEST_ASSERT_EQUAL_INT16(32767, q15_add(30000, 30000));
    TEST_ASSERT_EQUAL_INT16(-32768, q15_add(-30000, -30000));
    TEST_ASSERT_EQUAL_INT16(-32768, q15_sub(-30000, 30000));
    TEST_ASSERT_EQUAL_INT16(32767, q15_sub(30000, -30000));
    TEST_ASSERT_EQUAL_INT16(32767, q15_mul(Q15_MIN, Q15_MIN));   /* (-1)*(-1) = 1 khong bieu dien duoc */
    TEST_ASSERT_EQUAL_INT16(32767, q15_sat(100000));
    TEST_ASSERT_EQUAL_INT16(-32768, q15_sat(-100000));
    TEST_ASSERT_EQUAL_INT16(123, q15_sat(123));
}

static void test_q15_known_values(void)
{
    TEST_ASSERT_EQUAL_INT16(16384, q15_from_double(0.5));
    TEST_ASSERT_EQUAL_INT16(-16384, q15_from_double(-0.5));
    TEST_ASSERT_EQUAL_INT16(32767, q15_from_double(1.0));
    TEST_ASSERT_EQUAL_INT16(-32768, q15_from_double(-1.0));
    TEST_ASSERT_EQUAL_INT16(32767, q15_from_double(7.5));
    TEST_ASSERT_EQUAL_INT16(-32768, q15_from_double(-7.5));
    TEST_ASSERT_EQUAL_INT16(0, q15_from_double(NAN));
    TEST_ASSERT_EQUAL_INT16(1, q15_from_double(0.75 / 32768.0));      /* 0.75 LSB -> 1 */
    TEST_ASSERT_EQUAL_INT16(0, q15_from_double(0.25 / 32768.0));
    TEST_ASSERT_EQUAL_INT16(8192, q15_mul(16384, 16384));              /* 0.5 * 0.5 = 0.25 */
    TEST_ASSERT_EQUAL_INT16(16384, q15_div(8192, 16384));              /* 0.25 / 0.5 = 0.5 */
    TEST_ASSERT_EQUAL_DOUBLE(0.5, q15_to_double(16384));
    TEST_ASSERT_EQUAL_DOUBLE(-1.0, q15_to_double(Q15_MIN));
}

static void test_q15_div_by_zero(void)
{
    TEST_ASSERT_EQUAL_INT16(32767, q15_div(100, 0));
    TEST_ASSERT_EQUAL_INT16(-32768, q15_div(-100, 0));
    TEST_ASSERT_EQUAL_INT16(0, q15_div(0, 0));
    TEST_ASSERT_EQUAL_INT16(32767, q15_div(Q15_MIN, Q15_MIN) );        /* = 1.0 -> bao hoa */
}

static void test_q15_random_vs_double(void)
{
    for (int i = 0; i < 1000; i++) {
        q15_t a = (q15_t)(rnd() >> 16);
        q15_t b = (q15_t)(rnd() >> 16);
        TEST_ASSERT_EQUAL_INT16_MESSAGE(q15_sat((int32_t)a + b), q15_add(a, b), "add");
        TEST_ASSERT_EQUAL_INT16_MESSAGE(q15_sat((int32_t)a - b), q15_sub(a, b), "sub");

        double em = clampd((double)a * (double)b / 32768.0, -32768.0, 32767.0);
        TEST_ASSERT_TRUE_MESSAGE(fabs((double)q15_mul(a, b) - em) <= 1.0, "mul > 1 LSB");

        if (b != 0) {
            double ed = clampd((double)a / (double)b * 32768.0, -32768.0, 32767.0);
            TEST_ASSERT_TRUE_MESSAGE(fabs((double)q15_div(a, b) - ed) <= 1.0, "div > 1 LSB");
        }
    }
}

static void test_q15_conversion_roundtrip(void)
{
    for (int32_t v = -32768; v <= 32767; v += 7) {
        TEST_ASSERT_EQUAL_INT16((q15_t)v, q15_from_double(q15_to_double((q15_t)v)));
    }
}

/* ---------- Q16.16 ---------- */
static void test_q16_known_values(void)
{
    TEST_ASSERT_EQUAL_INT32(65536, q16_from_double(1.0));
    TEST_ASSERT_EQUAL_INT32(98304, q16_from_double(1.5));
    TEST_ASSERT_EQUAL_INT32(-98304, q16_from_double(-1.5));
    TEST_ASSERT_EQUAL_INT32(Q16_MAX, q16_from_double(40000.0));
    TEST_ASSERT_EQUAL_INT32(Q16_MIN, q16_from_double(-40000.0));
    TEST_ASSERT_EQUAL_INT32(0, q16_from_double(NAN));
    TEST_ASSERT_EQUAL_INT32(Q16_MIN, q16_from_double(-32768.0));
    TEST_ASSERT_EQUAL_INT32(2 * 65536, q16_mul(q16_from_double(4.0), q16_from_double(0.5)));
    TEST_ASSERT_EQUAL_INT32(3 * 65536, q16_div(q16_from_double(1.5), q16_from_double(0.5)));
    TEST_ASSERT_EQUAL_DOUBLE(2.5, q16_to_double(163840));
}

static void test_q16_saturation_and_div_zero(void)
{
    TEST_ASSERT_EQUAL_INT32(Q16_MAX, q16_add(Q16_MAX, 1));
    TEST_ASSERT_EQUAL_INT32(Q16_MIN, q16_sub(Q16_MIN, 1));
    TEST_ASSERT_EQUAL_INT32(Q16_MAX, q16_mul(q16_from_double(200.0), q16_from_double(200.0)));
    TEST_ASSERT_EQUAL_INT32(Q16_MIN, q16_mul(q16_from_double(200.0), q16_from_double(-200.0)));
    TEST_ASSERT_EQUAL_INT32(Q16_MAX, q16_div(65536, 0));
    TEST_ASSERT_EQUAL_INT32(Q16_MIN, q16_div(-65536, 0));
    TEST_ASSERT_EQUAL_INT32(0, q16_div(0, 0));
    TEST_ASSERT_EQUAL_INT32(Q16_MAX, q16_div(Q16_MIN, -1));            /* tuc 32768 -> bao hoa, khong tran */
    TEST_ASSERT_EQUAL_INT32(Q16_MAX, q16_sat(INT64_MAX));
    TEST_ASSERT_EQUAL_INT32(Q16_MIN, q16_sat(INT64_MIN));
}

static void test_q16_random_vs_double(void)
{
    for (int i = 0; i < 1000; i++) {
        q16_t a = (q16_t)rnd();
        q16_t b = (q16_t)rnd();
        TEST_ASSERT_EQUAL_INT32_MESSAGE(q16_sat((int64_t)a + b), q16_add(a, b), "add");
        TEST_ASSERT_EQUAL_INT32_MESSAGE(q16_sat((int64_t)a - b), q16_sub(a, b), "sub");

        double lo = -2147483648.0, hi = 2147483647.0;
        double em = clampd((double)a * (double)b / 65536.0, lo, hi);
        TEST_ASSERT_TRUE_MESSAGE(fabs((double)q16_mul(a, b) - em) <= 1.0, "mul > 1 LSB");
        if (b != 0) {
            double ed = clampd((double)a / (double)b * 65536.0, lo, hi);
            TEST_ASSERT_TRUE_MESSAGE(fabs((double)q16_div(a, b) - ed) <= 1.0, "div > 1 LSB");
        }
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_q15_saturation);
    RUN_TEST(test_q15_known_values);
    RUN_TEST(test_q15_div_by_zero);
    RUN_TEST(test_q15_random_vs_double);
    RUN_TEST(test_q15_conversion_roundtrip);
    RUN_TEST(test_q16_known_values);
    RUN_TEST(test_q16_saturation_and_div_zero);
    RUN_TEST(test_q16_random_vs_double);
    return UNITY_END();
}
