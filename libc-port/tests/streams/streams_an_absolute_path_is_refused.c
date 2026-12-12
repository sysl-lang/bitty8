// With a root, an absolute path is refused with EACCES (Bitty8's `docs/abi.md` § The sandbox): it is
// not read beneath the root, where `etc/hosts` stands.
#include "test.h"
#include "files_prelude.h"
int main(void) { errno = 0; pd(fopen("/etc/hosts", "r") == NULL); pd(errno == EACCES); return 0; }
