# bitty8

Bitty8 is a small 8-bit instruction set, simpler and more regular than the 6502, and this
repository is its toolchain, written in sysl: an assembler, a linker, an emulator, and a C
compiler that emits Bitty8 assembly with no LLVM anywhere.

The compiler is the point. It is written to stress sysl on a real compiler — lexing, a small
preprocessor, parsing, types, instruction selection for a machine whose `int` is a pair of bytes,
register allocation over four registers — and its code size feeds back into the instruction set's
open questions.

## The machine

Two 8-bit data registers A and B, which pair as a 16-bit D; two 16-bit pointers X and Y; a stack
pointer; 64 KB of little-endian memory. Every 8-bit ALU operation takes the same eight source
modes, including stack-relative `[SP+o]`, and all 256 opcodes sit on one page with no prefixes.
The full specification is [`docs/bitty8.md`](docs/bitty8.md).

## Layout

A sysl workspace of several projects:

| Directory | What it is |
| --- | --- |
| `isa/` | the opcode table, encodings, modes and flags — the one source of truth for everything below |
| `obj/` | the `.b8o` object and `.b8a` archive formats, written and read |
| `asm/` | the assembler library; `b8as/` is its command, `b8as in.s [-o out.b8o]` |
| `ld/` | the linker library; `b8ld/` is its command, `b8ld [-T map] [-o prog.bin] [--base] input…` |
| `ar/` | the archiver library; `b8ar/` is its command, `b8ar c\|t\|x lib.b8a [file…]` |
| `emu/` | the emulator library, which also runs the test corpus |
| `b8emu/` | `b8emu prog.bin [--base 0xNNNN] [--trace] [--max-steps N]`: runs an image hosted and exits with its status |
| `cc/` | the C compiler |
| `docs/` | the ISA, the C ABI, the object format, the runtime helpers and the C library |
| `tests/` | the C corpus, checked against host clang |

The parsers are written on [`parsing`](https://github.com/sysl-lang/parsing).

## Status

Specification and toolchain design are written. The assembler and emulator come first.

## License

ISC
