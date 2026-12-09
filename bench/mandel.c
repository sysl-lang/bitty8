/* soft float: a small Mandelbrot in float */
#include <stdio.h>

int main(void) {
    int total = 0;
    for (int y = 0; y < 12; y++) {
        char row[33];
        for (int x = 0; x < 32; x++) {
            float cr = -2.0f + x * 0.08f, ci = -1.0f + y * 0.17f;
            float zr = 0, zi = 0;
            int n = 0;
            while (n < 24 && zr * zr + zi * zi < 4.0f) {
                float t = zr * zr - zi * zi + cr;
                zi = 2.0f * zr * zi + ci;
                zr = t;
                n++;
            }
            total += n;
            row[x] = " .:-=+*#%@"[n % 10];
        }
        row[32] = 0;
        puts(row);
    }
    printf("%d\n", total);
    return 0;
}
