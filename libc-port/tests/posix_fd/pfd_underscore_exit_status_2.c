// _exit takes an int at either width: with a 32-bit int the stub reads the argument's low word, so
// 65539 ends the program with status 3, as 3 does with a 16-bit int (sys/b8stubs.h, docs/abi.md
// § The 32-bit int).
#include <unistd.h>
int main(void) {
    long wide = 65539L;
    _exit(sizeof(int) > 2 ? (int)wide : 3);
    return 1;
}
