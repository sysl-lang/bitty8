/* atexit: registers func to be called by exit, the last registered first (C99 §7.20.4.2, §7.20.4.3);
   32 may be registered, as C99 asks at least, and a 33rd is refused with a nonzero answer. A function
   registered while exit calls them is called next. The first registration hands exit the runner
   through __mica_exit_hook, so a program that registers nothing links none of this. Derived from
   PDCLib's functions/stdlib/atexit.c and the loop of functions/stdlib/exit.c (PDCLib, the Public Domain
   C Library, by Martin Baute and contributors, CC0 1.0, https://github.com/DevSolar/pdclib at commit
   38b588d2f97ca5346ebebfd01f05f318ef116692). */
#include <stdlib.h>

#define SLOTS 32

extern void (*__mica_exit_hook)(void);

static void (*handlers[SLOTS])(void);
static unsigned char count;

static void run(void)
{
    while (count)
        handlers[--count]();
}

int atexit(void (*func)(void))
{
    if (count == SLOTS)
        return -1;
    handlers[count++] = func;
    __mica_exit_hook = run;
    return 0;
}
