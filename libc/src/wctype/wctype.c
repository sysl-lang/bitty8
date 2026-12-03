/* wctype: the class that property names, as iswctype reads it — 1 to 12 for "alnum", "alpha",
   "blank", "cntrl", "digit", "graph", "lower", "print", "punct", "space", "upper" and "xdigit", the
   "C" locale's twelve (C99 §7.25.2.2.2) — or 0 for any other name. */
#include <wctype.h>
#include <string.h>

wctype_t wctype(const char *property)
{
    static const char names[12][7] = {
        "alnum", "alpha", "blank", "cntrl", "digit", "graph", "lower", "print", "punct", "space", "upper", "xdigit"
    };
    wctype_t i;

    for (i = 0; i < 12; i++)
        if (!strcmp(property, names[i]))
            return (wctype_t)(i + 1);
    return 0;
}
