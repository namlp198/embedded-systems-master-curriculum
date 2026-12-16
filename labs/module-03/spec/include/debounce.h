#ifndef DEBOUNCE_H
#define DEBOUNCE_H

#include <stdbool.h>
#include <stdint.h>

/* Chống dội bằng phần mềm (Module 03, mục 6; dùng lại ở Module 09).
 *
 * Gọi debounce_update() đều đặn (ví dụ mỗi 1 ms) với mức đọc thô.
 * `stable` chỉ đổi khi có ĐÚNG n mẫu liên tiếp (tính cả mẫu đầu tiên của mức mới) cùng khác `stable`;
 * khi đó hàm trả true đúng một lần cho mỗi lần đổi.
 *
 * Quy ước: raw là 0 hoặc 1; n = 0 được hiểu như n = 1; n lớn tùy ý (đến 255). */
typedef struct {
    uint8_t count;     /* số mẫu liên tiếp bằng `last` (bão hòa ở 255) */
    uint8_t stable;    /* mức đã được xác nhận */
    uint8_t last;      /* mẫu thô gần nhất */
} debounce_t;

/* Đặt trạng thái ổn định ban đầu = initial (ví dụ mức đọc được lúc khởi động):
 * KHÔNG được báo cạnh giả chỉ vì nút đang ở mức idle khác 0. */
void debounce_init(debounce_t *d, uint8_t initial);

bool debounce_update(debounce_t *d, uint8_t raw, uint8_t n);

#endif
