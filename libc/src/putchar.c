/* putchar: the byte (unsigned char)c written to fd 1 through the _write stub; answers that byte, or
   EOF when the write fails (C99 §7.19.7.3, docs/libc.md § I/O). */
#include <stdio.h>
#include <sys/b8stubs.h>

int putchar(int c)
{
    unsigned char b = (unsigned char)c;

    return _write(1, &b, 1) == 1 ? b : EOF;
}
