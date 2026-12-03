/* localeconv: the "C" locale's conventions (C99 §7.11.2.1), its char members the CHAR_MAX the library
   was compiled with; a call through locale.h's macro gives the calling unit's instead. */
#include <locale.h>
#include <limits.h>

#undef localeconv

struct lconv *localeconv(void)
{
    return __mica_localeconv(CHAR_MAX);
}
