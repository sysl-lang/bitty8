// stat and lstat beneath the emulator's root (docs/abi.md § The sandbox): a directory, the root among
// them, has no status here, the open service refusing it with EISDIR; an absolute path and one
// climbing above the root are EACCES, a path of 128 bytes ENAMETOOLONG, each with the buffer
// untouched; a path through a directory and back to a file is that file. Each line: the answer,
// errno, then the status or whether the buffer is untouched.
#include <errno.h>
#include <unistd.h>
#include "test.h"
#include "tm_prelude.h"
#include "fd_prelude.h"
#include "stat_prelude.h"
static void show(int r, const struct stat *s) { pd(r); pd(errno); if (r == 0) pst(s); else pd(untouched(s)); eol(); }
static void st(const char *path) { struct stat s; fill(&s); errno = 7; show(stat(path, &s), &s); }
static void lst(const char *path) { struct stat s; fill(&s); errno = 7; show(lstat(path, &s), &s); }
int main(void) {
    char lng[129];
    memset(lng, 'a', 128); lng[128] = 0;
    st("d"); lst("d"); st("."); st("d/..");
    st("/f"); st("../f"); st(lng);
    st("d/../f");
    return 0;
}
