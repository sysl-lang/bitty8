/* integer and array work: sieve, insertion sort, binary search, CRC-16 */
#include <stdio.h>

static unsigned char composite[2000];
static int primes[400];

static unsigned crc16(const unsigned char *p, int n) {
    unsigned crc = 0xFFFF;
    while (n--) {
        crc ^= (unsigned)*p++ << 8;
        for (int i = 0; i < 8; i++)
            crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
    }
    return crc;
}

int main(void) {
    int np = 0;
    for (int i = 2; i < 2000; i++) {
        if (composite[i]) continue;
        if (np < 400) primes[np++] = i;
        for (int j = i + i; j < 2000; j += i) composite[j] = 1;
    }
    int a[150];
    for (int i = 0; i < 150; i++) a[i] = (i * 7919) % 1000;
    for (int i = 1; i < 150; i++) {
        int k = a[i], j = i - 1;
        while (j >= 0 && a[j] > k) { a[j + 1] = a[j]; j--; }
        a[j + 1] = k;
    }
    int found = 0;
    for (int t = 0; t < 1000; t += 3) {
        int lo = 0, hi = np - 1;
        while (lo <= hi) {
            int mid = (lo + hi) / 2;
            if (primes[mid] == t) { found++; break; }
            if (primes[mid] < t) lo = mid + 1; else hi = mid - 1;
        }
    }
    printf("%d %d %d %u\n", np, a[0] + a[149], found, crc16(composite, 2000));
    return 0;
}
