; __yalibc_float_hook: the address of __yalibc_format_float, the formatter of the printf family's floating
; conversions, for __format to call through. The import is weak, so it pulls nothing: the word is the
; formatter's address in a program one of whose units imports it (b8cc imports it for a unit that may
; print a floating value), and 0 in any other, which then writes no floating code at all
; (docs/libc.md § Floating conversions).

        .rodata
        .global __yalibc_float_hook
        .weak __yalibc_format_float

__yalibc_float_hook:
        .word __yalibc_format_float
