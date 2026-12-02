/* islower: a lower-case letter, a-z (C99 §7.4.1.7, in the "C" locale). */
#include <ctype.h>

int islower(int c)
{
    return c >= 'a' && c <= 'z';
}
