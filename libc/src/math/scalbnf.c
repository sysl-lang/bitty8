/* scalbnf: x · 2^n (C99 §7.12.6.13), as scalblnf; ldexpf is the same function. */
#include <math.h>

float scalbnf(float x, int n)
{
    return scalblnf(x, n);
}
