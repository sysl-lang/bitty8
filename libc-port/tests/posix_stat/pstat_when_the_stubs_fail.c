// fstat, stat and lstat over a program's own _isatty, _lseek, _open and _close (sys/b8stubs.h), each
// failing where told. The core's __yalibc_fstat asks _isatty, then _lseek for the offset (c), the end
// (e) and back to the offset (s, with it); a failure of the first answers its error, ESPIPE making a
// pipe; a failure of the second answers its error with the offset unmoved; a failure of the third
// answers its error with the offset left at the end. st_blocks counts a part-filled block: 512 bytes
// 1, 513 and 1024 bytes 2, 0x7FFFFFFF bytes 4194304. With a 32-bit int an fd past the stubs' word is
// EBADF before any stub is asked. stat opens for reading (o0), then closes the fd it opened (x4): an
// open that fails is answered, nothing closed; an fstat that fails is answered after the close; a
// close that fails is answered when fstat did not fail. Each line: the answer, errno, the stubs asked,
// the offset after, then the mode, size and blocks, or whether the buffer is untouched.
#include <errno.h>
#include <sys/b8stubs.h>
#include <unistd.h>
#include "test.h"
#include "tm_prelude.h"
#include "fd_prelude.h"
#include "stat_prelude.h"
static char lg[40];
static int ln, watch, tty, cur_fails, end_fails, set_fails, open_fails, close_fails;
static long pos, size;
static void add(char c) { if (watch && ln < 39) lg[ln++] = c; }
static void addn(long v) { if (v >= 10) addn(v / 10); add((char)('0' + v % 10)); }
__b8_word _isatty(__b8_word fd) { (void)fd; if (tty) return 1; errno = ENOTTY; return 0; }
long _lseek(__b8_word fd, long offset, __b8_word whence) {
    int fails = whence == SEEK_CUR ? cur_fails : whence == SEEK_END ? end_fails : set_fails;
    if (!watch) return 0;
    add(whence == SEEK_CUR ? 'c' : whence == SEEK_END ? 'e' : 's');
    if (whence == SEEK_SET) addn(offset);
    add(' ');
    if (fd == 9) fails = EBADF;
    if (fails) { errno = fails; return -1; }
    pos = whence == SEEK_SET ? offset : whence == SEEK_END ? size + offset : pos + offset;
    return pos;
}
__b8_word _open(const char *path, __b8_word flags, __b8_word mode) {
    (void)path; (void)mode;
    add('o'); addn(flags); add(' ');
    if (open_fails) { errno = ENOENT; return -1; }
    return 4;
}
__b8_word _close(__b8_word fd) {
    if (!watch) return 0;
    add('x'); addn(fd); add(' ');
    if (close_fails) { errno = EIO; return -1; }
    return 0;
}
static void rep(int r, const struct stat *s) {
    int i, n = ln;
    watch = 0;
    pd(r); pd(errno); for (i = 0; i < n; i++) putchar(lg[i]); pll(pos);
    if (r == 0) { po(s->st_mode); pll(s->st_size); pll(s->st_blocks); } else pd(untouched(s));
    eol();
}
static void fs(int fd) { struct stat s; fill(&s); errno = 0; ln = 0; pos = 7; watch = 1; rep(fstat(fd, &s), &s); }
static void st(int l) { struct stat s; fill(&s); errno = 0; ln = 0; pos = 7; watch = 1; rep(l ? lstat("p", &s) : stat("p", &s), &s); }
int main(void) {
    long wide = 65536L;
    size = 20;
    fs(4);
    tty = 1; fs(4); tty = 0;
    cur_fails = EIO; fs(4);
    cur_fails = ESPIPE; fs(4); cur_fails = 0;
    end_fails = EIO; fs(4); end_fails = 0;
    set_fails = EINVAL; fs(4); set_fails = 0;
    fs(9);
    fs(sizeof(int) > 2 ? (int)wide : 9);
    size = 512; fs(4);
    size = 513; fs(4);
    size = 1024; fs(4);
    size = 0x7FFFFFFFL; fs(4);
    size = 20;
    st(0); st(1);
    open_fails = 1; st(0); open_fails = 0;
    cur_fails = EIO; st(0); cur_fails = 0;
    close_fails = 1; st(0); st(1);
    set_fails = EINVAL; st(0); set_fails = 0; close_fails = 0;
    return 0;
}
