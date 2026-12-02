/* isupper: an upper-case letter, A-Z (C99 §7.4.1.11, in the "C" locale). */
#include <ctype.h>

int isupper(int c)
{
    return c >= 'A' && c <= 'Z';
}
