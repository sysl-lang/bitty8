/* toupper: a lower-case letter's upper case; any other argument, EOF included, unchanged
   (C99 §7.4.2.2, in the "C" locale). */
#include <ctype.h>

int toupper(int c)
{
    return c >= 'a' && c <= 'z' ? c - ('a' - 'A') : c;
}
