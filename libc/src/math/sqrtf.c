/* sqrtf: the square root of a float, correctly rounded (C99 §7.12.7.5, F.9.4.5), in 32-bit integers.
   x = m · 2^e, m of 24 bits, subnormals normalized; m goes to the top of a word, its top bit at 31 for
   an even e and at 30 for an odd one, so the radicand m · 2^26 or m · 2^25 comes out of the top two
   bits at a time, then zeros; its 25-bit integer square root is found with its remainder, whose being
   nonzero is jammed below the root's last bit, and __mica_packf rounds once. A negative x but -0 is a
   NaN and EDOM. */
#include <math.h>
#include <errno.h>
#include "__math.h"

float sqrtf(float x)
{
    union __mica_fbits v;
    unsigned long top, root = 0, rem = 0, trial;
    int e, i;

    v.f = x;
    e = __MICA_FFIELD(v);
    if (x != x || x == 0.0f || (e == 255 && !(v.b[3] & 0x80)))
        return x;
    if (v.b[3] & 0x80) {
        errno = EDOM;
        return NAN;
    }
    top = v.u & 0x7FFFFF;
    if (e) {
        top |= 0x800000;
    } else {
        e = 1;
        while (!(top & 0x800000)) {
            top <<= 1;
            e--;
        }
    }
    e -= 150;
    top <<= 7;
    if (!(e & 1)) {
        top <<= 1;
        e--;
    }
    for (i = 0; i < 25; i++) {
        rem = rem << 2 | top >> 30;
        top <<= 2;
        trial = root << 2 | 1;
        root <<= 1;
        if (rem >= trial) {
            rem -= trial;
            root++;
        }
    }
    return __mica_packf(root << 1 | (rem != 0), (e - 25) / 2 - 1, 0);
}
