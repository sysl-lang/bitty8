/* __write: the n bytes at buf written to fd 1 through the _write stub, again after a short count
   until every byte is out; answers 0, or EOF when a write fails. The printf family's one way out
   (docs/libc.md § I/O). */
#include <sys/b8stubs.h>
#include "__stdio.h"

int __write(const char *buf, size_t n)
{
    while (n) {
        int k = _write(1, buf, n);

        if (k <= 0)
            return EOF;
        buf += k;
        n -= (size_t)k;
    }
    return 0;
}
