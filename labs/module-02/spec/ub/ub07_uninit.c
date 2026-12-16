/* Challenge 1: uninitialised read. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
#include <stdio.h>
int main(int argc, char **argv) { (void)argv; int x; if (argc > 5) { x = 1; } printf("%d\n", x); return 0; }
