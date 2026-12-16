#ifndef QUAD_H
#define QUAD_H

#include <stdint.h>

/* Bộ giải mã encoder vuông pha ×4 (Module 04, mục 4.4 và challenge 3).
 * state = (A << 1) | B.  Chiều THUẬN (A dẫn trước B): 00 -> 10 -> 11 -> 01 -> 00, mỗi bước +1.
 * Chiều NGHỊCH là chuỗi ngược lại, mỗi bước -1.
 * Cả hai bit cùng đổi giữa hai lần lấy mẫu (nhảy 2 bước, không biết chiều) là LỖI: vị trí không đổi, errors++,
 * nhưng trạng thái vẫn cập nhật để lần sau đồng bộ lại. */
typedef struct {
    uint8_t state;
    int32_t position;
    uint32_t errors;
} quad_t;

void quad_init(quad_t *q, uint8_t a, uint8_t b);

/* Trả +1, -1 hoặc 0 (không đổi hoặc lỗi). a, b khác 0 được coi là 1. */
int quad_update(quad_t *q, uint8_t a, uint8_t b);

/* Số vòng/giây từ độ lệch đếm trong dt giây; ppr = số xung mỗi vòng MỖI KÊNH (đếm ×4 nên 4·ppr đếm/vòng).
 * Trả 0 nếu ppr = 0 hoặc dt <= 0. */
double quad_rev_per_s(int32_t delta_counts, double dt_s, uint32_t ppr);

#endif
