/* The fixed-width integer types of the Bitty8 C ABI (docs/abi.md) and their limits: short is 16 bits,
   int 16 (or 32 with -mint32, when __SIZEOF_INT__ is 4), long 32 and a pointer 16. A limit has the
   type its type promotes to (C99 §7.18.2): beside a 32-bit int the 16-bit unsigned types promote to
   int, so their maximums have no suffix. */
#ifndef _STDINT_H
#define _STDINT_H

typedef signed char int8_t;
typedef unsigned char uint8_t;
#if __SIZEOF_INT__ == 2
typedef int int16_t;
typedef unsigned int uint16_t;
typedef int intptr_t;
typedef unsigned int uintptr_t;
#else
typedef short int16_t;
typedef unsigned short uint16_t;
typedef short intptr_t;
typedef unsigned short uintptr_t;
#endif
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
#if __SIZEOF_INT__ == 2
#define UINT16_MAX 0xFFFFu
#define UINTPTR_MAX 0xFFFFu
#define SIZE_MAX 0xFFFFu
#else
#define UINT16_MAX 65535
#define UINTPTR_MAX 65535
#define SIZE_MAX 65535
#endif

#endif
