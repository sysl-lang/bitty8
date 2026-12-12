// `offsetof` labels cases and initializes static objects, and a nested member, an array element and a
// union member have the offsets the layout gives them, `arr[1]`'s last.
#include <stddef.h>
#include <stdio.h>
struct in { int x; char y[4]; };
struct s { char a; int b; struct in arr[3]; int last; };
union u { char c; struct in n; };
static const size_t table[] = { offsetof(struct s, arr[2].y[1]), offsetof(union u, n.y), offsetof(struct s, a) };
static int which(size_t o) {
    switch (o) {
    case offsetof(struct s, b): return 1;
    case offsetof(struct s, last): return 2;
    default: return 0;
    }
}
int main(void) {
    putchar('A' + table[0]); putchar('0' + table[1]); putchar('0' + table[2]);
    putchar('0' + which(1)); putchar('0' + which(21)); putchar('0' + which(3)); putchar('0' + offsetof(struct s, arr[1]));
    putchar('\n');
    return 0;
}
