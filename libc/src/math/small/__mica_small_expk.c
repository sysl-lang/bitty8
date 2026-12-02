/* __mica_small_expk: e^(hi + lo) = (1 + result) · 2^n. n is hi / log 2 rounded, and r = hi - n log 2
   + lo with log 2 in two parts, the first of 42 bits so n times it, and hi less that, are exact; then
   e^r - 1 by __mica_small_em1 (docs/libc.md § The small math tier). */
#include "__math.h"

#define INVLN2 0x1.71547652b82fep+0
#define LN2_1 0x1.62e42fefa3800p-1
#define LN2_2 0x1.ef35793c76730p-45

double __mica_small_expk(double hi, double lo, int *n)
{
    double k;

    *n = (int)(hi * INVLN2 + (hi < 0 ? -0.5 : 0.5));
    k = *n;
    return __mica_small_em1((hi - k * LN2_1) - (k * LN2_2 - lo));
}
