/* numconv [-w 8|16|32] giá_trị...   (mặc định 32 bit; dùng "--" trước số âm nếu cần) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "numconv.h"

int main(int argc, char **argv)
{
    unsigned width = 32u;
    int status = 0;
    int i = 1;

    if (argc >= 3 && strcmp(argv[1], "-w") == 0) {
        width = (unsigned)strtoul(argv[2], NULL, 10);
        i = 3;
    }
    if (i < argc && strcmp(argv[i], "--") == 0) { i++; }
    if (i >= argc) {
        (void)fprintf(stderr, "dung: %s [-w 8|16|32] [--] gia_tri...\n", argv[0]);
        return 2;
    }

    for (; i < argc; i++) {
        uint32_t bits = 0;
        nc_status_t st = nc_parse(argv[i], width, &bits);
        if (st == NC_OK) {
            nc_text_t t;
            nc_format(bits, width, &t);
            (void)printf("%s (w=%u): signed=%s unsigned=%s hex=%s bin=%s\n",
                         argv[i], width, t.dec_signed, t.dec_unsigned, t.hex, t.bin);
        } else {
            const char *why = (st == NC_ERR_RANGE) ? "vuot dai" : (st == NC_ERR_SYNTAX) ? "sai cu phap" : "tham so";
            (void)fprintf(stderr, "loi: \"%s\": %s\n", argv[i], why);
            status = 1;
        }
    }
    return status;
}
