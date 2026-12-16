/* Challenge 1: signed overflow. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
int main(int argc, char **argv) { (void)argv; int x = 2147483647; x += argc; return x < 0; }
