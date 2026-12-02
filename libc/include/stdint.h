/* The integer types of the Bitty8 C ABI (docs/abi.md) by width, with their limits and the macros
   that write constants of them: short is 16 bits, int @INT_BITS@, long 32, long long 64 and a pointer
   16, written in by b8cc --make-sysroot for its sysroot's int (docs/libc.md § Configuration). The
   least and fast types are the exact ones, and intmax_t is long long. A limit, and a constant made
   by an INTn_C macro, has the type its type promotes to (C99 §7.18.2, §7.18.4.1): beside a 32-bit int
   the 16-bit unsigned types promote to int, so their maximums have no suffix. */
#ifndef _STDINT_H
#define _STDINT_H

#include <@CONFIG_HEADER@>

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef @INT16_TYPE@ int16_t;
typedef @UINT16_TYPE@ uint16_t;
typedef @INTPTR_TYPE@ intptr_t;
typedef @UINTPTR_TYPE@ uintptr_t;
typedef long int32_t;
typedef unsigned long uint32_t;
typedef long long int64_t;
typedef unsigned long long uint64_t;

typedef int8_t int_least8_t;
typedef uint8_t uint_least8_t;
typedef int16_t int_least16_t;
typedef uint16_t uint_least16_t;
typedef int32_t int_least32_t;
typedef uint32_t uint_least32_t;
typedef int64_t int_least64_t;
typedef uint64_t uint_least64_t;

typedef int8_t int_fast8_t;
typedef uint8_t uint_fast8_t;
typedef int16_t int_fast16_t;
typedef uint16_t uint_fast16_t;
typedef int32_t int_fast32_t;
typedef uint32_t uint_fast32_t;
typedef int64_t int_fast64_t;
typedef uint64_t uint_fast64_t;

typedef long long intmax_t;
typedef unsigned long long uintmax_t;

#define INT8_MIN (-128)
#define INT8_MAX 127
#define UINT8_MAX 255
#define INT16_MIN (-32767 - 1)
#define INT16_MAX 32767
#define INT32_MIN (-2147483647L - 1)
#define INT32_MAX 2147483647L
#define UINT32_MAX 0xFFFFFFFFuL
#define INT64_MIN (-9223372036854775807LL - 1)
#define INT64_MAX 9223372036854775807LL
#define UINT64_MAX 0xFFFFFFFFFFFFFFFFuLL

#define INT_LEAST8_MIN INT8_MIN
#define INT_LEAST8_MAX INT8_MAX
#define UINT_LEAST8_MAX UINT8_MAX
#define INT_LEAST16_MIN INT16_MIN
#define INT_LEAST16_MAX INT16_MAX
#define UINT_LEAST16_MAX UINT16_MAX
#define INT_LEAST32_MIN INT32_MIN
#define INT_LEAST32_MAX INT32_MAX
#define UINT_LEAST32_MAX UINT32_MAX
#define INT_LEAST64_MIN INT64_MIN
#define INT_LEAST64_MAX INT64_MAX
#define UINT_LEAST64_MAX UINT64_MAX

#define INT_FAST8_MIN INT8_MIN
#define INT_FAST8_MAX INT8_MAX
#define UINT_FAST8_MAX UINT8_MAX
#define INT_FAST16_MIN INT16_MIN
#define INT_FAST16_MAX INT16_MAX
#define UINT_FAST16_MAX UINT16_MAX
#define INT_FAST32_MIN INT32_MIN
#define INT_FAST32_MAX INT32_MAX
#define UINT_FAST32_MAX UINT32_MAX
#define INT_FAST64_MIN INT64_MIN
#define INT_FAST64_MAX INT64_MAX
#define UINT_FAST64_MAX UINT64_MAX

#define INTMAX_MIN INT64_MIN
#define INTMAX_MAX INT64_MAX
#define UINTMAX_MAX UINT64_MAX

#define INT8_C(c) c
#define UINT8_C(c) c
#define INT16_C(c) c
#define UINT16_C(c) @UINT16_C@
#define INT32_C(c) c ## L
#define UINT32_C(c) c ## UL
#define INT64_C(c) c ## LL
#define UINT64_C(c) c ## ULL
#define INTMAX_C(c) c ## LL
#define UINTMAX_C(c) c ## ULL

#define INTPTR_MIN (-32767 - 1)
#define INTPTR_MAX 32767
#define PTRDIFF_MIN (-32767 - 1)
#define PTRDIFF_MAX 32767

/* sig_atomic_t is signed char: a byte is all the CPU accesses atomically. */
#define SIG_ATOMIC_MIN (-127 - 1)
#define SIG_ATOMIC_MAX 127

/* wchar_t is @WCHAR_TYPE@, 16 bits and unsigned; wint_t is unsigned int. Each limit has the type the
   type promotes to (7.18.3). */
#define WCHAR_MIN @WCHAR_MIN@
#define WCHAR_MAX @WCHAR_MAX@
#define WINT_MIN @WINT_MIN@
#define WINT_MAX @WINT_MAX@

#define UINT16_MAX @UINT16_MAX@
#define UINTPTR_MAX @UINTPTR_MAX@
#define SIZE_MAX @SIZE_MAX@

#endif
