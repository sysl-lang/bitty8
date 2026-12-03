/* iswctype: whether wc is in the class desc, a value wctype answered: iswalnum's for 1 through
   iswxdigit's for 12 (C99 §7.25.2.2.1); 0, the class of no name, holds no character. */
#include <wctype.h>

int iswctype(wint_t wc, wctype_t desc)
{
    static int (*const is[12])(wint_t) = {
        iswalnum, iswalpha, iswblank, iswcntrl, iswdigit, iswgraph, iswlower, iswprint, iswpunct, iswspace, iswupper, iswxdigit
    };

    return desc >= 1 && desc <= 12 && is[desc - 1](wc);
}
