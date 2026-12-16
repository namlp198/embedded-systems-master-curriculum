/* __libc_init_array() của newlib gọi _init(). Ta link bằng -nostartfiles (không lấy
 * crti.o/crtn.o của GCC) nên cần tự cung cấp bản rỗng. Chi tiết học ở Module 07. */
void _init(void);
void _init(void) {}
