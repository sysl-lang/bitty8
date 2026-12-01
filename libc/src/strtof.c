/* strtof: the float that s spells (C99 §7.20.1.3), rounded once from the decimal itself — never
   through a double, which would round twice — by __b8_strtod (docs/libc.md § strtod). */
#include <stdlib.h>
#include "__fp.h"

unsigned long long __b8_strtod(const char *s, char **end, int single);

float strtof(const char *s, char **end)
{
    union __b8_fbits v;

    v.u = (unsigned long)__b8_strtod(s, end, 1);
    return v.f;
}
