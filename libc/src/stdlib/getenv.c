/* getenv: the environment's string for name, or NULL (C99 §7.20.4.5); a Bitty8 program has no
   environment, so every name gives NULL. */
#include <stdlib.h>

char *getenv(const char *name)
{
    (void)name;
    return NULL;
}
