#ifndef NUMCONV_H
#define NUMCONV_H

#include <stdint.h>

/* Chuyển đổi số nguyên giữa các cơ số, theo số bù hai với độ rộng 8, 16 hoặc 32 bit.
 *
 * nc_parse nhận:
 *   - thập phân, có thể kèm dấu: "123", "-5", "+7", "007".
 *       Hợp lệ khi nằm trong [-2^(width-1), 2^width - 1] (cả "-128" và "255" đều hợp lệ ở 8 bit).
 *   - hex "0x1F"/"0X1f" và nhị phân "0b1010"/"0B1010": không có dấu, phải vừa trong `width` bit.
 * Không chấp nhận khoảng trắng, chuỗi rỗng, tiền tố thiếu chữ số ("0x"), hay ký tự thừa.
 * Số quá dài phải trả NC_ERR_RANGE, KHÔNG được tràn âm thầm.
 * Kết quả *bits là mẫu bit của giá trị trong `width` bit (phần cao bằng 0).
 * Khi lỗi, *bits không được thay đổi.
 */
typedef enum { NC_OK = 0, NC_ERR_SYNTAX, NC_ERR_RANGE, NC_ERR_ARG } nc_status_t;

nc_status_t nc_parse(const char *s, unsigned width, uint32_t *bits);

typedef struct {
    char dec_signed[16];    /* "-5"          */
    char dec_unsigned[16];  /* "251"         */
    char hex[16];           /* "0xFB" (chữ hoa, đủ width/4 chữ số) */
    char bin[48];           /* "0b11111011" (đủ `width` chữ số, không dấu phân cách) */
} nc_text_t;

/* Diễn giải `bits` (chỉ width bit thấp có nghĩa) theo bốn cách. width không hợp lệ hoặc out NULL: không làm gì. */
void nc_format(uint32_t bits, unsigned width, nc_text_t *out);

#endif
