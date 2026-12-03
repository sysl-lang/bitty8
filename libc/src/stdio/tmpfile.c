/* tmpfile: a new file opened "wb+", removed when it is closed — by fclose, freopen or exit (C99
   §7.19.4.3, docs/libc.md § Temporary files). Its name is the first of tmp000 … tmp999, from where the
   last call stopped and round again, that an exclusive create (O_CREAT | O_EXCL) makes, so it is never
   a file that was already there; the stream is then fopen's. Answers the stream, or a null pointer
   with errno set: EEXIST when every name is taken, the stub's error for any other refusal, or fopen's.
   The first call hands fclose and exit the removal through __mica_close_hook, so a program that makes
   no temporary file links none of this. */
#include <errno.h>
#include "__port.h"
#include "__stdio.h"

/* The number of each slot's temporary file, and the next to try. */
static unsigned short num[FOPEN_MAX];
static unsigned short next;

/* Removes f's file, its stream closed. */
static void removed(FILE *f)
{
    char s[L_tmpnam];

    _unlink(__mica_tmpname(s, num[f - __mica_files]));
}

FILE *tmpfile(void)
{
    char s[L_tmpnam];
    FILE *f;
    int e = errno, fd, i;

    for (i = 0; i < TMP_MAX; i++) {
        if (next == TMP_MAX)
            next = 0;
        fd = _open(__mica_tmpname(s, next), O_WRONLY | O_CREAT | O_EXCL, 0x180);
        if (fd >= 0) {
            _close(fd);
            f = fopen(s, "wb+");
            if (!f) {
                _unlink(s);
                return NULL;
            }
            num[f - __mica_files] = next++;
            f->flags |= __MICA_TMP;
            __mica_close_hook = removed;
            errno = e;
            return f;
        }
        if (errno != EEXIST)
            return NULL;
        next++;
    }
    return NULL;
}
