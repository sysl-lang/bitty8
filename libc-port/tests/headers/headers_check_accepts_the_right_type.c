// The check of `headers_have_the_values_and_types_of_bitty8s_widths` accepts what is right: at a
// 16-bit `int`, `int16_t` is `int`, so a pointer to `int` is accepted; at a 32-bit `int` it is not.
#include <stdint.h>
void f(void) { int16_t *p = (int *)0; (void)p; }
int main(void) { return 0; }
