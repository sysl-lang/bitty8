/* __mica_kindf: what kind of number the float y is, read from its bits: 0 not an integer (an infinity
   or a NaN included), 1 an even integer, 2 an odd one. */
#include "__math.h"

int __mica_kindf(float y)
{
    union __mica_fbits v;
    unsigned long m;
    int field;

    v.f = y;
    field = __MICA_FFIELD(v);
    if (field == 255)
        return 0;
    if (field >= 151)
        return 1;
    if (field < 127)
        return !(v.u << 1);
    m = (v.u & 0x7FFFFF) | 0x800000;
    if (m & (((unsigned long)1 << (150 - field)) - 1))
        return 0;
    return (int)(m >> (150 - field) & 1) + 1;
}
