/* Challenge 1: out-of-bounds. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
int main(int argc, char **argv) { (void)argv; int a[4] = {0}; return a[3 + argc]; }
