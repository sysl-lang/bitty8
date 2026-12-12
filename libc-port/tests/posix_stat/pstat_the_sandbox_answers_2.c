// stat and lstat with no root (docs/abi.md § The sandbox): every path is refused with EACCES, the
// buffer untouched. Each line: the answer, errno, whether the buffer is untouched.
#include <errno.h>
#include <unistd.h>
#include "test.h"
#include "tm_prelude.h"
#include "fd_prelude.h"
#include "stat_prelude.h"
int main(void) {
    struct stat s;
    fill(&s); errno = 0; pd(stat("f", &s)); pd(errno); pd(untouched(&s)); eol();
    fill(&s); errno = 0; pd(lstat("f", &s)); pd(errno); pd(untouched(&s)); eol();
    return 0;
}
