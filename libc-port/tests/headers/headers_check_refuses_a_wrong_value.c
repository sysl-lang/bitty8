// The check of `headers_have_the_values_and_types_of_bitty8s_widths` can fail: a wrong value is refused.
#include <limits.h>
extern char checked[(INT_MAX) == (32766) ? 1 : -1];
int main(void) { return 0; }
