/* lrintf: the float x rounded to the nearest long, ties to even (C99 §7.12.9.5), on its own bits by
   __mica_integralf. Outside long's range the result is the conversion's, saturated, with ERANGE; a
   NaN gives 0 and EDOM (docs/libc.md § math.h). */
#include <math.h>
#include <errno.h>
#include "__math.h"

long lrintf(float x)
{
    float r = __mica_integralf(x, 4);

    if (r != r)
        errno = EDOM;
    else if (r < -2147483648.0f || r >= 2147483648.0f)
        errno = ERANGE;
    return (long)r;
}
