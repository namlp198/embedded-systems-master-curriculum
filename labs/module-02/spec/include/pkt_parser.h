#ifndef PKT_PARSER_H
#define PKT_PARSER_H

#include <stddef.h>
#include <stdint.h>

/* Khung gói:   | SOF 0xA5 | LEN (1 byte, 0..PKT_MAX_PAYLOAD) | PAYLOAD (LEN byte) | CRC16 (2 byte, big-endian) |
 * CRC16 = CRC-16/CCITT-FALSE (đa thức 0x1021, đầu 0xFFFF, không đảo) tính trên LEN và PAYLOAD.
 * Mẫu kiểm tra: pkt_crc16("123456789") = 0x29B1.
 *
 * Bộ phân tích chạy theo từng byte, phải:
 *  - bỏ qua byte rác giữa các gói;
 *  - tự đồng bộ lại khi một gói bị cắt hoặc sai CRC: byte 0xA5 nằm TRONG gói hỏng có thể là đầu của gói tốt,
 *    nên sau khi loại một ứng viên phải quét lại các byte đã nhận kể từ byte sau SOF đó;
 *  - nhận đúng khi payload chứa 0xA5, khi hai gói liền nhau, khi dữ liệu đến từng byte một. */
#define PKT_SOF          0xA5u
#define PKT_MAX_PAYLOAD  32u
#define PKT_OVERHEAD     4u
#define PKT_MAX_FRAME    (PKT_MAX_PAYLOAD + PKT_OVERHEAD)

typedef void (*pkt_cb_t)(void *ctx, const uint8_t *payload, uint8_t len);

typedef struct {
    uint8_t raw[PKT_MAX_FRAME];   /* các byte của ứng viên gói đang ghép, raw[0] == PKT_SOF */
    uint8_t fill;
    pkt_cb_t cb;
    void *ctx;
    uint32_t frames_ok;           /* gói đúng đã giao cho cb */
    uint32_t crc_errors;          /* ứng viên đủ độ dài nhưng sai CRC */
    uint32_t bytes_dropped;       /* byte bị loại vì không thuộc gói nào (rác, LEN quá lớn, ứng viên hỏng) */
} pkt_parser_t;

uint16_t pkt_crc16(const uint8_t *data, size_t len);

/* Đặt về trạng thái đầu, xóa bộ đếm. cb có thể NULL (chỉ đếm). */
void pkt_init(pkt_parser_t *p, pkt_cb_t cb, void *ctx);

/* Đưa n byte vào bộ phân tích; gọi cb cho mỗi gói đúng, theo thứ tự đến. data NULL hoặc p NULL: bỏ qua. */
void pkt_feed(pkt_parser_t *p, const uint8_t *data, size_t n);

/* Đóng gói payload vào out. Trả tổng số byte (len + PKT_OVERHEAD), hoặc 0 nếu len > PKT_MAX_PAYLOAD,
 * con trỏ NULL (payload được phép NULL khi len = 0), hoặc out_size không đủ. */
size_t pkt_encode(const uint8_t *payload, uint8_t len, uint8_t *out, size_t out_size);

#endif
