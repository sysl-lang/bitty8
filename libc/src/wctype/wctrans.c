/* wctrans: the mapping that property names, as towctrans reads it — 1 for "tolower" and 2 for
   "toupper", the "C" locale's two (C99 §7.25.3.2.2) — or 0 for any other name. */
#include <wctype.h>
#include <string.h>

wctrans_t wctrans(const char *property)
{
    if (!strcmp(property, "tolower"))
        return 1;
    if (!strcmp(property, "toupper"))
        return 2;
    return 0;
}
