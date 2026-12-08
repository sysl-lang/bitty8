# `b8as` — the Bitty8 assembler

```
b8as in.s [-o out.b8o]
```

Assembles one file to a relocatable object (`object-format.md`). Without `-o` the object goes beside
the source with `.b8o` in place of `.s`. Every diagnostic is printed (file, line, column, the line
and a caret); any error means exit status 1 and no object. `sysl build .` writes it as `asm/b8as`.

## Lines

```
label:  MNEMONIC operand, operand   ; comment
```

| Part | Rule |
| --- | --- |
| Comment | `;` to the end of the line |
| Label | `name:` — any number on a line, before the statement |
| Local label | `.name:` — scoped to the last global label; `.loop` after `copy:` is the symbol `copy.loop` |
| Names | `[A-Za-z_][A-Za-z0-9_]*`, and any byte past ASCII anywhere in one, so a C name in UTF-8 (`café`) is a symbol as it is; symbols are case-sensitive |
| Mnemonics, registers, directives | case-insensitive |

## Numbers and expressions

| Form | Example |
| --- | --- |
| Decimal, hex, binary | `42`, `0x2A`, `0b101010` (`_` may separate digits) |
| Character | `'A'`, `'\n'` |
| Symbol | a label, a `.equ` constant, or an undefined name (an import) |
| Byte selectors | `lo(e)` = e & 0xFF, `hi(e)` = (e >> 8) & 0xFF |

Operators, tightest first (C's order): unary `- ~ +`; `* / %`; `+ -`; `<< >>`; `&`; `^`; `|`;
parentheses group. Constant arithmetic is 64-bit and checked where it is used.

| Expression | Is |
| --- | --- |
| constants only | a constant |
| `sym ± constant` | an address: finished by the linker |
| `a - b`, both labels of one section | a constant |
| `lo(sym ± k)`, `hi(sym ± k)` | a byte the linker fills (`LO8` / `HI8`) |
| anything else on an address | an error |

## Operands

| Syntax | Meaning | Range |
| --- | --- | --- |
| `A` `B` `D` `X` `Y` `SP` `F` | register (only where a register may stand) | |
| `#e` | immediate | 8-bit −128…255, 16-bit −32768…65535, stored as two's-complement bits |
| `[e]` | absolute address | −32768…65535 |
| `[X]` | indirect (8-bit only; 16-bit writes `[X+0]`) | |
| `[X+o]` `[Y-o]` | indexed; `o` a constant expression including its sign | −128…127 |
| `[SP+o]` | indexed from SP; the offset is unsigned, and a negative one (a byte below SP) is refused | 0…255 |
| `[SP]` | `[SP+0]` | |

There is no `[Y]`: its slots hold the 16-bit operations on D (`bitty8.md` §4), so a byte at Y is
`[Y+0]`, and `[Y]` alone is refused saying so.
| branch operand | a constant is the offset from the next instruction (`JNZ -3`, `JR +0`); a label is a target | −128…127 |

Inside brackets only `X`, `Y`, `SP` are registers, so `[b]` is the symbol `b`; a branch or jump takes
no register but `X`, so `JNZ a` branches to the label `a`.

The instructions and their forms are `bitty8.md` §5; everything `isa.format` prints assembles back
to the same bytes. `JLO` and `JHS` are `JC` and `JNC`. Forms the machine lacks are refused with the
reason (`ST A, #1`: ST stores to memory; `SUB A, #1`: no immediate, add the negation). So are the
first revision's instructions the second gave up (§10), each naming what to write: `CLR A`/`CLR B`
(`LD r, #0`; `CLR D` remains), `EXG`, `JHI`/`JLS` (compare the other way round, then `JC`/`JNC`),
`SAR B` (`SAR A` and `SAR D` remain) and `ADD Y, X`/`Y`/`D` (`ADD Y` takes only a constant).

## Directives

| Directive | Effect |
| --- | --- |
| `.text` `.rodata` `.data` `.bss` | switch to that section (kind of the same name); code before any is in `.text` |
| `.section name, kind` | switch to section `name` of kind `text`, `rodata`, `data` or `bss` (a `debug` section is made by § Debug directives, not opened) |
| `.global name, …` | export the names; a name not defined here is an import |
| `.weak name, …` | make the names weak imports (`object-format.md` § Linking): neither defined here nor `.global` |
| `.byte e, …` | bytes, −128…255; `lo()`/`hi()` of an address allowed |
| `.word e, …` | little-endian words, −32768…65535 or an address |
| `.ascii "s", …` / `.asciz "s", …` | the string's bytes / each followed by a NUL |
| `.space n` | `n` zero bytes (0…65535); `n` a constant, forward `.equ` allowed |
| `name .equ e` | a constant (or an alias for an address); exported with `.global` if constant |

A `bss` section holds only `.space` and labels.

## Debug directives

What `b8cc -g` writes, and what hand-written assembly may write for the same records
(`object-format.md` § Debug information):

| Directive | Effect |
| --- | --- |
| `.file n, "name"` | source file number `n` (0…65535) is `name`; a number may be declared again only with the same name |
| `.loc n, line` | a statement of line `line` (1…65535) of file `n` begins here; `n` declared by an earlier `.file` |
| `.func` | a function begins here, named by the last global label (the one `.name` labels are scoped to) |
| `.endfunc` | the open function ends here; it must be in the `.func`'s section |

`.loc`, `.func` and `.endfunc` are allowed only in a `text` section; functions do not nest, and each
`.func` needs its `.endfunc`. The object numbers the files in the order of their `.file`s, whatever
the numbers written. Two `.loc`s at one place of a section record one line, the later: the earlier
statement has no instruction there. A `.loc` with nothing after it in its section records nothing.

With any of the four, the object gets a last section, `.debug` of kind `debug`, which holds the
records; with none it has no debug section and is exactly the object it always was. The assembler
does not make line entries of its own for assembly sources: a `.s` file has them where it writes
`.loc` lines.

## What becomes a relocation

| Operand | Result |
| --- | --- |
| a constant | finished |
| branch to a label in the same section | finished; error if out of −128…127 |
| branch to an import or another section's label | `REL8`, addend = the constant part |
| `JMP`/`CALL`/`LD p, #`/`ADD p, #`/`[ ]`/`.word` naming an address | `ABS16` |
| `lo(addr)` / `hi(addr)` in `#` or `.byte` | `LO8` / `HI8` |
| an address in an 8-bit field without `lo`/`hi` | error |

Every label is in the symbol table (local ones with binding 0, under their qualified name);
exported `.equ` constants are absolute symbols; imports are undefined global symbols.
