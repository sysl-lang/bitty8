// _exit(-1) ends the program with all ones, 255 as the host sees it.
#include <unistd.h>
int main(void) { _exit(-1); return 1; }
