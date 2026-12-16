#include <stddef.h>
#include <string.h>
#include "unity.h"
#include "pkt_hdr.h"

/* Nếu bỏ __attribute__((packed)) ở pkt_hdr.h, dòng này làm build THẤT BẠI: đó là mục đích của nó. */
_Static_assert(sizeof(pkt_hdr_t) == 6, "header trên dây phải đúng 6 byte");
_Static_assert(offsetof(pkt_hdr_t, seq) == 2 && offsetof(pkt_hdr_t, len) == 4, "vị trí trường");
_Static_assert(sizeof(pkt_hdr_unpacked_t) > 8, "bản không packed có padding");

void setUp(void) {}
void tearDown(void) {}

static void test_encode_known_bytes_little_endian(void)
{
    const pkt_hdr_t h = { .ver = 1, .type = 0x7E, .seq = 0x1234, .len = 0xABCD };
    uint8_t w[6];
    pkt_hdr_encode(&h, w);
    const uint8_t expect[6] = { 0x01, 0x7E, 0x34, 0x12, 0xCD, 0xAB };
    TEST_ASSERT_EQUAL_MEMORY(expect, w, 6);
}

static void test_decode_roundtrip_and_unaligned_source(void)
{
    uint8_t buf[16] = { 0 };
    const pkt_hdr_t h = { .ver = 2, .type = 3, .seq = 0xFFFE, .len = 5 };
    pkt_hdr_encode(&h, buf + 1);                        /* địa chỉ lẻ: không được giả định căn hàng */
    pkt_hdr_t back;
    pkt_hdr_decode(buf + 1, &back);
    TEST_ASSERT_EQUAL_UINT8(2, back.ver);
    TEST_ASSERT_EQUAL_UINT8(3, back.type);
    TEST_ASSERT_EQUAL_UINT16(0xFFFE, back.seq);
    TEST_ASSERT_EQUAL_UINT16(5, back.len);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_encode_known_bytes_little_endian);
    RUN_TEST(test_decode_roundtrip_and_unaligned_source);
    return UNITY_END();
}
