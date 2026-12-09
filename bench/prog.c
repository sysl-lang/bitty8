#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cmp(const void *a, const void *b) {
    return *(const int *)a - *(const int *)b;
}

static long fib(int n) {
    long a = 0, b = 1;
    for (int i = 0; i < n; i++) {
        long t = a + b;
        a = b;
        b = t;
    }
    return a;
}

int main(void) {
    int v[64];
    char buf[200], word[40];
    unsigned sum = 0;
    for (int i = 0; i < 64; i++)
        v[i] = (i * 37 + 11) % 101 - 50;
    qsort(v, 64, sizeof v[0], cmp);
    for (int i = 0; i < 64; i++)
        sum += (unsigned)v[i] * (unsigned)i;
    strcpy(buf, "the quick brown fox jumps over the lazy dog");
    int words = 0;
    for (char *p = strtok(buf, " "); p; p = strtok(0, " ")) {
        strncpy(word, p, sizeof word - 1);
        word[sizeof word - 1] = 0;
        words += (int)strlen(word);
    }
    printf("%d %u %d %ld\n", v[0], sum, words, fib(30));
    printf("%.3f %g\n", 3.14159 * 2.5, 1.0 / 3.0);
    return 0;
}
