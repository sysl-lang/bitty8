# The Bitty8 C compiler

`cc/` is the C compiler, module `sh.sysl.bitty8.cc`. What exists is its front end: C99 source to a
syntax tree with a span on every node, a type for every declaration and expression, and a report of
every error. Code generation comes after it.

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

`parse_file(reader, path, dirs)` runs the parse and answers the tree, the files read and the report;
`parse_text(name, text)` does the same for one in-memory file. `show_unit` prints a tree as C.
`check_file` and `check_text` parse and then type-check (a unit with parse errors is not checked) and
answer the parse and the checker: its symbols, its record and enum tables, every expression's type
and constant value by span, and the diagnostics of both.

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
checker is what refuses them (`docs/abi.md`).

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

A variable-length array with a size expression, `int a[n]`, is syntactically an array and is read as
one; the type checker refuses it. The rest of what the checker reports is C99's own rules, which
clang refuses too.
