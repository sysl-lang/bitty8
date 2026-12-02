/* lroundf: the float x rounded to the nearest long, halfway cases away from zero (C99 §7.12.9.7), on
   its own bits by __mica_integralf. Outside long's range the result is the conversion's, saturated
   (an infinity too), with ERANGE; a NaN gives 0 and EDOM (docs/libc.md § math.h). */
#include <math.h>
#include <errno.h>
#include "__math.h"

long lroundf(float x)
{
    float r = __mica_integralf(x, 3);

    if (r != r)
        errno = EDOM;
    else if (r < -2147483648.0f || r >= 2147483648.0f)
        errno = ERANGE;
    return (long)r;
}
