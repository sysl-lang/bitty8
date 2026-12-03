/* setlocale: selects the locale of category (C99 §7.11.1.1). The one locale is "C": "C", and "", the
   native environment, which here is "C", select it and answer "C"; a null locale asks which is
   selected, "C"; any other name, or a category that is no LC_ macro, answers NULL and changes
   nothing. */
#include <locale.h>

char *setlocale(int category, const char *locale)
{
    if ((unsigned)category > LC_TIME)
        return NULL;
    if (locale && locale[0] && (locale[0] != 'C' || locale[1]))
        return NULL;
    return (char *)"C";
}
