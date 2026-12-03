/* towctrans: wc mapped by desc, a value wctrans answered: towlower's mapping for 1, towupper's for 2
   (C99 §7.25.3.2.1); 0, the mapping of no name, leaves every character as it is. */
#include <wctype.h>

wint_t towctrans(wint_t wc, wctrans_t desc)
{
    if (desc == 1)
        return towlower(wc);
    if (desc == 2)
        return towupper(wc);
    return wc;
}
