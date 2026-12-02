/* __mica_sinpi: |sin(π x)| as a pair for x not an integer, |x| below 2^52 (docs/libc.md
   § Transcendental functions). x less the nearest even integer is exact, folded to t in [0, 1/2]
   (sin π t is symmetric about 1/2), and π t or π (1/2 - t), a pair with π as one, goes to the sine or
   cosine kernel, whichever argument is at most π/4. */
#include <math.h>
#include "__math.h"

#define PI_HI 0x1.921fb54442d18p+1
#define PI_LO 0x1.1a62633145c07p-53

struct __mica_dd __mica_sinpi(double x)
{
    struct __mica_dd p;
    double t = x - 2 * floor(x * 0.5 + 0.5), h, l;
    int c = 0;

    if (t < 0)
        t = -t;
    if (t > 0.5)
        t = 1 - t;
    if (t > 0.25) {
        t = 0.5 - t;
        c = 1;
    }
    p = __mica_mul_dd(t, PI_HI);
    __MICA_FAST_TWO_SUM(h, l, p.hi, p.lo + t * PI_LO);
    return c ? __mica_cos_k(h, l) : __mica_sin_k(h, l);
}
