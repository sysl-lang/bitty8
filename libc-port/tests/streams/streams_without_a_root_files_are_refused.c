// Without a root nothing beneath it can be reached (Bitty8's `docs/abi.md` § The sandbox): `fopen`,
// `remove` and `rename` answer with EACCES.
#include "test.h"
#include "files_prelude.h"
int main(void) {
    errno = 0; pd(fopen("f", "r") == NULL); pd(errno == EACCES);
    errno = 0; pd(fopen("f", "w") == NULL); pd(errno == EACCES);
    errno = 0; pd(remove("f")); pd(errno == EACCES);
    errno = 0; pd(rename("f", "g")); pd(errno == EACCES); nl();
    return 0;
}
