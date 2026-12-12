// What stdin's buffer already holds is still read after fd 0 is closed; then `getchar` answers EOF
// with EBADF in `errno`.
#include "test.h"
#include <errno.h>
#include <sys/b8stubs.h>
int main(void) {
    pd(getchar());
    _close(0);
    errno = 0;
    pd(getchar()); pd(getchar()); pd(errno);
    pd(getchar()); pd(errno);
    nl();
    return 0;
}
