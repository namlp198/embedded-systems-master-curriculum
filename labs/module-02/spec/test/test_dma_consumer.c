#include <sched.h>
#include <string.h>
#include "unity.h"
#include "consumer.h"

void setUp(void) {}
void tearDown(void) {}

#define N 16u
static uint32_t g_buf[N];
static dma_sim_t g_dma;
static consumer_t g_c;

static void reset(void)
{
    memset(g_buf, 0, sizeof g_buf);
    consumer_init(&g_c, g_buf, N);
    dma_sim_init(&g_dma, g_buf, N, consumer_on_dma, &g_c);
}

static void test_poll_after_every_half_loses_nothing(void)
{
    reset();
    for (int i = 0; i < 100; i++) {
        dma_sim_step_half(&g_dma);
        TEST_ASSERT_EQUAL_UINT(N / 2u, consumer_poll(&g_c));
    }
    TEST_ASSERT_EQUAL_UINT64(100u * (N / 2u), g_c.samples);
    TEST_ASSERT_EQUAL_UINT32(0u, g_c.errors_gap);
    TEST_ASSERT_EQUAL_UINT32(0u, atomic_load(&g_c.overruns));
}

static void test_nothing_pending_means_nothing_processed(void)
{
    reset();
    TEST_ASSERT_EQUAL_UINT(0u, consumer_poll(&g_c));
    dma_sim_step_half(&g_dma);
    TEST_ASSERT_EQUAL_UINT32(DMA_HT, atomic_load(&g_c.pending));
    (void)consumer_poll(&g_c);
    TEST_ASSERT_EQUAL_UINT32(0u, atomic_load(&g_c.pending));
    TEST_ASSERT_EQUAL_UINT(0u, consumer_poll(&g_c));              /* không xử lý hai lần */
}

static void test_both_halves_pending_processed_in_order(void)
{
    reset();
    dma_sim_step_half(&g_dma);                                    /* HT */
    dma_sim_step_half(&g_dma);                                    /* TC */
    TEST_ASSERT_EQUAL_UINT(N, consumer_poll(&g_c));
    TEST_ASSERT_EQUAL_UINT32(0u, g_c.errors_gap);
    TEST_ASSERT_EQUAL_UINT32(0u, atomic_load(&g_c.overruns));
}

/* HT, TC, HT mà không ai poll: nửa đầu đã bị ghi đè. Phải THẤY (overruns và gap), không được im lặng. */
static void test_overrun_is_detected_not_silent(void)
{
    reset();
    dma_sim_step_half(&g_dma);
    dma_sim_step_half(&g_dma);
    dma_sim_step_half(&g_dma);
    TEST_ASSERT_EQUAL_UINT32(1u, atomic_load(&g_c.overruns));
    (void)consumer_poll(&g_c);
    TEST_ASSERT_TRUE(g_c.errors_gap >= 1u);
}

/* Luồng DMA thật: tiêu thụ nhanh thì không mất; nếu bị mất thì phải có báo (overruns). */
static void test_threaded_never_loses_silently(void)
{
    enum { HALVES = 2000 };
    reset();
    dma_sim_start(&g_dma, HALVES, 100u);
    while (!dma_sim_done(&g_dma)) {
        (void)consumer_poll(&g_c);
        sched_yield();
    }
    dma_sim_join(&g_dma);
    (void)consumer_poll(&g_c);
    const uint64_t total = (uint64_t)HALVES * (N / 2u);
    TEST_ASSERT_TRUE(g_c.samples == total || atomic_load(&g_c.overruns) > 0u);
    TEST_ASSERT_TRUE(g_c.samples <= total);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_poll_after_every_half_loses_nothing);
    RUN_TEST(test_nothing_pending_means_nothing_processed);
    RUN_TEST(test_both_halves_pending_processed_in_order);
    RUN_TEST(test_overrun_is_detected_not_silent);
    RUN_TEST(test_threaded_never_loses_silently);
    return UNITY_END();
}
