; __yalibc_scan_hook: the address of __yalibc_scan_float, the scanf family's floating conversions, for
; __yalibc_scan to call through. The import is weak, so it pulls nothing: the word is the conversions'
; address in a program one of whose units imports them (b8cc imports them for a unit that may read a
; floating value), and 0 in any other, where a floating conversion is a matching failure
; (docs/libc.md § Formatted input).

        .rodata
        .global __yalibc_scan_hook
        .weak __yalibc_scan_float

__yalibc_scan_hook:
        .word __yalibc_scan_float
