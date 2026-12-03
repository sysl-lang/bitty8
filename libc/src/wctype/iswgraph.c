/* iswgraph: a printing wide character other than a space (C99 §7.25.2.1.6): in the "C" locale, below
   0x80, what isgraph classifies so, ! to ~. */
#include <wctype.h>
#include <ctype.h>

int iswgraph(wint_t wc)
{
    return wc < 0x80 && isgraph((int)wc);
}
