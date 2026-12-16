/* Challenge 1: strict aliasing. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
#include <stdint.h>
int main(void) { float f = 1.0f; uint32_t *u = (uint32_t *)&f; return (int)(*u >> 30); }
