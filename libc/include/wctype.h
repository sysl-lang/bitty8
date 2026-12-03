/* Wide character classification and mapping utilities (C99 §7.25, docs/libc.md § Multibyte and wide
   characters). In the "C" locale, the one there is, a wide character below 0x80 is classified and
   mapped as ctype.h's functions classify and map it, and every other is in no class and maps to
   itself, as C99 §7.25.2.1 and §7.25.3.1 permit. wctype answers the twelve classes' names, wctrans
   "tolower" and "toupper"; each function is its own member of libc.b8a. */
#ifndef _WCTYPE_H
#define _WCTYPE_H

#ifndef __MICA_WINT_T
#define __MICA_WINT_T
typedef unsigned int wint_t;
#endif

/* A class's number, 1 to 12 in the order of C99 §7.25.2.1, and a mapping's, 1 for "tolower" and 2
   for "toupper"; 0 is wctype's and wctrans's answer for a name they do not know. */
typedef unsigned char wctype_t;
typedef unsigned char wctrans_t;

#ifndef WEOF
#define WEOF 0xFFFFu
#endif

int iswalnum(wint_t wc);
int iswalpha(wint_t wc);
int iswblank(wint_t wc);
int iswcntrl(wint_t wc);
int iswdigit(wint_t wc);
int iswgraph(wint_t wc);
int iswlower(wint_t wc);
int iswprint(wint_t wc);
int iswpunct(wint_t wc);
int iswspace(wint_t wc);
int iswupper(wint_t wc);
int iswxdigit(wint_t wc);
int iswctype(wint_t wc, wctype_t desc);
wctype_t wctype(const char *property);
wint_t towlower(wint_t wc);
wint_t towupper(wint_t wc);
wint_t towctrans(wint_t wc, wctrans_t desc);
wctrans_t wctrans(const char *property);

#endif
