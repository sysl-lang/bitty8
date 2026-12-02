/* putchar: fputc on stdout (C99 §7.19.7.9). */
#include <stdio.h>

int putchar(int c)
{
    return fputc(c, stdout);
}
