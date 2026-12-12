#include <errno.h>
#include <sys/b8stubs.h>
static const void *base;
static void at(const void *p) { pp(p, base); }
static void grew(const void *top) { pu((uint16_t)((const char *)_sbrk(0) - (const char *)top)); }
static void en(void) { pd(errno == ENOMEM); errno = 0; }
