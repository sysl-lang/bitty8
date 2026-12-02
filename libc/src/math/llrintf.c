/* llrintf: the float x rounded to the nearest long long, ties to even (C99 §7.12.9.5), on its own
   bits by __mica_integralf. Outside the range the result is the conversion's, saturated, with ERANGE;
   a NaN gives 0 and EDOM (docs/libc.md § math.h). */
#include <math.h>
#include <errno.h>
#include "__math.h"

long long llrintf(float x)
{
    float r = __mica_integralf(x, 4);

    if (r != r)
        errno = EDOM;
    else if (r < -9223372036854775808.0f || r >= 9223372036854775808.0f)
        errno = ERANGE;
    return (long long)r;
}
