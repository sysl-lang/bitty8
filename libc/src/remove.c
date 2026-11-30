/* remove: the file at path removed through the _unlink stub; answers 0, or -1 with errno set
   (C99 §7.19.4.1). */
#include <stdio.h>
#include <sys/b8stubs.h>

int remove(const char *path)
{
    return _unlink(path);
}
