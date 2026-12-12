// _exit's status reaches the host as its low byte: the exit service keeps 16 bits and a host process's
// status is the low 8 of them, so 300 is seen as 44 (docs/abi.md § System calls).
#include <unistd.h>
int main(void) { _exit(300); return 1; }
