#include <string.h>
#include "unity.h"
#include "crc8.h"

void setUp(void) {}
void tearDown(void) {}

static void test_check_value(void)
{
    const uint8_t *s = (const uint8_t *)"123456789";
    TEST_ASSERT_EQUAL_HEX8(0xF4, crc8_bitwise(s, 9));
    TEST_ASSERT_EQUAL_HEX8(0xF4, crc8_table(s, 9));
}

static void test_empty_and_single(void)
{
    TEST_ASSERT_EQUAL_HEX8(0x00, crc8_bitwise(NULL, 0));
    TEST_ASSERT_EQUAL_HEX8(0x00, crc8_table(NULL, 0));
    const uint8_t one = 0x01;
    TEST_ASSERT_EQUAL_HEX8(0x07, crc8_bitwise(&one, 1));
    TEST_ASSERT_EQUAL_HEX8(0x07, crc8_table(&one, 1));
}

static void test_both_agree_on_random_data(void)
{
    uint32_t x = 12345u;
    for (int round = 0; round < 200; round++) {
        uint8_t buf[64];
        size_t n = (size_t)(round % 65);
        for (size_t i = 0; i < n; i++) { x = x * 1664525u + 1013904223u; buf[i] = (uint8_t)(x >> 24); }
        TEST_ASSERT_EQUAL_HEX8(crc8_bitwise(buf, n), crc8_table(buf, n));
    }
}

static void test_detects_every_single_bit_flip(void)
{
    uint8_t buf[16];
    memset(buf, 0x5A, sizeof buf);
    uint8_t good = crc8_table(buf, sizeof buf);
    for (size_t i = 0; i < sizeof buf; i++) {
        for (unsigned b = 0; b < 8; b++) {
            buf[i] ^= (uint8_t)(1u << b);
            TEST_ASSERT_NOT_EQUAL(good, crc8_table(buf, sizeof buf));
            buf[i] ^= (uint8_t)(1u << b);
        }
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_check_value);
    RUN_TEST(test_empty_and_single);
    RUN_TEST(test_both_agree_on_random_data);
    RUN_TEST(test_detects_every_single_bit_flip);
    return UNITY_END();
}
