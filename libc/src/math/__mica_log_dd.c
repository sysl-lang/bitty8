/* __mica_log_dd: log(hi + lo) as a pair: m · log 2 + log z from __mica_logk, log 2 split so m times its
   high part is exact (docs/libc.md § Transcendental functions). */
#include "__math.h"

#define LN2_HI 0x1.62e42fefa3800p-1
#define LN2_LO 0x1.ef35793c76730p-45

struct __mica_dd __mica_log_dd(double hi, double lo)
{
    struct __mica_dd z, r;
    double s, e;
    int m;

    z = __mica_logk(hi, lo, &m);
    __MICA_TWO_SUM(s, e, m * LN2_HI, z.hi);
    __MICA_FAST_TWO_SUM(r.hi, r.lo, s, (m * LN2_LO + z.lo) + e);
    return r;
}
