#include "pkt_parser.h"

#include <string.h>

uint16_t pkt_crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; data != NULL && i < len; i++) {
        crc = (uint16_t)(crc ^ (uint16_t)((uint16_t)data[i] << 8));
        for (int b = 0; b < 8; b++) {
            const unsigned shifted = (unsigned)crc << 1;
            crc = (uint16_t)((crc & 0x8000u) ? (shifted ^ 0x1021u) : shifted);
        }
    }
    return crc;
}

void pkt_init(pkt_parser_t *p, pkt_cb_t cb, void *ctx)
{
    if (p == NULL) { return; }
    memset(p, 0, sizeof *p);
    p->cb = cb;
    p->ctx = ctx;
}

/* Loại byte đầu của ứng viên và dồn phần còn lại lên. Chính nhờ bước này mà một 0xA5 nằm trong ứng viên hỏng
 * vẫn còn cơ hội trở thành SOF của gói tốt: các byte đã nhận không bị vứt cả cụm. */
static void drop_first(pkt_parser_t *p)
{
    memmove(p->raw, p->raw + 1, (size_t)p->fill - 1u);
    p->fill--;
    p->bytes_dropped++;
}

static void resolve(pkt_parser_t *p)
{
    while (p->fill > 0u) {
        if (p->raw[0] != PKT_SOF) { drop_first(p); continue; }
        if (p->fill < 2u) { return; }                                   /* chưa biết LEN */
        const uint8_t len = p->raw[1];
        if (len > PKT_MAX_PAYLOAD) { drop_first(p); continue; }        /* SOF giả */
        const uint8_t total = (uint8_t)(len + PKT_OVERHEAD);
        if (p->fill < total) { return; }                                /* chờ thêm byte */

        const uint16_t got = (uint16_t)(((uint16_t)p->raw[2u + len] << 8) | p->raw[3u + len]);
        if (pkt_crc16(&p->raw[1], (size_t)len + 1u) == got) {
            p->frames_ok++;
            if (p->cb != NULL) { p->cb(p->ctx, &p->raw[2], len); }
            const uint8_t rest = (uint8_t)(p->fill - total);
            memmove(p->raw, p->raw + total, rest);
            p->fill = rest;
        } else {
            p->crc_errors++;
            drop_first(p);                                              /* quét lại từ byte kế tiếp */
        }
    }
}

void pkt_feed(pkt_parser_t *p, const uint8_t *data, size_t n)
{
    if (p == NULL || data == NULL) { return; }
    for (size_t i = 0; i < n; i++) {
        p->raw[p->fill++] = data[i];            /* resolve luôn giữ fill < PKT_MAX_FRAME khi quay lại đây */
        resolve(p);
    }
}

size_t pkt_encode(const uint8_t *payload, uint8_t len, uint8_t *out, size_t out_size)
{
    if (len > PKT_MAX_PAYLOAD || out == NULL || (len > 0u && payload == NULL) ||
        out_size < (size_t)len + PKT_OVERHEAD) {
        return 0;
    }
    out[0] = (uint8_t)PKT_SOF;
    out[1] = len;
    if (len > 0u) { memcpy(&out[2], payload, len); }
    const uint16_t crc = pkt_crc16(&out[1], (size_t)len + 1u);
    out[2u + len] = (uint8_t)(crc >> 8);
    out[3u + len] = (uint8_t)(crc & 0xFFu);
    return (size_t)len + PKT_OVERHEAD;
}
