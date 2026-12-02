/* Mathematics (C99 §7.12, docs/libc.md § math.h): the functions whose results are exact or correctly
   rounded by definition — rounding to integers, remainders, sqrt, the exponent and sign functions,
   nextafter, fdim, fmax, fmin and fma — and the transcendental ones, each in its double, float (f)
   and long double (l) forms, and the classification and comparison macros. There is no
   floating-point environment, so errors are
   reported through errno alone: EDOM for a domain error, ERANGE for a range error (math_errhandling
   is MATH_ERRNO). long double is binary64, so each l function is its double one; each f function is
   its own, in float arithmetic and 32-bit integers, so a program using only floats does no double
   arithmetic. With -mdouble=32 double and long double are binary32, and each double and l function
   is its f one (docs/libc.md § The 32-bit double). */
#ifndef _MATH_H
#define _MATH_H

/* FLT_EVAL_METHOD is 0: each type is evaluated in itself, double_t in double's format whichever
   that is. */
typedef float float_t;
typedef double double_t;

/* Positive infinities and a quiet NaN, as constant expressions folded by the compiler. */
#if __SIZEOF_DOUBLE__ == 4
#define HUGE_VAL (1e30 * 1e30)
#define HUGE_VALL (1e30L * 1e30L)
#else
#define HUGE_VAL (1e300 * 1e300)
#define HUGE_VALL (1e300L * 1e300L)
#endif
#define HUGE_VALF (1e30f * 1e30f)
#define INFINITY HUGE_VALF
#define NAN (0.0f / 0.0f)

#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4

#define FP_ILOGB0 (-__INT_MAX__ - 1)
#define FP_ILOGBNAN (-__INT_MAX__ - 1)

#define MATH_ERRNO 1
#define MATH_ERREXCEPT 2
#define math_errhandling MATH_ERRNO

int __mica_fpclassify(double x);
int __mica_fpclassifyf(float x);
int __mica_signbit(double x);
int __mica_signbitf(float x);
int __mica_islessgreater(long double x, long double y);
int __mica_isunordered(long double x, long double y);

/* A float is classified by its own bits; a double or a long double by a double's. Only one arm of the
   conditional is evaluated, so x is evaluated once. */
#define fpclassify(x) (sizeof(x) == sizeof(float) ? __mica_fpclassifyf(x) : __mica_fpclassify(x))
#define isfinite(x) (fpclassify(x) >= FP_ZERO)
#define isinf(x) (fpclassify(x) == FP_INFINITE)
#define isnan(x) (fpclassify(x) == FP_NAN)
#define isnormal(x) (fpclassify(x) == FP_NORMAL)
#define signbit(x) (sizeof(x) == sizeof(float) ? __mica_signbitf(x) : __mica_signbit(x))

/* Comparisons that are false, and quiet, for a NaN: the relational operators already are. */
#define isgreater(x, y) ((x) > (y))
#define isgreaterequal(x, y) ((x) >= (y))
#define isless(x, y) ((x) < (y))
#define islessequal(x, y) ((x) <= (y))
#define islessgreater(x, y) __mica_islessgreater((x), (y))
#define isunordered(x, y) __mica_isunordered((x), (y))

double fabs(double x);
float fabsf(float x);
long double fabsl(long double x);
double floor(double x);
float floorf(float x);
long double floorl(long double x);
double ceil(double x);
float ceilf(float x);
long double ceill(long double x);
double trunc(double x);
float truncf(float x);
long double truncl(long double x);
double round(double x);
float roundf(float x);
long double roundl(long double x);
long lround(double x);
long lroundf(float x);
long lroundl(long double x);
long long llround(double x);
long long llroundf(float x);
long long llroundl(long double x);
double rint(double x);
float rintf(float x);
long double rintl(long double x);
long lrint(double x);
long lrintf(float x);
long lrintl(long double x);
long long llrint(double x);
long long llrintf(float x);
long long llrintl(long double x);
double nearbyint(double x);
float nearbyintf(float x);
long double nearbyintl(long double x);

double fmod(double x, double y);
float fmodf(float x, float y);
long double fmodl(long double x, long double y);
double remainder(double x, double y);
float remainderf(float x, float y);
long double remainderl(long double x, long double y);
double remquo(double x, double y, int *quo);
float remquof(float x, float y, int *quo);
long double remquol(long double x, long double y, int *quo);

double sqrt(double x);
float sqrtf(float x);
long double sqrtl(long double x);

double frexp(double x, int *e);
float frexpf(float x, int *e);
long double frexpl(long double x, int *e);
double ldexp(double x, int n);
float ldexpf(float x, int n);
long double ldexpl(long double x, int n);
double scalbn(double x, int n);
float scalbnf(float x, int n);
long double scalbnl(long double x, int n);
double scalbln(double x, long n);
float scalblnf(float x, long n);
long double scalblnl(long double x, long n);
int ilogb(double x);
int ilogbf(float x);
int ilogbl(long double x);
double logb(double x);
float logbf(float x);
long double logbl(long double x);
double modf(double x, double *ip);
float modff(float x, float *ip);
long double modfl(long double x, long double *ip);

double copysign(double x, double y);
float copysignf(float x, float y);
long double copysignl(long double x, long double y);
double nan(const char *tag);
float nanf(const char *tag);
long double nanl(const char *tag);
double nextafter(double x, double y);
float nextafterf(float x, float y);
long double nextafterl(long double x, long double y);
double nexttoward(double x, long double y);
float nexttowardf(float x, long double y);
long double nexttowardl(long double x, long double y);

double fdim(double x, double y);
float fdimf(float x, float y);
long double fdiml(long double x, long double y);
double fmax(double x, double y);
float fmaxf(float x, float y);
long double fmaxl(long double x, long double y);
double fmin(double x, double y);
float fminf(float x, float y);
long double fminl(long double x, long double y);
double fma(double x, double y, double z);
float fmaf(float x, float y, float z);
long double fmal(long double x, long double y, long double z);

/* The transcendental functions: a result within 1 ulp of the exact value, and the value itself when
   it is representable (lgamma's and lgammaf's near their zeros below -2 within an absolute bound
   instead); the float ones are computed in float (docs/libc.md § Transcendental functions, § The
   float forms). */
double exp(double x);
float expf(float x);
long double expl(long double x);
double exp2(double x);
float exp2f(float x);
long double exp2l(long double x);
double expm1(double x);
float expm1f(float x);
long double expm1l(long double x);
double log(double x);
float logf(float x);
long double logl(long double x);
double log10(double x);
float log10f(float x);
long double log10l(long double x);
double log2(double x);
float log2f(float x);
long double log2l(long double x);
double log1p(double x);
float log1pf(float x);
long double log1pl(long double x);
double pow(double x, double y);
float powf(float x, float y);
long double powl(long double x, long double y);
double cbrt(double x);
float cbrtf(float x);
long double cbrtl(long double x);
double hypot(double x, double y);
float hypotf(float x, float y);
long double hypotl(long double x, long double y);

double sin(double x);
float sinf(float x);
long double sinl(long double x);
double cos(double x);
float cosf(float x);
long double cosl(long double x);
double tan(double x);
float tanf(float x);
long double tanl(long double x);
double asin(double x);
float asinf(float x);
long double asinl(long double x);
double acos(double x);
float acosf(float x);
long double acosl(long double x);
double atan(double x);
float atanf(float x);
long double atanl(long double x);
double atan2(double y, double x);
float atan2f(float y, float x);
long double atan2l(long double y, long double x);

double sinh(double x);
float sinhf(float x);
long double sinhl(long double x);
double cosh(double x);
float coshf(float x);
long double coshl(long double x);
double tanh(double x);
float tanhf(float x);
long double tanhl(long double x);
double asinh(double x);
float asinhf(float x);
long double asinhl(long double x);
double acosh(double x);
float acoshf(float x);
long double acoshl(long double x);
double atanh(double x);
float atanhf(float x);
long double atanhl(long double x);

double erf(double x);
float erff(float x);
long double erfl(long double x);
double erfc(double x);
float erfcf(float x);
long double erfcl(long double x);
double lgamma(double x);
float lgammaf(float x);
long double lgammal(long double x);
double tgamma(double x);
float tgammaf(float x);
long double tgammal(long double x);

#endif
