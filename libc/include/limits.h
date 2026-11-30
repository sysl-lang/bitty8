/* The integer limits at Bitty8's widths (docs/abi.md): char 8 bits and unsigned, short and int 16.
   There are no LONG_ limits: the compiler has no long yet (docs/libc.md). */
#ifndef _LIMITS_H
#define _LIMITS_H

#define CHAR_BIT 8
#define MB_LEN_MAX 1

#define SCHAR_MIN (-128)
#define SCHAR_MAX 127
#define UCHAR_MAX 255
#define CHAR_MIN 0
#define CHAR_MAX 255

#define SHRT_MIN (-32767 - 1)
#define SHRT_MAX 32767
#define USHRT_MAX 0xFFFFu

#define INT_MIN (-32767 - 1)
#define INT_MAX 32767
#define UINT_MAX 0xFFFFu

#endif
