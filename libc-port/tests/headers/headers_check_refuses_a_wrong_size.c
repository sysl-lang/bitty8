// The check of `headers_have_the_values_and_types_of_bitty8s_widths` can fail: a wrong size is refused.
#include <limits.h>
extern char checked[sizeof(ULONG_MAX) == 2 ? 1 : -1];
int main(void) { return 0; }
