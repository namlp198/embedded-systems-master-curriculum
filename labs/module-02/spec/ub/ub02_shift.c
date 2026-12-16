/* Challenge 1: shift >= width. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
int main(int argc, char **argv) { (void)argv; unsigned x = 1u; return (int)(x << (31 + argc)); }
