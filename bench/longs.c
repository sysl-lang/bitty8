/* 32-bit work: CRC-32, an LCG, a long accumulator and divisions */
#include <stdio.h>

static unsigned long crc32(const unsigned char *p, int n) {
    unsigned long crc = 0xFFFFFFFFUL;
    while (n--) {
        crc ^= *p++;
        for (int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xEDB88320UL & (0UL - (crc & 1)));
    }
    return ~crc;
}

int main(void) {
    unsigned char buf[256];
    unsigned long seed = 12345;
    for (int i = 0; i < 256; i++) {
        seed = seed * 1103515245UL + 12345;
        buf[i] = (unsigned char)(seed >> 16);
    }
    long acc = 0;
    for (int i = 0; i < 200; i++)
        acc += (long)buf[i] * (i - 100) / 3;
    printf("%08lx %ld %lu\n", crc32(buf, 256), acc, seed % 1000003UL);
    return 0;
}
