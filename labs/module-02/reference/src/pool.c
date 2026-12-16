#include "pool.h"

#include <stdbool.h>
#include <string.h>

static uint32_t *block_at(pool_t *p, uint32_t idx)
{
    return (uint32_t *)(void *)(p->mem + (size_t)idx * p->block_size);   /* mem và block_size đều chia hết cho 4 */
}

static void used_set(pool_t *p, uint32_t i)   { p->used[i / 32u] |=  (1u << (i % 32u)); }
static void used_clear(pool_t *p, uint32_t i) { p->used[i / 32u] &= ~(1u << (i % 32u)); }
static bool used_get(const pool_t *p, uint32_t i) { return ((p->used[i / 32u] >> (i % 32u)) & 1u) != 0u; }

pool_status_t pool_init(pool_t *p, void *mem, size_t block_size, uint32_t count)
{
    if (p == NULL || mem == NULL || block_size < 4u || (block_size % 4u) != 0u ||
        count == 0u || count > POOL_MAX_BLOCKS || ((uintptr_t)mem % 4u) != 0u) {
        return POOL_ERR_ARG;
    }
    p->mem = mem;
    p->block_size = block_size;
    p->count = count;
    p->free_count = count;
    p->free_head = 0u;
    memset(p->used, 0, sizeof p->used);
    for (uint32_t i = 0; i < count; i++) {
        *block_at(p, i) = (i + 1u < count) ? (i + 1u) : POOL_NONE;
    }
    return POOL_OK;
}

void *pool_alloc(pool_t *p)
{
    if (p == NULL || p->free_head == POOL_NONE) { return NULL; }
    const uint32_t idx = p->free_head;
    uint32_t *blk = block_at(p, idx);
    p->free_head = *blk;                    /* đọc con trỏ kế TRƯỚC khi giao khối cho người dùng */
    used_set(p, idx);
    p->free_count--;
    return blk;
}

pool_status_t pool_free(pool_t *p, void *ptr)
{
    if (p == NULL || ptr == NULL) { return POOL_ERR_ARG; }
    const uintptr_t base = (uintptr_t)p->mem;
    const uintptr_t addr = (uintptr_t)ptr;
    if (addr < base || addr >= base + p->block_size * p->count) { return POOL_ERR_RANGE; }
    const size_t off = (size_t)(addr - base);
    if ((off % p->block_size) != 0u) { return POOL_ERR_RANGE; }
    const uint32_t idx = (uint32_t)(off / p->block_size);
    if (!used_get(p, idx)) { return POOL_ERR_DOUBLE_FREE; }

    used_clear(p, idx);
    *block_at(p, idx) = p->free_head;
    p->free_head = idx;
    p->free_count++;
    return POOL_OK;
}

uint32_t pool_free_count(const pool_t *p)
{
    return (p == NULL) ? 0u : p->free_count;
}
