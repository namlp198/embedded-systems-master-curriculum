#include <string.h>
#include "unity.h"
#include "pool.h"

void setUp(void) {}
void tearDown(void) {}

static uint32_t g_seed = 7u;
static uint32_t rnd(void) { g_seed = g_seed * 1664525u + 1013904223u; return g_seed; }

static uint32_t g_mem[64 * 4];            /* uint32_t: bảo đảm căn 4 byte */

static void test_init_validation(void)
{
    pool_t p;
    TEST_ASSERT_EQUAL_INT(POOL_ERR_ARG, pool_init(NULL, g_mem, 16, 4));
    TEST_ASSERT_EQUAL_INT(POOL_ERR_ARG, pool_init(&p, NULL, 16, 4));
    TEST_ASSERT_EQUAL_INT(POOL_ERR_ARG, pool_init(&p, g_mem, 2, 4));
    TEST_ASSERT_EQUAL_INT(POOL_ERR_ARG, pool_init(&p, g_mem, 10, 4));
    TEST_ASSERT_EQUAL_INT(POOL_ERR_ARG, pool_init(&p, g_mem, 16, 0));
    TEST_ASSERT_EQUAL_INT(POOL_ERR_ARG, pool_init(&p, g_mem, 16, POOL_MAX_BLOCKS + 1u));
    TEST_ASSERT_EQUAL_INT(POOL_ERR_ARG, pool_init(&p, (uint8_t *)g_mem + 1, 16, 4));
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_init(&p, g_mem, 16, 4));
    TEST_ASSERT_EQUAL_UINT32(4u, pool_free_count(&p));
    TEST_ASSERT_EQUAL_UINT32(0u, pool_free_count(NULL));
}

static void test_exhaust_distinct_aligned_blocks(void)
{
    pool_t p;
    void *blk[16];
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_init(&p, g_mem, 16, 16));
    for (unsigned i = 0; i < 16; i++) {
        blk[i] = pool_alloc(&p);
        TEST_ASSERT_NOT_NULL(blk[i]);
        TEST_ASSERT_EQUAL_UINT(0u, (uintptr_t)blk[i] % 4u);
        TEST_ASSERT_TRUE((uint8_t *)blk[i] >= (uint8_t *)g_mem && (uint8_t *)blk[i] < (uint8_t *)g_mem + 16 * 16);
        for (unsigned j = 0; j < i; j++) { TEST_ASSERT_TRUE(blk[i] != blk[j]); }
        memset(blk[i], 0xEE, 16);                           /* ghi hết khối: không được đè lên khối khác */
    }
    TEST_ASSERT_NULL(pool_alloc(&p));
    TEST_ASSERT_EQUAL_UINT32(0u, pool_free_count(&p));
    TEST_ASSERT_NULL(pool_alloc(NULL));
}

static void test_free_and_reuse(void)
{
    pool_t p;
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_init(&p, g_mem, 8, 2));
    void *a = pool_alloc(&p), *b = pool_alloc(&p);
    TEST_ASSERT_NULL(pool_alloc(&p));
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_free(&p, a));
    TEST_ASSERT_EQUAL_UINT32(1u, pool_free_count(&p));
    void *c = pool_alloc(&p);
    TEST_ASSERT_EQUAL_PTR(a, c);                            /* khối vừa trả được cấp lại */
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_free(&p, b));
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_free(&p, c));
}

static void test_double_free_and_bad_pointers(void)
{
    pool_t p;
    uint32_t outside;
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_init(&p, g_mem, 16, 4));
    void *a = pool_alloc(&p);
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_free(&p, a));
    TEST_ASSERT_EQUAL_INT(POOL_ERR_DOUBLE_FREE, pool_free(&p, a));
    TEST_ASSERT_EQUAL_UINT32(4u, pool_free_count(&p));      /* double free không làm hỏng danh sách */

    void *b = pool_alloc(&p);
    TEST_ASSERT_EQUAL_INT(POOL_ERR_RANGE, pool_free(&p, &outside));
    TEST_ASSERT_EQUAL_INT(POOL_ERR_RANGE, pool_free(&p, (uint8_t *)b + 4));           /* giữa khối */
    TEST_ASSERT_EQUAL_INT(POOL_ERR_RANGE, pool_free(&p, (uint8_t *)g_mem + 16 * 4));  /* ngay sau khối cuối */
    TEST_ASSERT_EQUAL_INT(POOL_ERR_ARG, pool_free(&p, NULL));
    TEST_ASSERT_EQUAL_INT(POOL_ERR_ARG, pool_free(NULL, b));
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_free(&p, b));
}

static void test_no_fragmentation_after_random_churn(void)
{
    pool_t p;
    void *held[POOL_MAX_BLOCKS] = { 0 };
    static uint32_t mem[POOL_MAX_BLOCKS * 2];
    TEST_ASSERT_EQUAL_INT(POOL_OK, pool_init(&p, mem, 8, POOL_MAX_BLOCKS));

    for (int i = 0; i < 20000; i++) {
        unsigned slot = rnd() % POOL_MAX_BLOCKS;
        if (held[slot] == NULL) {
            held[slot] = pool_alloc(&p);
        } else {
            TEST_ASSERT_EQUAL_INT(POOL_OK, pool_free(&p, held[slot]));
            held[slot] = NULL;
        }
    }
    for (unsigned s = 0; s < POOL_MAX_BLOCKS; s++) {
        if (held[s] != NULL) { TEST_ASSERT_EQUAL_INT(POOL_OK, pool_free(&p, held[s])); }
    }
    TEST_ASSERT_EQUAL_UINT32(POOL_MAX_BLOCKS, pool_free_count(&p));
    for (unsigned s = 0; s < POOL_MAX_BLOCKS; s++) { TEST_ASSERT_NOT_NULL(pool_alloc(&p)); }   /* đủ cả 256 khối */
    TEST_ASSERT_NULL(pool_alloc(&p));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_init_validation);
    RUN_TEST(test_exhaust_distinct_aligned_blocks);
    RUN_TEST(test_free_and_reuse);
    RUN_TEST(test_double_free_and_bad_pointers);
    RUN_TEST(test_no_fragmentation_after_random_churn);
    return UNITY_END();
}
