/* text and structures: a chained hash table of words with counts, linked lists, malloc */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

struct entry { struct entry *next; char *word; int count; };
static struct entry *table[64];

static unsigned hash(const char *s) {
    unsigned h = 5381;
    while (*s) h = h * 33 + (unsigned char)*s++;
    return h & 63;
}

static void add(const char *w) {
    unsigned h = hash(w);
    for (struct entry *e = table[h]; e; e = e->next)
        if (strcmp(e->word, w) == 0) { e->count++; return; }
    struct entry *e = malloc(sizeof *e);
    e->word = malloc(strlen(w) + 1);
    strcpy(e->word, w);
    e->count = 1;
    e->next = table[h];
    table[h] = e;
}

static const char text[] =
    "It was a bright cold day in April and the clocks were striking thirteen "
    "the hallway smelt of boiled cabbage and old rag mats at one end of it a "
    "coloured poster too large for indoor display had been tacked to the wall "
    "it depicted simply an enormous face more than a metre wide the face of a "
    "man of about forty five with a heavy black moustache and ruggedly handsome features";

int main(void) {
    for (int pass = 0; pass < 6; pass++) {
        const char *p = text;
        char w[32];
        while (*p) {
            while (*p && !isalpha((unsigned char)*p)) p++;
            int n = 0;
            while (isalpha((unsigned char)*p) && n < 31) w[n++] = (char)tolower((unsigned char)*p++);
            w[n] = 0;
            if (n) add(w);
        }
    }
    int distinct = 0, most = 0;
    const char *best = "";
    for (int i = 0; i < 64; i++)
        for (struct entry *e = table[i]; e; e = e->next) {
            distinct++;
            if (e->count > most) { most = e->count; best = e->word; }
        }
    char out[80];
    sprintf(out, "%d distinct, '%s' x%d", distinct, best, most);
    puts(out);
    return 0;
}
