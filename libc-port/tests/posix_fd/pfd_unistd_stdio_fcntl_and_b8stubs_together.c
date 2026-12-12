// unistd.h, stdio.h, fcntl.h and sys/b8stubs.h compile together at either width of int: their
// size_t, ssize_t, off_t, NULL, SEEK_ and O_ definitions agree, and _exit is declared alike, taking an
// int. off_t is long, ssize_t size_t's signed type; fcntl.h's flags are the stubs' own, and _exit
// through either name of its declaration ends the program with the status given.
#include <unistd.h>
#include <fcntl.h>
#include <sys/b8stubs.h>
#include <stdio.h>
#include "test.h"
#include "fd_prelude.h"
int main(void) {
    pu(sizeof(off_t)); pu(sizeof(ssize_t)); pu(sizeof(size_t)); pd((ssize_t)-1 < 0); pd(NULL == (void *)0); eol();
    pd(O_RDONLY); pd(O_WRONLY); pd(O_RDWR); pd(O_ACCMODE); pd(O_CREAT); pd(O_TRUNC); pd(O_APPEND); pd(O_EXCL); eol();
    pd(SEEK_SET); pd(SEEK_CUR); pd(SEEK_END); pd(STDIN_FILENO); pd(STDOUT_FILENO); pd(STDERR_FILENO); eol();
    pu(S_IRWXU); pu(S_IRUSR); pu(S_IWUSR); pu(S_IXUSR); pu(S_IRWXG); pu(S_IRGRP); pu(S_IWGRP); pu(S_IXGRP);
    pu(S_IRWXO); pu(S_IROTH); pu(S_IWOTH); pu(S_IXOTH); eol();
    fflush(stdout);
    _exit(4);
    return 1;
}
