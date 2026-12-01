/* __b8_isunordered: isunordered(x, y), whether either is a NaN (C99 §7.12.14.6). A function, so each
   argument is evaluated once. */
#include <math.h>

int __b8_isunordered(long double x, long double y)
{
    return x != x || y != y;
}
