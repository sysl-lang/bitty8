/* puts: s and a newline on stdout; answers 0, or EOF when a write fails (C99 §7.19.7.10). */
#include <stdio.h>

int puts(const char *s)
{
    if (fputs(s, stdout) || fputc('\n', stdout) == EOF)
        return EOF;
    return 0;
}
