/* sqrt: the square root, correctly rounded (C99 §7.12.7.5, F.9.4.5). x = m · 2^e with e made even;
   the integer square root of m · 2^56, 55 bits, is found two bits of the radicand at a time with its
   remainder, whose being nonzero is jammed below the root's last bit, and __mica_pack rounds once. The
   radicand's bits are taken from the top byte of a copy of m doubled twice a step, so no 64-bit shift
   is made (each would be a helper call). A negative x but -0 is a NaN and EDOM. */
#include <math.h>
#include <errno.h>
#include "__fp.h"

double sqrt(double x)
{
    union __mica_dbits v, top;
    unsigned long long root = 0, rem = 0, trial;
    int e, i;

    v.d = x;
    if (x != x || x == 0 || (__MICA_DFIELD(v.u) == 0x7FF && !(v.b[7] & 0x80)))
        return x;
    if (v.b[7] & 0x80) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    top.u = __mica_unpack(v.u, &e);
    /* m's top bit, 52, goes to 63, or to 62 when e is odd and m is doubled: its bits come out of the
       top in pairs, then zeros, the 56 bits below m. */
    for (i = 0; i < 10; i++)
        top.u += top.u;
    if (e & 1) {
        top.u += top.u;
        e--;
    }
    for (i = 0; i < 55; i++) {
        rem += rem;
        rem += rem;
        rem |= top.b[7] >> 6;
        top.u += top.u;
        top.u += top.u;
        trial = root + root;
        trial += trial;
        trial |= 1;
        root += root;
        if (rem >= trial) {
            rem -= trial;
            root++;
        }
    }
    v.u = __mica_pack(root | (rem != 0), (e - 56) / 2, 0, 0);
    return v.d;
}
