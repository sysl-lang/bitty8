/* The integer limits at Bitty8's widths (docs/abi.md): char 8 bits, short 16, int @INT_BITS@, long 32,
   long long 64. b8cc --make-sysroot writes the values in for the int its sysroot is built for
   (docs/libc.md § Configuration); b8config.h refuses a unit compiled for the other. Plain char is
   unsigned unless the program is compiled with -fsigned-char, which the library works with either
   way; the compiler predefines __CHAR_UNSIGNED__ when it is unsigned, as gcc and clang do. A limit of
   a type that promotes to int is an int constant (C99 §5.2.4.2.1). A multibyte character is UTF-8 of
   at most three bytes, the "C" locale's and the only one (docs/libc.md § Multibyte and wide
   characters). */
#ifndef _LIMITS_H
#define _LIMITS_H

#include <@CONFIG_HEADER@>

#define CHAR_BIT 8
#define MB_LEN_MAX 3

#define SCHAR_MIN (-128)
#define SCHAR_MAX 127
#define UCHAR_MAX 255
#ifdef __CHAR_UNSIGNED__
#define CHAR_MIN 0
#define CHAR_MAX 255
#else
#define CHAR_MIN (-128)
#define CHAR_MAX 127
#endif

#define SHRT_MIN (-32767 - 1)
#define SHRT_MAX 32767
#define USHRT_MAX @USHRT_MAX@
#define INT_MIN @INT_MIN@
#define INT_MAX @INT_MAX@
#define UINT_MAX @UINT_MAX@

#define LONG_MIN (-2147483647L - 1)
#define LONG_MAX 2147483647L
#define ULONG_MAX 0xFFFFFFFFuL

#define LLONG_MIN (-9223372036854775807LL - 1)
#define LLONG_MAX 9223372036854775807LL
#define ULLONG_MAX 0xFFFFFFFFFFFFFFFFuLL

#endif
