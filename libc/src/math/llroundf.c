/* llroundf: llround of the float x, which converts to a double exactly (C99 §7.12.9.7). */
#include <math.h>

long long llroundf(float x)
{
    return llround(x);
}
