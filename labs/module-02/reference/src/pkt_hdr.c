#include "pkt_hdr.h"

/* Ghép/tách từng byte: đúng với mọi endianness và mọi địa chỉ, không cần ép con trỏ sang kiểu rộng hơn. */
void pkt_hdr_encode(const pkt_hdr_t *h, uint8_t wire[6])
{
    const uint16_t seq = h->seq, len = h->len;       /* sao ra biến cục bộ: không lấy địa chỉ trường packed */
    wire[0] = h->ver;
    wire[1] = h->type;
    wire[2] = (uint8_t)(seq & 0xFFu);
    wire[3] = (uint8_t)(seq >> 8);
    wire[4] = (uint8_t)(len & 0xFFu);
    wire[5] = (uint8_t)(len >> 8);
}

void pkt_hdr_decode(const uint8_t wire[6], pkt_hdr_t *h)
{
    h->ver = wire[0];
    h->type = wire[1];
    h->seq = (uint16_t)(wire[2] | (wire[3] << 8));
    h->len = (uint16_t)(wire[4] | (wire[5] << 8));
}
