/* puts: s and a newline written to fd 1, s in one write; answers 0, or EOF when a write fails
   (C99 §7.19.7.10). */
#include <stdio.h>
#include <string.h>
#include "__stdio.h"

int puts(const char *s)
{
    if (__write(s, strlen(s)) || __write("\n", 1))
        return EOF;
    return 0;
}
