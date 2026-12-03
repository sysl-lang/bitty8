/* Signal handling (C99 §7.14, docs/libc.md § Signals). Derived from PDCLib's
   platform/example/include/signal.h (PDCLib, the Public Domain C Library, by Martin Baute and
   contributors, CC0 1.0, https://github.com/DevSolar/pdclib at commit
   38b588d2f97ca5346ebebfd01f05f318ef116692): the signal numbers are Linux's, as PDCLib's are, and
   SIG_DFL, SIG_ERR and SIG_IGN are pointers no function has. No signal arrives but by raise; each
   function is its own member of libc.b8a. */
#ifndef _SIGNAL_H
#define _SIGNAL_H

/* The one width the CPU reads and writes in one access (stdint.h's SIG_ATOMIC_MIN and
   SIG_ATOMIC_MAX are its limits). */
typedef signed char sig_atomic_t;

#define SIG_DFL ((void (*)(int))0)
#define SIG_ERR ((void (*)(int))-1)
#define SIG_IGN ((void (*)(int))1)

#define SIGINT 2
#define SIGILL 4
#define SIGABRT 6
#define SIGFPE 8
#define SIGSEGV 11
#define SIGTERM 15

void (*signal(int sig, void (*func)(int)))(int);
int raise(int sig);

#endif
