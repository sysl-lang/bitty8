/* system: hands command to the command processor (C99 §7.20.4.6). There is none: system(NULL) answers
   0, which says so, and any command answers -1, the value C99 leaves to the implementation, having run
   nothing; errno is left alone. */
#include <stdlib.h>

int system(const char *command)
{
    return command ? -1 : 0;
}
