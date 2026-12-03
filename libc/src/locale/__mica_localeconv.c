/* __mica_localeconv: the "C" locale's numeric and monetary conventions (C99 §7.11.2.1, §7.11p2):
   decimal_point ".", every other string "", and every char member char_max, the CHAR_MAX of the unit
   that asks (locale.h's localeconv macro passes it), written in on each call. */
#include <locale.h>
#include <stddef.h>

static struct lconv c_locale = { ".", "", "", "", "", "", "", "", "", "" };

struct lconv *__mica_localeconv(int char_max)
{
    char *p = (char *)&c_locale + offsetof(struct lconv, frac_digits);
    int i;

    for (i = 0; i < 14; i++)
        p[i] = (char)char_max;
    return &c_locale;
}
