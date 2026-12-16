#include <string.h>
#define HOST_TEST 1
#include "unity.h"
#include "gpio_drv.h"

gpio_regs_t fake_gpioa;

void setUp(void) { memset((void *)&fake_gpioa, 0, sizeof fake_gpioa); }
void tearDown(void) {}

static void fill_all_ones(void)
{
    fake_gpioa.MODER = fake_gpioa.OTYPER = fake_gpioa.OSPEEDR = fake_gpioa.PUPDR = 0xFFFFFFFFu;
    fake_gpioa.AFR[0] = fake_gpioa.AFR[1] = 0xFFFFFFFFu;
}

static void test_init_output_pin5_like_ld2(void)
{
    const gpio_cfg_t cfg = { GPIO_MODE_OUT, GPIO_OTYPE_PP, GPIO_PULL_NONE, GPIO_SPEED_HIGH, 0 };
    TEST_ASSERT_EQUAL_INT(0, gpio_init_pin(GPIOA, 5, &cfg));
    TEST_ASSERT_EQUAL_HEX32(0x1u << 10, fake_gpioa.MODER);
    TEST_ASSERT_EQUAL_HEX32(0x0u, fake_gpioa.OTYPER);
    TEST_ASSERT_EQUAL_HEX32(0x3u << 10, fake_gpioa.OSPEEDR);
    TEST_ASSERT_EQUAL_HEX32(0x0u, fake_gpioa.PUPDR);
}

static void test_init_touches_only_its_own_pin(void)
{
    const gpio_cfg_t cfg = { GPIO_MODE_IN, GPIO_OTYPE_PP, GPIO_PULL_DOWN, GPIO_SPEED_LOW, 0 };
    fill_all_ones();
    TEST_ASSERT_EQUAL_INT(0, gpio_init_pin(GPIOA, 13, &cfg));
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFFu & ~(0x3u << 26), fake_gpioa.MODER);              /* 00 */
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFFu & ~(0x1u << 13), fake_gpioa.OTYPER);             /* PP */
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFFu & ~(0x3u << 26), fake_gpioa.OSPEEDR);            /* low */
    TEST_ASSERT_EQUAL_HEX32((0xFFFFFFFFu & ~(0x3u << 26)) | (0x2u << 26), fake_gpioa.PUPDR);   /* down = 10 */
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFFu, fake_gpioa.AFR[0]);                             /* không AF: AFR giữ nguyên */
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFFu, fake_gpioa.AFR[1]);
}

static void test_init_alternate_function_registers(void)
{
    const gpio_cfg_t tx = { GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_PULL_UP, GPIO_SPEED_FAST, 7 };   /* USART2 TX = PA2 AF7 */
    const gpio_cfg_t sda = { GPIO_MODE_AF, GPIO_OTYPE_OD, GPIO_PULL_UP, GPIO_SPEED_MED, 4 };   /* chân 9 nằm ở AFRH */
    TEST_ASSERT_EQUAL_INT(0, gpio_init_pin(GPIOA, 2, &tx));
    TEST_ASSERT_EQUAL_HEX32(0x2u << 4, fake_gpioa.MODER);
    TEST_ASSERT_EQUAL_HEX32(0x7u << 8, fake_gpioa.AFR[0]);
    TEST_ASSERT_EQUAL_HEX32(0x0u, fake_gpioa.AFR[1]);
    TEST_ASSERT_EQUAL_INT(0, gpio_init_pin(GPIOA, 9, &sda));
    TEST_ASSERT_EQUAL_HEX32(0x4u << 4, fake_gpioa.AFR[1]);
    TEST_ASSERT_EQUAL_HEX32(0x1u << 9, fake_gpioa.OTYPER);
    TEST_ASSERT_EQUAL_HEX32(0x7u << 8, fake_gpioa.AFR[0]);                               /* không đè lên chân 2 */
}

static void test_init_replaces_old_af_value(void)
{
    const gpio_cfg_t cfg = { GPIO_MODE_AF, GPIO_OTYPE_PP, GPIO_PULL_NONE, GPIO_SPEED_LOW, 0 };
    fake_gpioa.AFR[0] = 0xFFFFFFFFu;
    TEST_ASSERT_EQUAL_INT(0, gpio_init_pin(GPIOA, 1, &cfg));
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFF0Fu, fake_gpioa.AFR[0]);
}

static void test_init_rejects_bad_arguments_without_writing(void)
{
    gpio_cfg_t cfg = { GPIO_MODE_OUT, GPIO_OTYPE_PP, GPIO_PULL_NONE, GPIO_SPEED_LOW, 0 };
    fill_all_ones();
    gpio_regs_t before;
    memcpy((void *)&before, (const void *)&fake_gpioa, sizeof before);
    TEST_ASSERT_EQUAL_INT(-1, gpio_init_pin(NULL, 1, &cfg));
    TEST_ASSERT_EQUAL_INT(-1, gpio_init_pin(GPIOA, 1, NULL));
    TEST_ASSERT_EQUAL_INT(-1, gpio_init_pin(GPIOA, 16, &cfg));
    cfg.mode = GPIO_MODE_AF; cfg.af = 16;
    TEST_ASSERT_EQUAL_INT(-1, gpio_init_pin(GPIOA, 1, &cfg));
    cfg.af = 0; cfg.pull = (gpio_pull_t)3;
    TEST_ASSERT_EQUAL_INT(-1, gpio_init_pin(GPIOA, 1, &cfg));
    TEST_ASSERT_EQUAL_MEMORY((const void *)&before, (const void *)&fake_gpioa, sizeof before);
}

static void test_set_clear_use_bsrr_only(void)
{
    fake_gpioa.ODR = 0xA5A5A5A5u;
    gpio_set(GPIOA, 5);
    TEST_ASSERT_EQUAL_HEX32(1u << 5, fake_gpioa.BSRR);
    gpio_clear(GPIOA, 5);
    TEST_ASSERT_EQUAL_HEX32(1u << 21, fake_gpioa.BSRR);
    gpio_set(GPIOA, 15);
    TEST_ASSERT_EQUAL_HEX32(1u << 15, fake_gpioa.BSRR);
    gpio_clear(GPIOA, 15);
    TEST_ASSERT_EQUAL_HEX32(1u << 31, fake_gpioa.BSRR);
    TEST_ASSERT_EQUAL_HEX32(0xA5A5A5A5u, fake_gpioa.ODR);    /* không đọc-sửa-ghi ODR */
}

static void test_toggle_follows_odr(void)
{
    fake_gpioa.ODR = 0u;
    gpio_toggle(GPIOA, 3);
    TEST_ASSERT_EQUAL_HEX32(1u << 3, fake_gpioa.BSRR);       /* đang 0 -> set */
    fake_gpioa.ODR = 1u << 3;
    gpio_toggle(GPIOA, 3);
    TEST_ASSERT_EQUAL_HEX32(1u << 19, fake_gpioa.BSRR);      /* đang 1 -> reset */
    fake_gpioa.ODR = 0xFFFFFFFFu & ~(1u << 7);
    gpio_toggle(GPIOA, 7);
    TEST_ASSERT_EQUAL_HEX32(1u << 7, fake_gpioa.BSRR);       /* chỉ ảnh hưởng chân 7 */
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFFFu & ~(1u << 7), fake_gpioa.ODR);
}

static void test_read_and_invalid_pins(void)
{
    fake_gpioa.IDR = 1u << 13;
    TEST_ASSERT_TRUE(gpio_read(GPIOA, 13));
    TEST_ASSERT_FALSE(gpio_read(GPIOA, 12));
    TEST_ASSERT_FALSE(gpio_read(GPIOA, 16));
    TEST_ASSERT_FALSE(gpio_read(NULL, 13));

    fake_gpioa.BSRR = 0x1234u;
    gpio_set(GPIOA, 16); gpio_clear(GPIOA, 200); gpio_toggle(GPIOA, 16);
    gpio_set(NULL, 1); gpio_clear(NULL, 1); gpio_toggle(NULL, 1);
    TEST_ASSERT_EQUAL_HEX32(0x1234u, fake_gpioa.BSRR);       /* pin sai: không ghi */
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_output_pin5_like_ld2);
    RUN_TEST(test_init_touches_only_its_own_pin);
    RUN_TEST(test_init_alternate_function_registers);
    RUN_TEST(test_init_replaces_old_af_value);
    RUN_TEST(test_init_rejects_bad_arguments_without_writing);
    RUN_TEST(test_set_clear_use_bsrr_only);
    RUN_TEST(test_toggle_follows_odr);
    RUN_TEST(test_read_and_invalid_pins);
    return UNITY_END();
}
