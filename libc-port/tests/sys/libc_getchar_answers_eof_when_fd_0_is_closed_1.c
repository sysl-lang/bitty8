// With fd 0 closed, `getchar` answers EOF though input is waiting, with EBADF in `errno` and the
// error indicator set.
#include "test.h"
#include <errno.h>
#include <sys/b8stubs.h>
int main(void) {
    _close(0);
    errno = 0;
    pd(getchar()); pd(errno); pd(ferror(stdin) != 0); pd(feof(stdin) != 0);
    nl();
    return 0;
}
