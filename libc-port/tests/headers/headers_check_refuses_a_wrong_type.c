// The check of `headers_have_the_values_and_types_of_bitty8s_widths` can fail: at a 16-bit `int`,
// `int16_t` is `int`, so a pointer to `short` is refused; at a 32-bit `int` it is `short`, and accepted.
#include <stdint.h>
void f(void) { int16_t *p = (short *)0; (void)p; }
int main(void) { return 0; }
