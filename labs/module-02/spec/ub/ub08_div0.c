/* Challenge 1: divide by zero. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
int main(int argc, char **argv) { (void)argv; return 10 / (argc - 1); }
