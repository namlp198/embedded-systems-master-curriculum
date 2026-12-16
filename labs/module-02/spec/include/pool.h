#ifndef POOL_H
#define POOL_H

#include <stddef.h>
#include <stdint.h>

/* Memory pool khối cố định: alloc/free O(1), không phân mảnh, không malloc.
 * Bộ nhớ do người dùng cấp. Khối trống được nối thành danh sách; chỉ số khối nằm trong 4 byte đầu của khối trống. */
#define POOL_MAX_BLOCKS 256u
#define POOL_NONE       0xFFFFFFFFu

typedef enum { POOL_OK = 0, POOL_ERR_ARG, POOL_ERR_RANGE, POOL_ERR_DOUBLE_FREE } pool_status_t;

typedef struct {
    uint8_t *mem;
    size_t block_size;
    uint32_t count;
    uint32_t free_head;                          /* chỉ số khối trống đầu tiên, POOL_NONE nếu hết */
    uint32_t free_count;
    uint32_t used[POOL_MAX_BLOCKS / 32u];        /* bitmap: 1 = đang cấp phát */
} pool_t;

/* ARG nếu: pool/mem NULL; block_size < 4 hoặc không chia hết cho 4; count = 0 hoặc > POOL_MAX_BLOCKS;
 * mem không căn 4 byte. */
pool_status_t pool_init(pool_t *p, void *mem, size_t block_size, uint32_t count);

/* NULL khi hết khối (hoặc p NULL). */
void *pool_alloc(pool_t *p);

/* ARG: p hoặc ptr NULL. RANGE: ptr ngoài vùng nhớ hoặc không trùng đầu một khối. DOUBLE_FREE: khối chưa được cấp phát. */
pool_status_t pool_free(pool_t *p, void *ptr);

uint32_t pool_free_count(const pool_t *p);   /* NULL -> 0 */

#endif
