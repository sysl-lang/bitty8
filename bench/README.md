# bench — instructions executed

Seven small C programs and a script that compiles each, runs it traced in the emulator and counts the
instructions it executes, split between compiled C and hand-written assembly (crt0, `libb8rt`,
`libb8host` and yalibc's assembly members), with the objects that execute the most. It is the yardstick
for code generation: a change to the compiler or the runtime is measured by running it before and
after.

| Program | What it exercises |
| --- | --- |
| `prog.c` | a little of everything: `qsort`, `strtok`, a `long` Fibonacci, `printf` of doubles |
| `sieve.c` | integer and array work: a sieve, insertion sort, binary search, CRC-16 |
| `calc.c` | an interpreter's shape: a tokenizer and recursive-descent evaluator over ints, with variables |
| `words.c` | text and structures: a chained hash table of words with counts, linked lists, `malloc` |
| `longs.c` | 32-bit work: CRC-32, an LCG, a `long` accumulator and divisions |
| `mandel.c` | a small Mandelbrot set in `float`: the soft-float helpers |
| `game.c` | a game loop's shape: Life on a 32×24 byte grid, structs of sprites with small arithmetic |

## Running it

From the top of the tree, `sysl build .` builds every command beside its library, then:

```
cc/b8cc --make-sysroot <dir>
cd bench
python3 bench.py ../cc/b8cc ../emu/b8emu <dir> prog.c sieve.c calc.c words.c longs.c mandel.c game.c
```

The programs are compiled into a temporary directory; nothing is written into the tree.

## Baseline

Measured when `bench/` was added, on dev 6611075 with yalibc at 545a9a9 (ISA revision 2; b8cc with the
revision's instructions, division and multiplication by a constant inline; the runtime helpers
rewritten on the 16-bit operations on D):

| Program | Executed | Compiled C | Assembly |
| --- | ---: | ---: | ---: |
| prog | 138,456 | 94,041 | 44,415 |
| sieve | 925,956 | 901,820 | 24,136 |
| calc | 227,910 | 185,972 | 41,938 |
| words | 387,407 | 381,133 | 6,274 |
| longs | 492,227 | 207,788 | 284,439 |
| mandel | 15,717,724 | 566,230 | 15,151,494 |
| game | 4,519,394 | 4,505,027 | 14,367 |
| **all** | **22,409,074** | 6,842,011 (31%) | 15,567,063 (69%) |

The hottest objects are the soft-float helpers: `sfmul` 37.3%, `sfcore` 23.4%, `sfadd` 6.0%, all from
`mandel`. For the record, the same seven programs executed 64,912,780 instructions on revision 1 of
the instruction set.
