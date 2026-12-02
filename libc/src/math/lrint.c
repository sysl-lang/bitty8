/* lrint: x rounded to the nearest long, ties to even (C99 §7.12.9.5). Outside long's range the result
   is the conversion's, saturated, with ERANGE; a NaN gives 0 and EDOM. */
#include <math.h>
#include <errno.h>

long lrint(double x)
{
    double r = rint(x);

    if (r != r)
        errno = EDOM;
    else if (r < -2147483648.0 || r >= 2147483648.0)
        errno = ERANGE;
    return (long)r;
}
