#ifndef PKT_HDR_H
#define PKT_HDR_H

#include <stdint.h>

/* Header 6 byte trên dây: ver(1) type(1) seq(2) len(2). Challenge 4: vì sao cần packed, và rủi ro của nó. */
typedef struct __attribute__((packed)) {
    uint8_t  ver;
    uint8_t  type;
    uint16_t seq;
    uint16_t len;
} pkt_hdr_t;

/* Cùng các trường nhưng không packed: compiler được chèn padding. */
typedef struct {
    uint8_t  ver;
    uint8_t  type;
    uint32_t seq;      /* nhóm này cố ý khác kiểu để thấy padding */
    uint16_t len;
} pkt_hdr_unpacked_t;

/* Đọc/ghi header từ byte thô trên dây (little-endian), KHÔNG ép con trỏ byte sang pkt_hdr_t*:
 * không phụ thuộc endianness của CPU, không phụ thuộc căn hàng. wire phải có 6 byte. */
void pkt_hdr_encode(const pkt_hdr_t *h, uint8_t wire[6]);
void pkt_hdr_decode(const uint8_t wire[6], pkt_hdr_t *h);

#endif
