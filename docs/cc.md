# The Bitty8 C compiler

`cc/` is the C compiler, module `sh.sysl.bitty8.cc`. What exists is its front end: C99 source to a
syntax tree with a span on every node, and a report of every error. Types and code generation come
after it.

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

`parse_file(reader, path, dirs)` runs all of it and answers the tree, the files read and the report;
`parse_text(name, text)` does the same for one in-memory file. `show_unit` prints a tree as C.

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

A variable-length array with a size expression, `int a[n]`, is syntactically an array and is read as
one; whether its size is a constant is the type checker's question.
