; __yalibc_wscan_hook: the address of __yalibc_wscan_float, the wscanf family's floating conversions, for
; __yalibc_wscan to call through. The import is weak, so it pulls nothing: the word is the conversions'
; address in a program one of whose units imports them (b8cc imports them for a unit that may read a
; floating value with a wscanf function), and 0 in any other, where a floating conversion is a
; matching failure (docs/libc.md § Formatted input).

        .rodata
        .global __yalibc_wscan_hook
        .weak __yalibc_wscan_float

__yalibc_wscan_hook:
        .word __yalibc_wscan_float
