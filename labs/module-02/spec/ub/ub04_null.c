/* Challenge 1: null deref. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
int main(int argc, char **argv) { (void)argv; int *p = 0; if (argc > 0) { return *p; } return 0; }
