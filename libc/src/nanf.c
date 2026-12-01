/* nanf: the canonical quiet float NaN, whatever tag says (C99 §7.12.11.2). */
#include <math.h>
#include "__fp.h"

float nanf(const char *tag)
{
    union __b8_fbits v;

    (void)tag;
    v.u = __B8_FNAN;
    return v.f;
}
