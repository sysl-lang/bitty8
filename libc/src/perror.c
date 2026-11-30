/* perror: s, a colon and a space when s is neither null nor empty, then strerror(errno) and a newline,
   on stderr (C99 §7.19.10.4). */
#include <errno.h>
#include <stdio.h>
#include <string.h>

void perror(const char *s)
{
    const char *m = strerror(errno);

    if (s && *s) {
        fputs(s, stderr);
        fputs(": ", stderr);
    }
    fputs(m, stderr);
    fputc('\n', stderr);
}
