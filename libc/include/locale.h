/* Localization (C99 §7.11, docs/libc.md § Locales). struct lconv is derived from PDCLib's
   include/locale.h (PDCLib, the Public Domain C Library, by Martin Baute and contributors, CC0 1.0,
   https://github.com/DevSolar/pdclib at commit 38b588d2f97ca5346ebebfd01f05f318ef116692), whose
   members are in the order C99 §7.11p2 allows any of, the fourteen char members last and together.
   The one locale is "C". Each function is its own member of libc.b8a. */
#ifndef _LOCALE_H
#define _LOCALE_H

#define NULL ((void *)0)

struct lconv {
    char *decimal_point;
    char *thousands_sep;
    char *grouping;
    char *mon_decimal_point;
    char *mon_thousands_sep;
    char *mon_grouping;
    char *positive_sign;
    char *negative_sign;
    char *currency_symbol;
    char *int_curr_symbol;
    char frac_digits;
    char p_cs_precedes;
    char n_cs_precedes;
    char p_sep_by_space;
    char n_sep_by_space;
    char p_sign_posn;
    char n_sign_posn;
    char int_frac_digits;
    char int_p_cs_precedes;
    char int_n_cs_precedes;
    char int_p_sep_by_space;
    char int_n_sep_by_space;
    char int_p_sign_posn;
    char int_n_sign_posn;
};

#define LC_ALL 0
#define LC_COLLATE 1
#define LC_CTYPE 2
#define LC_MONETARY 3
#define LC_NUMERIC 4
#define LC_TIME 5

char *setlocale(int category, const char *locale);
struct lconv *localeconv(void);

/* The "C" locale's char members are CHAR_MAX, which is the unit's: 255 or 127 by whether its plain
   char is unsigned (limits.h's test). The macro passes the unit's to the library, which may have been
   built the other way (§7.1.4 allows a function to be a macro as well); localeconv itself, through a
   pointer or in parentheses, gives the library's. */
struct lconv *__mica_localeconv(int char_max);
#ifdef __CHAR_UNSIGNED__
#define localeconv() __mica_localeconv(255)
#else
#define localeconv() __mica_localeconv(127)
#endif

#endif
