/* isgraph: a printing character other than space (C99 §7.4.1.6, in the "C" locale): ! to ~. */
#include <ctype.h>

int isgraph(int c)
{
    return c > ' ' && c < 127;
}
