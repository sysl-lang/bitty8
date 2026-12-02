/* lround: x rounded to the nearest long, halfway cases away from zero (C99 §7.12.9.7). Outside long's
   range the result is the conversion's, saturated (an infinity too), with ERANGE; a NaN gives 0 and
   EDOM (docs/libc.md § math.h). */
#include <math.h>
#include <errno.h>

long lround(double x)
{
    double r = round(x);

    if (r != r)
        errno = EDOM;
    else if (r < -2147483648.0 || r >= 2147483648.0)
        errno = ERANGE;
    return (long)r;
}
