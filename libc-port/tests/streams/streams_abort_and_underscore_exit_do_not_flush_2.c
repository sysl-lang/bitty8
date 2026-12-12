// `abort` and `_exit` end the program without flushing: what waits in a buffer, stdout's or a file's,
// is lost (C99 §7.20.4.1 leaves it to the library).
#include "test.h"
#include "files_prelude.h"
#include <sys/b8stubs.h>
int main(void) { FILE *f = fopen("f", "w"); fputs("lost", f); printf("lost"); _exit(2); return 1; }
