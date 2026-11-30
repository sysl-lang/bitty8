/* getchar: the next byte of fd 0 through the _read stub, as an unsigned char, or EOF at the end of
   the input or when the read fails (C99 §7.19.7.6, docs/libc.md § I/O). */
#include <stdio.h>
#include <sys/b8stubs.h>

int getchar(void)
{
    unsigned char b;

    return _read(0, &b, 1) == 1 ? b : EOF;
}
