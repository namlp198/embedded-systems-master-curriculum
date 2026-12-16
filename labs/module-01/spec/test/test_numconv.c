#include <stdio.h>
#include "unity.h"
#include "numconv.h"

void setUp(void) {}
void tearDown(void) {}

typedef struct { const char *text; unsigned width; nc_status_t status; uint32_t bits; } vec_t;

static const vec_t VEC[] = {
    {"0", 8, NC_OK, 0x00000000U},
    {"255", 8, NC_OK, 0x000000FFU},
    {"256", 8, NC_ERR_RANGE, 0x00000000U},
    {"-128", 8, NC_OK, 0x00000080U},
    {"-129", 8, NC_ERR_RANGE, 0x00000000U},
    {"-1", 8, NC_OK, 0x000000FFU},
    {"127", 8, NC_OK, 0x0000007FU},
    {"0xFF", 8, NC_OK, 0x000000FFU},
    {"0x100", 8, NC_ERR_RANGE, 0x00000000U},
    {"0b11111111", 8, NC_OK, 0x000000FFU},
    {"0b100000000", 8, NC_ERR_RANGE, 0x00000000U},
    {"65535", 16, NC_OK, 0x0000FFFFU},
    {"-32768", 16, NC_OK, 0x00008000U},
    {"-32769", 16, NC_ERR_RANGE, 0x00000000U},
    {"0x8000", 16, NC_OK, 0x00008000U},
    {"4294967295", 32, NC_OK, 0xFFFFFFFFU},
    {"4294967296", 32, NC_ERR_RANGE, 0x00000000U},
    {"-2147483648", 32, NC_OK, 0x80000000U},
    {"-2147483649", 32, NC_ERR_RANGE, 0x00000000U},
    {"99999999999999999999999999", 32, NC_ERR_RANGE, 0x00000000U},
    {"0xFFFFFFFFFFFFFFFFF", 32, NC_ERR_RANGE, 0x00000000U},
    {"+7", 8, NC_OK, 0x00000007U},
    {"-0", 8, NC_OK, 0x00000000U},
    {"007", 8, NC_OK, 0x00000007U},
    {"0X1f", 8, NC_OK, 0x0000001FU},
    {"0B101", 8, NC_OK, 0x00000005U},
    {"", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"abc", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"12a", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"0x", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"0b", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"0xG1", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"0b102", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"- 5", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"-0x5", 8, NC_ERR_SYNTAX, 0x00000000U},
    {" 5", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"5 ", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"-", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"--5", 8, NC_ERR_SYNTAX, 0x00000000U},
    {"5", 12, NC_ERR_ARG, 0x00000000U},
    {"5", 0, NC_ERR_ARG, 0x00000000U},
    {"5", 64, NC_ERR_ARG, 0x00000000U},
};

static void test_parse_vectors(void)
{
    for (unsigned i = 0; i < sizeof VEC / sizeof VEC[0]; i++) {
        uint32_t bits = 0xDEADBEEFu;
        nc_status_t st = nc_parse(VEC[i].text, VEC[i].width, &bits);
        char msg[96];
        (void)snprintf(msg, sizeof msg, "vector %u: \"%s\" width %u", i, VEC[i].text, VEC[i].width);
        TEST_ASSERT_EQUAL_INT_MESSAGE((int)VEC[i].status, (int)st, msg);
        if (st == NC_OK) {
            TEST_ASSERT_EQUAL_HEX32_MESSAGE(VEC[i].bits, bits, msg);
        } else {
            TEST_ASSERT_EQUAL_HEX32_MESSAGE(0xDEADBEEFu, bits, "loi thi *bits khong duoc doi");
        }
    }
}

static void test_parse_null_args(void)
{
    uint32_t bits = 0;
    TEST_ASSERT_EQUAL_INT(NC_ERR_ARG, nc_parse(NULL, 8, &bits));
    TEST_ASSERT_EQUAL_INT(NC_ERR_ARG, nc_parse("1", 8, NULL));
}

static void check_format(uint32_t bits, unsigned w, const char *sd, const char *ud, const char *hex, const char *bin)
{
    nc_text_t t;
    nc_format(bits, w, &t);
    TEST_ASSERT_EQUAL_STRING(sd, t.dec_signed);
    TEST_ASSERT_EQUAL_STRING(ud, t.dec_unsigned);
    TEST_ASSERT_EQUAL_STRING(hex, t.hex);
    TEST_ASSERT_EQUAL_STRING(bin, t.bin);
}

static void test_format(void)
{
    check_format(0xFBu, 8, "-5", "251", "0xFB", "0b11111011");
    check_format(0x05u, 8, "5", "5", "0x05", "0b00000101");
    check_format(0x8000u, 16, "-32768", "32768", "0x8000", "0b1000000000000000");
    check_format(0x80000000u, 32, "-2147483648", "2147483648", "0x80000000",
                 "0b10000000000000000000000000000000");
    check_format(0xFFFFFFFFu, 32, "-1", "4294967295", "0xFFFFFFFF",
                 "0b11111111111111111111111111111111");
    check_format(0x7Fu, 8, "127", "127", "0x7F", "0b01111111");
}

static void test_format_ignores_bits_above_width(void)
{
    check_format(0xABCDEF05u, 8, "5", "5", "0x05", "0b00000101");
}

static void test_roundtrip_all_8bit(void)
{
    for (uint32_t v = 0; v < 256u; v++) {
        nc_text_t t;
        uint32_t back = 0;
        nc_format(v, 8, &t);
        TEST_ASSERT_EQUAL_INT(NC_OK, nc_parse(t.dec_signed, 8, &back));
        TEST_ASSERT_EQUAL_HEX32(v, back);
        TEST_ASSERT_EQUAL_INT(NC_OK, nc_parse(t.hex, 8, &back));
        TEST_ASSERT_EQUAL_HEX32(v, back);
        TEST_ASSERT_EQUAL_INT(NC_OK, nc_parse(t.bin, 8, &back));
        TEST_ASSERT_EQUAL_HEX32(v, back);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_parse_vectors);
    RUN_TEST(test_parse_null_args);
    RUN_TEST(test_format);
    RUN_TEST(test_format_ignores_bits_above_width);
    RUN_TEST(test_roundtrip_all_8bit);
    return UNITY_END();
}
