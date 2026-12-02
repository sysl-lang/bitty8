/* atoi: the int that s spells in decimal (C99 §7.20.1.2): leading white space, an optional sign,
   then digits up to the first byte that is not one. No digits give 0; a value outside int is
   undefined. */
#include <stdlib.h>
#include <ctype.h>

int atoi(const char *s)
{
    unsigned int n = 0;
    int negative = 0;

    while (isspace(*s))
        s++;
    if (*s == '-' || *s == '+')
        negative = *s++ == '-';
    while (isdigit(*s))
        n = n * 10 + (unsigned int)(*s++ - '0');
    return negative ? (int)(0u - n) : (int)n;
}
