/* isspace: space, or one of \t \n \v \f \r (C99 §7.4.1.10, in the "C" locale). */
#include <ctype.h>

int isspace(int c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}
