// Fully buffered — fd 1 is not a terminal — `putchar` only fills the buffer, so it answers its byte
// with fd 1 closed; the failure surfaces at the flush, which answers EOF with EBADF and the error
// indicator set, and the bytes are dropped. What it finds goes to fd 2 through `_write`: `ed` prints a
// signed value and a space.
#include "test.h"
#include <errno.h>
#include <sys/b8stubs.h>
static void e_u(unsigned v) { char c = '0' + v % 10; if (v >= 10) e_u(v / 10); _write(2, &c, 1); }
static void ed(int v) { if (v < 0) { _write(2, "-", 1); e_u(0u - (unsigned)v); } else e_u((unsigned)v); _write(2, " ", 1); }
int main(void) {
    _close(1);
    errno = 0;
    ed(putchar('x')); ed(errno); ed(ferror(stdout) != 0);
    ed(fflush(stdout)); ed(errno); ed(ferror(stdout) != 0);
    ed(fflush(stdout));
    return 0;
}
