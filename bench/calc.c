/* an interpreter's shape: tokenizer and recursive-descent evaluator over ints, with variables */
#include <stdio.h>
#include <ctype.h>
#include <string.h>

static const char *src;
static int vars[26];

static int expr(void);

static void skip(void) { while (*src == ' ') src++; }

static int primary(void) {
    skip();
    if (*src == '(') { src++; int v = expr(); skip(); src++; return v; }
    if (*src == '-') { src++; return -primary(); }
    if (isalpha((unsigned char)*src)) return vars[*src++ - 'a'];
    int v = 0;
    while (isdigit((unsigned char)*src)) v = v * 10 + (*src++ - '0');
    return v;
}

static int term(void) {
    int v = primary();
    for (;;) {
        skip();
        if (*src == '*') { src++; v *= primary(); }
        else if (*src == '/') { src++; int d = primary(); v = d ? v / d : 0; }
        else if (*src == '%') { src++; int d = primary(); v = d ? v % d : 0; }
        else return v;
    }
}

static int expr(void) {
    int v = term();
    for (;;) {
        skip();
        if (*src == '+') { src++; v += term(); }
        else if (*src == '-') { src++; v -= term(); }
        else return v;
    }
}

static const char *prog[] = {
    "a = 12", "b = a * 3 + 7", "c = (a + b) * (b - a) / 5", "d = c % 97 + -a",
    "e = (d * d - c) / (a + 1)", "f = e * 2 + d * 3 - c / 7", "a = a + f % 13",
};

int main(void) {
    long total = 0;
    for (int round = 0; round < 40; round++) {
        for (unsigned i = 0; i < sizeof prog / sizeof prog[0]; i++) {
            const char *line = prog[i];
            int var = line[0] - 'a';
            src = strchr(line, '=') + 1;
            vars[var] = expr();
            total += vars[var];
        }
    }
    printf("%d %d %d %ld\n", vars[0], vars[4], vars[5], total);
    return 0;
}
