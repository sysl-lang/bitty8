// `exit`'s status is the program's, its low byte as a host's shell sees it: 0, 1, 255, a negative
// value and one past a byte, from below `main`; what was written before it stays written.
#include "test.h"
static void deep(int n) { if (n == 0) exit(EXIT_FAILURE); deep(n - 1); }
int main(void) {
    ps("before ");
    deep(3);
    ps("after");
    return 7;
}
