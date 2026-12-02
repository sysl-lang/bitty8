/* lrintf: lrint of the float x, which converts to a double exactly (C99 §7.12.9.5). */
#include <math.h>

long lrintf(float x)
{
    return lrint(x);
}
