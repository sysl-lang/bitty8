/* atof: strtod(s, (char **)0) (C99 §7.20.1.1). */
#include <stdlib.h>

double atof(const char *s)
{
    return strtod(s, (char **)0);
}
