/* The integer limits at Bitty8's widths (docs/abi.md): char 8 bits, short and int 16, long 32. Plain
   char is unsigned unless the program is compiled with -fsigned-char; the compiler predefines
   __CHAR_UNSIGNED__ when it is unsigned, as gcc and clang do. */
#ifndef _LIMITS_H
#define _LIMITS_H

#define CHAR_BIT 8
#define MB_LEN_MAX 1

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
#define USHRT_MAX 0xFFFFu

#define INT_MIN (-32767 - 1)
#define INT_MAX 32767
#define UINT_MAX 0xFFFFu

#define LONG_MIN (-2147483647L - 1)
#define LONG_MAX 2147483647L
#define ULONG_MAX 0xFFFFFFFFuL

#endif
