// Bitty8's size_t is 16 bits at either width of int, so the state machine (src/regex/__yalibc_re_vm.c)
// refuses, with REG_ESPACE, any table whose bytes a size_t cannot count, before it asks for it; then
// regexec hands the pattern to the backtracker, which answers as it always does. Each line: regcomp's
// answer and re_nsub, then regexec's on the default, the backtracker and (after "/") the state
// machine alone, 0x100.
// The tables of order under the mirror rule, two of histories x (states + 1)^2 bytes:
// "(a{0,N}?){1}" has N + 9 states of 2 places each, so 2N + 19 numbers and one history: with N = 10,
// 2 x 39^2 = 3042 bytes, which the state machine makes; with N = 81, 2 x 181^2 = 65522, which a size_t
// counts but the heap cannot hold; with N = 82, 2 x 183^2 = 66978, past 65535 (taken modulo 65536 it
// was 1442 bytes, and the tables were written far past them). "a??++()(.)" on "aa" has two histories
// of 157 numbers: 4 x 157^2 = 98596 bytes (modulo 65536, 33060, which the heap held).
// Four 16-bit numbers an instruction, made before the states are counted: 8190 '.' and the end are
// 8191 instructions, 4 x 8192 numbers, 65536 bytes (modulo 65536, none); 8191 '.' fill the program's
// 8192 bytes, 65544 (modulo 65536, 8). Both are refused before, as their instructions alone pass the
// tables' bound; the backtracker finds no match in "x". A program of 8192 bytes leaves a 32-bit int's
// heap no room for regcomp's working memory (rgx_bounds_answer_reg_espace), so those two lines are
// tried with a 16-bit int alone, and their 8192-byte buffer is made there alone (beside a 32-bit
// int's larger library it would leave the heap too little for the first line's tables).
#include "test.h"
#include "regex_prelude.h"
#include <limits.h>
#define E REG_EXTENDED
#if INT_MAX == 32767
static char p[8192];
#endif
static void three(const char *pat, int cf, const char *str, unsigned n) {
    if (!rc(pat, cf)) { rm(str, n, 0); ps("| "); rm(str, n, RX_BT); ps("/ "); rm(str, n, RX_VM); regfree(&rx); }
    en();
}
int main(void) {
    three("(a{0,10}?){1}", E, "aa", 2);
    three("(a{0,81}?){1}", E, "aa", 2);
    three("(a{0,82}?){1}", E, "aa", 2);
    three("a?\?++()(.)", E, "aa", 3);
#if INT_MAX == 32767
    memset(p, '.', 8190);
    three(p, E, "x", 1);
    p[8190] = '.';
    three(p, E, "x", 1);
#endif
    return 0;
}
