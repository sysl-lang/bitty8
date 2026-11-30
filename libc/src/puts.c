/* puts: s and a newline written to the console, s in one TRAP; answers 0, which is not negative
   (C99 §7.19.7.10). */
#include <stdio.h>
#include <string.h>
#include "__stdio.h"

int puts(const char *s)
{
    __write(s, strlen(s));
    __write("\n", 1);
    return 0;
}
