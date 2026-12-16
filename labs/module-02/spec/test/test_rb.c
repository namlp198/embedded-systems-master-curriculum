#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include "unity.h"
#include "rb.h"

void setUp(void) {}
void tearDown(void) {}

static void test_init_validation(void)
{
    uint8_t s[8];
    rb_t r;
    TEST_ASSERT_FALSE(rb_init(NULL, s, 8));
    TEST_ASSERT_FALSE(rb_init(&r, NULL, 8));
    TEST_ASSERT_FALSE(rb_init(&r, s, 0));
    TEST_ASSERT_FALSE(rb_init(&r, s, 1));
    TEST_ASSERT_FALSE(rb_init(&r, s, 3));
    TEST_ASSERT_FALSE(rb_init(&r, s, 6));
    TEST_ASSERT_TRUE(rb_init(&r, s, 2));
    TEST_ASSERT_TRUE(rb_init(&r, s, 8));
    TEST_ASSERT_EQUAL_UINT32(7u, rb_capacity(&r));
    TEST_ASSERT_EQUAL_UINT32(0u, rb_capacity(NULL));
}

static void test_empty_and_null(void)
{
    uint8_t s[4], b = 0x55;
    rb_t r;
    TEST_ASSERT_TRUE(rb_init(&r, s, 4));
    TEST_ASSERT_FALSE(rb_get(&r, &b));
    TEST_ASSERT_EQUAL_HEX8(0x55, b);
    TEST_ASSERT_EQUAL_UINT32(0u, rb_count(&r));
    TEST_ASSERT_FALSE(rb_put(NULL, 1));
    TEST_ASSERT_FALSE(rb_get(NULL, &b));
    TEST_ASSERT_EQUAL_UINT32(0u, rb_count(NULL));
}

static void test_get_null_out_does_not_consume(void)
{
    uint8_t s[4], b = 0;
    rb_t r;
    TEST_ASSERT_TRUE(rb_init(&r, s, 4));
    TEST_ASSERT_TRUE(rb_put(&r, 0x42));
    TEST_ASSERT_FALSE(rb_get(&r, NULL));
    TEST_ASSERT_EQUAL_UINT32(1u, rb_count(&r));
    TEST_ASSERT_TRUE(rb_get(&r, &b));
    TEST_ASSERT_EQUAL_HEX8(0x42, b);
}

static void test_full_then_drain_in_order(void)
{
    uint8_t s[8], b;
    rb_t r;
    TEST_ASSERT_TRUE(rb_init(&r, s, 8));
    for (uint8_t i = 0; i < 7; i++) { TEST_ASSERT_TRUE(rb_put(&r, (uint8_t)(10 + i))); }
    TEST_ASSERT_FALSE(rb_put(&r, 99));                      /* đầy: sức chứa = size - 1 */
    TEST_ASSERT_EQUAL_UINT32(7u, rb_count(&r));
    for (uint8_t i = 0; i < 7; i++) {
        TEST_ASSERT_TRUE(rb_get(&r, &b));
        TEST_ASSERT_EQUAL_HEX8(10 + i, b);
    }
    TEST_ASSERT_FALSE(rb_get(&r, &b));
}

static void test_wraparound_many_times(void)
{
    uint8_t s[8], b;
    rb_t r;
    uint8_t put = 0, get = 0;
    TEST_ASSERT_TRUE(rb_init(&r, s, 8));
    for (int round = 0; round < 1000; round++) {
        unsigned n = 1u + (unsigned)(round % 7);            /* 1..7 */
        for (unsigned i = 0; i < n; i++) { TEST_ASSERT_TRUE(rb_put(&r, put++)); }
        for (unsigned i = 0; i < n; i++) { TEST_ASSERT_TRUE(rb_get(&r, &b)); TEST_ASSERT_EQUAL_HEX8(get++, b); }
    }
    TEST_ASSERT_EQUAL_UINT32(0u, rb_count(&r));
}

/* ---- hai luồng thật: 10^7 byte, không mất, không đổi thứ tự ---- */
#define N_BYTES 10000000u
static rb_t g_rb;
static uint8_t g_storage[1024];
static _Atomic uint32_t g_bad;

static void *producer(void *arg)
{
    (void)arg;
    for (uint32_t i = 0; i < N_BYTES; i++) {
        while (!rb_put(&g_rb, (uint8_t)i)) { sched_yield(); }
    }
    return NULL;
}

static void *consumer(void *arg)
{
    (void)arg;
    for (uint32_t i = 0; i < N_BYTES; i++) {
        uint8_t b;
        while (!rb_get(&g_rb, &b)) { sched_yield(); }
        if (b != (uint8_t)i) { atomic_fetch_add(&g_bad, 1u); }
    }
    return NULL;
}

static void test_two_threads_ten_million_bytes(void)
{
    pthread_t p, c;
    atomic_store(&g_bad, 0u);
    TEST_ASSERT_TRUE(rb_init(&g_rb, g_storage, sizeof g_storage));
    TEST_ASSERT_EQUAL_INT(0, pthread_create(&c, NULL, consumer, NULL));
    TEST_ASSERT_EQUAL_INT(0, pthread_create(&p, NULL, producer, NULL));
    pthread_join(p, NULL);
    pthread_join(c, NULL);
    TEST_ASSERT_EQUAL_UINT32(0u, atomic_load(&g_bad));
    TEST_ASSERT_EQUAL_UINT32(0u, rb_count(&g_rb));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_validation);
    RUN_TEST(test_empty_and_null);
    RUN_TEST(test_get_null_out_does_not_consume);
    RUN_TEST(test_full_then_drain_in_order);
    RUN_TEST(test_wraparound_many_times);
    RUN_TEST(test_two_threads_ten_million_bytes);
    return UNITY_END();
}
