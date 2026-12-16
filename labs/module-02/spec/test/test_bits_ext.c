#include "unity.h"
#include "bits_ext.h"

void setUp(void) {}
void tearDown(void) {}

static uint32_t g_seed = 99u;
static uint32_t rnd(void) { g_seed = g_seed * 1664525u + 1013904223u; return g_seed; }

static void test_count_known(void)
{
    TEST_ASSERT_EQUAL_UINT(0u, bits_count(0u));
    TEST_ASSERT_EQUAL_UINT(32u, bits_count(0xFFFFFFFFu));
    TEST_ASSERT_EQUAL_UINT(2u, bits_count(0x80000001u));
    TEST_ASSERT_EQUAL_UINT(16u, bits_count(0xF0F0F0F0u));
}

static void test_count_matches_naive(void)
{
    for (int i = 0; i < 1000; i++) {
        uint32_t x = rnd(), n = 0;
        for (unsigned b = 0; b < 32u; b++) { n += (x >> b) & 1u; }
        TEST_ASSERT_EQUAL_UINT(n, bits_count(x));
    }
}

static void test_reverse(void)
{
    TEST_ASSERT_EQUAL_HEX32(0u, bits_reverse(0u));
    TEST_ASSERT_EQUAL_HEX32(0x80000000u, bits_reverse(1u));
    TEST_ASSERT_EQUAL_HEX32(0x1E6A2C48u, bits_reverse(0x12345678u));
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFFu, bits_reverse(0xFFFFFFFFu));
    for (int i = 0; i < 1000; i++) {
        uint32_t x = rnd();
        TEST_ASSERT_EQUAL_HEX32(x, bits_reverse(bits_reverse(x)));
        TEST_ASSERT_EQUAL_UINT(bits_count(x), bits_count(bits_reverse(x)));
    }
}

static void test_rotate_known(void)
{
    TEST_ASSERT_EQUAL_HEX32(0x00000003u, bits_rotl(0x80000001u, 1u));
    TEST_ASSERT_EQUAL_HEX32(0x80000001u, bits_rotr(0x00000003u, 1u));
    TEST_ASSERT_EQUAL_HEX32(0x12345678u, bits_rotl(0x12345678u, 0u));
    TEST_ASSERT_EQUAL_HEX32(0x12345678u, bits_rotr(0x12345678u, 0u));
}

/* n = 0 và n >= 32 là nơi `x << (32 - n)` / `x << n` gây UB. */
static void test_rotate_any_count(void)
{
    const uint32_t x = 0x12345678u;
    TEST_ASSERT_EQUAL_HEX32(x, bits_rotl(x, 32u));
    TEST_ASSERT_EQUAL_HEX32(x, bits_rotr(x, 64u));
    TEST_ASSERT_EQUAL_HEX32(bits_rotl(x, 1u), bits_rotl(x, 33u));
    TEST_ASSERT_EQUAL_HEX32(bits_rotl(x, 4u), bits_rotl(x, 100u));
    for (unsigned n = 0; n < 70u; n++) {
        TEST_ASSERT_EQUAL_HEX32(bits_rotl(x, n), bits_rotr(x, (32u - (n % 32u)) % 32u));
        TEST_ASSERT_EQUAL_HEX32(x, bits_rotr(bits_rotl(x, n), n));
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_count_known);
    RUN_TEST(test_count_matches_naive);
    RUN_TEST(test_reverse);
    RUN_TEST(test_rotate_known);
    RUN_TEST(test_rotate_any_count);
    return UNITY_END();
}
