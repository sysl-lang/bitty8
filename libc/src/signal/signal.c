/* signal: makes func, SIG_DFL or SIG_IGN the handling of the signal sig and answers the handling it
   replaces, SIG_DFL for one never set (C99 §7.14.1.1). A number that is no signal, or func SIG_ERR,
   answers SIG_ERR with errno EINVAL and changes nothing. Derived from PDCLib's
   platform/example/functions/signal/signal.c (PDCLib, the Public Domain C Library, by Martin Baute
   and contributors, CC0 1.0, https://github.com/DevSolar/pdclib at commit
   38b588d2f97ca5346ebebfd01f05f318ef116692), its six variables made one table. */
#include <signal.h>
#include <errno.h>
#include "__signal.h"

void (*signal(int sig, void (*func)(int)))(int)
{
    void (*old)(int);

    if (!__MICA_IS_SIGNAL(sig) || func == SIG_ERR) {
        errno = EINVAL;
        return SIG_ERR;
    }
    old = __mica_signal_handlers[sig];
    __mica_signal_handlers[sig] = func;
    return old;
}
