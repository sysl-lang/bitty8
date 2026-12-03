/* mbsinit: whether *ps, or a null ps, describes the initial conversion state — no character read in
   part (C99 §7.24.6.2.1). */
#include <wchar.h>

int mbsinit(const mbstate_t *ps)
{
    return !ps || !ps->__need;
}
