/* atoll: the long long that s spells in decimal (C99 §7.20.1.2): leading white space, an optional
   sign, then digits up to the first byte that is not one. No digits give 0; a value outside long long
   is undefined. */
#include <stdlib.h>
#include <ctype.h>

long long atoll(const char *s)
{
    unsigned long long n = 0;
    int negative = 0;

    while (isspace(*s))
        s++;
    if (*s == '-' || *s == '+')
        negative = *s++ == '-';
    while (isdigit(*s))
        n = n * 10 + (unsigned)(*s++ - '0');
    return negative ? (long long)(0ull - n) : (long long)n;
}
