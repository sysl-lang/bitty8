// `_lseek` from each whence, over a file of 66560 bytes written in chunks, so positions pass 64 KB
// in both words of the answer; a position below 0 or past 0x7FFFFFFF and a bad whence are EINVAL and
// move nothing, an fd not open is EBADF, and a console fd is ESPIPE — each failure -1L in both words.
#include "test.h"
#include "files_prelude.h"
#include <sys/b8stubs.h>
static void put_ul(unsigned long v) { if (v >= 10) put_ul(v / 10); putchar('0' + (int)(v % 10)); }
static void pl(long v) { if (v < 0) { putchar('-'); put_ul(0ul - (unsigned long)v); } else put_ul((unsigned long)v); putchar(' '); }

static char chunk[512];
int main(void) {
    int fd = _open("f", O_RDWR | O_CREAT | O_TRUNC, 0x1B6), i;
    char c;
    for (i = 0; i < 512; i++) chunk[i] = 'a' + i % 26;
    for (i = 0; i < 130; i++) _write(fd, chunk, 512);
    pl(_lseek(fd, 0L, SEEK_CUR));
    pl(_lseek(fd, 65540L, SEEK_SET)); _read(fd, &c, 1); putchar(c); putchar(' ');
    pl(_lseek(fd, 10L, SEEK_CUR));
    pl(_lseek(fd, -1L, SEEK_END)); nl();
    errno = 0; pl(_lseek(fd, -70000L, SEEK_CUR)); pd(errno == EINVAL); pl(_lseek(fd, 0L, SEEK_CUR));
    errno = 0; pl(_lseek(fd, 0L, 3)); pd(errno == EINVAL);
    pl(_lseek(fd, 0x7FFFFFFFL, SEEK_SET)); errno = 0; pl(_lseek(fd, 1L, SEEK_CUR)); pd(errno == EINVAL); nl();
    errno = 0; pl(_lseek(7, 0L, SEEK_SET)); pd(errno == EBADF);
    errno = 0; pl(_lseek(0, 0L, SEEK_CUR)); pd(errno == ESPIPE);
    errno = 0; pl(_lseek(1, 0L, SEEK_SET)); pd(errno == ESPIPE);
    errno = 0; pl(_lseek(2, 5L, SEEK_END)); pd(errno == ESPIPE); nl();
    return 0;
}
