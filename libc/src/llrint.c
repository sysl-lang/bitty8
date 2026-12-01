/* llrint: x rounded to the nearest long long, ties to even (C99 §7.12.9.5). Outside the range the
   result is the conversion's, saturated, with ERANGE; a NaN gives 0 and EDOM. */
#include <math.h>
#include <errno.h>

long long llrint(double x)
{
    double r = rint(x);

    if (r != r)
        errno = EDOM;
    else if (r < -9223372036854775808.0 || r >= 9223372036854775808.0)
        errno = ERANGE;
    return (long long)r;
}
