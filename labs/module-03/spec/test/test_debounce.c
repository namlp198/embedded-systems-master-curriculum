#include "unity.h"
#include "debounce.h"

void setUp(void) {}
void tearDown(void) {}

static uint32_t g_seed = 31337u;
static uint32_t rnd(void) { g_seed = g_seed * 1664525u + 1013904223u; return g_seed >> 8; }

static void test_idle_high_start_gives_no_phantom_edge(void)
{
    debounce_t d;
    debounce_init(&d, 1u);                      /* nút kéo lên, chưa nhấn */
    for (int i = 0; i < 100; i++) { TEST_ASSERT_FALSE(debounce_update(&d, 1u, 5u)); }
    TEST_ASSERT_EQUAL_UINT8(1u, d.stable);
}

static void test_needs_exactly_n_consecutive_samples(void)
{
    debounce_t d;
    debounce_init(&d, 1u);
    for (int i = 0; i < 4; i++) { TEST_ASSERT_FALSE(debounce_update(&d, 0u, 5u)); }
    TEST_ASSERT_EQUAL_UINT8(1u, d.stable);
    TEST_ASSERT_TRUE(debounce_update(&d, 0u, 5u));              /* mẫu thứ 5 */
    TEST_ASSERT_EQUAL_UINT8(0u, d.stable);
    for (int i = 0; i < 50; i++) { TEST_ASSERT_FALSE(debounce_update(&d, 0u, 5u)); }   /* chỉ báo một lần */
}

static void test_glitch_shorter_than_n_is_ignored(void)
{
    debounce_t d;
    debounce_init(&d, 1u);
    for (unsigned run = 1; run < 5; run++) {
        for (unsigned i = 0; i < run; i++) { TEST_ASSERT_FALSE(debounce_update(&d, 0u, 5u)); }
        TEST_ASSERT_FALSE(debounce_update(&d, 1u, 5u));
    }
    TEST_ASSERT_EQUAL_UINT8(1u, d.stable);
}

static void test_alternating_input_never_fires(void)
{
    debounce_t d;
    debounce_init(&d, 0u);
    for (int i = 0; i < 1000; i++) { TEST_ASSERT_FALSE(debounce_update(&d, (uint8_t)(i & 1), 2u)); }
}

static void test_n_zero_and_one_react_immediately_and_nonzero_is_one(void)
{
    debounce_t d;
    debounce_init(&d, 0u);
    TEST_ASSERT_TRUE(debounce_update(&d, 7u, 0u));              /* mọi giá trị khác 0 là mức 1 */
    TEST_ASSERT_EQUAL_UINT8(1u, d.stable);
    TEST_ASSERT_FALSE(debounce_update(&d, 1u, 1u));
    TEST_ASSERT_TRUE(debounce_update(&d, 0u, 1u));
}

static void test_large_n_and_counter_saturation(void)
{
    debounce_t d;
    debounce_init(&d, 0u);
    for (int i = 0; i < 1000; i++) { (void)debounce_update(&d, 0u, 255u); }   /* count không được tràn về 0 */
    for (int i = 0; i < 254; i++) { TEST_ASSERT_FALSE(debounce_update(&d, 1u, 255u)); }
    TEST_ASSERT_TRUE(debounce_update(&d, 1u, 255u));
}

static void test_null_is_safe(void)
{
    debounce_init(NULL, 0u);
    TEST_ASSERT_FALSE(debounce_update(NULL, 1u, 3u));
}

/* Mô phỏng nút: idle 1, nhấn lúc t_press, dội B ms (mỗi ms ngẫu nhiên 0/1), rồi giữ 0; nhả tương tự. */
static void run_press_release(unsigned bounce_ms, uint8_t n, unsigned *press_events, unsigned *release_events,
                              unsigned *press_latency)
{
    debounce_t d;
    const unsigned t_press = 30, hold = 200, t_release = t_press + hold;
    debounce_init(&d, 1u);
    *press_events = *release_events = 0;
    *press_latency = 0;
    for (unsigned t = 0; t < 500; t++) {
        uint8_t raw;
        if (t < t_press) { raw = 1; }
        else if (t < t_press + bounce_ms) { raw = (uint8_t)(rnd() & 1u); }
        else if (t < t_release) { raw = 0; }
        else if (t < t_release + bounce_ms) { raw = (uint8_t)(rnd() & 1u); }
        else { raw = 1; }
        if (debounce_update(&d, raw, n)) {
            if (d.stable == 0u) { (*press_events)++; *press_latency = t - t_press; }
            else { (*release_events)++; }
        }
    }
    TEST_ASSERT_EQUAL_UINT8(1u, d.stable);
}

static void test_random_bounce_shorter_than_n_gives_one_press_one_release(void)
{
    for (int trial = 0; trial < 500; trial++) {
        unsigned p, r, lat;
        const unsigned bounce = 1u + (unsigned)(trial % 4);     /* 1..4 ms */
        run_press_release(bounce, 5u, &p, &r, &lat);
        TEST_ASSERT_EQUAL_UINT(1u, p);
        TEST_ASSERT_EQUAL_UINT(1u, r);
        TEST_ASSERT_TRUE(lat + 1u >= 5u);                       /* không bao giờ nhanh hơn n mẫu */
        TEST_ASSERT_TRUE(lat < bounce + 5u);                    /* và không chậm hơn B + n */
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_idle_high_start_gives_no_phantom_edge);
    RUN_TEST(test_needs_exactly_n_consecutive_samples);
    RUN_TEST(test_glitch_shorter_than_n_is_ignored);
    RUN_TEST(test_alternating_input_never_fires);
    RUN_TEST(test_n_zero_and_one_react_immediately_and_nonzero_is_one);
    RUN_TEST(test_large_n_and_counter_saturation);
    RUN_TEST(test_null_is_safe);
    RUN_TEST(test_random_bounce_shorter_than_n_gives_one_press_one_release);
    return UNITY_END();
}
