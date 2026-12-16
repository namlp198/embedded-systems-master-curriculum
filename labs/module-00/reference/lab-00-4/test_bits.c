#include "unity.h"
#include "bits.h"

void setUp(void) {}
void tearDown(void) {}

/* Biên trên: bit 31 là nơi `1 << 31` (signed) gây undefined behavior. */
static void test_set_bit31_keeps_others(void)
{
    uint32_t r = 0x1u;
    bits_set(&r, 31);
    TEST_ASSERT_EQUAL_HEX32(0x80000001u, r);
}

static void test_clear_only_target_bit(void)
{
    uint32_t r = 0xFFFFFFFFu;
    bits_clear(&r, 0);
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFEu, r);
}

static void test_toggle_twice_restores(void)
{
    uint32_t r = 0xA5A5A5A5u;
    bits_toggle(&r, 7);
    TEST_ASSERT_EQUAL_HEX32(0xA5A5A525u, r);
    bits_toggle(&r, 7);
    TEST_ASSERT_EQUAL_HEX32(0xA5A5A5A5u, r);
}

/* Giá trị rộng hơn field không được tràn sang bit bên cạnh. */
static void test_set_field_masks_oversized_value(void)
{
    uint32_t r = 0;
    bits_set_field(&r, 4, 2, 0xFFu);
    TEST_ASSERT_EQUAL_HEX32(0x30u, r);
}

static void test_set_field_replaces_old_value(void)
{
    uint32_t r = 0xFFFFFFFFu;
    bits_set_field(&r, 8, 4, 0x5u);
    TEST_ASSERT_EQUAL_HEX32(0xFFFFF5FFu, r);
}

/* width = 32: `1u << 32` là undefined behavior nên phải xử lý riêng. */
static void test_full_width_field(void)
{
    uint32_t r = 0x12345678u;
    TEST_ASSERT_EQUAL_HEX32(0x12345678u, bits_get_field(r, 0, 32));
    bits_set_field(&r, 0, 32, 0xDEADBEEFu);
    TEST_ASSERT_EQUAL_HEX32(0xDEADBEEFu, r);
}

static void test_top_field(void)
{
    TEST_ASSERT_EQUAL_HEX32(0xAu, bits_get_field(0xA0000000u, 28, 4));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_set_bit31_keeps_others);
    RUN_TEST(test_clear_only_target_bit);
    RUN_TEST(test_toggle_twice_restores);
    RUN_TEST(test_set_field_masks_oversized_value);
    RUN_TEST(test_set_field_replaces_old_value);
    RUN_TEST(test_full_width_field);
    RUN_TEST(test_top_field);
    return UNITY_END();
}
