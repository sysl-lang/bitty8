# The Bitty8 C compiler

`cc/` is the C compiler, module `sh.sysl.bitty8.cc`: C99 source to a syntax tree with a span on
every node, a type for every declaration and expression, a report of every error, and Bitty8
assembly (`asm.md`) that follows the ABI (`abi.md`). Its command is `bin/b8cc.sysl`:

```
b8cc in.c [-o out.s] [-I dir]…
```

Without `-o` the assembly goes beside the source with `.s` in place of `.c`. `-I` adds a search
directory for `#include`. Every diagnostic is printed; any error means exit status 1 and no
assembly. A program is then assembled and linked behind `crt0.b8o` (`runtime.md` § Start-up):

```
b8cc prog.c -I libc/include
b8as prog.s
b8ld -o prog.bin crt0.b8o prog.b8o libc.b8a libb8rt.b8a
```

## The front end

| File | What it does |
| --- | --- |
| `files.sysl` | `FileReader` (how `#include` reads a file; `MemoryFiles` for tests) and `Sources`: `parsing`'s `SourceSet`, one offset space over every file read (rendered by `Report.render_in` against the file each diagnostic is in), beside each file's text with its line splices taken out, which the lexer reads |
| `lex.sysl` | source text to preprocessing tokens; comments, line splices (undone before lexing, with every offset mapped back to the written text) |
| `pp.sysl`, `pp_if.sysl` | the preprocessor, and the `#if` expression evaluator |
| `literals.sysl`, `ctoken.sysl` | the values of constants, C's escapes, and preprocessing tokens to the parser's tokens |
| `ast.sysl` | the syntax tree |
| `parse*.sysl` | the parser: declarations, expressions (Pratt), statements |
| `print.sysl` | the tree back to C |
| `types.sysl` | C types at Bitty8's widths: promotions, conversions, compatibility, composite types, sizes |
| `check*.sysl` | the type checker: declarations and scopes, expressions and constants, statements |
| `gen.sysl`, `gen_expr.sysl`, `gen_data.sysl` | the code generator: functions and statements, expressions, objects and initializers |

`parse_file(reader, path, dirs)` runs the parse and answers the tree, the files read and the report;
`parse_text(name, text)` does the same for one in-memory file. `show_unit` prints a tree as C.
`check_file` and `check_text` parse and then type-check (a unit with parse errors is not checked) and
answer the parse and the checker: its symbols, its record and enum tables, every expression's type,
constant value and symbol, and the diagnostics of both. `typed_of(e)` finds what an expression was
given by the identity of its node, and `sym_declared(d)` the symbol a declarator declared: a macro's
body gives every expression it expands to the span of the macro's name, so a span alone names no one
expression (`typed_at(span)` answers the outermost). `compile_file` and `compile_text` go on to
generate code.

The printed C is fully parenthesised — `a + b * c` prints as `(a + (b * c))` — so it shows how the
parser grouped every expression. Printing, reading the print back and printing again gives the same
text, and the tests hold clang to accepting it (`clang -fsyntax-only -std=c99 -pedantic-errors`).

## The preprocessor

- `#include "file"` searches the including file's directory, then the search directories;
  `#include <file>` searches the search directories only. A computed `#include MACRO` works.
  Includes nest at most 64 deep; past that the diagnostic names the include cycle if there is one.
  `#pragma once` is honoured.
- Object-like and function-like `#define`, `#undef`, `#` and `##` with placemarkers, rescanning,
  and the no-recursion rule by hide sets (Prosser's algorithm). Every example of C99 §6.10.3.5 gives
  what `clang -E` gives.
- `#if`, `#ifdef`, `#ifndef`, `#elif`, `#else`, `#endif`; `defined X` and `defined(X)`; integer
  constant expressions in 64 bits, signed and unsigned as C99 says, with no complaint about an
  operand that is never evaluated.
- `#error`; `#pragma` and `_Pragma("…")` are dropped; `__FILE__` and `__LINE__`.

## The accepted language

C99, all of it, except what is listed below. In particular: declarators of any nesting, abstract
declarators in casts, `sizeof` and compound literals, typedef names in their scope and hidden by an
inner object, parameter or enumerator of the same name (`typedef int T; void f(void) { int T; T * x;
}` multiplies), struct, union and
enum definitions and forward declarations, bit-fields, initializer lists nested and designated
(`.f =`, `[i] =`, and chains of them), compound literals, function definitions and prototypes with
`...`, array parameters with `static` and qualifiers, every statement, every operator. Floating
constants and the `float`, `double` and `long double` types are read and kept in the tree; the type
checker is what refuses them (`docs/abi.md`). One builtin is read beside C99: `__builtin_offsetof`,
which `stddef.h`'s `offsetof` is (§ The type checker).

## The type checker

Types are those of `docs/abi.md`: `char` 8 bits and unsigned, `signed char` and `unsigned char`,
`_Bool` a byte, `short` and `int` 16 bits, pointers 16, every alignment 1. The tests hold every type,
value and layout to clang with `--target=msp430 -funsigned-char` (which has these widths), layouts
under `#pragma pack(1)` (which has this alignment).

- **Scopes**: file, block, function body (with its parameters) and prototype scopes, for ordinary
  identifiers and for tags apart; members per record, labels per function. A redeclaration in one
  scope is an error unless both declarations have linkage, and then the types must be compatible and
  the name takes their composite (`extern int a[]; int a[3];`). `static` after a non-`static`
  declaration and the reverse are errors; a block-scope `extern` meets the file-scope declaration.
  A typedef may not be repeated (C99, not C11).
- **Conversions**: the integer promotions at 16-bit `int` — `unsigned char + unsigned char` is
  `int`, but `unsigned short` promotes to `unsigned int`, and a bit-field narrower than 16 bits to
  `int`; the usual arithmetic conversions (`int + unsigned` is `unsigned`). An enum's compatible type
  is `unsigned int` when no enumerator is negative and `int` otherwise, as clang chooses; the
  enumerators are `int`. An integer constant is `int`, then (octal, hexadecimal) `unsigned int`; one
  with `u` is `unsigned int`.
- **Expressions**: lvalues and modifiable lvalues (no `const`, no array, no struct with a `const`
  member), array and function decay, pointer arithmetic and comparison, assignment compatibility as
  §6.5.16.1 says it (no implicit integer–pointer conversion, no dropped qualifiers, `char`, `signed
  char` and `unsigned char` three types), casts between scalars, `sizeof`, `?:`, the comma. A call
  through a prototype is checked against it; a variadic one checks its named arguments and promotes
  the rest. There are no implicit declarations; a declaration with no prototype, `int f();`, is
  incompatible with a variadic one, so a variadic function is called only through its prototype.
- **Integer constant expressions** are folded in the type each operator computes in, wrapped to
  its width after every step (`65535u + 1` is `0`, `32767 + 1` is `-32768`, `-1 < 1u` is `0`). They
  size arrays and bit-fields, give enumerators their values (which must fit `int`), label cases
  (duplicates are compared after conversion to the switch's promoted type), and check static
  initializers, which must be integer constants, null pointers or address constants (`&x`, an array,
  a function, a string, plus or minus a constant).
- **`__builtin_offsetof(type, member-designator)`**, spelled as clang and gcc spell it and behind
  `stddef.h`'s `offsetof`, is an integer constant expression of type `size_t` (C99 §7.17p3): the
  byte offset of the designated member, where the designator is a member name followed by any
  `.member` and `[index]` (`arr[2].y[1]`). Every member of a union is at 0. A subscript must be an
  integer constant expression, since §7.17 asks that `&(t.member-designator)` be an address
  constant; like clang's, it may lie outside its array (`arr[-1]`). The type must be a complete
  struct or union, each `.member` must name a member of a struct or union, each `[index]` must
  follow an array, and the designated member may not be a bit-field — each an error, as in clang.
- **Initializers**: designators (`.f`, `[i]`, chains), brace elision, a string for a `char` array
  (whose NUL may be left out when the array is exactly as long), array sizes from the initializer,
  and excess elements refused.
- **Layout**: members in order with no padding. Bit-fields take the bits after the last one and may
  cross bytes; a zero-width bit-field moves to the next multiple of its type's size, and a member
  that is not a bit-field starts at the next byte — what clang does under `#pragma pack(1)`. A
  flexible array member adds nothing to the size.
- **Statements**: conditions are scalars, a `switch` value an integer; `break`, `continue`, `case`
  and `default` only where they belong; no duplicate case value, default or label; every `goto`'s
  label defined in its function; `return` checked against the function's type.

## Code generation

There is no intermediate form: code is written straight from the typed tree, one function at a time.

- **Values.** Every expression leaves its value in D (A high). A value of a one-byte type is held
  extended to all of D — sign-extended for `signed char`, zero-extended for `char`, `unsigned char`
  and `_Bool` — so arithmetic is always 16-bit and only a store or a conversion to a narrower type
  looks at the width; conversion to `_Bool` makes 0 or 1. An expression of struct, union, array or
  function type leaves its address.
- **The frame.** A function reserves one frame for every local of every block (sibling blocks share
  space) and every temporary object, with `ADD SP, #-n`; there is no frame pointer. A temporary is
  pushed, and the generator counts the bytes pushed, so a local or parameter is `[SP+o]`; past 127
  bytes it is reached through X (`MOV X, SP` / `ADD X, #o`). Parameters are above the return
  address, the hidden struct-result pointer first. Because a parameter's offset depends on the size
  of the frame, each function is generated twice and the first walk only measures it.
- **Registers.** X is scratch and never live across a subexpression's code: an address that must
  survive one is pushed. Y, callee-saved, is used only to copy a struct, saved around the copy.
- **Operators.** A constant right operand is folded into the instruction: `ADD B, #lo` / `ADC A, #hi`,
  byte-wise `AND`/`OR`/`XOR` that skip a byte the constant leaves alone, shifts by a constant as
  `SHL`/`ROL` (or `SHR`, `SAR` / `ROR`) per bit after a byte move for 8 or more, multiplication by a
  power of two as a shift, unsigned division and remainder by a power of two as a shift and an
  `AND`. Everything else — `*`, `/`, `%`, a shift by a variable — calls the helper of `runtime.md`
  with the left operand in D and the right in X. Pointer arithmetic scales by the pointee's size,
  and a pointer difference divides by it (an arithmetic shift for a power of two).
- **Comparisons** are `CMP B, lo` / `SBC A, hi` against a pushed operand, or `ADD B, #lo(-k)` /
  `ADC A, #hi(-k)` against a constant k as `abi.md` § Comparisons says: unsigned `>` and `<=`
  compare with k + 1, and the bounds that make the answer fixed (`u < 0`, `s >= -32768`) need no
  compare at all. A condition branches; `&&`, `||` and `!` are branches too, and a truth value is
  made 1 or 0 only where it is used as a value.
- **Branches** are kept apart from the other instructions, whose lengths are known as they are
  written. A branch whose target is beyond a relative branch's −128…127 becomes `JMP` (behind the
  inverse condition when it is conditional), repeated until every one reaches.
- **Calls** follow `abi.md`: arguments right to left, converted to the parameter's type (or promoted
  where there is no prototype or they are variadic), each a word or a struct copied and rounded up to
  an even size; the caller removes them. A struct result goes to a frame temporary whose address is
  the hidden first argument. A call through a pointer is `CALL X`.
- **`switch`** is a chain of compares of the promoted value with each case, then a jump to `default`
  or past the end.
- **Data.** An object with static storage is written from its initializer — flattened the way the
  type checker reads it, with brace elision and designators, later items overriding earlier ones —
  into `.data`, `.rodata` when every byte is `const`, or `.bss` when it is all zeros; an address
  constant is a `.word` the linker finishes. String literals are in `.rodata`. A local's initializer
  zeroes the bytes it does not name and stores the rest. A file-scope object defined with no
  initializer is in `.bss`.
- **Symbols.** C names are the assembly names (`abi.md` § Symbols), exported with `.global` unless
  `static`; a `static` local is `__<function>_<name>_<n>`, a string `__str<n>`, a label of the
  function `.L<n>` and a C label `.U_<name>`. A C name the assembler would read as a register — `a`,
  `b`, `d`, `x`, `y`, `sp`, `f` in either case — is written in parentheses, `[(x)]`, `CALL (f)`.
- **`main`** reaching its `}` returns 0 (C99 §5.1.2.2.3).

The tests compile every program twice — with host clang, natively, and with this compiler, run in
the emulator — and hold the two to the same output and exit status; they also hold the bytes of
`.text` the generator counts to what the assembler makes. The corpus programs under `tests/c/` run
the same way behind drivers of their own (`tests_gen_corpus.sysl`); their code is 744 bytes
(`list.c`), 830 (`strings.c`) and 921 (`state.c`) with no peephole pass.

## What is refused

Each of these is a diagnostic, never a misreading.

| Construct | Diagnostic |
| --- | --- |
| a variadic macro, `...` or `__VA_ARGS__` | `variadic macros are not supported` |
| `#line` | `'#line' is not supported` |
| any other unknown directive (`#warning`, `# 33 "x.c"`) | `unknown preprocessing directive '#warning'` |
| a trigraph | `trigraphs are not supported: '??='` |
| a variable-length array parameter `[*]` | `variable-length array declarators '[*]' are not supported` |
| an old-style parameter list, `int f(a, b)` | `old-style parameter lists are not supported: give each parameter a type` |
| an old-style definition, `int f() int a; { … }` | `old-style function definitions are not supported: declare the parameters in the parentheses` |
| `_Complex`, `_Imaginary` | `'_Complex' types are not supported` |
| a wide character constant or string, `L'a'`, `L"s"` | `wide character constants are not supported`, `wide string literals are not supported` |
| a multi-character constant, `'ab'` | `a character constant holds exactly one character` |
| the GNU designator range `[a ... b] =` | `designator ranges '[a ... b]' are not supported` |
| the GNU case range `case a ... b:` | `case ranges 'case a ... b:' are not supported` |
| an empty struct, enum or initializer list (C99 has none) | `a struct needs at least one member`, `an enum needs at least one enumerator`, `an initializer list needs at least one item` |
| no type specifier (C99 has no implicit `int`) | `expected a type, found 'x'` |
| `long`, `long long`, either `unsigned` (Stage A has no `long`, and never a 16-bit one) | `'long' types are not supported`, `'unsigned long long' types are not supported` |
| `float`, `double`, `long double` | `'float' types are not supported` |
| a floating constant, `1.5` | `floating constants are not supported` |
| an integer constant C would make a `long`: an `l` suffix, a decimal past 32767, any past 65535 | `the integer constant '1L' is a 'long', and 'long' types are not supported`, `the integer constant '32768' does not fit 'int', and 'long' types are not supported` |
| a variable-length array, `int a[n]` | `variable-length arrays are not supported: the size must be an integer constant expression` |
| reading or writing a bit-field (a struct that has them is fine) | `reading or writing the bit-field 'f' is not supported yet` |
| an initializer for a bit-field | `initializing the bit-field 'f' is not supported yet` |
| a variadic function definition, `int f(int a, ...) { … }` (a call through a variadic prototype is fine) | `the variadic function definition 'f' is not supported yet` |
| a subscript in `__builtin_offsetof` that is not a constant, `c[i]` (clang's extension; C99 §7.17 asks for an address constant) | `a subscript in '__builtin_offsetof' must be an integer constant expression` |

`va_start`, `va_arg` and `va_end` come with variadic definitions and `stdarg.h`; until then they are
undeclared names. There is no peephole pass yet.

A variable-length array with a size expression, `int a[n]`, is syntactically an array and is read as
one; the type checker refuses it. The rest of what the checker reports is C99's own rules, which
clang refuses too.
