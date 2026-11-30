# Bitty8 object files, archives and linking

The assembler writes relocatable objects (`.b8o`); the archiver bundles them into libraries
(`.b8a`); the linker combines objects and archive members into a memory image. All multi-byte
fields are little-endian.

## Pipeline

```
foo.c --cc--> foo.s --asm--> foo.b8o --+
                                       +--ld--> prog.bin + prog.map + prog.sym
libc.b8a, libb8rt.b8a -----------------+
```

`b8cc` runs the whole pipeline in memory: `b8cc --sysroot DIR foo.c bar.s -o prog.bin` compiles,
assembles and links `crt0.b8o foo bar libc.b8a libb8host.b8a libb8rt.b8a` from the sysroot, by the
rules of § Linking, and writes the same three outputs (`cc.md` § The driver).

## Assembler conventions the format depends on

| Feature | Syntax |
| --- | --- |
| Sections | `.text`, `.rodata`, `.data`, `.bss`, `.section name, kind` |
| Export / import | `.global name`; undefined names are imports automatically |
| Data | `.byte`, `.word`, `.ascii`, `.asciz`, `.space n` |
| Constants | `name .equ expr` |
| Local labels | `.name` — scoped to the preceding global label |
| Byte selectors | `lo(expr)`, `hi(expr)` |

An expression that refers to a symbol outside the current section becomes a relocation.

## Object file (`.b8o`)

| Part | Layout |
| --- | --- |
| Header | magic `B8O` + version byte `1`; u16 section count; u16 symbol count; u16 relocation count; u16 string-table size |
| Sections | per section: u16 name (string offset); u8 kind; u16 size; then `size` bytes of contents (none for `bss`) |
| Symbols | per symbol: u16 name; u8 section index (`0xFF` undefined, `0xFE` absolute); u8 binding (0 local, 1 global); u16 value (offset within the section) |
| Relocations | per relocation: u8 section index; u8 type; u16 offset of the patched byte(s); u16 symbol index; i16 addend |
| String table | NUL-terminated names |

Section kinds: 0 `text`, 1 `rodata`, 2 `data`, 3 `bss`.

- Section and symbol indices are 0-based. An object holds at most 253 sections, since `0xFE` and
  `0xFF` are the absolute and undefined markers.
- Every label is in the symbol table. A local label `.name` is stored with binding 0 under its
  qualified name `func.name`; an import is an undefined global. A relocation's symbol may be local.
- A field a relocation patches holds zeros in the file; the addend lives only in the relocation.
- An exported `.equ` is an absolute symbol (section `0xFE`, value = the constant).

### Relocation types

S = symbol's final address, A = addend, P = final address of the patched byte.

| Type | Value | Writes | Used by |
| --- | --- | --- | --- |
| 1 `ABS16` | S + A | 2 bytes, little-endian | `JMP nn`, `CALL nn`, `LD p, #nn`, `[nn]`, `.word sym` |
| 2 `LO8` | (S + A) & 0xFF | 1 byte | `LD B, #lo(sym)` |
| 3 `HI8` | (S + A) >> 8 | 1 byte | `LD A, #hi(sym)` |
| 4 `REL8` | S + A − (P + 1) | 1 byte; must fit −128…127 | `JR`/`Jcc` to a label in another section or object |

A branch to a label in the same section is resolved by the assembler and needs no relocation.
A `REL8` that does not fit is a link error naming the branch's object, section and offset; the
compiler avoids it by using `JMP` for calls to other functions and far jumps.

## Archive (`.b8a`)

| Part | Layout |
| --- | --- |
| Header | magic `B8A` + version byte `1`; u16 member count; u16 index entry count |
| Index | per global symbol: u16 name (string offset); u16 member number |
| Members | per member: u16 name; u16 size; then `size` bytes (a whole `.b8o`) |
| String table | NUL-terminated names, running to the end of the file |

- The index lists every global symbol a member defines (absolute ones included, imports not), in
  member order and, within a member, in symbol-table order. Member numbers are 0-based.
- A member is stored under its file name without the directory; `b8ar` refuses two files that
  would be stored under one name, and a member of 65536 bytes or more.

Library code is one function (or one tight group) per member, so a program links only what
it uses.

## Linking

1. Load every object named on the command line.
2. For each archive, in command-line order: while some undefined symbol is defined by a member
   of this archive, add that member. Repeat until no member is added.
3. Any symbol still undefined, or defined twice as global, is an error naming the objects.
4. Place sections by the memory map (below), in input order within each kind.
5. Define the linker symbols, apply relocations, and write the outputs.

Objects load first wherever they sit among the archives. An archive is searched once, so a symbol
that a later archive's member needs is not looked for in an earlier archive; name archives
callers-first. Input order is the objects as named, then the members in the order they were
pulled. An object may not define a linker symbol.

`ABS16`, `LO8` and `HI8` take S + A modulo 0x10000 (`LD X, #table-1` with `table` at 0 is 0xFFFF).
A `REL8` error's offset is that of the patched byte within its section.

### Memory map

A small text file. The default, for the emulator's flat 64 KB of RAM:

```
region ram    0x0000 0xFF00
region io     0xFF00 0x00FA
place  .text   ram
place  .rodata ram
place  .data   ram
place  .bss    ram
place  .vectors at 0xFFFA
symbol __stack_top = 0xFF00
```

A ROM-based board loads `.data` in ROM and runs it in RAM:

```
place  .data   ram load rom
```

`.vectors` holds three words: the TRAP, RESET and IRQ handlers (`bitty8.md` §3); an object writes
them with `.section .vectors, rodata`.

One directive per line, words separated by blanks, `;` to the end of a line a comment, numbers
decimal or `0x` hex:

| Directive | Meaning |
| --- | --- |
| `region NAME START SIZE` | SIZE bytes from START; inside 64 KB, overlapping no other region |
| `place SECTION REGION` | SECTION runs and is stored in REGION, after what is already there |
| `place SECTION REGION load LR` | runs in REGION, stored in LR (a `bss` section stores nothing) |
| `place SECTION at ADDRESS` | runs and is stored from ADDRESS |
| `symbol NAME = VALUE` | an absolute global symbol |

A region is declared before a `place` names it, and a section is placed once. An input section goes
to the `place` naming it, or else to the one naming its kind's section (`.text`, `.rodata`,
`.data`, `.bss`); one that has neither is an error. Placements are made in the map's order. A region
overflowing (naming the region and the bytes over), a fixed placement running past 0xFFFF, and two
placements whose run ranges or stored copies meet are errors.

### Linker-defined symbols

| Symbol | Value |
| --- | --- |
| `__bss_start`, `__bss_end` | bounds of `.bss` |
| `__data_start`, `__data_size` | where `.data` runs, and its size |
| `__data_load` | where `.data` is stored (equal to `__data_start` when loaded in place) |
| `__heap_start` | first free byte after `.bss` |
| `__stack_top` | from the map; the initial SP |

`__heap_start` is `__bss_end`. The `__bss_*` symbols and `__heap_start` exist when the map places
`.bss`, the `__data_*` ones when it places `.data`; with no input section there, start and end meet
where it would have gone.

### Outputs

| File | Contents |
| --- | --- |
| `prog.bin` | the memory image: a 64 KB file, or the occupied range with its base address via `--base` |
| `prog.map` | each section's address and size, each member pulled from each archive, and why |
| `prog.sym` | `address name` per line, for the emulator's debugger and disassembler |

`b8ld [-T map] [-o prog.bin] [--base] input…` writes `prog.map` and `prog.sym` beside the image (the
`-o` name with `.bin` replaced). With `--base` the image is the bytes from the lowest to the highest
stored address, and that base is printed on stdout (`base 0x8000`, for `b8emu --base`) and is the
map's first line. In `prog.map` every address and size is `0x` and four hex digits: the image range,
each region's use, each output section (address, size, region, and `load` region and address) with
its input sections under it, then `pulled lib.b8a(m.b8o) for sym, used by x.b8o` per member.
`prog.sym` is sorted by address then name, four hex digits and the name; it lists every symbol in a
section (local ones under their qualified names) and the linker and map symbols, but not an object's
absolute symbols or `__data_size`, which are numbers rather than places.

## Tools

| Tool | Job |
| --- | --- |
| `b8as` | assemble `.s` to `.b8o` |
| `b8ar` | create, list and extract `.b8a` |
| `b8ld` | link to `.bin` + `.map` + `.sym` |
| `b8objdump` | print an object's sections, symbols and relocations, and disassemble `.text` |
| `b8nm` | list the symbols of objects and archive members, as Unix `nm` |
| `b8size` | the text, data and bss sizes of objects and archive members, as Berkeley `size` |

`b8nm` and `b8size` take any number of `.b8o` and `.b8a` files and report on each object, an archive
member by member. Each reads every file even after one fails, names what did not read on stderr
(`cannot read 'path': why`, or `path: ` or `lib.b8a(m.b8o): ` and the reader's complaint), and then
exits 1; a bad member does not stop the archive's other members. Neither reads a linked image or a
`.sym` file: an image has no sections and a `.sym` line has no section or binding, so neither carries
what the tools print — the `.map` already gives each output section's size, and a `.sym` is sorted.

### `b8nm`

`b8nm [-n] [-u] [-g] [-A] file…` prints a line per symbol: its value as four hex digits (blank for an
undefined symbol), a type letter, and its name (a local label under its qualified name `func.name`).

| Letter | Symbol |
| --- | --- |
| `T` / `t` | in a `text` section |
| `R` / `r` | in a `rodata` section |
| `D` / `d` | in a `data` section |
| `B` / `b` | in a `bss` section |
| `A` / `a` | absolute (an exported `.equ`) |
| `U` | undefined (an import) |

Uppercase is global, lowercase local. The value is the symbol's offset within its section, as the
object holds it, or an absolute symbol's number. Lines are sorted by name, byte by byte; `-n` sorts by
value with the undefined symbols, which have none, first. Ties fall to the name, then the value, then
the symbol table's order. `-u` lists only the undefined symbols and `-g` only the global ones, imports
included. Options may be grouped (`-gn`) and given anywhere; `--` ends them. Each archive member, and
each object when several files are named, is headed by a blank line and `label:` — the path, or
`lib.b8a(m.b8o)` as the linker's map names a member; `-A` drops the headers and begins every line with
`label: ` instead. An object with no symbols prints nothing.

```
$ b8nm libc.b8a

libc.b8a(putchar.b8o):
     U __b8_files
     U fputc
0000 T putchar
000C t putchar.L1
```

### `b8size`

`b8size [-t] file…` prints Berkeley `size`'s table: a header, then for each object or member its text,
data and bss sizes, their sum in decimal and in hex, and its label (the path, or `lib.b8a(m.b8o)`).
The format's four section kinds fold into the three columns as Berkeley `size` folds read-only data
into text:

| Column | Sections |
| --- | --- |
| text | every `text` and every `rodata` section |
| data | every `data` section |
| bss | every `bss` section |

`-t` adds a last row summing every other, labelled `(TOTALS)`, printed even when no file read. The
header is printed once, before the first row.

```
$ b8size -t libc.b8a
   text    data     bss     dec     hex filename
     13       0       0      13       d libc.b8a(putchar.b8o)
      0     112     257     369     171 libc.b8a(__b8_files.b8o)
   8846     114     265    9225    2409 (TOTALS)
```
