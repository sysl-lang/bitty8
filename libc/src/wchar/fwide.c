/* fwide: f's orientation (C99 §7.24.3.5): a stream with none is made wide-oriented when mode is
   positive and byte-oriented when it is negative, and a stream with one keeps it. Answers a positive
   value when f is then wide-oriented, a negative one when it is byte-oriented, and 0 when it has no
   orientation (docs/libc.md § Streams). */
#include "__stdio.h"

int fwide(FILE *f, int mode)
{
    if (!(f->flags & (__MICA_BYTE | __MICA_WIDE))) {
        if (mode > 0) {
            __mica_wide(f);
            __MICA_WIDE_END(f);
        } else if (mode)
            f->flags |= __MICA_BYTE;
    }
    return f->flags & __MICA_WIDE ? 1 : f->flags & __MICA_BYTE ? -1 : 0;
}
