// Each inner loop the port supplies in assembly answers as the core's C does (the `default` and the
// `portable` builds, `tests/README.md` § Library builds), the edges of each held: `__yalibc_big_mul10`
// with a carry out of the top making a new byte and without; `__yalibc_big_mul125` likewise;
// `__yalibc_big_sub` borrowing through three bytes of zeros, and borrowing from one byte to the next;
// `__yalibc_big_half` moving a bit down into the byte below; `__yalibc_halve12` dividing 0.5 by 4096, which
// drops three leading zeros, to 0.1220703125 × 10^-3; and `__yalibc_quadruple` with a carry making a new
// limb, and without one, leaving the limb past the top alone. The struct layouts are
// `internal/__fp.h`'s, the same at either width of `int`. Every value is worked by hand.
#include "test.h"
struct big { unsigned char *at; unsigned short len; };
struct dec { unsigned char *at; unsigned short n; short point; unsigned short *limb; unsigned short limbs; };
void __yalibc_big_mul10(struct big *n, unsigned d);
void __yalibc_big_mul125(struct big *n);
void __yalibc_big_sub(struct big *a, const struct big *b);
void __yalibc_big_half(struct big *n);
void __yalibc_halve12(struct dec *s);
void __yalibc_quadruple(struct dec *s);
static void show(const struct big *n) { pu(n->len); pm(n->at, n->len); }
int main(void) {
    unsigned char a[8] = {255, 255}, b[8] = {7}, c[8] = {0, 2}, d[8] = {255}, e[8] = {0, 0, 0, 1}, f[8] = {1};
    unsigned char g[8] = {16, 2}, h[8] = {32, 1}, k[8] = {1, 3}, digits[16] = {5};
    unsigned short limbs[4] = {9999, 9999}, one[4] = {1234};
    struct big n, m;
    struct dec s;
    int i;
    n.at = a; n.len = 2; __yalibc_big_mul10(&n, 9); show(&n);
    n.at = b; n.len = 1; __yalibc_big_mul10(&n, 3); show(&n);
    n.at = c; n.len = 2; __yalibc_big_mul125(&n); show(&n);
    n.at = d; n.len = 1; __yalibc_big_mul125(&n); show(&n);
    n.at = e; n.len = 4; m.at = f; m.len = 1; __yalibc_big_sub(&n, &m); show(&n);
    n.at = g; n.len = 2; m.at = h; m.len = 2; __yalibc_big_sub(&n, &m); show(&n);
    n.at = k; n.len = 2; __yalibc_big_half(&n); show(&n);
    s.at = digits; s.n = 1; s.point = 0; __yalibc_halve12(&s); pu(s.n); pd(s.point); pm(digits, s.n);
    s.limb = limbs; s.limbs = 2; __yalibc_quadruple(&s); pu(s.limbs); for (i = 0; i < s.limbs; i++) pu(limbs[i]); nl();
    s.limb = one; s.limbs = 1; __yalibc_quadruple(&s); pu(s.limbs); pu(one[0]); pu(one[1]); nl();
    return 0;
}
