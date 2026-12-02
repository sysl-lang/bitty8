/* __mica_islessgreater: islessgreater(x, y), x < y or x > y, false for NaNs (C99 §7.12.14.5). A function,
   so each argument is evaluated once; every real floating type converts to long double exactly. */
#include <math.h>

int __mica_islessgreater(long double x, long double y)
{
    return x < y || x > y;
}
