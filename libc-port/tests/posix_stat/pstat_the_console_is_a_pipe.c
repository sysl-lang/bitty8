// fstat of stdin, stdout and stderr, none a terminal: the emulator's console cannot seek (lseek is
// ESPIPE, docs/abi.md § System calls), so each is a pipe, mode
// 010600, of 0 bytes and 0 blocks, its other members the fixed values (docs/libc.md § File status);
// fstat answers 0 and leaves errno as it was, 7, though the seek it tried failed. Each line: the
// answer, errno, then the status.
#include <errno.h>
#include <unistd.h>
#include "test.h"
#include "tm_prelude.h"
#include "fd_prelude.h"
#include "stat_prelude.h"
int main(void) {
    struct stat s;
    int fd;
    for (fd = STDIN_FILENO; fd <= STDERR_FILENO; fd++) {
        fill(&s); errno = 7;
        pd(fstat(fd, &s)); pd(errno); pst(&s); eol();
    }
    return 0;
}
