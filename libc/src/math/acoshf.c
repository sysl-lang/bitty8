/* acoshf (C99 §7.12.5.1, F.9.2.1): log(x + sqrt(x^2 - 1)) by __mica_log_rootf. acosh 1 is +0 and acosh
   +∞ +∞; x < 1 is a NaN with EDOM (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float acoshf(float x)
{
    if (x != x || x == HUGE_VALF)
        return x + x;
    if (x < 1.0f) {
        errno = EDOM;
        return NAN;
    }
    if (x == 1.0f)
        return 0.0f;
    return __mica_log_rootf(x, -1.0f);
}
