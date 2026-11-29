# `b8as` — the Bitty8 assembler

```
b8as in.s [-o out.b8o]
```

Assembles one file to a relocatable object (`object-format.md`). Without `-o` the object goes beside
the source with `.b8o` in place of `.s`. Every diagnostic is printed (file, line, column, the line
and a caret); any error means exit status 1 and no object. Build it with `sysl build -p b8as`, which writes `b8as/b8as`.

## Lines

```
label:  MNEMONIC operand, operand   ; comment
```

| Part | Rule |
| --- | --- |
| Comment | `;` to the end of the line |
| Label | `name:` — any number on a line, before the statement |
| Local label | `.name:` — scoped to the last global label; `.loop` after `copy:` is the symbol `copy.loop` |
| Names | `[A-Za-z_][A-Za-z0-9_]*`; symbols are case-sensitive |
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
| `[X]` `[Y]` | indirect (8-bit only; 16-bit writes `[X+0]`) | |
| `[X+o]` `[Y-o]` `[SP+o]` | indexed; `o` a constant expression including its sign | −128…127 |
| `[SP]` | `[SP+0]` | |
| branch operand | a constant is the offset from the next instruction (`JNZ -3`, `JR +0`); a label is a target | −128…127 |

Inside brackets only `X`, `Y`, `SP` are registers, so `[b]` is the symbol `b`; a branch or jump takes
no register but `X`, so `JNZ a` branches to the label `a`.

The instructions and their forms are `bitty8.md` §5; everything `isa.format` prints assembles back
to the same bytes. `JLO` and `JHS` are `JC` and `JNC`. Forms the machine lacks are refused with the
reason (`ST A, #1`: ST stores to memory; `SUB A, #1`: no immediate, add the negation).

## Directives

| Directive | Effect |
| --- | --- |
| `.text` `.rodata` `.data` `.bss` | switch to that section (kind of the same name); code before any is in `.text` |
| `.section name, kind` | switch to section `name` of kind `text`, `rodata`, `data` or `bss` |
| `.global name, …` | export the names; a name not defined here is an import |
| `.byte e, …` | bytes, −128…255; `lo()`/`hi()` of an address allowed |
| `.word e, …` | little-endian words, −32768…65535 or an address |
| `.ascii "s", …` / `.asciz "s", …` | the string's bytes / each followed by a NUL |
| `.space n` | `n` zero bytes (0…65535); `n` a constant, forward `.equ` allowed |
| `name .equ e` | a constant (or an alias for an address); exported with `.global` if constant |

A `bss` section holds only `.space` and labels.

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
