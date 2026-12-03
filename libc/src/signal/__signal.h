/* What signal and raise share (docs/libc.md § Signals): each signal's handler, indexed by its number
   and SIG_DFL (0) until signal sets another, and which numbers below 16 are signals — SIGINT 2, SIGILL
   4, SIGABRT 6, SIGFPE 8, SIGSEGV 11 and SIGTERM 15, one bit each. raise defines the table. */
#ifndef __MICA_SIGNAL_H
#define __MICA_SIGNAL_H

extern void (*__mica_signal_handlers[16])(int);

#define __MICA_SIGNALS 0x8954u
#define __MICA_IS_SIGNAL(sig) ((unsigned)(sig) < 16 && (__MICA_SIGNALS >> (sig) & 1))

#endif
