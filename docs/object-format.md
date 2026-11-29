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
| String table | NUL-terminated names |

Library code is one function (or one tight group) per member, so a program links only what
it uses.

## Linking

1. Load every object named on the command line.
2. For each archive, in command-line order: while some undefined symbol is defined by a member
   of this archive, add that member. Repeat until no member is added.
3. Any symbol still undefined, or defined twice as global, is an error naming the objects.
4. Place sections by the memory map (below), in input order within each kind.
5. Define the linker symbols, apply relocations, and write the outputs.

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

`.vectors` holds three words: the TRAP, RESET and IRQ handlers (`bitty8.md` §3).

### Linker-defined symbols

| Symbol | Value |
| --- | --- |
| `__bss_start`, `__bss_end` | bounds of `.bss` |
| `__data_start`, `__data_size` | where `.data` runs, and its size |
| `__data_load` | where `.data` is stored (equal to `__data_start` when loaded in place) |
| `__heap_start` | first free byte after `.bss` |
| `__stack_top` | from the map; the initial SP |

### Outputs

| File | Contents |
| --- | --- |
| `prog.bin` | the memory image: a 64 KB file, or the occupied range with its base address via `--base` |
| `prog.map` | each section's address and size, each member pulled from each archive, and why |
| `prog.sym` | `address name` per line, for the emulator's debugger and disassembler |

## Tools

| Tool | Job |
| --- | --- |
| `b8as` | assemble `.s` to `.b8o` |
| `b8ar` | create, list and extract `.b8a` |
| `b8ld` | link to `.bin` + `.map` + `.sym` |
| `b8objdump` | print an object's sections, symbols and relocations, and disassemble `.text` |
