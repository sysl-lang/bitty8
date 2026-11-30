/* rename: the file at old given the name new through the _rename stub, replacing what new named;
   answers 0, or -1 with errno set (C99 §7.19.4.2). */
#include <stdio.h>
#include <sys/b8stubs.h>

int rename(const char *old, const char *new)
{
    return _rename(old, new);
}
