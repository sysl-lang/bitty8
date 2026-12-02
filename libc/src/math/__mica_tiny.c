/* __mica_tiny: x, with ERANGE when it is subnormal — the answer of a function whose value near zero
   is x less something far below x's last bit (sin, tan, asin, atan, sinh, tanh, asinh, atanh,
   expm1, log1p), which is tiny and inexact there (docs/libc.md § Range errors). */
#include <errno.h>
#include "__math.h"

double __mica_tiny(double x)
{
    union __mica_dbits v;

    v.d = x;
    if (x != 0 && !(v.b[7] & 0x7F) && !(v.b[6] & 0xF0))
        errno = ERANGE;
    return x;
}
