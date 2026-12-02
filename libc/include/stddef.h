/* The common definitions of the Bitty8 C ABI (docs/abi.md, docs/libc.md). size_t and ptrdiff_t are
   the unsigned and signed integer types a pointer wide, @SIZE_TYPE@ and @PTRDIFF_TYPE@ beside this
   sysroot's @INT_BITS@-bit int, and wchar_t the unsigned type 16 bits wide, @WCHAR_TYPE@, written in
   by b8cc --make-sysroot (docs/libc.md § Configuration). */
#ifndef _STDDEF_H
#define _STDDEF_H

#include <@CONFIG_HEADER@>

#ifndef __MICA_SIZE_T
#define __MICA_SIZE_T
typedef @SIZE_TYPE@ size_t;
#endif

typedef @PTRDIFF_TYPE@ ptrdiff_t;

#ifndef __MICA_WCHAR_T
#define __MICA_WCHAR_T
typedef @WCHAR_TYPE@ wchar_t;
#endif

#define NULL ((void *)0)

#define offsetof(type, member) __builtin_offsetof(type, member)

#endif
