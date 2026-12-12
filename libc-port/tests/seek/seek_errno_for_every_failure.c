// Every failure sets errno: the console cannot seek (ESPIPE from `fseek`, `ftell`, `fgetpos`,
// `fsetpos` and `rewind`), a stream whose fd was closed is EBADF from `ftell` and `fseek` and keeps
// its input, a flush that fails inside `fseek` sets the error indicator, and `ftell` after `ungetc`
// at position 0 is EINVAL.
#include "test.h"
#include "files_prelude.h"
#include <sys/b8stubs.h>
static void put_ul(unsigned long v) { if (v >= 10) put_ul(v / 10); putchar('0' + (int)(v % 10)); }
static void pl(long v) { if (v < 0) { putchar('-'); put_ul(0ul - (unsigned long)v); } else put_ul((unsigned long)v); putchar(' '); }

int main(void) {
    FILE *f;
    fpos_t p;
    errno = 0; pd(fseek(stdin, 0L, SEEK_SET)); pd(errno == ESPIPE);
    errno = 0; pl(ftell(stdout)); pd(errno == ESPIPE);
    errno = 0; pd(fgetpos(stderr, &p) != 0); pd(errno == ESPIPE);
    p = 0; errno = 0; pd(fsetpos(stdout, &p)); pd(errno == ESPIPE);
    errno = 0; rewind(stdin); pd(errno == ESPIPE); nl();
    f = fopen("f", "r"); fgetc(f);
    _close(f->fd);
    errno = 0; pl(ftell(f)); pd(errno == EBADF);
    errno = 0; pd(fseek(f, 0L, SEEK_SET)); pd(errno == EBADF); pd(fgetc(f)); nl();
    f = fopen("g", "w"); fputs("xy", f); _close(f->fd);
    errno = 0; pd(fseek(f, 0L, SEEK_SET)); pd(errno == EBADF); pd(ferror(f) != 0); nl();
    f = fopen("h", "w+"); fputs("a", f); rewind(f); ungetc('Q', f);
    errno = 0; pl(ftell(f)); pd(errno == EINVAL); pd(fgetpos(f, &p) != 0); nl();
    return 0;
}
