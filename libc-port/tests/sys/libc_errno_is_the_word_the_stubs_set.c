// `errno` is a modifiable lvalue (C99 §7.5p2), the very word a failing stub stores its number in and
// a succeeding one leaves alone.
#include "test.h"
#include <errno.h>
#include <sys/b8stubs.h>
int main(void) {
    int *p = &errno;
    pd(p == &__b8_errno);
    errno = 0;
    pd(_close(5)); pd(errno); pd(errno == EBADF);
    pd(_open("f", O_RDONLY, 0)); pd(errno == EACCES);
    *p = 42;
    pd(__b8_errno);
    pd(_write(1, "", 0)); pd(errno);
    errno += 1;
    pd(errno);
    nl();
    return 0;
}
