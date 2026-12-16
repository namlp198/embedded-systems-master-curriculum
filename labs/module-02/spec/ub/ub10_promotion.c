/* Challenge 1: uint16*uint16 promotes to int: overflow. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
#include <stdint.h>
int main(int argc, char **argv) { (void)argv; uint16_t a = 65535u, b = (uint16_t)(65535u + (unsigned)argc - 1u); return (int)(a * b) > 0; }
