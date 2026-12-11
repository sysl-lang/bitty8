# Bitty8 object files, archives and linking

The assembler writes relocatable objects (`.b8o`); the archiver bundles them into libraries
(`.b8a`); the linker combines objects and archive members into a memory image. All multi-byte
fields are little-endian.

## Pipeline

```
foo.c --cc--> foo.s --asm--> foo.b8o --+
                                       +--ld--> prog.bin + prog.map + prog.sym (+ prog.dbg)
libc.b8a, libb8rt.b8a -----------------+
```

`prog.dbg` is written when an input carries debug information (`b8cc -g`, § Debug information).

`b8cc` runs the whole pipeline in memory: `b8cc --sysroot DIR foo.c bar.s -o prog.bin` compiles,
assembles and links `crt0.b8o foo bar libc.b8a libb8host.b8a libb8rt.b8a` from the sysroot, by the
rules of § Linking, and writes the same three outputs (`cc.md` § The driver).

## Assembler conventions the format depends on

| Feature | Syntax |
| --- | --- |
| Sections | `.text`, `.rodata`, `.data`, `.bss`, `.section name, kind` |
| Export / import | `.global name`; undefined names are imports automatically |
| Weak import | `.weak name`: an import that pulls no archive member and is 0 when nothing defines it |
| Data | `.byte`, `.word`, `.ascii`, `.asciz`, `.space n` |
| Constants | `name .equ expr` |
| Local labels | `.name` — scoped to the preceding global label |
| Byte selectors | `lo(expr)`, `hi(expr)` |
| Debug records | `.file n, "name"`, `.loc n, line`, `.func`, `.endfunc` (`asm.md` § Debug directives) |

An expression that refers to a symbol outside the current section becomes a relocation.

## Object file (`.b8o`)

| Part | Layout |
| --- | --- |
| Header | magic `B8O` + version byte `1`; u16 section count; u16 symbol count; u16 relocation count; u16 string-table size |
| Sections | per section: u16 name (string offset); u8 kind; u16 size; then `size` bytes of contents (none for `bss`) |
| Symbols | per symbol: u16 name; u8 section index (`0xFF` undefined, `0xFE` absolute); u8 binding (0 local, 1 global, 2 weak import); u16 value (offset within the section) |
| Relocations | per relocation: u8 section index; u8 type; u16 offset of the patched byte(s); u16 symbol index; i16 addend |
| String table | NUL-terminated names |

Section kinds: 0 `text`, 1 `rodata`, 2 `data`, 3 `bss`, 4 `debug`.

- A `debug` section holds the debug records of § Debug information. It is never loaded: no symbol
  is in it, no relocation patches it, and the linker reads it rather than placing it. An object
  without one is as valid as ever; the assembler makes one, named `.debug` and last, only from debug
  directives.
- Section and symbol indices are 0-based. An object holds at most 253 sections, since `0xFE` and
  `0xFF` are the absolute and undefined markers.
- Every label is in the symbol table. A local label `.name` is stored with binding 0 under its
  qualified name `func.name`; an import is an undefined global. A relocation's symbol may be local.
- Binding 2 is a weak import, a global that only an undefined symbol may be; a reader refuses it on a
  defined or absolute one. The assembler writes it for a name given to `.weak`, which may be neither
  defined in the file nor `.global`.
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
3. Any symbol still undefined, or defined twice as global, is an error naming the objects. A weak
   import is not looked for in step 2 and is no error here: it is the address of whatever definition
   the link has anyway — in an object, in a member another import pulled, or a linker symbol — and 0
   when there is none. The C library reaches its floating formatter so (`libc.md` § Floating
   conversions).
4. Place sections by the memory map (below), in input order within each kind. A `debug` section is
   not placed.
5. Define the linker symbols, apply relocations, merge the debug sections (§ Debug information),
   and write the outputs.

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
region io     0xFF00 0x00F8
place  .text   ram
place  .rodata ram
place  .data   ram
place  .bss    ram
place  .vectors at 0xFFF8
symbol __stack_top = 0xFF00
```

A ROM-based board loads `.data` in ROM and runs it in RAM:

```
place  .data   ram load rom
```

`.vectors` holds four words from 0xFFF8: the NMI, TRAP, RESET and IRQ handlers (`bitty8.md` §3); an object writes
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
| `prog.dbg` | the merged debug information (§ Debug information), when some input has a debug section |

`b8ld [-T map] [-o prog.bin] [--base] input…` writes `prog.map` and `prog.sym` beside the image (the
`-o` name with `.bin` replaced), and `prog.dbg` when some input has a debug section; when none has,
a `prog.dbg` already there is removed, as it would describe another program. With `--base` the image is the bytes from the lowest to the highest
stored address, and that base is printed on stdout (`base 0x8000`, for `b8emu --base`) and is the
map's first line. In `prog.map` every address and size is `0x` and four hex digits: the image range,
each region's use, each output section (address, size, region, and `load` region and address) with
its input sections under it, then `pulled lib.b8a(m.b8o) for sym, used by x.b8o` per member, then,
in a link with debug information, `debug x.b8o: 2 files, 3 functions, 17 lines` per unit with a debug
section (a debug section is in no output section).
`prog.sym` is sorted by address then name, four hex digits and the name; it lists every symbol in a
section (local ones under their qualified names) and the linker and map symbols, but not an object's
absolute symbols or `__data_size`, which are numbers rather than places.

## Debug information

Source-level debug information answers three questions about a linked program: which function and
`file:line` an address is in, at which addresses the statements of a `file:line` begin, and where each
function starts and ends. `b8cc -g` writes it as assembler directives (`cc.md` § Debug information),
the assembler turns them into an object's debug section, and the linker merges every input's into
`prog.dbg`. Variables and types are not recorded (`cc.md` gives why).

### Debug section

A section of kind 4 `debug`, named `.debug`. Its contents are a version byte, `1`, then records to
the end of the section, each a tag byte and its fields, multi-byte fields little-endian:

| Tag | Record | Fields after the tag |
| --- | --- | --- |
| 1 | file | the name: bytes up to a NUL, at least one |
| 2 | function | u8 section index; u16 start offset; u16 size; the name, NUL-terminated, at least one byte |
| 3 | line | u8 section index; u16 offset; u16 file number; u16 line |

- **A place is a section and an offset, not a relocation.** Every place in the records is an offset
  in a text section of the same object, which the linker turns into an address by adding where it
  placed that section. No symbol is needed for a statement's address, so the assembler makes none.
- **Files are numbered from 0** in the order of the file records; a line record's file number counts
  them. Records may come in any order — a line before the file it names reads — and the assembler
  writes every file, then every function, then every line, each in source order.
- A line record says a statement of `line` (from 1) of the file begins at the offset. A function
  record says the function `name` occupies `size` bytes from `start`.
- A line's offset lies inside its section (less than its size); a function ends at or before its
  section's end; both name a `text` section. An object may carry more than one debug section (the
  assembler makes one); each is read on its own and its file numbers are its own.

The version byte is the debug section's own. The object format's version stays `1`: an object
without a debug section is byte for byte what it was, and a reader older than the `debug` kind refuses
an object with one by its kind byte, which is the refusal it should make — no old reader misreads
one.

The reader refuses a debug section that breaks a rule, naming the file offset of the byte that does
and the section's number:

| Complaint | When |
| --- | --- |
| `debug section N ends inside its version byte` | the section is empty |
| `debug section N has version V; this reader knows version 1` | another version |
| `debug section N has a record of tag T; the tags are 1 file, 2 function, 3 line` | an unknown tag |
| `debug section N ends inside a file record` (or `function`, `line`) | a record, or a name's NUL, past the end |
| `debug section N has a file record with an empty name` (or `function`) | a name of no bytes |
| `debug section N has a line record in section S, and the object has K` (or `function`) | no such section |
| `debug section N has a line record in section S, which is rodata, not text` (or `function`) | not a `text` section |
| `debug section N has a line record at offset 0xOOOO, outside its Z-byte section` | offset ≥ size |
| `debug section N has function 'f' running to 0xEEEE, past the end of its Z-byte section` | start + size > size of the section |
| `debug section N has a line record for line 0; lines count from 1` | line 0 |
| `debug section N has a line record naming file F, and the section has K files` | no such file |

### Linking

The linker places no debug section. After placing every other section it reads each unit's debug
sections — objects as named and archive members as pulled, in input order; a member left in its
archive gives nothing — and merges them:

- a place becomes the run address of its section plus the offset;
- file names are numbered again for the link, each distinct name once, in the order first met;
- functions are sorted by address (at one address the shorter first, then by name), lines by address;
- of two lines at one address the one met later stands.

A unit without a debug section gives nothing, so objects with and without debug information link
together. The map file ends with a `debug` line per unit that had a debug section (§ Outputs).

### The `.dbg` file

Text, one entry per line, beside the image as `prog.dbg`:

```
file 0 main.c
file 1 inc/util.h
func 0010 0024 main
func 0034 0006 helper
line 0010 0 3
line 0016 0 4
line 0034 1 12
```

| Line | Meaning |
| --- | --- |
| `file N NAME` | file number N is NAME: the rest of the line after one blank, blanks included; numbered from 0 in order |
| `func ADDR SIZE NAME` | the function NAME occupies SIZE bytes from ADDR |
| `line ADDR N L` | a statement of line L of file N begins at ADDR |

Addresses and sizes are four uppercase hex digits, file numbers and lines decimal. Every file line
comes first, then the functions in address order, then the lines in address order. `parse_dbg` in
`obj` reads it back and refuses, naming the line, an entry of none of the three forms, a file out of
number order, a line naming a file not yet given or line 0, and a function or line out of address
order; blank lines are skipped. Over the table it reads:

- **the function of an address** is the one whose range holds it;
- **the line of an address** is the line entry at the highest address not above it — inside the
  same function, when a function holds the address;
- **the addresses of a `file:line`** are every line entry's with that file name and line, in
  order: a `for` line has its first clause, its test and its third clause.

## Tools

| Tool | Job |
| --- | --- |
| `b8as` | assemble `.s` to `.b8o` |
| `b8ar` | create, list and extract `.b8a` |
| `b8ld` | link to `.bin` + `.map` + `.sym` (+ `.dbg`) |
| `b8objdump` | print an object's sections, symbols, relocations and debug records, and disassemble `.text` |
| `b8nm` | list the symbols of objects and archive members, as Unix `nm` |
| `b8size` | the text, data and bss sizes of objects and archive members, as Berkeley `size` |

`b8nm` and `b8size` take any number of `.b8o` and `.b8a` files and report on each object, an archive
member by member. Each reads every file even after one fails, names what did not read on stderr
(`cannot read 'path': why`, or `path: ` or `lib.b8a(m.b8o): ` and the reader's complaint), and then
exits 1; a bad member does not stop the archive's other members. Neither reads a linked image or a
`.sym` file: an image has no sections and a `.sym` line has no section or binding, so neither carries
what the tools print — the `.map` already gives each output section's size, and a `.sym` is sorted.

`b8objdump` shows a debug section decoded after the relocations — each file with its number, each
function with its place and size, each line with its place and `file:line` — and heads each
instruction a line record names with `; file:line` in the disassembly:

```
debug records of .debug
  file 0  main.c
  function main  .text+0x0000  0x0004 bytes
  line .text+0x0000  main.c:3

disassembly of .text
  ; main.c:3
  0000  ...
```

A debug section has no symbols for `b8nm` to list, and `b8size` counts it in no column.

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
| `w` | a weak import |

Uppercase is global, lowercase local; a weak import, global though it is, is `w`, as GNU `nm` writes it. The value is the symbol's offset within its section, as the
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
     U __yalibc_files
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
| none | every `debug` section: never loaded, as Berkeley `size` counts no debugging section |

`-t` adds a last row summing every other, labelled `(TOTALS)`, printed even when no file read. The
header is printed once, before the first row.

```
$ b8size -t libc.b8a
   text    data     bss     dec     hex filename
     13       0       0      13       d libc.b8a(putchar.b8o)
      0     112     257     369     171 libc.b8a(__yalibc_files.b8o)
   8846     114     265    9225    2409 (TOTALS)
```
