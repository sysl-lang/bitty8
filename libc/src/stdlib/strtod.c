/* strtod: the double that s spells (C99 §7.20.1.3), read by __mica_strtod: rounded once, ties to even;
   ±HUGE_VAL and ERANGE past the largest double; ERANGE for a subnormal or zero result that is not
   exact (docs/libc.md § strtod). */
#include <stdlib.h>
#include "__fp.h"

unsigned long long __mica_strtod(const char *s, char **end, int single, int wide);

double strtod(const char *s, char **end)
{
    union __mica_dbits v;

    v.u = __mica_strtod(s, end, 0, 0);
    return v.d;
}
