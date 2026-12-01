/* __b8_narrow: the float nearest r, a float function's result computed in double (docs/libc.md
   § Transcendental functions): ERANGE when it overflows to an infinity from a finite r, and when it
   is subnormal or zero from a nonzero r that is either known `inexact` or not exactly the float. */
#include <errno.h>
#include "__math.h"

float __b8_narrow(double r, int inexact)
{
    union __b8_fbits v;

    v.f = (float)r;
    if ((v.u & __B8_FEXP) == __B8_FEXP) {
        if (r == r && r - r == 0)
            errno = ERANGE;
    } else if (!(v.u & __B8_FEXP) && r != 0 && (inexact || (double)v.f != r)) {
        errno = ERANGE;
    }
    return v.f;
}
