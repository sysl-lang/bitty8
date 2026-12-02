/* tolower: an upper-case letter's lower case; any other argument, EOF included, unchanged
   (C99 §7.4.2.1, in the "C" locale). */
#include <ctype.h>

int tolower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}
