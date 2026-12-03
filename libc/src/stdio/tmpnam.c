/* tmpnam: a name no file has, different at each call, TMP_MAX of them (C99 §7.19.4.4, docs/libc.md
   § Temporary files): tmp000, tmp001, … in turn, a name being free when opening it answers ENOENT. A
   name a file or a directory holds is passed over. Answers s, or with s null a static array the next
   call writes over; or a null pointer once the TMP_MAX names are spent, or when an open answers an
   error that does not tell (EACCES with no root), leaving that error in errno. errno is left as it was
   when a name is found. */
#include <errno.h>
#include "__port.h"
#include "__stdio.h"

char *tmpnam(char *s)
{
    static char name[L_tmpnam];
    static unsigned next;
    int e = errno, fd;

    if (!s)
        s = name;
    while (next < TMP_MAX) {
        fd = _open(__mica_tmpname(s, next++), O_RDONLY, 0);
        if (fd >= 0)
            _close(fd);
        else if (errno == ENOENT) {
            errno = e;
            return s;
        } else if (errno != EISDIR)
            break;
    }
    return NULL;
}
