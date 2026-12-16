#ifndef TICKS_H
#define TICKS_H

#include <stdbool.h>
#include <stdint.h>

/* Thời gian theo bộ đếm 32 bit tự quay vòng (ví dụ tick 1 ms của SysTick, quay vòng sau 49,7 ngày).
 * Đúng khi khoảng cách thực giữa hai mốc nhỏ hơn 2^31 tick. */

/* Số tick đã trôi từ `start` đến `now`, đúng cả khi bộ đếm đã quay qua 0. */
uint32_t tick_elapsed(uint32_t now, uint32_t start);

/* true nếu `now` đã tới hoặc vượt `deadline` (đúng cả khi quay vòng). */
bool tick_reached(uint32_t now, uint32_t deadline);

#endif
