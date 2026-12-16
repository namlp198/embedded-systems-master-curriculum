/* Challenge 1: misaligned access. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
#include <stdint.h>
int main(void) { uint8_t b[8] = {1,2,3,4,5,6,7,8}; uint32_t *p = (uint32_t *)(b + 1); return (int)(*p & 0xFF); }
