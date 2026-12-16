#include <string.h>
#include "unity.h"
#include "pkt_parser.h"

void setUp(void) {}
void tearDown(void) {}

#define MAX_SINK 512u
typedef struct {
    uint8_t data[MAX_SINK][PKT_MAX_PAYLOAD];
    uint8_t len[MAX_SINK];
    unsigned n;
} sink_t;

static sink_t g_sink;
static pkt_parser_t g_p;

static void on_frame(void *ctx, const uint8_t *payload, uint8_t len)
{
    sink_t *s = ctx;
    if (s->n < MAX_SINK) {
        memcpy(s->data[s->n], payload, len);
        s->len[s->n] = len;
    }
    s->n++;
}

static uint32_t g_seed = 4242u;
static uint32_t rnd(void) { g_seed = g_seed * 1664525u + 1013904223u; return g_seed >> 8; }

static void reset(void)
{
    memset(&g_sink, 0, sizeof g_sink);
    pkt_init(&g_p, on_frame, &g_sink);
}

static void feed_frame(const uint8_t *payload, uint8_t len)
{
    uint8_t buf[PKT_MAX_FRAME];
    size_t n = pkt_encode(payload, len, buf, sizeof buf);
    TEST_ASSERT_EQUAL_UINT(len + PKT_OVERHEAD, n);
    pkt_feed(&g_p, buf, n);
}

static void expect_frame(unsigned idx, const uint8_t *payload, uint8_t len)
{
    TEST_ASSERT_TRUE(idx < g_sink.n);
    TEST_ASSERT_EQUAL_UINT8(len, g_sink.len[idx]);
    if (len > 0u) { TEST_ASSERT_EQUAL_MEMORY(payload, g_sink.data[idx], len); }   /* Unity cấm so sánh 0 byte */
}

static void test_crc16_check_value(void)
{
    TEST_ASSERT_EQUAL_HEX16(0x29B1, pkt_crc16((const uint8_t *)"123456789", 9));
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, pkt_crc16(NULL, 0));
}

static void test_encode_layout_and_limits(void)
{
    const uint8_t pl[3] = { 1, 2, 3 };
    uint8_t out[PKT_MAX_FRAME];
    TEST_ASSERT_EQUAL_UINT(7u, pkt_encode(pl, 3, out, sizeof out));
    TEST_ASSERT_EQUAL_HEX8(PKT_SOF, out[0]);
    TEST_ASSERT_EQUAL_HEX8(3, out[1]);
    TEST_ASSERT_EQUAL_MEMORY(pl, &out[2], 3);
    uint16_t crc = pkt_crc16(&out[1], 4);                 /* LEN + PAYLOAD */
    TEST_ASSERT_EQUAL_HEX8((uint8_t)(crc >> 8), out[5]);
    TEST_ASSERT_EQUAL_HEX8((uint8_t)crc, out[6]);

    uint8_t big[PKT_MAX_PAYLOAD + 1] = { 0 };
    TEST_ASSERT_EQUAL_UINT(0u, pkt_encode(big, PKT_MAX_PAYLOAD + 1u, out, sizeof out));
    TEST_ASSERT_EQUAL_UINT(0u, pkt_encode(pl, 3, out, 6));            /* thiếu chỗ */
    TEST_ASSERT_EQUAL_UINT(7u, pkt_encode(pl, 3, out, 7));
    TEST_ASSERT_EQUAL_UINT(0u, pkt_encode(NULL, 3, out, sizeof out));
    TEST_ASSERT_EQUAL_UINT(0u, pkt_encode(pl, 3, NULL, 100));
    TEST_ASSERT_EQUAL_UINT(4u, pkt_encode(NULL, 0, out, sizeof out)); /* payload rỗng hợp lệ */
}

static void test_roundtrip_all_lengths(void)
{
    reset();
    uint8_t pl[PKT_MAX_PAYLOAD];
    for (unsigned len = 0; len <= PKT_MAX_PAYLOAD; len++) {
        for (unsigned i = 0; i < len; i++) { pl[i] = (uint8_t)(len * 7u + i); }
        feed_frame(pl, (uint8_t)len);
        expect_frame(len, pl, (uint8_t)len);
    }
    TEST_ASSERT_EQUAL_UINT(PKT_MAX_PAYLOAD + 1u, g_sink.n);
    TEST_ASSERT_EQUAL_UINT32(PKT_MAX_PAYLOAD + 1u, g_p.frames_ok);
    TEST_ASSERT_EQUAL_UINT32(0u, g_p.crc_errors);
}

static void test_garbage_between_frames_is_skipped(void)
{
    reset();
    const uint8_t a[2] = { 0x11, 0x22 }, b[1] = { 0x33 };
    const uint8_t junk[10] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    pkt_feed(&g_p, junk, sizeof junk);
    TEST_ASSERT_EQUAL_UINT32(10u, g_p.bytes_dropped);
    feed_frame(a, 2);
    pkt_feed(&g_p, junk, sizeof junk);
    feed_frame(b, 1);
    TEST_ASSERT_EQUAL_UINT(2u, g_sink.n);
    expect_frame(0, a, 2);
    expect_frame(1, b, 1);
}

static void test_back_to_back_frames_in_one_feed(void)
{
    reset();
    const uint8_t a[3] = { 1, 2, 3 }, b[2] = { 4, 5 };
    uint8_t buf[2 * PKT_MAX_FRAME];
    size_t n = pkt_encode(a, 3, buf, sizeof buf);
    n += pkt_encode(b, 2, buf + n, sizeof buf - n);
    pkt_feed(&g_p, buf, n);
    TEST_ASSERT_EQUAL_UINT(2u, g_sink.n);
    expect_frame(0, a, 3);
    expect_frame(1, b, 2);
}

static void test_byte_by_byte(void)
{
    reset();
    const uint8_t pl[5] = { 9, 8, 7, 6, 5 };
    uint8_t buf[PKT_MAX_FRAME];
    size_t n = pkt_encode(pl, 5, buf, sizeof buf);
    for (size_t i = 0; i < n; i++) {
        TEST_ASSERT_EQUAL_UINT(0u, g_sink.n);
        pkt_feed(&g_p, &buf[i], 1);
    }
    TEST_ASSERT_EQUAL_UINT(1u, g_sink.n);
    expect_frame(0, pl, 5);
}

static void test_payload_containing_sof(void)
{
    reset();
    const uint8_t pl[4] = { PKT_SOF, PKT_SOF, 0x01, PKT_SOF };
    feed_frame(pl, 4);
    TEST_ASSERT_EQUAL_UINT(1u, g_sink.n);
    expect_frame(0, pl, 4);
}

static void test_bad_crc_is_rejected_and_counted(void)
{
    reset();
    const uint8_t pl[3] = { 0x10, 0x20, 0x30 };
    uint8_t buf[PKT_MAX_FRAME];
    size_t n = pkt_encode(pl, 3, buf, sizeof buf);
    buf[3] ^= 0x01;                                          /* lật 1 bit trong payload */
    pkt_feed(&g_p, buf, n);
    TEST_ASSERT_EQUAL_UINT(0u, g_sink.n);
    TEST_ASSERT_EQUAL_UINT32(1u, g_p.crc_errors);
    TEST_ASSERT_EQUAL_UINT32(0u, g_p.frames_ok);
    feed_frame(pl, 3);                                       /* vẫn nhận được gói đúng kế tiếp */
    TEST_ASSERT_EQUAL_UINT(1u, g_sink.n);
}

static void test_len_too_large_resyncs(void)
{
    reset();
    const uint8_t pl[2] = { 0xAB, 0xCD };
    const uint8_t bad[3] = { PKT_SOF, 0xFF, 0x00 };
    pkt_feed(&g_p, bad, sizeof bad);
    feed_frame(pl, 2);
    TEST_ASSERT_EQUAL_UINT(1u, g_sink.n);
    expect_frame(0, pl, 2);
    TEST_ASSERT_EQUAL_UINT32(0u, g_p.crc_errors);
}

/* Gói đầu bị cắt (khai báo LEN = 5 nhưng chỉ có 2 byte), ngay sau là một gói tốt.
 * Ứng viên đầu nuốt cả gói tốt; chỉ khi quét lại từ byte sau SOF đầu mới tìm được nó. */
static void test_truncated_frame_followed_by_good_frame(void)
{
    reset();
    const uint8_t pl[2] = { 0x77, 0x66 };
    const uint8_t truncated[4] = { PKT_SOF, 5, 0x01, 0x02 };
    pkt_feed(&g_p, truncated, sizeof truncated);
    feed_frame(pl, 2);
    const uint8_t pad[PKT_MAX_FRAME] = { 0 };               /* cho ứng viên đủ dài để bị loại */
    pkt_feed(&g_p, pad, sizeof pad);
    TEST_ASSERT_EQUAL_UINT(1u, g_sink.n);
    expect_frame(0, pl, 2);
}

static void test_random_stream_with_garbage(void)
{
    enum { FRAMES = 200 };
    static uint8_t stream[FRAMES * (PKT_MAX_FRAME + 20) + 64];
    static uint8_t want[FRAMES][PKT_MAX_PAYLOAD];
    uint8_t want_len[FRAMES];
    size_t n = 0;

    reset();
    for (unsigned f = 0; f < FRAMES; f++) {
        unsigned junk = rnd() % 21u;
        for (unsigned i = 0; i < junk; i++) { stream[n++] = (uint8_t)rnd(); }   /* có thể chứa 0xA5 */
        want_len[f] = (uint8_t)(rnd() % (PKT_MAX_PAYLOAD + 1u));
        for (unsigned i = 0; i < want_len[f]; i++) { want[f][i] = (uint8_t)rnd(); }
        n += pkt_encode(want[f], want_len[f], stream + n, sizeof stream - n);
    }
    memset(stream + n, 0, PKT_MAX_FRAME + 8u);             /* đủ byte để ứng viên cuối cùng được giải quyết */
    n += PKT_MAX_FRAME + 8u;

    for (size_t pos = 0; pos < n; ) {
        size_t chunk = 1u + rnd() % 17u;
        if (pos + chunk > n) { chunk = n - pos; }
        pkt_feed(&g_p, stream + pos, chunk);
        pos += chunk;
    }
    TEST_ASSERT_EQUAL_UINT(FRAMES, g_sink.n);
    for (unsigned f = 0; f < FRAMES; f++) { expect_frame(f, want[f], want_len[f]); }
}

static void test_null_and_no_callback(void)
{
    reset();
    pkt_feed(&g_p, NULL, 5);
    pkt_feed(NULL, (const uint8_t *)"x", 1);
    pkt_init(&g_p, NULL, NULL);
    uint8_t buf[PKT_MAX_FRAME];
    size_t n = pkt_encode(NULL, 0, buf, sizeof buf);
    pkt_feed(&g_p, buf, n);
    TEST_ASSERT_EQUAL_UINT32(1u, g_p.frames_ok);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_crc16_check_value);
    RUN_TEST(test_encode_layout_and_limits);
    RUN_TEST(test_roundtrip_all_lengths);
    RUN_TEST(test_garbage_between_frames_is_skipped);
    RUN_TEST(test_back_to_back_frames_in_one_feed);
    RUN_TEST(test_byte_by_byte);
    RUN_TEST(test_payload_containing_sof);
    RUN_TEST(test_bad_crc_is_rejected_and_counted);
    RUN_TEST(test_len_too_large_resyncs);
    RUN_TEST(test_truncated_frame_followed_by_good_frame);
    RUN_TEST(test_random_stream_with_garbage);
    RUN_TEST(test_null_and_no_callback);
    return UNITY_END();
}
