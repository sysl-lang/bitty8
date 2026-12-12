// What the emulator's open, lseek and read answer where POSIX leaves it to the system: O_TRUNC with
// O_RDONLY, an access mode of 3, O_EXCL without O_CREAT and a flag it has no bit for are EINVAL, as is,
// with a 32-bit int, a flag past the stubs' word whose low 16 bits are O_RDONLY; lseek of the
// console is ESPIPE; a count past one transfer reads what the file holds and writes 0x7FFF bytes
// (docs/abi.md § System calls).
#include "test.h"
#include "fd_prelude.h"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
static void e(long r, int want) { pd((int)r); pd(errno == want); errno = 0; }
int main(void) {
    char b[8];
    long wide = 65536L;
    int fd;
    errno = 0;
    e(open("f", O_RDONLY | O_TRUNC), EINVAL); e(open("f", 3), EINVAL); e(open("f", O_EXCL), EINVAL);
    e(open("f", 0x40), EINVAL); e(open("f", sizeof(int) > 2 ? (int)wide : 0x100), EINVAL); eol();
    e(lseek(0, 0, SEEK_CUR), ESPIPE); e(lseek(1, 0, SEEK_SET), ESPIPE); e(lseek(2, 0, SEEK_END), ESPIPE); eol();
    fd = open("f", O_RDONLY); pd(read(fd, b, (size_t)-1)); bytes(b, 3); eol();
    pd(close(fd));
    fd = open("g", O_WRONLY | O_CREAT | O_TRUNC, 0600); pd(write(fd, b, (size_t)-1)); pd(lseek(fd, 0, SEEK_END) == 0x7FFF);
    pd(close(fd)); pd(unlink("g")); eol();
    return 0;
}
