/* The fixed-width integer types of the Bitty8 C ABI (docs/abi.md) and their limits: short is 16 bits,
   int @INT_BITS@, long 32 and a pointer 16, written in by b8cc --make-sysroot for its sysroot's int
   (docs/libc.md § Configuration). A limit has the type its type promotes to (C99 §7.18.2): beside a
   32-bit int the 16-bit unsigned types promote to int, so their maximums have no suffix. */
#ifndef _STDINT_H
#define _STDINT_H

#include <b8config.h>

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef @INT16_TYPE@ int16_t;
typedef @UINT16_TYPE@ uint16_t;
typedef @INTPTR_TYPE@ intptr_t;
typedef @UINTPTR_TYPE@ uintptr_t;
typedef long int32_t;
typedef unsigned long uint32_t;

#define INT8_MIN (-128)
#define INT8_MAX 127
#define UINT8_MAX 255
#define INT16_MIN (-32767 - 1)
#define INT16_MAX 32767
#define INT32_MIN (-2147483647L - 1)
#define INT32_MAX 2147483647L
#define UINT32_MAX 0xFFFFFFFFuL

#define INTPTR_MIN (-32767 - 1)
#define INTPTR_MAX 32767
#define PTRDIFF_MIN (-32767 - 1)
#define PTRDIFF_MAX 32767
#define UINT16_MAX @UINT16_MAX@
#define UINTPTR_MAX @UINTPTR_MAX@
#define SIZE_MAX @SIZE_MAX@

#endif
