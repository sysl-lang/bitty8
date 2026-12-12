// C99 §7.17 makes `offsetof` an integer constant expression: it is `__builtin_offsetof`, so it sizes
// an array.
#include <stddef.h>
#include <stdio.h>
struct s { char a; int b; int last; };
static char sized[offsetof(struct s, last)];
int main(void) { putchar('0' + sizeof sized); putchar('\n'); return 0; }
