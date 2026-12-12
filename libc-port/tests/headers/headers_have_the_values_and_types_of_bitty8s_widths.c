// Every limit and type of `limits.h`, `stdint.h`, `stddef.h` and `stdbool.h` at a 16-bit `int`,
// checked by the compiler as constant expressions: the values are what clang predefines for
// `--target=msp430 -funsigned-char`, which has the ABI's widths (`__INT_MAX__` 32767, `__LONG_MAX__`
// 2147483647L, `__SIZE_MAX__` 65535U, `__INT8_TYPE__` signed char, `__INT32_TYPE__` long int,
// `__SIZE_TYPE__` unsigned int …, read once from `clang --target=msp430 -funsigned-char -dM -E`). The
// one difference is chosen: `int16_t` and `uint16_t` are `int` and `unsigned int`, where clang's are
// `short`, so an `int16_t *` and an `int *` are one type. A constant's type is told by its size and
// sign, a typedef's by assigning a pointer to it from a pointer to the type it must be, which the
// compiler refuses between incompatible types. At a 32-bit `int` the values differ, and it is refused.
#include <limits.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <errno.h>
#include <sys/b8stubs.h>
#define SAME(a, b) extern char checked[(a) == (b) ? 1 : -1]
#define IS(c) extern char checked[(c) ? 1 : -1]
#define INT(e) IS(sizeof(e) == 2 && 0 * (e) - 1 < 0)
#define UINT(e) IS(sizeof(e) == 2 && 0 * (e) - 1 > 0)
#define LONG(e) IS(sizeof(e) == 4 && 0 * (e) - 1 < 0)
#define ULONG(e) IS(sizeof(e) == 4 && 0 * (e) - 1 > 0)
#define TYPE(a, b) { a *p = (b *)0; (void)p; }
SAME(EOF, -1); SAME(RAND_MAX, 32767); SAME(EXIT_SUCCESS, 0); SAME(EXIT_FAILURE, 1); INT(RAND_MAX); INT(EXIT_FAILURE);
SAME(CHAR_BIT, 8); SAME(MB_LEN_MAX, 3);
SAME(SCHAR_MIN, -128); SAME(SCHAR_MAX, 127); SAME(UCHAR_MAX, 255); SAME(CHAR_MIN, 0); SAME(CHAR_MAX, 255);
SAME(SHRT_MIN, -32767 - 1); SAME(SHRT_MAX, 32767); SAME(USHRT_MAX, 65535u);
SAME(INT_MIN, -32767 - 1); SAME(INT_MAX, 32767); SAME(UINT_MAX, 65535u);
INT(SCHAR_MIN); INT(UCHAR_MAX); INT(CHAR_MAX); INT(SHRT_MIN); UINT(USHRT_MAX); INT(INT_MIN); INT(INT_MAX); UINT(UINT_MAX);
SAME(sizeof(int16_t), 2); SAME(sizeof(uint16_t), 2);
SAME(INT8_MIN, -128); SAME(INT8_MAX, 127); SAME(UINT8_MAX, 255);
SAME(INT16_MIN, -32767 - 1); SAME(INT16_MAX, 32767); SAME(UINT16_MAX, 65535u);
SAME(INTPTR_MIN, -32767 - 1); SAME(INTPTR_MAX, 32767); SAME(UINTPTR_MAX, 65535u);
SAME(PTRDIFF_MIN, -32767 - 1); SAME(PTRDIFF_MAX, 32767); SAME(SIZE_MAX, 65535u);
INT(INT16_MIN); UINT(UINT16_MAX); UINT(SIZE_MAX); INT(UINT8_MAX);
UINT(sizeof(int)); SAME(sizeof((char *)0 - (char *)0), sizeof(ptrdiff_t));
INT(true); INT(false); SAME(true, 1); SAME(false, 0); SAME(__bool_true_false_are_defined, 1);
SAME(LONG_MIN, -2147483647L - 1); SAME(LONG_MAX, 2147483647L); SAME(ULONG_MAX, 4294967295ul);
LONG(LONG_MIN); LONG(LONG_MAX); ULONG(ULONG_MAX);
SAME(INT32_MIN, -2147483647L - 1); SAME(INT32_MAX, 2147483647L); SAME(UINT32_MAX, 4294967295ul);
LONG(INT32_MIN); LONG(INT32_MAX); ULONG(UINT32_MAX);
void types(void) {
    TYPE(va_list, __yalibc_va_list) TYPE(int8_t, signed char) TYPE(uint8_t, unsigned char) TYPE(int16_t, int)
    TYPE(uint16_t, unsigned int) TYPE(intptr_t, int) TYPE(uintptr_t, unsigned int) TYPE(size_t, unsigned int)
    TYPE(ptrdiff_t, int) TYPE(bool, _Bool) TYPE(int32_t, long) TYPE(uint32_t, unsigned long)
}
int main(void) { return 0; }
