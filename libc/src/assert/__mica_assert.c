/* __mica_assert: what a failing assert calls (C99 §7.2.1.1, docs/libc.md § Diagnostics). Writes
   "file:line: func: assertion failed: expr" and a newline on stderr, then calls abort. The line is
   read as an unsigned int and written in decimal. */
#include <stdio.h>
#include <stdlib.h>

void __mica_assert(const char *expr, const char *file, int line, const char *func)
{
    char digits[6];
    char *p = digits + 5;
    unsigned int n = (unsigned int)line;

    *p = 0;
    do {
        *--p = '0' + n % 10;
        n /= 10;
    } while (n);
    fputs(file, stderr);
    fputc(':', stderr);
    fputs(p, stderr);
    fputs(": ", stderr);
    fputs(func, stderr);
    fputs(": assertion failed: ", stderr);
    fputs(expr, stderr);
    fputc('\n', stderr);
    abort();
}
