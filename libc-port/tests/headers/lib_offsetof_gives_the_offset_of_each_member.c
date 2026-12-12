// `offsetof` gives each member's offset, with no padding (`docs/abi.md` § Data types): `int` takes 2
// bytes or 4, so the offsets after the first `int` differ between the widths.
#include <stddef.h>
#include <stdio.h>
struct s { char a; int b; char c[3]; struct { int x; char y; } in; int last; };
int main(void) {
    putchar('0' + offsetof(struct s, a)); putchar('0' + offsetof(struct s, b)); putchar('0' + offsetof(struct s, c));
    putchar('0' + offsetof(struct s, c[2])); putchar('0' + offsetof(struct s, in)); putchar('0' + offsetof(struct s, in.y));
    putchar('0' + offsetof(struct s, last));
    putchar('\n');
    return 0;
}
