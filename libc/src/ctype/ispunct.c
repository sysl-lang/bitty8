/* ispunct: a printing character other than space that is not a letter or a digit
   (C99 §7.4.1.9, in the "C" locale): ! to /, : to @, [ to ` and { to ~. */
#include <ctype.h>

int ispunct(int c)
{
    return (c >= '!' && c <= '/') || (c >= ':' && c <= '@') || (c >= '[' && c <= '`') || (c >= '{' && c <= '~');
}
