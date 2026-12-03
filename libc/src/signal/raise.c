/* raise: delivers the signal sig (C99 §7.14.2.1). A number that is no signal answers -1. A signal
   ignored (SIG_IGN) answers 0 and does nothing. A signal at SIG_DFL ends the program abnormally,
   flushing nothing and calling no atexit function: SIGABRT through the _abort stub, as abort does,
   and any other through _exit with 128 + sig, the status a host shell reports for a death by that
   signal. A handler is first reset to SIG_DFL, then called with sig (§7.14.1.1p3 leaves to the
   implementation whether to reset or to block; this resets every signal, SIGILL too), and when it
   returns raise answers 0. Derived from PDCLib's platform/example/functions/signal/raise.c (PDCLib,
   the Public Domain C Library, by Martin Baute and contributors, CC0 1.0,
   https://github.com/DevSolar/pdclib at commit 38b588d2f97ca5346ebebfd01f05f318ef116692), where an
   unknown number ended the program and the default action wrote a message first. */
#include <signal.h>
#include "__port.h"
#include "__signal.h"

void (*__mica_signal_handlers[16])(int);

int raise(int sig)
{
    void (*h)(int);

    if (!__MICA_IS_SIGNAL(sig))
        return -1;
    h = __mica_signal_handlers[sig];
    if (h == SIG_DFL) {
        if (sig == SIGABRT)
            _abort();
        _exit(128 + sig);
    }
    if (h != SIG_IGN) {
        __mica_signal_handlers[sig] = SIG_DFL;
        h(sig);
    }
    return 0;
}
