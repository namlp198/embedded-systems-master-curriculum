/* Challenge 1: return address of local. Chạy với ./tools/sanitize.sh rồi giải thích sanitizer báo gì và sửa thế nào. */
static int *f(void) { int x = 5; return &x; }
int main(void) { int *p = f(); volatile int sink = *p; return sink; }
