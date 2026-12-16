#ifndef RB_H
#define RB_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

/* Ring buffer SPSC (một bên ghi, một bên đọc), không khóa.
 * - size phải là lũy thừa của 2 và >= 2. Sức chứa tối đa là size - 1 (chừa một ô để phân biệt đầy/rỗng).
 * - Chỉ bên ghi được gọi rb_put; chỉ bên đọc được gọi rb_get. rb_count/rb_capacity gọi từ bên nào cũng được.
 * - head/tail là _Atomic: bên ghi publish dữ liệu bằng release, bên đọc nhận bằng acquire.
 *   (Module 02 mục 6 dùng volatile: đúng trên Cortex-M một lõi nhưng là data race theo chuẩn C11.) */
typedef struct {
    uint8_t *buf;
    uint32_t mask;
    _Atomic uint32_t head;   /* bên ghi sửa */
    _Atomic uint32_t tail;   /* bên đọc sửa */
} rb_t;

/* false nếu r/storage NULL hoặc size không hợp lệ (khi đó không sửa gì). */
bool rb_init(rb_t *r, uint8_t *storage, uint32_t size);

/* false nếu đầy (hoặc r NULL). */
bool rb_put(rb_t *r, uint8_t b);

/* false nếu rỗng, r NULL hoặc out NULL (trong hai trường hợp sau không được lấy mất byte). */
bool rb_get(rb_t *r, uint8_t *out);

uint32_t rb_count(const rb_t *r);      /* số byte đang chứa; NULL -> 0 */
uint32_t rb_capacity(const rb_t *r);   /* size - 1; NULL -> 0 */

#endif
