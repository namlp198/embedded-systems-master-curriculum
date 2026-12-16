#include "unity.h"
#include "bits.h"

void setUp(void) {}
void tearDown(void) {}

static void test_set_clear_toggle(void)
{
    uint32_t r = 0;
    bits_set(&r, 5);     TEST_ASSERT_EQUAL_HEX32(0x20u, r);
    bits_toggle(&r, 0);  TEST_ASSERT_EQUAL_HEX32(0x21u, r);
    bits_clear(&r, 5);   TEST_ASSERT_EQUAL_HEX32(0x01u, r);
}

static void test_field_roundtrip(void)
{
    uint32_t r = 0xFFFFFFFFu;
    bits_set_field(&r, 10, 2, 0x1u);   /* như đặt MODER của PA5 = output */
    TEST_ASSERT_EQUAL_HEX32(0x1u, bits_get_field(r, 10, 2));
    TEST_ASSERT_EQUAL_HEX32(0xFFFFF7FFu, r);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_set_clear_toggle);
    RUN_TEST(test_field_roundtrip);
    return UNITY_END();
}
