// With stdout unbuffered and fd 1 closed, `putchar` and `puts` answer EOF and leave EBADF in `errno`
// (Bitty8's `docs/abi.md` § System calls: a write to an fd that is not open), and the error indicator
// is set. What it finds goes to fd 2 through `_write`: `ed` prints a signed value and a space.
#include "test.h"
#include <errno.h>
#include <sys/b8stubs.h>
static void e_u(unsigned v) { char c = '0' + v % 10; if (v >= 10) e_u(v / 10); _write(2, &c, 1); }
static void ed(int v) { if (v < 0) { _write(2, "-", 1); e_u(0u - (unsigned)v); } else e_u((unsigned)v); _write(2, " ", 1); }
int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    ps("open ");
    _close(1);
    errno = 0;
    ed(putchar('x')); ed(errno);
    errno = 0;
    ed(puts("x")); ed(errno == EBADF); ed(ferror(stdout) != 0);
    return 0;
}
