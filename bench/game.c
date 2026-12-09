/* a game loop's shape: Life on a 32x24 byte grid, structs of sprites with small arithmetic */
#include <stdio.h>
#include <string.h>

#define W 32
#define H 24
static unsigned char grid[H][W], next[H][W];

struct sprite { signed char x, y, dx, dy; unsigned char hits; };
static struct sprite sp[16];

int main(void) {
    for (int i = 0; i < H; i++)
        for (int j = 0; j < W; j++)
            grid[i][j] = ((i * 31 + j * 17) % 7) == 0;
    for (int i = 0; i < 16; i++) {
        sp[i].x = (signed char)(i * 2); sp[i].y = (signed char)(i % H);
        sp[i].dx = (signed char)(i & 1 ? 1 : -1); sp[i].dy = (signed char)(i & 2 ? 1 : -1);
    }
    for (int gen = 0; gen < 8; gen++) {
        for (int i = 0; i < H; i++)
            for (int j = 0; j < W; j++) {
                int n = 0;
                for (int di = -1; di <= 1; di++)
                    for (int dj = -1; dj <= 1; dj++) {
                        if (!di && !dj) continue;
                        int r = (i + di + H) % H, c = (j + dj + W) % W;
                        n += grid[r][c];
                    }
                next[i][j] = n == 3 || (n == 2 && grid[i][j]);
            }
        memcpy(grid, next, sizeof grid);
        for (int i = 0; i < 16; i++) {
            struct sprite *s = &sp[i];
            s->x += s->dx; s->y += s->dy;
            if (s->x < 0 || s->x >= W) { s->dx = (signed char)-s->dx; s->x += s->dx; }
            if (s->y < 0 || s->y >= H) { s->dy = (signed char)-s->dy; s->y += s->dy; }
            if (grid[s->y][s->x]) s->hits++;
        }
    }
    int live = 0, hits = 0;
    for (int i = 0; i < H; i++) for (int j = 0; j < W; j++) live += grid[i][j];
    for (int i = 0; i < 16; i++) hits += sp[i].hits;
    printf("%d %d\n", live, hits);
    return 0;
}
