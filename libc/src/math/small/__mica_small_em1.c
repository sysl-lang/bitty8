/* __mica_small_em1: e^r - 1 = r + r^2 P(r) for |r| <= 0.3474, P a minimax polynomial of degree 10
   fitted for this library, absolute error 2^-58.6 — so the result keeps its relative precision near 0,
   as expm1 needs (docs/libc.md § The small math tier). */
#include "__math.h"

static const double P[11] = {
    0x1.0000000000000p-1, 0x1.5555555555557p-3, 0x1.5555555555558p-5, 0x1.111111111009cp-7,
    0x1.6c16c16c15194p-10, 0x1.a01a01ac0abcbp-13, 0x1.a01a01ad210f9p-16, 0x1.71de01c3aafd8p-19,
    0x1.27e4cc71d2e05p-22, 0x1.af4ecdb6f465dp-26, 0x1.1f8be79050329p-29
};

double __mica_small_em1(double r)
{
    return r + r * r * __mica_poly(r, P, 11);
}
