; __yalibc_wide_hook: the address of __yalibc_format_wide, the writer of %lc, %ls and the wprintf family's c
; and s conversions, for __format to call through. The import is weak, so it pulls nothing: the word is
; the writer's address in a program that links a wprintf function (each refers to it) or one of whose
; units imports it (b8cc imports it for a unit that may reach a printf family %lc or %ls), and 0 in any
; other, where %lc and %ls are written as they stand (docs/libc.md § Formatted output).

        .rodata
        .global __yalibc_wide_hook
        .weak __yalibc_format_wide

__yalibc_wide_hook:
        .word __yalibc_format_wide
