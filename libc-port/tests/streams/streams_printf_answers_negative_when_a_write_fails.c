// `printf` answers a negative number when a write fails (C99 §7.19.6.3), seeing only its own call's
// failure: unbuffered with fd 1 closed it answers EOF with EBADF; with nothing to write, 0; once fd 1
// is a file again, its count, the error indicator still set as it was.
#include "test.h"
#include "files_prelude.h"
#include <sys/b8stubs.h>
int main(void) {
    int r1, r2, r3, e;
    setvbuf(stdout, NULL, _IONBF, 0);
    _close(1);
    errno = 0;
    r1 = printf("x%d", 5); e = errno;
    r2 = printf("");
    fprintf(stderr, "%d %d %d %d ", r1, e == EBADF, ferror(stdout) != 0, r2);
    fprintf(stderr, "%d ", _open("f", O_WRONLY | O_CREAT, 0x1A4));
    r3 = printf("ok");
    fprintf(stderr, "%d %d ", r3, ferror(stdout) != 0);
    clearerr(stdout);
    fprintf(stderr, "%d", vprintf("!", NULL));
    return 0;
}
